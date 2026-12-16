#include "InstrumentView.h"
#include "Application/AppWindow.h"
#include "Application/Controllers/Shortcuts.h"
#include "Application/Utils/char.h"
#ifdef LGPT_PLAITS
#include "Application/Instruments/PlaitsInstrument.h"
#endif

#define SIP_EDIT MAKE_FOURCC('E', 'D', 'I', 'T')
#define SIP_ENGINE MAKE_FOURCC('E', 'N', 'G', 'N')
#include "Application/Instruments/MidiInstrument.h"
#include "Application/Instruments/SampleInstrument.h"
#include "Application/Instruments/SamplePool.h"
#include "Application/Model/Config.h"
#include "BaseClasses/UIBigHexVarField.h"
#include "BaseClasses/UIIntVarOffField.h"
#include "BaseClasses/UINoteVarField.h"
#include "Foundation/Variables/Variable.h"
#include "ModalDialogs/ImportSampleDialog.h"
#include "ModalDialogs/MessageBox.h"
#include "System/FileSystem/FileSystem.h"
#include "System/System/System.h"

namespace {
const bool compact = AppWindow::SCREEN_COLUMNS == 40;
const int leftValue = 11;
const int rightLabel = compact ? 20 : 23;
const int rightValue = rightLabel + (compact ? 8 : 10);

class ModeField : public UIIntVarField {
  public:
    ModeField(GUIPoint &pos, Variable &value, int max)
        : UIIntVarField(pos, value, "%s", 0, max, 1, 1) {}

    void Draw(GUIWindow &window, int offset) {
        GUITextProperties props;
        props.invert_ = HasFocus();
        static_cast<AppWindow &>(window).SetColor(HasFocus() ? CD_CURSOR
                                                             : CD_ROW);
        GUIPoint pos = GetPosition();
        pos._y += offset;
        const char *text = src_.GetType() == Variable::BOOL
                               ? (src_.GetInt() ? "ON" : "OFF")
                               : src_.GetString();
        window.DrawString(text, pos, props);
    }
};

struct Parameter {
    FourCC id;
    const char *label;
    int row;
    bool right;
    const char *format;
    int min, max, step;
};

const Parameter sampler[] = {
    {SIP_TABLEAUTO, "AUTO", 4, true, "%s", 0, 1, 1},
    {SIP_ROOTNOTE, "ROOT", 7, false, "%s", NOTE_C0, NOTE_C9, 12},
    {SIP_FINETUNE, "DETUNE", 8, false, "%02X", 0, 255, 16},
    {SIP_START, "START", 9, false, "%07X", 0, 0, 16},
    {SIP_INTERPOLATION, "INTERP", 10, false, "%s", 0, 1, 1},
    {SIP_VOLUME, "VOLUME", 7, true, "%02X", 0, 255, 10},
    {SIP_PAN, "PAN", 8, true, "%02X", 0, 254, 16},
    {SIP_ATTENUATE, "ATTEN", 9, true, "%02X", 1, 255, 16},
    {SIP_FILTMODE, "MODE", 13, false, "%s", 0, 2, 1},
    {SIP_FILTMIX, "TYPE", 14, false, "%02X", 0, 255, 16},
    {SIP_FILTCUTOFF, "CUTOFF", 15, false, "%02X", 0, 255, 16},
    {SIP_FILTRESO, "RES", 16, false, "%02X", 0, 255, 16},
    {SIP_CRUSH, "CRUSH", 13, true, "%d", 1, 16, 4},
    {SIP_CRUSHVOL, "DRIVE", 14, true, "%02X", 0, 255, 16},
    {SIP_DOWNSMPL, "DOWN", 15, true, "%d", 0, 8, 4},
    {SIP_FBTUNE, "TUNE", 19, false, "%02X", 0, 255, 16},
    {SIP_FBMIX, "MIX", 20, false, "%02X", 0, 255, 16},
    {SIP_TABLE, "TABLE", 4, false, "%2.2X", 0, 127, 16}};
const size_t samplerCount = sizeof(sampler) / sizeof(sampler[0]);
} // namespace

