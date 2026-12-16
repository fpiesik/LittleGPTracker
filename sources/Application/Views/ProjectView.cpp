#include "ProjectView.h"
#include "Application/AppWindow.h"
#include "Application/Controllers/Shortcuts.h"
#include "Application/Mixer/MixerService.h"
#include "Application/Model/ProjectDatas.h"
#include "Application/Model/Scale.h"
#include "Application/Persistency/PersistencyService.h"
#include "Application/Views/ModalDialogs/MessageBox.h"
#include "Application/Views/ModalDialogs/NewProjectDialog.h"
#include "Application/Views/ModalDialogs/SelectProjectDialog.h"
#include "BaseClasses/UIActionField.h"
#include "BaseClasses/UIField.h"
#include "BaseClasses/UIIntVarField.h"
#include "BaseClasses/UITempoField.h"
#include "System/System/System.h"

#if defined(PLATFORM_X64)
#define ACTION_SETTINGS MAKE_FOURCC('S', 'E', 'T', 'S')
#define ACTION_RECORD_OPTIONS MAKE_FOURCC('R', 'O', 'P', 'T')
#endif

#define ACTION_PURGE MAKE_FOURCC('P', 'U', 'R', 'G')
#define ACTION_SAVE MAKE_FOURCC('S', 'A', 'V', 'E')
#define ACTION_SAVE_AS MAKE_FOURCC('S', 'V', 'A', 'S')
#define ACTION_LOAD MAKE_FOURCC('L', 'O', 'A', 'D')
#define ACTION_QUIT MAKE_FOURCC('Q', 'U', 'I', 'T')
#define ACTION_PURGE_INSTRUMENT MAKE_FOURCC('P', 'R', 'G', 'I')
#define ACTION_TEMPO_CHANGED    MAKE_FOURCC('T','E','M','P')
#define ACTION_MIDI_OPTIONS MAKE_FOURCC('M', 'O', 'P', 'T')

static unsigned short ProjectEditMask(const Shortcuts &keys,
                                      unsigned short mask, bool pressed) {
    static const struct {
        Shortcuts::Action action;
        unsigned short direction;
    } edits[] = {
        {Shortcuts::ProjectEditDown, EPBM_DOWN},
        {Shortcuts::ProjectEditUp, EPBM_UP},
        {Shortcuts::ProjectEditLeft, EPBM_LEFT},
        {Shortcuts::ProjectEditRight, EPBM_RIGHT},
    };

    unsigned short fieldMask = 0;
    for (unsigned i = 0; i < sizeof(edits) / sizeof(edits[0]); ++i) {
        if (keys.Matches(edits[i].action, mask, pressed))
            fieldMask |= EPBM_A | edits[i].direction;
    }
    return fieldMask;
}

MidiOptionsView::MidiOptionsView(GUIWindow &window, ViewData *data)
    : FieldView(window, data) {
    GUIPoint position = GetAnchor();
    Variable *device = data->project_->FindVariable(VAR_MIDIDEVICE);
    NAssert(device);
    T_SimpleList<UIField>::Insert(new UIIntVarField(
        position, *device, "MIDI: %s", 0, device->GetListSize(), 1, 1));
    position._y += 1;
    Variable *clockOut = data->project_->FindVariable(VAR_MIDI_CLOCK_OUT);
    NAssert(clockOut);
    T_SimpleList<UIField>::Insert(
        new UIIntVarField(position, *clockOut, "CLOCK OUT: %s", 0, 3, 1, 1));
}

void MidiOptionsView::DrawView() {
    Clear();
    SetColor(CD_NORMAL);
    GUITextProperties props;
    GUIPoint title = GetTitlePosition();
    DrawString(title._x, title._y, "Midi Options", props);
    FieldView::Redraw();
    drawMap();
    EnableNotification();
}

