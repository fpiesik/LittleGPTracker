#include "AppWindow.h"
#include "Application/Commands/ApplicationCommandDispatcher.h"
#include "Application/Commands/EventDispatcher.h"
#include "Application/Controllers/Shortcuts.h"
#include "Application/Instruments/SamplePool.h"
#include "Application/Mixer/MixerService.h"
#include "Application/Model/Mixer.h"
#include "Application/Persistency/PersistencyService.h"
#include "Application/Player/TablePlayback.h"
#include "Application/Utils/char.h"
#include "Application/Views/ModalDialogs/MessageBox.h"
#include "Application/Views/ModalDialogs/SelectProjectDialog.h"
#include "Application/Views/SampleEditorView.h"
#include "Foundation/Variables/WatchedVariable.h"
#include "Player/Player.h"
#include "Services/Midi/MidiService.h"
#include "System/Console/Trace.h"
#include "UIFramework/Interfaces/I_GUIWindowFactory.h"
#include "UIFramework/Interfaces/I_GUIWindowImp.h"
#include "Views/UIController.h"
#include <algorithm>
#include <cstdlib>
#include <string.h>

#if defined(PLATFORM_X64)
#include "Application/Views/RecordOptionsView.h"
#include "Application/Views/SettingsView.h"
#include "UIFramework/BasicDatas/FontConfig.h"
#endif
#ifdef SDL2
#include "Adapters/SDL2/GUI/SDLGUIWindowImp.h"
#endif

AppWindow *instance = 0;

GUIColor AppWindow::backgroundColor_(0x1D, 0x0A, 0x1F);
GUIColor AppWindow::normalColor_(0xF5, 0xEB, 0xFF);
GUIColor AppWindow::borderColor_(0xFF, 0x00, 0x8C);
GUIColor AppWindow::songviewfeColor_(0xA5, 0x5B, 0x8F);
GUIColor AppWindow::songview00Color_(0x85, 0x3B, 0x6F);
GUIColor AppWindow::highlightColor_(0xB7, 0x50, 0xD1);
GUIColor AppWindow::highlight2Color_(0xDB, 0x33, 0xDB);
GUIColor AppWindow::consoleColor_(0x00, 0xFF, 0x00);
GUIColor AppWindow::cursorColor_(0xFF, 0x00, 0x8C);
GUIColor AppWindow::playColor_(0xFF, 0x00, 0x8C);
GUIColor AppWindow::muteColor_(0xF5, 0xEB, 0xFF);
GUIColor AppWindow::rownumberColor_(0xBA, 0x28, 0xF9);
GUIColor AppWindow::rownumber2Color_(0xFF, 0x00, 0xFF);
GUIColor AppWindow::majorbeatColor_(0xBA, 0x28, 0xF9);
GUIColor AppWindow::columnTitleColor_(0xA5, 0x5B, 0x8F);

int AppWindow::charWidth_ = 8;
int AppWindow::charHeight_ = 8;

// #define _FORCE_SDL_EVENT_

static void ProjectSelectCallback(View &v, ModalView &dialog) {

    SelectProjectDialog &spd = (SelectProjectDialog &)dialog;
    if (dialog.GetReturnCode() > 0) {
        Path selected = spd.GetSelection();
        instance->SaveLastProject(selected);
        instance->LoadProject(selected.GetPath().c_str());
    } else {
        System::GetInstance()->PostQuitMessage();
    }
};

void AppWindow::defineColor(const char *colorName, GUIColor &color) {

    Config *config = Config::GetInstance();
    const char *value = config->GetValue(colorName);
    if (value) {
        unsigned char r;
        char2hex(value, &r);
        unsigned char g;
        char2hex(value + 2, &g);
        unsigned char b;
        char2hex(value + 4, &b);
        color = GUIColor(r, g, b);
    }
}

static unsigned gestureTime(const char *key, unsigned fallback) {
    const char *text = Config::GetInstance()->GetValue(key);
    if (!text)
        return fallback;
    char *end = 0;
    long ms = std::strtol(text, &end, 10);
    return end != text && !*end && ms >= 1 && ms <= 2000 ? ms : fallback;
}

// Wake the event loop even when playback is stopped. The timer never touches
// the view or gesture state. Obsolete wakeups simply poll the current deadline.
static Uint32 SDLCALL wakeGesture(Uint32, void *) {
    SDL_Event event = {};
    event.type = SDL_USEREVENT;
    GUIEvent *idle = new GUIEvent(0, ET_IDLE);
    event.user.data1 = idle;
#ifdef SDL2
    if (SDL_PushEvent(&event) != 1)
#else
    if (SDL_PushEvent(&event) < 0)
#endif
        delete idle;
    return 0;
}