#ifdef LGPT_PLAITS
static const char *engineNames[] = {"Sampler", "Plaits"};
#endif

void ImportSampleDialogCallback(View &v, ModalView &dialog) {
    ((InstrumentView &)v).OnFocus();
}

InstrumentView::InstrumentView(GUIWindow &w, ViewData *data)
    : FieldView(w, data),
#ifdef LGPT_PLAITS
      engine_("engine", SIP_ENGINE, engineNames, 2, 0),
#endif
      editSample_("edit", SIP_EDIT, 0) {

    project_ = data->project_;
    lastFocusID_=0 ;
	current_=0 ;
    currentIndex_ = -1;
    onInstrumentChange() ;
}

InstrumentView::~InstrumentView() {
    if (current_ &&
        project_->GetInstrumentBank()->GetInstrument(currentIndex_) == current_)
        current_->RemoveObserver(*this);
}

GUIPoint InstrumentView::GetAnchor() {
    GUIPoint position = View::GetAnchor();
    if (w_.GetRect().Width() == 480)
        --position._y;
    return position;
}

InstrumentType InstrumentView::getInstrumentType() {
	int i=viewData_->currentInstrument_ ;
	InstrumentBank *bank=viewData_->project_->GetInstrumentBank() ;
	I_Instrument *instrument=bank->GetInstrument(i) ;
    return instrument->GetType() ;
} ;

void InstrumentView::onInstrumentChange() {

	ClearFocus() ;

    int i = viewData_->currentInstrument_;
    InstrumentBank *bank=viewData_->project_->GetInstrumentBank() ;
    I_Instrument *next = bank->GetInstrument(i);
    bool changed = current_ != next;
    // Another view may have replaced the old slot while this view was hidden.
    // Never dereference a cached pointer unless the bank still owns it.
    if (changed && current_ && bank->GetInstrument(currentIndex_) == current_)
        current_->RemoveObserver(*this);
    current_ = next;
    currentIndex_ = i;
    T_SimpleList<UIField>::Empty();

    InstrumentType it = getInstrumentType();

#ifdef LGPT_PLAITS
    if (it == IT_SAMPLE || it == IT_PLAITS) {
        engine_.SetInt(it == IT_PLAITS ? 1 : 0);
        GUIPoint position(leftValue, 2);
        T_SimpleList<UIField>::Insert(new ModeField(position, engine_, 1));
    }
#endif

    switch (it) {
#ifdef LGPT_PLAITS
    case IT_PLAITS: {
        PlaitsInstrument *instrument =
            static_cast<PlaitsInstrument *>(current_);
        GUIPoint position(leftValue, 7);
        for (int p = 0; p < PlaitsInstrument::PARAMETER_COUNT; ++p) {
            T_SimpleList<UIField>::Insert(new UIIntVarField(
                position, instrument->Parameter(p),
                p == PlaitsInstrument::MODEL ? "%d" : "%02X", 0,
                p == PlaitsInstrument::MODEL ? 23 : 255, 1, 16));
            ++position._y;
        }
        break;
    }
#endif
    case IT_MIDI:
        fillMidiParameters();
        break;
    case IT_SAMPLE:
        fillSampleParameters();
        break;
    default:
        break;
    };

    UIField *focus = 0;
    IteratorPtr<UIField> fields(T_SimpleList<UIField>::GetIterator());
    for (fields->Begin(); !fields->IsDone(); fields->Next()) {
        UIField &field = fields->CurrentItem();
        if (field.IsStatic())
            continue;
        const FourCC id = static_cast<UIIntVarField &>(field).GetVariableID();
        if (id == lastFocusID_) {
            focus = &field;
            break;
        }
        if (!focus && id != SIP_ENGINE)
            focus = &field;
    }
    SetFocus(focus);
    // A parameter notification may already be iterating this observer list.
    if (changed)
        current_->AddObserver(*this);
} ;