void MidiOptionsView::ProcessButtonMask(unsigned short mask, bool pressed) {
    if (!pressed)
        return;

    const Shortcuts &keys = Shortcuts::Get();
    if (keys.Matches(Shortcuts::RecordOptionsBackAlt, mask, pressed) ||
        keys.Matches(Shortcuts::RecordOptionsBack, mask, pressed)) {
        ViewType type = VT_PROJECT;
        ViewEvent event(VET_SWITCH_VIEW, &type);
        SetChanged();
        NotifyObservers(&event);
        return;
    }
    unsigned short fieldMask = ProjectEditMask(keys, mask, pressed);
    if (keys.Matches(Shortcuts::ProjectUp, mask, pressed))
        fieldMask |= EPBM_UP;
    if (keys.Matches(Shortcuts::ProjectDown, mask, pressed))
        fieldMask |= EPBM_DOWN;
    FieldView::ProcessButtonMask(fieldMask);
}

static void SaveAsProjectCallback(View &v,ModalView &dialog) {

    FileSystemService FSS;
    NewProjectDialog &npd=(NewProjectDialog &)dialog;

    if (dialog.GetReturnCode()>0) {
		std::string str_dstprjdir;
		std::string str_dstsmpdir;

		Path root("root:");
		str_dstprjdir = root.GetName() + "/" + npd.GetName();
		str_dstsmpdir = str_dstprjdir + "/samples/";

		Path path_srcprjdir("project:");
		Path path_srcsmpdir("project:samples");
		Path path_dstprjdir = Path(str_dstprjdir);
		Path path_dstsmpdir = Path(str_dstsmpdir);

        Path path_srclgptdatsav = path_srcprjdir.GetPath() + "lgptsav_tmp.dat";
        Path path_dstlgptdatsav = path_dstprjdir.GetPath() + "/lgptsav.dat";

		if (path_dstprjdir.Exists()) {
			Trace::Log("ProjectView", "Dst Dir '%s' Exist == true",
			path_dstprjdir.GetPath().c_str());
		} else {
			if (FileSystem::GetInstance()->MakeDir(path_dstprjdir.GetPath().c_str()).Failed()) {
				Trace::Log("ProjectView", "Failed to create dir '%s'", path_dstprjdir.GetPath().c_str());
				return;
			};

		if (FileSystem::GetInstance()->MakeDir(path_dstsmpdir.GetPath().c_str()).Failed()) {
			Trace::Log("ProjectView", "Failed to create sample dir '%s'", path_dstprjdir.GetPath().c_str());
			return;
		};

        if (FSS.Copy(path_srclgptdatsav, path_dstlgptdatsav) > -1) {
            FSS.Delete(path_srclgptdatsav);
        }

        I_Dir *idir_srcsmpdir =
            FileSystem::GetInstance()->Open(path_srcsmpdir.GetPath().c_str());
        if (idir_srcsmpdir) {
				idir_srcsmpdir->GetContent("*");
				idir_srcsmpdir->Sort();
				IteratorPtr<Path>it(idir_srcsmpdir->GetIterator());
				for (it->Begin();!it->IsDone();it->Next()) {
					Path &current=it->CurrentItem();
					if (current.IsFile()) {
						Path dstfile = Path((str_dstsmpdir+current.GetName()).c_str());
						Path srcfile = Path(current.GetPath());
						FSS.Copy(srcfile.GetPath(),dstfile.GetPath());
					}
				}
			}

		((ProjectView &)v).OnSaveAsProject((char*)str_dstprjdir.c_str());
		}
    }
}

static void LoadCallback(View &v,ModalView &dialog) {
    MixerService::GetInstance()->SetRenderMode(0);
    if (dialog.GetReturnCode()==MBL_YES) {
		((ProjectView &)v).OnLoadProject() ;
	}
} ;

static void QuitCallback(View &v,ModalView &dialog) {
    MixerService::GetInstance()->SetRenderMode(0);
    if (dialog.GetReturnCode()==MBL_YES) {
		((ProjectView &)v).OnQuit() ;
	}
} ;

static void PurgeCallback(View &v,ModalView &dialog) {
	((ProjectView &)v).OnPurgeInstruments(dialog.GetReturnCode()==MBL_YES) ;
} ;