void AppWindow::dispatchGesture(unsigned short mask) {
    if (mask && _currentView && _currentView->InputTarget() == gestureTarget_)
        _currentView->ProcessButton(mask, true);
}

AppWindow::AppWindow(I_GUIWindowImp &imp) : GUIWindow(imp) {
    Shortcuts::Get(); // Load editable bindings once, before opening any views.

    instance = this;

    // Init all members

    _statusLine[0] = 0;

    _currentView = 0;
    _viewData = 0;
    _songView = 0;
    _chainView = 0;
    _phraseView = 0;
    _projectView = 0;
    _midiOptionsView = 0;
#if defined(PLATFORM_X64)
    _recordOptionsView = 0;
    _settingsView = 0;
#endif
    _instrumentView = 0;
    _sampleEditorView = 0;
    _tableView = 0;
    _nullView = 0;
    _mixerView = 0;
    _fxView = 0;
    _grooveView = 0;
    _closeProject = 0;
    _loadAfterSaveAsProject = 0;
    _loadAfterResume = 0;
    _lastA = 0;
    _lastB = 0;
    _mask = 0;
    gestureTarget_ = 0;
    gesture_ = ButtonGesture(gestureTime("SHORT_PRESS_MS", 250),
                             gestureTime("LONG_PRESS_MS", 500),
                             gestureTime("MULTI_PRESS_MS", 250));
    colorIndex_ = CD_NORMAL;

    EventDispatcher *ed = EventDispatcher::GetInstance();
    ed->SetWindow(this);

    Status::Install(this);

    // Init midi services
    MidiService::GetInstance()->Init();

    defineColor("BACKGROUND", backgroundColor_);
    defineColor("FOREGROUND", normalColor_);
    defineColor("BORDER", borderColor_);
    defineColor("SONGVIEW_FE", songviewfeColor_);
    defineColor("SONGVIEW_00", songview00Color_);
    defineColor("HICOLOR1", highlightColor_);
    defineColor("HICOLOR2", highlight2Color_);
    defineColor("CURSORCOLOR", cursorColor_);
    defineColor("PLAYCOLOR", playColor_);
    defineColor("MUTECOLOR", muteColor_);
    defineColor("ROWCOLOR1", rownumberColor_);
    defineColor("ROWCOLOR2", rownumber2Color_);
    defineColor("MAJORBEAT", majorbeatColor_);
    defineColor("COL_TITLE", columnTitleColor_);
    defineColor("CONSOLE", consoleColor_);

    GUIWindow::Clear(backgroundColor_);

    _nullView = new NullView((*this), 0);
    _currentView = _nullView;
    _nullView->SetDirty(true);

    Config *config = Config::GetInstance(); // Possible to disable autoloading
    const char *autoLoadEnabled = config->GetValue("AUTO_LOAD_LAST");
    bool shouldAutoLoad =
        (!autoLoadEnabled || // Default to yes if not in config
         strcmp(autoLoadEnabled, "YES") == 0);

    SelectProjectDialog *spd = new SelectProjectDialog(*_currentView);
    Path lastProjectPath = GetLastProjectPath();
    if (shouldAutoLoad && lastProjectPath.Exists()) {
        Trace::Log("AppWindow", "Auto-loading last project: %s",
                   lastProjectPath.GetPath().c_str());
        _newProjectToLoad = lastProjectPath.GetPath().c_str();
        _loadAfterResume = true;
        delete spd;
    } else { // Show project selection dialog
        _currentView->DoModal(spd, ProjectSelectCallback);
    }

    memset(_charScreen, ' ', SCREEN_CELLS);
    memset(_preScreen, ' ', SCREEN_CELLS);
    memset(_charScreenProp, 0, SCREEN_CELLS);
    memset(_preScreenProp, 0, SCREEN_CELLS);

    Redraw();
};

AppWindow::~AppWindow() { MidiService::GetInstance()->Close(); }