void InstrumentView::fillSampleParameters() {
    SampleInstrument *instrument = static_cast<SampleInstrument *>(current_);
    const bool large = w_.GetRect().Width() == 480;
    GUIPoint position(leftValue, 3);
    Insert(new UIIntVarField(position, *instrument->FindVariable(SIP_SAMPLE),
                             compact ? "%.22s" : (large ? "%.30s" : "%.42s"), 0,
                             SamplePool::GetInstance()->GetNameListSize() - 1,
                             1, 16));
    position._x = (large && !compact ? int(largeTextColumns_)
                                     : int(AppWindow::SCREEN_COLUMNS)) -
                  5;
    Insert(new UIIntVarField(position, editSample_, "EDIT", 0, 0, 0, 0));

    for (size_t i = 0; i < samplerCount; ++i) {
        const Parameter &p = sampler[i];
        GUIPoint pos(p.right ? rightValue : leftValue, p.row);
        Variable &v = *instrument->FindVariable(p.id);
        if (p.id == SIP_TABLEAUTO || p.id == SIP_FILTMODE ||
            p.id == SIP_INTERPOLATION)
            Insert(new ModeField(pos, v, p.max));
        else if (p.id == SIP_ROOTNOTE)
            Insert(
                new UINoteVarField(pos, v, p.format, p.min, p.max, 1, p.step));
        else if (p.id == SIP_START)
            Insert(new UIBigHexVarField(pos, v, 7, p.format, 0,
                                        instrument->GetSampleSize() - 1,
                                        p.step));
        else if (p.id == SIP_TABLE)
            Insert(new UIIntVarOffField(pos, v, p.format, p.min, p.max, 1,
                                        p.step));
        else
            Insert(
                new UIIntVarField(pos, v, p.format, p.min, p.max, 1, p.step));
    }
}

void InstrumentView::fillMidiParameters() {

	int i=viewData_->currentInstrument_ ;
	InstrumentBank *bank=viewData_->project_->GetInstrumentBank() ;
	I_Instrument *instr=bank->GetInstrument(i) ;
	MidiInstrument *instrument=(MidiInstrument *)instr  ;
	GUIPoint position=GetAnchor() ;

	Variable *v=instrument->FindVariable(MIP_CHANNEL) ;
	UIIntVarField* f1=new UIIntVarField(position,*v,"channel: %2.2d",0,0x0F,1,0x04,1) ;
    T_SimpleList<UIField>::Insert(f1);

    position._y += 1;
    v=instrument->FindVariable(MIP_VOLUME) ;
	f1=new UIIntVarField(position,*v,"volume: %2.2X",0,0xFF,1,0x10) ;
	T_SimpleList<UIField>::Insert(f1) ;

	position._y+=1;
	v=instrument->FindVariable(MIP_NOTELENGTH) ;
	f1=new UIIntVarField(position,*v,"length: %2.2X",0,0xFF,1,0x10) ;
	T_SimpleList<UIField>::Insert(f1) ;

	v=instrument->FindVariable(MIP_TABLEAUTO) ;
	position._y+=2 ;
	UIIntVarField *f2=new UIIntVarField(position,*v,"automation: %s",0,1,1,1) ;
	T_SimpleList<UIField>::Insert(f2) ;

	position._y+=1;
	v=instrument->FindVariable(MIP_TABLE) ;
	f1=new UIIntVarOffField(position,*v,"table: %2.2X",0,0x7F,1,0x10) ;
	T_SimpleList<UIField>::Insert(f1) ;

} ;


void InstrumentView::warpToNext(int offset) {
	int instrument=viewData_->currentInstrument_+offset ;
	if (instrument>=MAX_INSTRUMENT_COUNT) {
		instrument=instrument-MAX_INSTRUMENT_COUNT ;
	} ;
	if (instrument<0) {
		instrument=MAX_INSTRUMENT_COUNT+instrument ;
	} ;
	viewData_->currentInstrument_=instrument ;
	onInstrumentChange() ;
	isDirty_=true ;
} ;

