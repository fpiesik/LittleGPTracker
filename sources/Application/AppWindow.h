
#ifndef _APP_WINDOW_H_
#define _APP_WINDOW_H_

#include "Application/Views/ChainView.h"
#include "Application/Views/ConsoleView.h"
#include "Application/Views/FxView.h"
#include "Application/Views/GrooveView.h"
#include "Application/Views/InstrumentView.h"
#include "Application/Views/MixerView.h"
#include "Application/Views/NullView.h"
#include "Application/Views/PhraseView.h"
#include "Application/Views/ProjectView.h"
#include "Application/Views/SongView.h"
#include "Application/Views/TableView.h"
#include "Application/Views/ViewData.h"
#include "Foundation/Observable.h"
#include "System/Process/SysMutex.h"
#include "System/io/Status.h"
#include "UIFramework/SimpleBaseClasses/GUIWindow.h"

#include <vector>

#define PROP_INVERT 0x80
#define PROP_INDICATOR_EDGE_MASK 0x60
#define PROP_INDICATOR_EDGE_SHIFT 5
#define PROP_EXTEND_BACKGROUND_TOP_1 0x10
#define PROP_COLOR_MASK 0x0F

class SampleEditorView;

#if defined(PLATFORM_X64)
class RecordOptionsView;
class SettingsView;
#endif

class AppWindow : public GUIWindow, I_Observer, Status {
  protected:
    AppWindow(I_GUIWindowImp &imp);
    virtual ~AppWindow();

  public:
    enum {
        SCREEN_COLUMNS = SONG_CHANNEL_COUNT > 8 ? 60 : 40,
        SCREEN_ROWS = 30
    };

    static AppWindow *Create(GUICreateWindowParams &);
    void LoadProject(const Path &path);
    void SaveLastProject(const Path &p);
    void CloseProject();

    virtual void Clear(bool all = false);
    virtual void ClearRect(GUIRect &rect);
    virtual void SetColor(ColorDefinition cd);
#if defined(PLATFORM_X64)
    void ChangeFont(int direction);
#endif
    void SetDirty();
    bool SupportsPixelRects();
    static int GetCharWidth() { return charWidth_; }
    static int GetCharHeight() { return charHeight_; }
    void AddPixelRect(const GUIRect &rect, ColorDefinition color);

  protected: // GUIWindow implementation
    virtual bool onEvent(GUIEvent &event);
    virtual void onUpdate();
    virtual void LayoutChildren();
    virtual void Flush();
    virtual void Redraw();

    // override draw string to avoid going too far off
    // the screen.
    virtual void DrawString(const char *string, GUIPoint &pos,
                            GUITextProperties &props, bool overlay = false);

    // I_Observer implementation

    virtual void Update(Observable &o, I_ObservableData *d);

    // Status implementation

    virtual void Print(char *);

    void defineColor(const char *colorName, GUIColor &color);

    void onQuitApp();

  private:
    struct PixelRect {
        GUIRect rect;
        GUIColor color;
        PixelRect(const GUIRect &r, const GUIColor &c) : rect(r), color(c) {}
        bool operator==(const PixelRect &other) const {
            return rect._topLeft == other.rect._topLeft &&
                   rect._bottomRight == other.rect._bottomRight &&
                   color._r == other.color._r && color._g == other.color._g &&
                   color._b == other.color._b;
        }
    };
    std::vector<PixelRect> pixelRects_;
    std::vector<PixelRect> drawnPixelRects_;
    View *_currentView;
    ViewData *_viewData;
    SongView *_songView;
    ChainView *_chainView;
    PhraseView *_phraseView;
    ProjectView *_projectView;
    MidiOptionsView *_midiOptionsView;
#if defined(PLATFORM_X64)
    RecordOptionsView *_recordOptionsView;
    SettingsView *_settingsView;
#endif
    InstrumentView *_instrumentView;
    SampleEditorView *_sampleEditorView;
    TableView *_tableView;
    GrooveView *_grooveView;
    NullView *_nullView;
    MixerView *_mixerView;
    FxView *_fxView;

    Path _root;

    bool _isDirty;
    bool _closeProject;
    bool _loadAfterSaveAsProject;
    bool _loadAfterResume;
    bool _shouldQuit;
    unsigned short _mask;
    ButtonGesture gesture_;
    View *gestureTarget_;
    void dispatchGesture(unsigned short mask);
    unsigned long _lastA;
    unsigned long _lastB;
    char _statusLine[80];
    std::string _newProjectToLoad;
    enum { SCREEN_CELLS = SCREEN_COLUMNS * SCREEN_ROWS };
    unsigned char _charScreen[SCREEN_CELLS];
    unsigned char _charScreenProp[SCREEN_CELLS];
    unsigned char _preScreen[SCREEN_CELLS];
    unsigned char _preScreenProp[SCREEN_CELLS];

    static GUIColor backgroundColor_;
    static GUIColor normalColor_;
    static GUIColor borderColor_;
    static GUIColor songviewfeColor_;
    static GUIColor songview00Color_;
    static GUIColor highlight2Color_;
    static GUIColor highlightColor_;
    static GUIColor consoleColor_;
    static GUIColor cursorColor_;
    static GUIColor playColor_;
    static GUIColor muteColor_;
    static GUIColor rownumberColor_;
    static GUIColor rownumber2Color_;
    static GUIColor majorbeatColor_;
    static GUIColor columnTitleColor_;
#define LAST_PROJECT_NAME "bin:last_project"

    ColorDefinition colorIndex_;

    static int charWidth_;
    static int charHeight_;

    SysMutex drawMutex_;

    Path GetLastProjectPath();
};

#endif