void AppWindow::DrawString(const char *string, GUIPoint &pos,
                           GUITextProperties &props, bool force) {

    if (pos._y < 0 || pos._y >= SCREEN_ROWS || pos._x >= SCREEN_COLUMNS)
        return;
    int offset = pos._x < 0 ? -pos._x : 0;
    int len = strlen(string);
    if (offset >= len)
        return;
    int x = pos._x < 0 ? 0 : pos._x;
    len = MIN(len - offset, SCREEN_COLUMNS - x);
    int index = x + SCREEN_COLUMNS * pos._y;
    memcpy(_charScreen + index, string + offset, len);
    const bool extendTop = props.extendBackgroundTop1_ ||
                           (props.invert_ && colorIndex_ == CD_CURSOR);
    unsigned char prop = colorIndex_ | (props.invert_ ? PROP_INVERT : 0) |
                         (props.indicatorEdge_ << PROP_INDICATOR_EDGE_SHIFT) |
                         (extendTop ? PROP_EXTEND_BACKGROUND_TOP_1 : 0);
    memset(_charScreenProp + index, prop, len);
};

void AppWindow::Clear(bool all) {
    pixelRects_.clear();
    memset(_charScreen, ' ', SCREEN_CELLS);
    memset(_charScreenProp, 0, SCREEN_CELLS);
    if (all) {
        drawnPixelRects_.clear();
        memset(_preScreen, ' ', SCREEN_CELLS);
        memset(_preScreenProp, 0, SCREEN_CELLS);
    };
};

#if defined(PLATFORM_X64)
void AppWindow::ChangeFont(int direction) {
    SysMutexLocker locker(drawMutex_);
    if (!CycleFont(direction)) {
        _currentView->SetNotification("Could not save font");
        return;
    }
    static_cast<SDLGUIWindowImp *>(GetImpWindow())->RefreshFontCache();
    memset(_preScreen, 0xff, sizeof(_preScreen));
}
#endif

bool AppWindow::SupportsPixelRects() {
    return GetImpWindow()->SupportsPixelRects();
}

void AppWindow::AddPixelRect(const GUIRect &rect, ColorDefinition color) {
    const GUIColor &pixelColor = color == CD_NORMAL    ? normalColor_
                                 : color == CD_BORDER  ? borderColor_
                                 : color == CD_PLAY    ? playColor_
                                 : color == CD_HILITE2 ? highlight2Color_
                                                       : highlightColor_;
    pixelRects_.push_back(PixelRect(rect, pixelColor));
}

void AppWindow::ClearRect(GUIRect &r) {
    // Clearing a modal's cells also removes graphics covered by that modal.
    for (std::vector<PixelRect>::iterator it = pixelRects_.begin();
         it != pixelRects_.end();) {
        const GUIRect &p = it->rect;
        if (p.Left() < r.Right() * charWidth_ &&
            p.Right() > r.Left() * charWidth_ &&
            p.Top() < r.Bottom() * charHeight_ &&
            p.Bottom() > r.Top() * charHeight_)
            it = pixelRects_.erase(it);
        else
            ++it;
    }

    int x = r.Left();
    int y = r.Top();
    int w = r.Width();
    int h = r.Height();

    unsigned char *st = _charScreen + x + (SCREEN_COLUMNS * y);
    unsigned char *pr = _charScreenProp + x + (SCREEN_COLUMNS * y);
    for (int i = 0; i < h; i++) {
        for (int j = 0; j < w; j++) {
            *st++ = ' ';
            *pr++ = 0;
        }
        st += (SCREEN_COLUMNS - w);
        pr += (SCREEN_COLUMNS - w);
    }
};

//
// Redraws the screen and flush it.
//

void AppWindow::Redraw() {

    SysMutexLocker locker(drawMutex_);

    if (_currentView) {
        _currentView->Redraw();
        Invalidate();
    }
};

//
// Flush current screen to display
//

