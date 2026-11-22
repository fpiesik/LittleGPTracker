
#include "InstrumentBank.h"
#include "Application/Instruments/MidiInstrument.h"
#include "Application/Instruments/SampleInstrument.h"
#include "Application/Instruments/SamplePool.h"
#include "Application/Model/Config.h"
#include "Application/Persistency/PersistencyService.h"
#include "Application/Player/Player.h"
#include "Application/Utils/char.h"
#include "Filters.h"
#include "System/io/Status.h"
#ifdef LGPT_PLAITS
#include "PlaitsInstrument.h"
#endif

const char *InstrumentTypeData[IT_LAST] = {"Sample", "Midi", "PLTS"};

// Contain all instrument definition

InstrumentBank::InstrumentBank():Persistent("INSTRUMENTBANK") {

   	for (int i=0;i<MAX_SAMPLEINSTRUMENT_COUNT;i++) {
        SampleInstrument *s=new SampleInstrument() ;
        instrument_[i]=s ;
    }
	for (int i=0;i<MAX_MIDIINSTRUMENT_COUNT;i++) {
        MidiInstrument *s=new MidiInstrument() ;
        s->SetChannel(i) ;
        instrument_[MAX_SAMPLEINSTRUMENT_COUNT+i]=s ;
    }
    Status::Set("All instrument loaded") ;
} ;

//
// Assigns default instruments value for new project
//

void InstrumentBank::AssignDefaults() {

	SamplePool *pool=SamplePool::GetInstance() ;
   	for (int i=0;i<MAX_SAMPLEINSTRUMENT_COUNT;i++) {
        if (instrument_[i]->GetType() != IT_SAMPLE)
            continue;
        SampleInstrument *s=(SampleInstrument*)instrument_[i] ;
		if (i<pool->GetNameListSize()) {
	        s->AssignSample(i) ;
		} else {
			s->AssignSample(-1) ;
		} 
    } ;
} ;

InstrumentBank::~InstrumentBank() {
	for (int i=0;i<MAX_INSTRUMENT_COUNT;i++) {
		delete instrument_[i] ;
	}	
} ;

I_Instrument *InstrumentBank::GetInstrument(int i) {
	return instrument_[i] ;
} ;

bool InstrumentBank::SetType(int i, InstrumentType type) {
    if (i < 0 || i >= MAX_SAMPLEINSTRUMENT_COUNT ||
        (instrument_[i]->GetType() != IT_SAMPLE &&
         instrument_[i]->GetType() != IT_PLAITS))
        return false;
    if (type != IT_SAMPLE && type != IT_PLAITS)
        return false;
#ifndef LGPT_PLAITS
    if (type == IT_PLAITS)
        return false;
#endif
    if (instrument_[i]->GetType() == type)
        return true;
    I_Instrument *replacement = 0;
#ifdef LGPT_PLAITS
    if (type == IT_PLAITS)
        replacement = new PlaitsInstrument();
    else
#endif
        replacement = new SampleInstrument();
    replacement->Init();
    I_Instrument *old = instrument_[i];
    Player::GetInstance()->ReplaceInstrument(old, replacement);
    instrument_[i] = replacement;
    delete old;
    return true;
}

void InstrumentBank::SaveContent(TiXmlNode *node) {
	char hex[3] ;
	for (int i=0;i<MAX_INSTRUMENT_COUNT;i++) {

		I_Instrument *instr=instrument_[i] ;
		if (!instr->IsEmpty()) {
			TiXmlElement data("INSTRUMENT") ;
			hex2char(i,hex) ;
			data.SetAttribute("ID",hex) ;
			data.SetAttribute("TYPE",InstrumentTypeData[instr->GetType()]) ;

			IteratorPtr<Variable> it(instr->GetIterator()) ;
			int count=0 ;
			for (it->Begin();!it->IsDone();it->Next()) {
				Variable &v=it->CurrentItem() ;
				TiXmlElement param("PARAM") ;
				param.SetAttribute("NAME",v.GetName()) ;
				param.SetAttribute("VALUE",v.GetString()) ;
				data.InsertEndChild(param) ;
				count++ ;
			}
            if (instr->GetType() == IT_SAMPLE) {
                const std::vector<int> &ends =
                    static_cast<SampleInstrument *>(instr)->GetSliceEnds();
                for (size_t i = 0; i < ends.size(); ++i) {
                    TiXmlElement slice("PARAM");
                    slice.SetAttribute("NAME", "slice end");
                    slice.SetAttribute("VALUE", ends[i]);
                    data.InsertEndChild(slice);
                }
            }
            if (count) node->InsertEndChild(data) ;
		}
	}
} ;