namespace {
const bool compact = AppWindow::SCREEN_COLUMNS == 40;
const int rightColumn = compact ? 21 : 24;
const int masterValue = rightColumn + (compact ? 8 : 10);

class ExitField : public UIActionField {
  public:
    ExitField(GUIPoint &pos) : UIActionField("EXIT", ACTION_QUIT, pos) {}
    void Draw(GUIWindow &window, int offset) {
        if (HasFocus()) {
            UIActionField::Draw(window, offset);
            return;
        }
        GUITextProperties props;
        GUIPoint pos = GetPosition();
        pos._y += offset;
        static_cast<AppWindow &>(window).SetColor(CD_PLAY);
        window.DrawString(GetString(), pos, props);
    }
};
} // namespace

ProjectView::ProjectView(GUIWindow &w, ViewData *data, const std::string &name)
    : FieldView(w, data), project_(data->project_),
      projectName_(name.compare(0, 5, "lgpt_") == 0 ? name.substr(5) : name),
      lastTick_(0), lastClock_(0) {
    GUIPoint pos(11, 3);
    UITempoField *tempo = new UITempoField(
        ACTION_TEMPO_CHANGED, pos, *project_->FindVariable(VAR_TEMPO),
        "%d [%02X]", Project::MIN_EDIT_TEMPO, Project::MAX_EDIT_TEMPO, 1, 10);
    Insert(tempo);
    tempo->AddObserver(*this);
    tempoField_ = tempo;

    Variable *scale = project_->FindVariable(VAR_SCALE);
    if (scale->GetInt() < 0)
        scale->SetInt(0);
    const struct {
        FourCC id;
        int x, y;
        const char *format;
        int min, max, step;
    } fields[] = {{VAR_MASTERVOL, masterValue, 3, "%d", 10, 100, 10},
                  {VAR_PREGAIN, masterValue, 4, "%d", 10, 200, 10},
                  {VAR_SOFTCLIP, masterValue, 5, "%s", 0, 4, 4},
                  {VAR_SOFTCLIP_GAIN, masterValue, 6, "%s", 0, 1, 1},
                  {VAR_TRANSPOSE, 11, 4, "%3.2d", -48, 48, 12},
                  {VAR_SCALE, 1, 6, "%s", 0, scaleCount - 1, 10},
                  {VAR_RENDER, masterValue, 9, "%s", 0,
                   project_->MAX_RENDER_MODE - 1, 2}};
    for (size_t i = 0; i < sizeof(fields) / sizeof(fields[0]); ++i) {
        GUIPoint value(fields[i].x, fields[i].y);
        Insert(new UIIntVarField(value, *project_->FindVariable(fields[i].id),
                                 fields[i].format, fields[i].min, fields[i].max,
                                 1, fields[i].step));
    }

    const struct {
        const char *label;
        FourCC action;
        int x, y;
    } actions[] = {
        {"LOAD SONG", ACTION_LOAD, 1, 9},
        {"SAVE SONG", ACTION_SAVE, 1, 10},
        {"SAVE SONG AS", ACTION_SAVE_AS, 1, 11},
        {"COMPACT SEQUENCER", ACTION_PURGE, 1, 14},
        {"COMPACT INSTRUMENTS", ACTION_PURGE_INSTRUMENT, 1, 15},
        {"MIDI OPTIONS", ACTION_MIDI_OPTIONS, rightColumn, 11},
#if defined(PLATFORM_X64)
        {"RECORD OPTIONS", ACTION_RECORD_OPTIONS, rightColumn, 10},
        {"SETTINGS", ACTION_SETTINGS, rightColumn, 14},
#endif
    };
    for (size_t i = 0; i < sizeof(actions) / sizeof(actions[0]); ++i) {
        GUIPoint location(actions[i].x, actions[i].y);
        UIActionField *action =
            new UIActionField(actions[i].label, actions[i].action, location);
        action->AddObserver(*this);
        Insert(action);
    }
    GUIPoint exitPos(rightColumn, 15);
    ExitField *exit = new ExitField(exitPos);
    exit->AddObserver(*this);
    Insert(exit);
    SetFocus(tempo);
}