void AppWindow::Flush() {

    SysMutexLocker locker(drawMutex_);

#ifdef SDL2
    const bool largeText = _currentView && _currentView->UsesLargeText();
    const GUIRect canvas = GetRect();
    static_cast<SDLGUIWindowImp *>(GetImpWindow())
        ->SetRenderSize(largeText ? View::largeTextColumns_ * charWidth_
                                  : canvas.Width(),
                        largeText ? View::largeTextRows_ * charHeight_ + 2
                                  : canvas.Height());
#endif

    Lock();
    long flushStart = System::GetInstance()->GetClock();

    GUITextProperties props;
    GUIPoint pos;

    ColorDefinition color = (ColorDefinition)-1;
    pos._x = 0;
    pos._y = 0;

    const bool graphicsChanged = drawnPixelRects_ != pixelRects_;
    if (graphicsChanged) {
        // Restore the text cells underneath the previous waveform.
        for (size_t i = 0; i < drawnPixelRects_.size(); ++i) {
            const GUIRect &r = drawnPixelRects_[i].rect;
            for (int y = r.Top() / charHeight_;
                 y <= (r.Bottom() - 1) / charHeight_; ++y)
                for (int x = r.Left() / charWidth_;
                     x <= (r.Right() - 1) / charWidth_; ++x)
                    if (x >= 0 && x < SCREEN_COLUMNS && y >= 0 && y < 30)
                        _preScreenProp[y * SCREEN_COLUMNS + x] = 0xff;
        }
    }
    int dirtyTop = SCREEN_ROWS * charHeight_;
    int dirtyBottom = 0;

    unsigned char *current = _charScreen;
    unsigned char *previous = _preScreen;
    unsigned char *currentProp = _charScreenProp;
    unsigned char *previousProp = _preScreenProp;
    const int indicatorColumn =
        _currentView ? _currentView->GetTrackIndicatorColumn() : SCREEN_COLUMNS;
    const int indicatorRow =
#ifdef SDL2
        largeText ? View::largeTextRows_ - View::trackIndicatorRows_ :
#endif
                  SCREEN_ROWS - View::trackIndicatorRows_;
#ifndef _LGPT_NO_SCREEN_CACHE_
    bool redrawnAbove[SCREEN_COLUMNS] = {};
#endif
    for (int y = 0; y < SCREEN_ROWS; y++) {
        for (int x = 0; x < SCREEN_COLUMNS; x++) {
#ifndef _LGPT_NO_SCREEN_CACHE_
            // A top border occupies the last pixel row of the cell above.
            // Restore that row when the border disappears, and repaint any
            // remaining border after redrawing the cell above it.
            const bool restoreBottom =
                y + 1 < SCREEN_ROWS &&
                (previousProp[SCREEN_COLUMNS] & PROP_EXTEND_BACKGROUND_TOP_1) &&
                !(currentProp[SCREEN_COLUMNS] & PROP_EXTEND_BACKGROUND_TOP_1);
            const bool redrawBorder =
                redrawnAbove[x] && (*currentProp & PROP_EXTEND_BACKGROUND_TOP_1);
            redrawnAbove[x] = *current != *previous ||
                              *currentProp != *previousProp || restoreBottom ||
                              redrawBorder;
            if (redrawnAbove[x]) {
#endif
                props.invert_ = (*currentProp & PROP_INVERT) != 0;
                props.indicatorEdge_ = (GUITextProperties::IndicatorEdge)(
                    (*currentProp & PROP_INDICATOR_EDGE_MASK) >>
                    PROP_INDICATOR_EDGE_SHIFT);
                props.extendBackgroundTop1_ =
                    (*currentProp & PROP_EXTEND_BACKGROUND_TOP_1) != 0;
                if (((*currentProp) & PROP_COLOR_MASK) != color) {
                    color = (ColorDefinition)((*currentProp) & PROP_COLOR_MASK);
                    GUIColor gcolor = normalColor_;
                    switch (color) {
                    case CD_BACKGROUND:
                        gcolor = backgroundColor_;
                        break;
                    case CD_NORMAL:
                        break;
                    case CD_BORDER:
                        gcolor = borderColor_;
                        break;
                    case CD_HILITE1:
                        gcolor = highlightColor_;
                        break;
                    case CD_HILITE2:
                        gcolor = highlight2Color_;
                        break;
                    case CD_CONSOLE:
                        gcolor = consoleColor_;
                        break;
                    case CD_CURSOR:
                        gcolor = cursorColor_;
                        break;
                    case CD_PLAY:
                        gcolor = playColor_;
                        break;
                    case CD_MUTE:
                        gcolor = muteColor_;
                        break;
                    case CD_SONGVIEWFE:
                        gcolor = songviewfeColor_;
                        break;
                    case CD_SONGVIEW00:
                        gcolor = songview00Color_;
                        break;
                    case CD_ROW:
                        gcolor = rownumberColor_;
                        break;
                    case CD_ROW2:
                        gcolor = rownumber2Color_;
                        break;
                    case CD_MAJORBEAT:
                        gcolor = majorbeatColor_;
                        break;
                    case CD_COL_TITLE:
                        gcolor = columnTitleColor_;
                        break;
                    default:
                        NAssert(0);
                        break;
                    }
                    GUIWindow::SetColor(gcolor);
                }
                GUIPoint drawPos = pos;
                if (y >= indicatorRow &&
                    y < indicatorRow + View::trackIndicatorRows_ &&
                    x >= indicatorColumn &&
                    x < indicatorColumn + SONG_CHANNEL_COUNT * 3) {
                    drawPos._x -= charWidth_ / 2;
                }
                GUIWindow::DrawChar(*current, drawPos, props);
                if (props.indicatorEdge_ !=
                    GUITextProperties::INDICATOR_EDGE_NONE) {
                    const bool left = props.indicatorEdge_ ==
                                      GUITextProperties::INDICATOR_EDGE_LEFT;
                    const int right = drawPos._x + charWidth_;
                    const int top =
                        drawPos._y - (props.extendBackgroundTop1_ ? 1 : 0);
                    const int gapX = left ? drawPos._x : right - 1;
                    GUIRect gap(gapX, top, gapX + 1,
                                drawPos._y + charHeight_);
                    GUIWindow::ClearRect(gap);
                }
                dirtyTop = std::min(dirtyTop, int(drawPos._y) -
                                                  props.extendBackgroundTop1_);
                dirtyBottom =
                    std::max(dirtyBottom, int(drawPos._y) + charHeight_);
#ifndef _LGPT_NO_SCREEN_CACHE_
            }
#endif
            current++;
            previous++;
            currentProp++;
            previousProp++;
            pos._x += AppWindow::charWidth_;
        }
        pos._y += AppWindow::charHeight_;
        pos._x = 0;
    }
    for (size_t i = 0; i < pixelRects_.size(); ++i) {
        GUIRect rect = pixelRects_[i].rect;
        if (!graphicsChanged) {
            rect._topLeft._y = std::max(rect.Top(), dirtyTop);
            rect._bottomRight._y = std::min(rect.Bottom(), dirtyBottom);
            if (rect.Top() >= rect.Bottom())
                continue;
        }
        GUIWindow::SetColor(pixelRects_[i].color);
        GetImpWindow()->DrawRect(rect);
    }
    if (graphicsChanged)
        drawnPixelRects_ = pixelRects_;
    long flushEnd = System::GetInstance()->GetClock();
    GUIWindow::Flush();
    Unlock();
    memcpy(_preScreen, _charScreen, SCREEN_CELLS);
    memcpy(_preScreenProp, _charScreenProp, SCREEN_CELLS);
};