void InstrumentBank::RestoreContent(TiXmlElement *element) {

	TiXmlElement *current=element->FirstChildElement() ;

	PersistencyDocument *doc=(PersistencyDocument *)element->GetDocument() ;
  if (doc->version_ < 130)
  {
    if (Config::GetInstance()->GetValue("LEGACYDOWNSAMPLING") != NULL)
    {
      SampleInstrument::EnableDownsamplingLegacy();
    }
  }
	while (current) {

		// Check it is an instrument
		
		if (!strcmp(current->Value(),"INSTRUMENT")) {

			// Get the instrument ID
			
			const char* hexid=current->Attribute("ID") ;
			unsigned char b1=(c2h__(hexid[0]))<<4 ;
			unsigned char b2=c2h__(hexid[1]) ;
			unsigned char id=b1+b2 ;			

			InstrumentType it=IT_LAST ;
			const char* instype=current->Attribute("TYPE") ;
			if (instype) {
				for (int i=0;i<IT_LAST;i++) {
					if (!strcmp(instype,InstrumentTypeData[i])) {
						it=(InstrumentType)i ;
						break ;
					}
				}
			} else {
				it=(id<MAX_SAMPLEINSTRUMENT_COUNT)?IT_SAMPLE:IT_MIDI ;
			} ;
            // Unknown/disabled types must never leave a dangling instrument.
            bool supported = it == IT_SAMPLE || it == IT_MIDI;
#ifdef LGPT_PLAITS
            supported = supported || it == IT_PLAITS;
#endif
            if (!supported) {
                Trace::Error("Unsupported instrument type: %s",
                             instype ? instype : "unknown");
                current = current->NextSiblingElement();
                continue;
            }
            if (id<MAX_INSTRUMENT_COUNT) {
        I_Instrument *instr=instrument_[id] ;
				if (instr->GetType()!=it) {
					delete instr ;
					switch (it) {
						case IT_SAMPLE:
							instr=new SampleInstrument() ;
							break ;
#ifdef LGPT_PLAITS
                        case IT_PLAITS:
                            instr = new PlaitsInstrument();
                            break;
#endif
                        case IT_MIDI:
							instr=new MidiInstrument() ;
							break ;
                        default:
                            break;
                    }
					instrument_[id]=instr ;
				} ;

                Variable *sliceBase = instr->FindVariable(SIP_SLICEBASE);
                if (sliceBase)
                    sliceBase->SetInt(-1);
                std::vector<int> ends;
                bool validEnds = true;
                for (TiXmlElement *param = current->FirstChildElement("PARAM");
                     param; param = param->NextSiblingElement("PARAM")) {
                    const char *name=param->Attribute("NAME") ;
					const char *value=param->Attribute("VALUE") ;
                    if (!name || !value)
                        continue;
                    if (it == IT_SAMPLE && !strcmp(name, "slice end")) {
                        int end;
                        validEnds = validEnds &&
                                    param->QueryIntAttribute("VALUE", &end) ==
                                        TIXML_SUCCESS &&
                                    end > (ends.empty() ? 0 : ends.back()) &&
                                    ends.size() < SampleInstrument::MAX_SLICES;
                        if (validEnds)
                            ends.push_back(end);
                        continue;
                    }

          // Convert old filter dist to newer filter mode

          if (!strcmp(name,"filter dist"))
          {
            name = "filter mode";
            if (!strcmp(value,"none"))
            {
              value = "original";
            }
            else
            {
              value = "scream";
            }
          }

					IteratorPtr<Variable> it(instr->GetIterator()) ;
					for (it->Begin();!it->IsDone();it->Next()) {
						Variable &v=it->CurrentItem() ;
						if (!strcmp(v.GetName(),name)) {
							v.SetString(value) ;
						} ;
                    }
                }
                if (validEnds && ends.size() > 1 &&
                    int(ends.size()) ==
                        instr->FindVariable(SIP_SLICES)->GetInt())
                    static_cast<SampleInstrument *>(instr)->SwapSliceEnds(ends);
                if (sliceBase && sliceBase->GetInt() < 0)
                    sliceBase->SetInt(
                        instr->FindVariable(SIP_SLICES)->GetInt() > 1
                            ? 0
                            : NOTE_C0);
                if (doc->version_ < 38) {
                    Variable *cvl=instr->FindVariable(SIP_CRUSHVOL) ;
					Variable *vol=instr->FindVariable(SIP_VOLUME);
					Variable *crs=instr->FindVariable(SIP_CRUSH) ;
					if ((vol)&&(cvl)&&(crs)) {
						if (crs->GetInt()!=16) {
							int temp=vol->GetInt() ;
							vol->SetInt(cvl->GetInt()) ;
							cvl->SetInt(temp) ;
						}
					} ;
                }
            }
		}
		current=current->NextSiblingElement() ;
	} ;
};