static unsigned short instrumentDirections(const Shortcuts &keys,
                                           unsigned short mask, bool edit) {
    static const struct {
        Shortcuts::Action move, adjust;
        unsigned short direction;
    } directions[] = {
        {Shortcuts::InstrumentDown, Shortcuts::InstrumentEditDown, EPBM_DOWN},
        {Shortcuts::InstrumentUp, Shortcuts::InstrumentEditUp, EPBM_UP},
        {Shortcuts::InstrumentLeft, Shortcuts::InstrumentEditLeft, EPBM_LEFT},
        {Shortcuts::InstrumentRight, Shortcuts::InstrumentEditRight,
         EPBM_RIGHT},
    };
    unsigned short result = 0;
    for (unsigned i = 0; i < sizeof(directions) / sizeof(directions[0]); ++i) {
        if (keys.Matches(edit ? directions[i].adjust : directions[i].move, mask,
                         true))
            result |= directions[i].direction;
    }
    return result;
}

bool InstrumentView::AllowsGesture(Shortcuts::Action action) {
    const FourCC field =
        GetFocus() ? static_cast<UIIntVarField *>(GetFocus())->GetVariableID()
                   : 0;
    switch (action) {
    case Shortcuts::InstrumentImportSample:
        return field == SIP_SAMPLE;
    case Shortcuts::InstrumentCloneTable:
    case Shortcuts::InstrumentNewTable:
        return field == SIP_TABLE;
    case Shortcuts::InstrumentOpenEditor:
        return field == SIP_EDIT;
    default:
        return true;
    }
}