void AppWindow::LoadProject(const Path &p) {
    Trace::Log("LoadProject", "%s\n", p.GetPath().c_str());
    _root = p;

    _closeProject = false;
    _loadAfterSaveAsProject = false;

    PersistencyService *persist = PersistencyService::GetInstance();

    TablePlayback::Reset();

    Path::SetAlias("project", _root.GetPath().c_str());
    Path::SetAlias("samples", "project:samples");

    // Load the sample pool

    SamplePool *pool = SamplePool::GetInstance();

    unsigned int load_result = pool->Load();

    Project *project = new Project();

    bool succeeded = persist->Load();
    if (!succeeded) {
        project->GetInstrumentBank()->AssignDefaults();
    };

    // Project

    WatchedVariable::Disable();

    project->GetInstrumentBank()->Init();

    WatchedVariable::Enable();

    ApplicationCommandDispatcher::GetInstance()->Init(project);

    // Create view data

    _viewData = new ViewData(project);

    // Create & observe the player
    Player *player = Player::GetInstance();
    bool playerOK = player->Init(project, _viewData);
    player->AddObserver(*this);

    // Create the controller
    UIController *controller = UIController::GetInstance();
    controller->Init(project, _viewData);

    // Create & observe all views
    _songView = new SongView((*this), _viewData, _root.GetName().c_str());
    _songView->AddObserver((*this));

    _chainView = new ChainView((*this), _viewData);
    _chainView->AddObserver((*this));

    _phraseView = new PhraseView((*this), _viewData);
    _phraseView->AddObserver((*this));

    _projectView = new ProjectView((*this), _viewData, _root.GetName());
    _projectView->AddObserver((*this));
    _midiOptionsView = new MidiOptionsView(*this, _viewData);
    _midiOptionsView->AddObserver(*this);
#if defined(PLATFORM_X64)
    _recordOptionsView = new RecordOptionsView(*this, _viewData);
    _recordOptionsView->AddObserver(*this);
    _settingsView = new SettingsView(*this, _viewData);
    _settingsView->AddObserver(*this);
#endif

    _instrumentView = new InstrumentView((*this), _viewData);
    _instrumentView->AddObserver((*this));
    _sampleEditorView = new SampleEditorView(*this, _viewData);
    _sampleEditorView->AddObserver(*this);

    _tableView = new TableView((*this), _viewData);
    _tableView->AddObserver((*this));

    _grooveView = new GrooveView((*this), _viewData);
    _grooveView->AddObserver(*this);

    _mixerView = new MixerView((*this), _viewData);
    _mixerView->AddObserver(*this);
    _fxView = new FxView(*this, _viewData);
    _fxView->AddObserver(*this);

    _currentView = _songView;
    _currentView->SetFocus(VT_SONG);

    if (!playerOK) {
        MessageBox *mb =
            new MessageBox(*_songView, "Failed to initialize audio", MBBF_OK);
        _songView->DoModal(mb);
    }

    // Report on sample & SoundFont load fails
    if (load_result) {
        const char *err_str =
            (load_result == SLOAD_ERR_MAX_SAMPLES)
                ? "Maximum number of samples exceeded"
            : (load_result == SLOAD_ERR_MAX_SOUNDFONTS)
                ? "Maximum number of SoundFonts exceeded"
            : (load_result == SLOAD_ERR_MAX_SAMPLES | SLOAD_ERR_MAX_SOUNDFONTS)
                ? "Maximum number of samples and SoundFonts exceeded"
            : (load_result == SLOAD_ERR_INVALID_DIR)
                ? "Sample directory could not be opened"
                : "Unknown error loading sample pool";
        Trace::Error(err_str);
        MessageBox *mb = new MessageBox(*_currentView, err_str);
        _currentView->DoModal(mb);
    }

    Redraw();
}