void InstrumentBank::Init() {
	for (int i=0;i<MAX_INSTRUMENT_COUNT;i++) {
		instrument_[i]->Init() ;
	}
}

unsigned short InstrumentBank::GetNext() {
    return findFreeSlot(NO_MORE_INSTRUMENT);
}

unsigned short InstrumentBank::findFreeSlot(unsigned short excluded) {
    for (int i = 0; i < MAX_SAMPLEINSTRUMENT_COUNT; i++) {
        if (i == excluded || instrument_[i]->GetType() != IT_SAMPLE)
            continue;
        Variable *sample = instrument_[i]->FindVariable(SIP_SAMPLE);
        if (sample && sample->GetInt() == -1)
            return i;
    }
    return NO_MORE_INSTRUMENT;
};

unsigned short InstrumentBank::Clone(unsigned short i) {
    if (i >= MAX_INSTRUMENT_COUNT)
        return NO_MORE_INSTRUMENT;
    unsigned short next = findFreeSlot(i);
    if (next == NO_MORE_INSTRUMENT)
        return NO_MORE_INSTRUMENT;
    I_Instrument *src = instrument_[i];
    I_Instrument *dst = instrument_[next];
    delete dst ;
  
	if (src->GetType()==IT_SAMPLE) {
		dst=new SampleInstrument() ;
#ifdef LGPT_PLAITS
    } else if (src->GetType() == IT_PLAITS) {
        dst = new PlaitsInstrument();
#endif
    } else {
		dst=new MidiInstrument() ;
	}
	instrument_[next]=dst ;
	IteratorPtr<Variable> it(src->GetIterator()) ;
	for (it->Begin();!it->IsDone();it->Next()) {
		Variable &srcV=it->CurrentItem() ;
		Variable *dstV=dst->FindVariable(srcV.GetID()) ;
		if (dstV) {
			dstV->CopyFrom(srcV) ;
		}
	}
    if (src->GetType() == IT_SAMPLE) {
        std::vector<int> ends =
            static_cast<SampleInstrument *>(src)->GetSliceEnds();
        if (!ends.empty())
            static_cast<SampleInstrument *>(dst)->SwapSliceEnds(ends);
    }
    return next;
}

void InstrumentBank::OnStart() {
	for (int i=0;i<MAX_INSTRUMENT_COUNT;i++) {
		instrument_[i]->OnStart() ;
	}
	init_filters() ;
} ;