ProjectView::~ProjectView() {
}

void ProjectView::ProcessButtonMask(unsigned short mask, bool pressed) {
    if (!pressed)
        return;

    static const struct {
        Shortcuts::Action action;
        unsigned short fieldMask;
    } fields[] = {
        {Shortcuts::ProjectActivate, EPBM_A},
        {Shortcuts::ProjectTapTempo, EPBM_B},
        {Shortcuts::ProjectDown, EPBM_DOWN},
        {Shortcuts::ProjectUp, EPBM_UP},
        {Shortcuts::ProjectLeft, EPBM_LEFT},
        {Shortcuts::ProjectRight, EPBM_RIGHT},
        {Shortcuts::ProjectNudgeDown, EPBM_B | EPBM_LEFT},
        {Shortcuts::ProjectNudgeUp, EPBM_B | EPBM_RIGHT},
    };

    const Shortcuts &keys = Shortcuts::Get();
    unsigned short fieldMask = ProjectEditMask(keys, mask, pressed);
    for (unsigned i = 0; i < sizeof(fields) / sizeof(fields[0]); ++i)
        if (keys.Matches(fields[i].action, mask, pressed))
            fieldMask |= fields[i].fieldMask;
    processColumnNavigation(fieldMask, rightColumn);

    if (keys.Matches(Shortcuts::ProjectSong, mask, pressed)) {
        ViewType type = VT_SONG;
        ViewEvent event(VET_SWITCH_VIEW, &type);
        SetChanged();
        NotifyObservers(&event);
    } else if (keys.Matches(Shortcuts::ProjectPlay, mask, pressed)) {
        Player *player = Player::GetInstance();
        if (viewData_->renderMode_ > 0 && !player->IsRunning()) {
            viewData_->isRendering_ = true;
            View::SetNotification("Rendering started!");
        } else if (viewData_->isRendering_ && player->IsRunning()) {
            viewData_->isRendering_ = false;
            View::SetNotification("Rendering done!");
        }
        player->OnStartButton(PM_SONG, viewData_->songX_, false,
                              viewData_->songX_);
    }
}

void ProjectView::DrawView() {

    Clear();

    GUITextProperties props;
    const int titleRow = GetTitlePosition()._y;
    SetColor(CD_ROW);
    DrawString(1, titleRow, "PROJECT", props);
    SetColor(CD_NORMAL);
    const int columns = UsesLargeText() ? int(largeTextColumns_)
                                        : int(AppWindow::SCREEN_COLUMNS);
    DrawString(11, titleRow, projectName_.substr(0, columns - 12).c_str(),
               props);

    SetColor(CD_COL_TITLE);
    DrawString(1, 2, "SONG", props);
    DrawString(rightColumn, 2, "MASTER", props);
    DrawString(1, 8, "FILE", props);
    DrawString(rightColumn, 8, "OUTPUT", props);
    DrawString(1, 13, "CLEANUP", props);
    DrawString(rightColumn, 13, "SYSTEM", props);

    SetColor(CD_MUTE);
    DrawString(1, 3, "TEMPO", props);
    DrawString(1, 4, "TRANSP", props);
    DrawString(1, 5, "SCALE", props);
    DrawString(rightColumn, 3, "VOLUME", props);
    DrawString(rightColumn, 4, "DRIVE", props);
    DrawString(rightColumn, 5, "CLIP", props);
    DrawString(rightColumn, 6, "GAIN", props);
    DrawString(rightColumn, 9, "RENDER", props);
    drawBar(masterValue + 4, 3, project_->FindVariable(VAR_MASTERVOL)->GetInt(),
            100);
    drawBar(masterValue + 4, 4, project_->FindVariable(VAR_PREGAIN)->GetInt(),
            200);

    FieldView::Redraw();
    drawMap();

    int currentMode = project_->GetRenderMode();
    if ((viewData_->renderMode_ != currentMode) && !MixerService::GetInstance()->IsRendering()) {
        // Mode changed
        if (currentMode > 0 && viewData_->renderMode_ == 0) {
            const std::string hint =
                "Rendering on, press " +
                Shortcuts::Get().KeyNames(Shortcuts::ProjectPlay);
            View::SetNotification(hint.c_str());
        } else if (currentMode == 0 && viewData_->renderMode_ > 0) {
            View::SetNotification("Rendering off");
        }
        viewData_->renderMode_ = currentMode;
        MixerService::GetInstance()->SetRenderMode(currentMode);
    }

    View::EnableNotification();
};