void AppWindow::CloseProject() {
    if (_songView)
        _songView->CancelRecording();

    _closeProject = false;
    Player *player = Player::GetInstance();
    player->Stop();
    player->RemoveObserver(*this);

    player->Reset();

    SamplePool *pool = SamplePool::GetInstance();
    pool->Reset();

    TableHolder::GetInstance()->Reset();
    TablePlayback::Reset();

    ApplicationCommandDispatcher::GetInstance()->Close();

    SAFE_DELETE(_songView);
    SAFE_DELETE(_chainView);
    SAFE_DELETE(_phraseView);
    SAFE_DELETE(_projectView);
    SAFE_DELETE(_midiOptionsView);
#if defined(PLATFORM_X64)
    SAFE_DELETE(_recordOptionsView);
    SAFE_DELETE(_settingsView);
#endif
    SAFE_DELETE(_instrumentView);
    SAFE_DELETE(_sampleEditorView);
    SAFE_DELETE(_tableView);
    SAFE_DELETE(_mixerView);
    SAFE_DELETE(_fxView);

    UIController *controller = UIController::GetInstance();
    controller->Reset();

    SAFE_DELETE(_viewData);

    _currentView = _nullView;
    _nullView->SetDirty(true);

    SelectProjectDialog *spd = new SelectProjectDialog(*_currentView);
    _currentView->DoModal(spd, ProjectSelectCallback);
};

AppWindow *AppWindow::Create(GUICreateWindowParams &params) {
    I_GUIWindowImp &imp =
        I_GUIWindowFactory::GetInstance()->CreateWindowImp(params);
    AppWindow *w = new AppWindow(imp);
    return w;
};

void AppWindow::SetDirty() { _isDirty = true; };