void InstrumentView::ProcessButtonMask(unsigned short mask, bool pressed) {

    if (!pressed)
        return;

    isDirty_ = false;
    const Shortcuts &keys = Shortcuts::Get();
    bool engineField = false;
#ifdef LGPT_PLAITS
    // Handle engine edits before the generic field processing. Rebuild only
    // after ProcessArrow returns, so no field deletes itself during a callback.
    engineField =
        GetFocus() &&
        static_cast<UIIntVarField *>(GetFocus())->GetVariableID() == SIP_ENGINE;
    if (engineField &&
        keys.Matches(Shortcuts::InstrumentEngineModifier, mask, pressed)) {
        unsigned short remaining =
            keys.RemainingButtons(Shortcuts::InstrumentEngineModifier, mask);
        unsigned short directions =
            instrumentDirections(keys, remaining, false);
        if (remaining && !directions)
            return;
        viewMode_ = VM_NORMAL;
        FieldView::ProcessButtonMask(EPBM_A | directions);
        InstrumentType type = engine_.GetInt() ? IT_PLAITS : IT_SAMPLE;
        if (type != getInstrumentType()) {
            // AppWindow::onEvent already holds MixerService's lock here.
            ClearFocus();
            T_SimpleList<UIField>::Empty();
            current_->RemoveObserver(*this);
            current_ = 0;
            project_->GetInstrumentBank()->SetType(
                viewData_->currentInstrument_, type);
            lastFocusID_ = SIP_ENGINE;
            viewMode_ = VM_NORMAL;
            onInstrumentChange();
            isDirty_ = true;
        }
        return;
    }
#endif
    if (keys.Matches(Shortcuts::InstrumentOpenEditor, mask, pressed) &&
        GetFocus() &&
        ((UIIntVarField *)GetFocus())->GetVariableID() == SIP_EDIT) {
        viewMode_ = VM_NORMAL;
        ViewType type = VT_SAMPLE_EDITOR;
        ViewEvent event(VET_SWITCH_VIEW, &type);
        SetChanged();
        NotifyObservers(&event);
        return;
    }

    if (GetFocus()) {
        Variable &value =
            static_cast<UIIntVarField *>(GetFocus())->GetVariable();
        FourCC field = value.GetID();
        const Shortcuts::Action create = field == SIP_SAMPLE
                                             ? Shortcuts::InstrumentImportSample
                                             : Shortcuts::InstrumentNewTable;
        if ((viewMode_ == VM_NEW && keys.WaitingFor(create, mask)) ||
            (viewMode_ == VM_CLONE &&
             keys.WaitingFor(Shortcuts::InstrumentCloneTable, mask)))
            return;
        const bool ready = viewMode_ == VM_NEW || !keys.RequiresPrefix(create);
        if (ready && field == SIP_SAMPLE &&
            keys.Matches(Shortcuts::InstrumentImportSample, mask, pressed)) {
            mask =
                keys.RemainingButtons(Shortcuts::InstrumentImportSample, mask);
            Path library(SamplePool::GetInstance()->GetSampleLib());
            if (FileSystem::GetInstance()->GetFileType(
                    library.GetPath().c_str()) != FT_DIR)
                DoModal(new MessageBox(*this, "Can't access the samplelib",
                                       MBBF_OK));
            else
                DoModal(new ImportSampleDialog(*this),
                        ImportSampleDialogCallback);
        } else if (ready && field == SIP_TABLE &&
                   keys.Matches(Shortcuts::InstrumentNewTable, mask, pressed)) {
            mask = keys.RemainingButtons(Shortcuts::InstrumentNewTable, mask);
            int next = TableHolder::GetInstance()->GetNext();
            if (next != NO_MORE_TABLE) {
                value.SetInt(next);
                isDirty_ = true;
            }
        }
    }

    if ((viewMode_ == VM_CLONE ||
         !keys.RequiresPrefix(Shortcuts::InstrumentCloneTable)) &&
        getInstrumentType() != IT_PLAITS && GetFocus() &&
        static_cast<UIIntVarField *>(GetFocus())->GetVariableID() ==
            SIP_TABLE) {
        if (keys.Matches(Shortcuts::InstrumentCloneTable, mask, pressed)) {
            Variable &value =
                static_cast<UIIntVarField *>(GetFocus())->GetVariable();
            if (value.GetInt() == VAR_OFF)
                return;
            int next = TableHolder::GetInstance()->Clone(value.GetInt());
            if (next != NO_MORE_TABLE) {
                value.SetInt(next);
                isDirty_ = true;
            }
            mask = keys.RemainingButtons(Shortcuts::InstrumentCloneTable, mask);
        }
    }

    if (viewMode_ == VM_SELECTION) {
    } else {
        viewMode_ = VM_NORMAL;
    }

    unsigned short edit =
        engineField ? 0 : instrumentDirections(keys, mask, true);
    const unsigned short direction =
        edit ? (EPBM_A | edit) : instrumentDirections(keys, mask, false);
    processColumnNavigation(direction);

    if (keys.Matches(Shortcuts::InstrumentPrevious, mask, pressed))
        warpToNext(-1);
    if (keys.Matches(Shortcuts::InstrumentNext, mask, pressed))
        warpToNext(1);
    if (keys.Matches(Shortcuts::InstrumentPrevious16, mask, pressed))
        warpToNext(-16);
    if (keys.Matches(Shortcuts::InstrumentNext16, mask, pressed))
        warpToNext(16);

    if (GetFocus()) {
        UIIntVarField *field = static_cast<UIIntVarField *>(GetFocus());
        if (field->GetVariableID() == SIP_SAMPLE &&
            getInstrumentType() == IT_SAMPLE &&
            keys.Matches(Shortcuts::InstrumentClearSample, mask, pressed)) {
            current_->Purge();
            isDirty_ = true;
        } else if (field->GetVariableID() == SIP_TABLE &&
                   keys.Matches(Shortcuts::InstrumentClearTable, mask,
                                pressed)) {
            field->GetVariable().SetInt(VAR_OFF);
            isDirty_ = true;
        }
    }
    if (keys.Matches(Shortcuts::InstrumentBeginClone, mask, pressed)) {
        viewMode_ = VM_CLONE;
    } else if (keys.Matches(Shortcuts::InstrumentBeginNew, mask, pressed)) {
        FourCC varID = ((UIIntVarField *)GetFocus())->GetVariableID();
        if (varID == SIP_TABLE || varID == MIP_TABLE || varID == SIP_SAMPLE) {
            viewMode_ = VM_NEW;
        }
    }

    if (keys.Matches(Shortcuts::InstrumentPhrase, mask, pressed)) {
        ViewType type = VT_PHRASE;
        ViewEvent event(VET_SWITCH_VIEW, &type);
        SetChanged();
        NotifyObservers(&event);
    }
    if (keys.Matches(Shortcuts::InstrumentTable, mask, pressed)) {
        InstrumentBank *bank = project_->GetInstrumentBank();
        int table =
            bank->GetInstrument(viewData_->currentInstrument_)->GetTable();
        if (table != VAR_OFF)
            viewData_->currentTable_ = table;
        ViewType type = VT_TABLE2;
        ViewEvent event(VET_SWITCH_VIEW, &type);
        SetChanged();
        NotifyObservers(&event);
    }
    bool fromStart =
        keys.Matches(Shortcuts::InstrumentPlayFromStart, mask, pressed);
    if (fromStart || keys.Matches(Shortcuts::InstrumentPlay, mask, pressed))
        Player::GetInstance()->OnStartButton(PM_PHRASE, viewData_->songX_,
                                             fromStart, viewData_->chainRow_);

    UIIntVarField *field = (UIIntVarField *)GetFocus();
    if (field) {
        lastFocusID_ = field->GetVariableID();
    }
};

