#include "Song.h"
#include "System/io/Status.h"
#include "Application/Utils/HexBuffers.h"
#include "Application/Instruments/CommandList.h"
#include "Table.h"
#include <stdlib.h>
#include <string.h>
#include <assert.h>


Song::Song():Persistent("SONG") {

	data_=(unsigned char *)SYS_MALLOC(SONG_CHANNEL_COUNT*SONG_ROW_COUNT) ;
	memset(data_,0xFF,SONG_CHANNEL_COUNT*SONG_ROW_COUNT) ;
	
	chain_=new Chain() ;   // Allocate chain datas
	phrase_=new Phrase() ; // Allocate phrase datas
} ;

Song::~Song() {
	if (data_!=NULL) SYS_FREE (data_) ;
	delete chain_ ;
	delete phrase_ ;
} ;

#ifdef __ppc__
static void swapPhraseParameters(Phrase *phrase) {
    for (int lane = 0; lane < Phrase::FX_COUNT; ++lane) {
        ushort *params = phrase->parameters(lane);
        for (int i = 0; i < PHRASE_COUNT * 16; ++i)
            params[i] = Swap16(params[i]);
    }
}
#endif

void Song::SaveContent(TiXmlNode *node) {
#ifdef __ppc__
    swapPhraseParameters(phrase_);
#endif
    // Keep a valid eight-track projection for older versions.
    unsigned char legacy[SONG_ROW_COUNT * 8];
    for (int row = 0; row < SONG_ROW_COUNT; ++row)
        memcpy(legacy + row * 8, data_ + row * SONG_CHANNEL_COUNT, 8);
    saveHexBuffer(node, "SONG", legacy, sizeof(legacy));
    if (SONG_CHANNEL_COUNT == 12)
        saveHexBuffer(node, "SONG12", data_,
                      SONG_ROW_COUNT * SONG_CHANNEL_COUNT);
    saveHexBuffer(node, "CHAINS", chain_->data_, CHAIN_COUNT * 16);
    saveHexBuffer(node,"TRANSPOSES",chain_->transpose_,CHAIN_COUNT*16) ;
    saveHexBuffer(node, "VELOCITY", phrase_->velocity_, PHRASE_COUNT * 16);
    saveHexBuffer(node,"NOTES",phrase_->note_,PHRASE_COUNT*16) ;
	saveHexBuffer(node,"INSTRUMENTS",phrase_->instr_,PHRASE_COUNT*16) ;
	saveHexBuffer(node,"COMMAND1",phrase_->cmd1_,PHRASE_COUNT*16) ;
	saveHexBuffer(node,"PARAM1",phrase_->param1_,PHRASE_COUNT*16) ;
	saveHexBuffer(node,"COMMAND2",phrase_->cmd2_,PHRASE_COUNT*16) ;
	saveHexBuffer(node,"PARAM2",phrase_->param2_,PHRASE_COUNT*16) ;
    saveHexBuffer(node, "COMMAND3", phrase_->cmd3_, PHRASE_COUNT * 16);
    saveHexBuffer(node, "PARAM3", phrase_->param3_, PHRASE_COUNT * 16);
#ifdef __ppc__
    swapPhraseParameters(phrase_);
#endif
} ;

void Song::RestoreContent(TiXmlElement *element) {
    const int steps = PHRASE_COUNT * 16;
    memset(phrase_->cmd3_, '-', steps * sizeof(FourCC));
    memset(phrase_->param3_, 0, steps * sizeof(ushort));
    memset(phrase_->velocity_, 127, PHRASE_COUNT * 16);
    TiXmlElement *vel = element->FirstChildElement("VELOCITY");
    if (vel) {
        restoreHexBuffer(vel, phrase_->velocity_, PHRASE_COUNT * 16);
        for (int i = 0; i < PHRASE_COUNT * 16; ++i)
            if (phrase_->velocity_[i] > 127)
                phrase_->velocity_[i] = 127;
    }

    TiXmlElement *current = element->FirstChildElement();
    while(current) {
		const char *value=current->Value() ;
		if (!strcmp("SONG",value)) {
            unsigned char legacy[SONG_ROW_COUNT * 8];
            memset(data_, 0xff, SONG_ROW_COUNT * SONG_CHANNEL_COUNT);
            if (restoreHexBuffer(current, legacy, sizeof(legacy)) ==
                sizeof(legacy))
                for (int row = 0; row < SONG_ROW_COUNT; ++row)
                    memcpy(data_ + row * SONG_CHANNEL_COUNT, legacy + row * 8,
                           8);
            TiXmlElement *extended = element->FirstChildElement("SONG12");
            if (SONG_CHANNEL_COUNT == 12 && extended) {
                unsigned char full[SONG_ROW_COUNT * SONG_CHANNEL_COUNT];
                if (restoreHexBuffer(extended, full, sizeof(full)) ==
                    sizeof(full))
                    memcpy(data_, full, sizeof(full));
            }
        };
        if (!strcmp("CHAINS",value)) {
			restoreHexBuffer(current,chain_->data_) ;
		} ;
		if (!strcmp("TRANSPOSES",value)) {
			restoreHexBuffer(current,chain_->transpose_) ;
		} ;
		if (!strcmp("NOTES",value)) {
			restoreHexBuffer(current,phrase_->note_) ;
		} ;
		if (!strcmp("INSTRUMENTS",value)) {
			restoreHexBuffer(current,phrase_->instr_) ;
		} ;
		if (!strcmp("COMMAND1",value)) {
			restoreHexBuffer(current,(uchar *)phrase_->cmd1_) ;
		} ;
		if (!strcmp("PARAM1",value)) {
			restoreHexBuffer(current,(uchar *)phrase_->param1_) ;
		} ;
		if (!strcmp("COMMAND2",value)) {
			restoreHexBuffer(current,(uchar *)phrase_->cmd2_) ;
		} ;
		if (!strcmp("PARAM2",value)) {
			restoreHexBuffer(current,(uchar *)phrase_->param2_) ;
		} ;
        if (!strcmp("COMMAND3", value))
            restoreHexBuffer(current, (uchar *)phrase_->cmd3_, steps * sizeof(FourCC));
        if (!strcmp("PARAM3", value))
            restoreHexBuffer(current, (uchar *)phrase_->param3_, steps * sizeof(ushort));
		current=current->NextSiblingElement() ;
	} ;
	
#ifdef __ppc__
    swapPhraseParameters(phrase_);
#endif
    Status::Set("Restoring allocation") ;

	// Restore chain & phrase allocation table

	unsigned char *data=data_ ;
	for (int i=0;i<256*SONG_CHANNEL_COUNT;i++) {
		if (*data!=0xFF) {
			if (*data<0x80) {
				chain_->SetUsed(*data) ;
			}	
		}
	 	data++ ;
	}

    data=chain_->data_ ;

	for (int i=0;i<CHAIN_COUNT;i++) {
        for (int j=0;j<16;j++) {
            if (*data!=0xFF) {
                chain_->SetUsed(i) ;
                phrase_->SetUsed(*data) ;
			}
            data++ ;
        } ;
    }

    TableHolder *tables = TableHolder::GetInstance();
    for (int step = 0; step < steps; ++step) {
        if (phrase_->note_[step] != 0xff)
            phrase_->SetUsed(step / 16);
        for (int lane = 0; lane < Phrase::FX_COUNT; ++lane) {
            if (phrase_->commands(lane)[step] == I_CMD_TABL) {
                ushort &param = phrase_->parameters(lane)[step];
                param &= 0x7f;
                tables->SetUsed(param);
            }
        }
    }
};