bool AppWindow::onEvent(GUIEvent &event) {

    // We need to tell the app to quit once we're out of the
    // mixer lock, otherwise the windows driver will never return

    _shouldQuit = false;

    _isDirty = false;

    unsigned short v = 1 << event.GetValue();

    MixerService *sm = MixerService::GetInstance();
    sm->Lock();

    switch (event.GetType()) {

    case ET_IDLE:
    case ET_PADBUTTONDOWN:
    case ET_PADBUTTONUP: {
        const Uint32 now = SDL_GetTicks();
        View *target = _currentView ? _currentView->InputTarget() : 0;
        if (gestureTarget_ != target)
            gesture_.Reset();
        dispatchGesture(
            gesture_.Poll(now, event.GetType() == ET_PADBUTTONDOWN ? v : 0));
        if (event.GetType() == ET_IDLE)
            break;

        if (event.GetType() == ET_PADBUTTONDOWN) {
            const bool repeat = (_mask & v) != 0;
            _mask |= v;
            if (!repeat && target && _currentView &&
                _currentView->InputTarget() == target) {
                gestureTarget_ = target;
                gesture_.Down(_mask,
                              Shortcuts::Get().Events(target->ShortcutContext(),
                                                      target->Selecting(),
                                                      _mask, target),
                              now);
            }
            if (_currentView)
                _currentView->ProcessButton(_mask, true);
            if (repeat)
                break;
        } else {
            if (!(_mask & v))
                break;
            _mask &= ~v;
            if (_currentView)
                _currentView->ProcessButton(_mask, false);
            dispatchGesture(gesture_.ReleaseMask());
            dispatchGesture(gesture_.Up(now));
        }
        if (!_currentView || _currentView->InputTarget() != gestureTarget_)
            gesture_.Reset();
        if (gesture_.Delay())
            SDL_AddTimer(gesture_.Delay(), wakeGesture, 0);
        break;
    }

    case ET_SYSQUIT:
        _shouldQuit = true;
        break;

        /*		case ET_KEYDOWN:
            if
           (event.GetValue()==EKT_ESCAPE&&!Player::GetInstance()->IsRunning()) {
                if (_currentView!=_listView) {
                    CloseProject() ;
                    _isDirty=true ;
                } else {
                    System::GetInstance()->PostQuitMessage() ;
                };
            } ;*/

    default:
        break;
    }
    sm->Unlock();

    if (_shouldQuit) {
        onQuitApp();
    }
    if (_closeProject) {
        CloseProject();
        _isDirty = true;
    }
    if (_loadAfterSaveAsProject) {
        CloseProject();
        _isDirty = true;
        LoadProject(_newProjectToLoad.c_str());
    }
#ifdef _SHOW_GP2X_
    Redraw();
#else
    if (_isDirty)
        Redraw();
#endif
    return false;
};

void AppWindow::onUpdate() {
    if (_loadAfterResume) {
        _loadAfterResume = false;
        _isDirty = true;
        LoadProject(_newProjectToLoad.c_str());
        return;
    }

    // Call AnimationUpdate periodically (~10-25Hz depending on frame rate)
    static unsigned int animTick = 0;
    if ((animTick++ % 2) ==
        0) { // every 2nd call, roughly 25Hz at 50Hz main loop
        if (_currentView) {
            _currentView->AnimationUpdate();
        }
    }
    Flush();
}

void AppWindow::LayoutChildren(){};

void AppWindow::Update(Observable &o, I_ObservableData *d) {

    ViewEvent *ve = (ViewEvent *)d;

    switch (ve->GetType()) {

    case VET_SWITCH_VIEW: {
        gesture_.Reset();
        ViewType *vt = (ViewType *)ve->GetData();
        if (_currentView) {
            _currentView->LooseFocus();
        }
        switch (*vt) {
        case VT_SONG:
            _currentView = _songView;
            break;
        case VT_CHAIN:
            _currentView = _chainView;
            break;
        case VT_PHRASE:
            _currentView = _phraseView;
            break;
#if defined(PLATFORM_X64)
        case VT_SETTINGS:
            _currentView = _settingsView;
            break;
        case VT_RECORD_OPTIONS:
            _currentView = _recordOptionsView;
            break;
#endif
        case VT_PROJECT:
            _currentView = _projectView;
            break;
        case VT_MIDI_OPTIONS:
            _currentView = _midiOptionsView;
            break;
        case VT_INSTRUMENT:
            _currentView = _instrumentView;
            break;
        case VT_SAMPLE_EDITOR:
            _currentView = _sampleEditorView;
            break;
        case VT_TABLE:
            _currentView = _tableView;
            break;
        case VT_TABLE2:
            _currentView = _tableView;
            break;
        case VT_GROOVE:
            _currentView = _grooveView;
            break;
        case VT_MIXER:
            _currentView = _mixerView;
            break;
        case VT_FX:
            _currentView = _fxView;
            break;
        }
        _currentView->SetFocus(*vt);
        _isDirty = true;
        GUIWindow::Clear(backgroundColor_, true);
        Clear(true);
        Redraw();
        break;
    }

    case VET_PLAYER_POSITION_UPDATE: {
        PlayerEvent *pt = (PlayerEvent *)ve;

        if (_currentView) {
            SysMutexLocker locker(drawMutex_);
            _currentView->OnPlayerUpdate(pt->GetType(), pt->GetTickCount());
            Invalidate();
        }

        break;
    }

        /*	  case VET_LIST_SELECT:
              {
                char *name=(char*)ve->GetData() ;
                LoadProject(name) ;
                break ;
              } */

    case VET_SAVEAS_PROJECT: {
        char *name = (char *)ve->GetData();
        _loadAfterSaveAsProject = true;
        _newProjectToLoad = name;
        break;
    }

    case VET_QUIT_PROJECT: {
        // defer event to after we got out of the view
        _closeProject = true;
        break;
    }
    case VET_QUIT_APP:
        _shouldQuit = true;
        break;
    }
}