void ProjectView::Update(Observable &,I_ObservableData *data) {

	if (!hasFocus_) {
		return ;
	}

# ifdef _64BIT
	int fourcc=*((int*)data);
#else
    int fourcc = (unsigned int)data;
#endif

    UIField *focus = GetFocus();
    if (fourcc!= ACTION_TEMPO_CHANGED) {
		focus->ClearFocus() ;
		focus->Draw(w_) ;
		w_.Flush() ;
		focus->SetFocus() ;
	} else {
		focus=tempoField_ ;
	}
    Player *player = Player::GetInstance();
    switch (fourcc) {
    case ACTION_MIDI_OPTIONS: {
        ViewType type = VT_MIDI_OPTIONS;
        ViewEvent event(VET_SWITCH_VIEW, &type);
        SetChanged();
        NotifyObservers(&event);
        break;
    }
#if defined(PLATFORM_X64)
    case ACTION_SETTINGS:
    case ACTION_RECORD_OPTIONS: {
        ViewType type = fourcc == ACTION_SETTINGS ? VT_SETTINGS : VT_RECORD_OPTIONS;
        ViewEvent event(VET_SWITCH_VIEW, &type);
        SetChanged();
        NotifyObservers(&event);
        break;
    }
#endif
		case ACTION_PURGE:
			project_->Purge() ;
			break ;
		case ACTION_PURGE_INSTRUMENT:
		{
            MessageBox *mb = new MessageBox(*this, "Purge unused samples?",
                                            MBBF_YES | MBBF_NO);
            DoModal(mb,PurgeCallback) ;
			break ;
		}
        case ACTION_SAVE: {
            MixerService::GetInstance()->SetRenderMode(0);
            PersistencyService *service = PersistencyService::GetInstance();
            service->Save();
            break;
        }
        case ACTION_SAVE_AS: {
            PersistencyService *service = PersistencyService::GetInstance();
            service->Save("project:lgptsav_tmp.dat");
            NewProjectDialog *mb = new NewProjectDialog(*this, "root:");
            DoModal(mb, SaveAsProjectCallback);
            break;
        }
        case ACTION_LOAD: {
            MessageBox *mb = new MessageBox(
                *this, "Load song and lose changes ?", MBBF_YES | MBBF_NO);
            DoModal(mb, LoadCallback);
            break;
        }
        case ACTION_QUIT: {
            MessageBox *mb = new MessageBox(*this, "Quit and lose faith ?",
                                            MBBF_YES | MBBF_NO);
            DoModal(mb, QuitCallback);
            break;
        }
        case ACTION_TEMPO_CHANGED:
			break ;
		default:
			NInvalid ;
			break ;
	} ;
    focus->Draw(w_) ;
	isDirty_=true ;
} ;

void ProjectView::OnPurgeInstruments(bool removeFromDisk) {
	project_->PurgeInstruments(removeFromDisk) ;
} ;

void ProjectView::OnLoadProject() {
	ViewEvent ve(VET_QUIT_PROJECT) ;
	SetChanged();
	NotifyObservers(&ve) ;
} ;

void ProjectView::OnSaveAsProject(char * data) {
        ViewEvent ve(VET_SAVEAS_PROJECT,data) ;
	SetChanged();
	NotifyObservers(&ve) ;
} ;

void ProjectView::OnQuit() {
	ViewEvent ve(VET_QUIT_APP) ;
	SetChanged();
	NotifyObservers(&ve) ;
} ;