void InstrumentView::DrawView() {
    Clear();
    View::EnableNotification();
    GUITextProperties props;
    char title[20];
    SetColor(CD_ROW);
    const InstrumentType type = getInstrumentType();
    sprintf(title, "INST. %02X", viewData_->currentInstrument_);
    DrawString(1, GetTitlePosition()._y, title, props);

    SetColor(CD_COL_TITLE);
    if (type != IT_MIDI) {
        DrawString(1, 2, "ENGINE", props);
#ifndef LGPT_PLAITS
        DrawString(leftValue, 2, "SAMPLER", props);
#endif
    }
    if (type == IT_SAMPLE) {
        DrawString(1, 6, "PLAYBACK", props);
        DrawString(rightLabel, 6, "AMPLIFIER", props);
        DrawString(1, 12, "FILTER", props);
        DrawString(rightLabel, 12, "DISTORTION", props);
        DrawString(1, 18, "FEEDBACK", props);
        SetColor(CD_MUTE);
        DrawString(1, 3, "SAMPLE", props);
        for (size_t i = 0; i < samplerCount; ++i) {
            const Parameter &p = sampler[i];
            DrawString(p.right ? rightLabel : 1, p.row, p.label, props);
            if (p.id == SIP_VOLUME || p.id == SIP_PAN ||
                p.id == SIP_ATTENUATE || p.id == SIP_FILTCUTOFF) {
                SampleInstrument *instrument =
                    static_cast<SampleInstrument *>(current_);
                drawBar((p.right ? rightValue : leftValue) + 3, p.row,
                        instrument->FindVariable(p.id)->GetInt(), p.max,
                        p.id == SIP_PAN);
            }
        }
    }
#ifdef LGPT_PLAITS
    if (type == IT_PLAITS) {
        DrawString(1, 6, "SYNTH", props);
        const char *labels[] = {"MODEL", "HARMONICS", "TIMBRE", "MORPH",
                                "DECAY"};
        SetColor(CD_MUTE);
        for (int i = 0; i < PlaitsInstrument::PARAMETER_COUNT; ++i)
            DrawString(1, 7 + i, labels[i], props);
    }
#endif
    FieldView::Redraw();
    drawMap();
}

void InstrumentView::OnFocus() {
    lastFocusID_ = 0;
    onInstrumentChange();
}

void InstrumentView::Update(Observable &o,I_ObservableData *d) {
	onInstrumentChange() ;
}