void AppWindow::onQuitApp() {
    if (_songView)
        _songView->CancelRecording();
    Player *player = Player::GetInstance();
    player->Stop();
    player->RemoveObserver(*this);

    player->Reset();
    if (_currentView == _sampleEditorView)
        _currentView = 0;
    SAFE_DELETE(_sampleEditorView);
    System::GetInstance()->PostQuitMessage();
}
void AppWindow::Print(char *line) {

    //	GUIWindow::Clear(View::backgroundColor_,true) ;
    Clear();
    strcpy(_statusLine, line);
    // unwrapped for gcc
    int position = SCREEN_COLUMNS;
    position -= strlen(_statusLine);
    position /= 2;
    GUIPoint pos(position, 12);
    //
    GUITextProperties props;
    SetColor(CD_NORMAL);
    DrawString(_statusLine, pos, props);
    char buildString[80];
    sprintf(buildString, "Piggy build %s.%s.%s", PROJECT_NUMBER,
            PROJECT_RELEASE, BUILD_COUNT);
    pos._y = 28;
    pos._x = (SCREEN_COLUMNS - strlen(buildString)) / 2;
    DrawString(buildString, pos, props);
    Flush();
};

void AppWindow::SetColor(ColorDefinition cd) { colorIndex_ = cd; };

Path AppWindow::GetLastProjectPath() {
    Path lastProjectFile(LAST_PROJECT_NAME);
    FileSystem *fs = FileSystem::GetInstance();
    I_File *file = fs->Open(lastProjectFile.GetPath().c_str(), "r");

    if (!file) {
        return Path();
    }

    // Get file size
    file->Seek(0, SEEK_END);
    int length = file->Tell();

    if (length <= 0) {
        file->Close();
        delete file;
        return Path();
    }

    // Allocate buffer and seek back to start
    char *buffer = (char *)SYS_MALLOC(length + 1);
    memset(buffer, 0, length + 1);

    file->Seek(0, SEEK_SET);                   // Seek back to start
    int bytes = file->Read(buffer, 1, length); // Read full length
    file->Close();
    delete file;

    if (bytes <= 0) {
        Trace::Error("GetLastProject: Failed to read last project file");
        SYS_FREE(buffer);
        return Path();
    }

    buffer[bytes] = 0; // Null terminate

    // Remove newline if present
    int len = strlen(buffer);
    if (len > 0 && buffer[len - 1] == '\n') {
        buffer[len - 1] = 0;
    }

    Path result;
    if (strlen(buffer) > 0) {
        if (strstr(buffer, "lgpt_") != NULL) { // Ensure it's an lgpt project
            result = Path(buffer);
        } else {
            Trace::Error("GetLastProject: Invalid project path format: %s",
                         buffer);
        }
    }
    if (!result.IsDirectory()) {
        Trace::Error("GetLastProject: path does not exist: %s",
                     result.GetPath().c_str());
    }

    SYS_FREE(buffer);
    return result;
}

void AppWindow::SaveLastProject(const Path &p) {
    Path lastProjectFile(LAST_PROJECT_NAME);
    FileSystem *fs = FileSystem::GetInstance();
    I_File *file = fs->Open(lastProjectFile.GetPath().c_str(), "w");

    if (!file) {
        Trace::Error("SaveLastProject: Failed to open %s for writing",
                     LAST_PROJECT_NAME);
        return;
    }

    std::string pathStr = p.GetPath();
    file->Write(pathStr.c_str(), 1, pathStr.length());
    file->Write("\n", 1, 1);
    file->Close();
    delete file;

    Trace::Log("SaveLastProject", "Saved last project: %s",
               p.GetPath().c_str());
}
