#include "Adapters/LINUX/System/LINUXSystem.h"
#include "Adapters/Unix/FileSystem/UnixFileSystem.h"
#include "Application/Controllers/Shortcuts.h"
#include "Application/Instruments/PlaitsInstrument.h"
#include "Application/Instruments/SampleInstrument.h"
#include "Application/Persistency/PersistencyService.h"
#include "Application/Player/PlayerMixer.h"
#include "Application/Views/BaseClasses/UIIntVarField.h"
#include "Application/Views/InstrumentView.h"
#include "Application/Views/SampleEditorView.h"
#include "Services/Audio/Audio.h"
#include "Services/Midi/MidiService.h"
#include "UIFramework/Interfaces/I_GUIWindowImp.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>

class TestWindowImp : public I_GUIWindowImp {
  public:
    void Clear(GUIColor &, bool) {}
    void SetColor(GUIColor &) {}
    void ClearRect(GUIRect &) {}
    void DrawString(const char *, GUIPoint &, GUITextProperties &, bool) {}
    void DrawChar(char, GUIPoint &, GUITextProperties &) {}
    GUIRect GetRect() { return GUIRect(0, 0, 320, 240); }
    void Invalidate() {}
    void Lock() {}
    void Unlock() {}
    void Flush() {}
    void PushEvent(GUIEvent &) {}
};

class TestWindow : public GUIWindow {
  public:
    TestWindow() : GUIWindow(*new TestWindowImp) {}
    void onUpdate() {}
    bool onEvent(GUIEvent &) { return false; }
};

class TestMidi : public MidiService {
    void buildDriverList() {}
};

class TestAudio : public Audio {
  public:
    TestAudio(AudioSettings &settings) : Audio(settings) {}
    void Init() {}
    void Close() {}
};

static Variable &Focused(InstrumentView &view) {
    return static_cast<UIIntVarField *>(view.GetFocus())->GetVariable();
}

class InstrumentSwitchObserver : public I_Observer {
  public:
    std::vector<ViewType> destinations;
    void Update(Observable &, I_ObservableData *data) {
        ViewEvent *event = static_cast<ViewEvent *>(data);
        assert(event->GetType() == VET_SWITCH_VIEW);
        destinations.push_back(*static_cast<ViewType *>(event->GetData()));
    }
};

static std::vector<bool> playRequests;
extern "C" void __wrap__ZN6Player13OnStartButtonE8PlayModejbh(
    Player *, PlayMode mode, unsigned int channel, bool fromStart,
    unsigned char row) {
    assert(mode == PM_PHRASE && channel == 2 && row == 3);
    playRequests.push_back(fromStart);
}

static void CheckInstrumentShortcuts(InstrumentView &view, ViewData &data) {
    view.ProcessButtonMask(EPBM_B | EPBM_LEFT, true);
    assert(data.currentInstrument_ == MAX_INSTRUMENT_COUNT - 1);
    view.ProcessButtonMask(EPBM_B | EPBM_RIGHT, true);
    assert(data.currentInstrument_ == 0);
    view.ProcessButtonMask(EPBM_B | EPBM_DOWN, true);
    assert(data.currentInstrument_ == MAX_INSTRUMENT_COUNT - 16);
    view.ProcessButtonMask(EPBM_B | EPBM_UP, true);
    assert(data.currentInstrument_ == 0);

    InstrumentSwitchObserver observer;
    view.AddObserver(observer);
    view.ProcessButtonMask(EPBM_R | EPBM_LEFT, true);
    view.ProcessButtonMask(EPBM_R | EPBM_DOWN, true);
    assert(observer.destinations.size() == 2);
    assert(observer.destinations[0] == VT_PHRASE);
    assert(observer.destinations[1] == VT_TABLE2);
    view.RemoveObserver(observer);

    data.songX_ = 2;
    data.chainRow_ = 3;
    view.ProcessButtonMask(EPBM_START, true);
    view.ProcessButtonMask(EPBM_B | EPBM_START, true);
    view.ProcessButtonMask(EPBM_R | EPBM_START, true);
    assert(playRequests.size() == 2 && !playRequests[0] && playRequests[1]);

    TiXmlDocument document;
    document.Parse("<SHORTCUTS version='1'><BIND action='instrument.next' "
                   "keys='SELECT' event='press'/></SHORTCUTS>");
    std::string error;
    assert(Shortcuts::Get().Load(document.RootElement(), error));
    view.ProcessButtonMask(EPBM_B | EPBM_RIGHT, true);
    view.ProcessButtonMask(EPBM_SELECT, false);
    assert(data.currentInstrument_ == 0);
    view.ProcessButtonMask(EPBM_SELECT, true);
    assert(data.currentInstrument_ == 1);
    view.ProcessButtonMask(EPBM_B | EPBM_LEFT, true);
    assert(data.currentInstrument_ == 0);
}

static void CheckTableGestures(InstrumentView &view) {
    UIField *originalFocus = view.GetFocus();
    view.SetFocus(view.GetLast());
    Variable &table = Focused(view);
    assert(table.GetID() == SIP_TABLE);
    table.SetInt(VAR_OFF);
    view.ProcessButtonMask(EPBM_A, true);
    view.ProcessButtonMask(0, false);
    assert(table.GetInt() == VAR_OFF);
    view.ProcessButtonMask(EPBM_A, true);
    int source = table.GetInt();
    assert(source >= 0 && source < TABLE_COUNT);
    TableHolder &tables = *TableHolder::GetInstance();
    tables.GetTable(source).param2_[4] = 0x1234;

    view.ProcessButtonMask(EPBM_L | EPBM_B, true);
    view.ProcessButtonMask(EPBM_L, false);
    view.ProcessButtonMask(EPBM_L | EPBM_A, true);
    int copy = table.GetInt();
    assert(copy != source && tables.GetTable(copy).param2_[4] == 0x1234);

    TiXmlDocument document;
    document.Parse(
        "<SHORTCUTS version='1'>"
        "<BIND action='instrument.begin_clone' keys='SELECT+B' event='press'/>"
        "<BIND action='instrument.clone_table' keys='SELECT+START' "
        "event='press'/>"
        "</SHORTCUTS>");
    std::string error;
    assert(Shortcuts::Get().Load(document.RootElement(), error));
    view.ProcessButtonMask(EPBM_L | EPBM_B, true);
    view.ProcessButtonMask(EPBM_L | EPBM_A, true);
    assert(table.GetInt() == copy);
    size_t plays = playRequests.size();
    view.ProcessButtonMask(EPBM_SELECT | EPBM_B, true);
    view.ProcessButtonMask(EPBM_SELECT, false);
    view.ProcessButtonMask(EPBM_SELECT | EPBM_START, true);
    int secondCopy = table.GetInt();
    assert(secondCopy != copy && secondCopy != source);
    assert(tables.GetTable(secondCopy).param2_[4] == 0x1234);
    assert(playRequests.size() == plays);
    TiXmlDocument direct;
    direct.Parse(
        "<SHORTCUTS version='3'>"
        "<BIND action='instrument.new_table' keys='L' event='long'/>"
        "<BIND action='instrument.clone_table' keys='B' event='double'/>"
        "<BIND action='instrument.import_sample' keys='L' event='triple'/>"
        "</SHORTCUTS>");
    Shortcuts &keys = Shortcuts::Get();
    assert(keys.Load(direct.RootElement(), error));
    ButtonGesture g;
    unsigned events = keys.Events("instrument.", false, EPBM_SELECT, &view);
    assert(events == (1 << ButtonGesture::Long));
    g.Down(EPBM_SELECT, events, 0);
    view.ProcessButtonMask(EPBM_SELECT, true);
    assert(table.GetInt() == secondCopy);
    view.ProcessButtonMask(g.Poll(500), true);
    int allocated = table.GetInt();
    assert(allocated != secondCopy && allocated != VAR_OFF);
    tables.GetTable(allocated).param2_[4] = 123;
    view.ProcessButtonMask(ButtonGesture::Encode(EPBM_B, ButtonGesture::Double),
                           true);
    assert(table.GetInt() != allocated &&
           tables.GetTable(table.GetInt()).param2_[4] == 123);
    view.SetFocus(originalFocus);
}

static void CheckFieldBindings(InstrumentView &view, InstrumentBank &bank) {
    TiXmlDocument config;
    config.Parse(
        "<SHORTCUTS version='1'>"
        "<BIND action='instrument.down' keys='SELECT' event='press'/>"
        "<BIND action='instrument.edit_right' keys='L+RIGHT' event='press'/>"
        "<BIND action='instrument.engine_modifier' keys='L' event='press'/>"
        "<BIND action='instrument.clear_table' keys='R+B' event='press'/>"
        "<BIND action='instrument.clear_sample' keys='R+B' event='press'/>"
        "</SHORTCUTS>");
    std::string error;
    assert(Shortcuts::Get().Load(config.RootElement(), error));
    view.ProcessButtonMask(EPBM_A | EPBM_RIGHT, true);
    assert(bank.GetInstrument(0)->GetType() == IT_SAMPLE);
    view.ProcessButtonMask(EPBM_L | EPBM_RIGHT, true);
    assert(bank.GetInstrument(0)->GetType() == IT_PLAITS);
    view.ProcessButtonMask(EPBM_L | EPBM_LEFT, true);
    assert(bank.GetInstrument(0)->GetType() == IT_SAMPLE);
    view.ProcessButtonMask(EPBM_DOWN, true);
    assert(view.GetFocusIndex() == 0);
    view.ProcessButtonMask(EPBM_SELECT, true);
    assert(Focused(view).GetID() == SIP_SAMPLE);
    UIField *sample = view.GetFocus();
    view.SetFocus(view.GetLast());
    Variable &table = Focused(view);
    table.SetInt(4);
    view.ProcessButtonMask(EPBM_A | EPBM_RIGHT, true);
    assert(table.GetInt() == 4);
    view.ProcessButtonMask(EPBM_L | EPBM_RIGHT, true);
    assert(table.GetInt() == 5);
    view.ProcessButtonMask(EPBM_B | EPBM_A, true);
    view.ProcessButtonMask(EPBM_R | EPBM_B, false);
    assert(table.GetInt() == 5);
    view.ProcessButtonMask(EPBM_R | EPBM_B, true);
    assert(table.GetInt() == VAR_OFF);
    table.SetInt(5);
    view.SetFocus(sample);
    view.ProcessButtonMask(EPBM_A | EPBM_B, true);
    assert(table.GetInt() == 5);
    view.ProcessButtonMask(EPBM_R | EPBM_B, true);
    assert(table.GetInt() == VAR_OFF);
}
int main() {
    System::Install(new LINUXSystem);
    UnixFileSystem fs;
    FileSystem::Install(&fs);
    Path::SetAlias("bin", "projects");
    TestMidi midi;
    MidiService::Install(&midi);
    AudioSettings settings;
    settings.bufferSize_ = 256;
    settings.preBufferCount_ = 2;
    settings.sampleRate_ = 44100;
    TestAudio audio(settings);
    Audio::Install(&audio);
    PlaitsInstrument::InitVoices(44100);
    TablePlayback::Reset();
    // ViewData owns and deletes its project.
    ViewData data(new Project);
    data.currentInstrument_ = 0;
    InstrumentBank *bank = data.project_->GetInstrumentBank();
    TestWindow window;
    {
        SampleEditorView editor(window, &data);
        editor.SetFocus(VT_SAMPLE_EDITOR);
        assert(editor.AllowsGesture(Shortcuts::EditorAddSlice));
        assert(!editor.AllowsGesture(Shortcuts::EditorSetLoopBoundary));
        assert(Shortcuts::Get().Events(editor.ShortcutContext(), false, EPBM_A,
                                       &editor) ==
               (1 << ButtonGesture::Double));
    }
    {
        InstrumentView view(window, &data);
        assert(Focused(view).GetID() == SIP_SAMPLE);
        view.ProcessButtonMask(EPBM_DOWN, true);
        assert(Focused(view).GetID() == SIP_TABLE);
        view.ProcessButtonMask(EPBM_DOWN, true);
        assert(Focused(view).GetID() == SIP_ROOTNOTE);
        const int left = view.GetFocus()->GetPosition()._x;
        view.ProcessButtonMask(EPBM_RIGHT, true);
        assert(Focused(view).GetID() == SIP_VOLUME);
        view.ProcessButtonMask(EPBM_DOWN, true);
        assert(Focused(view).GetID() == SIP_PAN);
        view.ProcessButtonMask(EPBM_DOWN, true);
        view.ProcessButtonMask(EPBM_DOWN, true);
        assert(Focused(view).GetID() == SIP_CRUSH);
        view.ProcessButtonMask(EPBM_LEFT, true);
        assert(Focused(view).GetID() == SIP_FILTMODE);
        for (int i = 0; i < 4; ++i)
            view.ProcessButtonMask(EPBM_DOWN, true);
        assert(Focused(view).GetID() == SIP_FBTUNE);
        assert(view.GetFocus()->GetPosition()._x == left);
        view.OnFocus();
        CheckInstrumentShortcuts(view, data);
        CheckTableGestures(view);
        view.ProcessButtonMask(EPBM_UP, true);
        assert(!std::strcmp(Focused(view).GetString(), "Sampler"));
        int selectorY = view.GetFocus()->GetPosition()._y;
        IteratorPtr<UIField> fields(view.GetIterator());
        int highlighted = 0;
        for (fields->Begin(); !fields->IsDone(); fields->Next()) {
            highlighted += fields->CurrentItem().HasFocus();
            assert(fields->CurrentItem().GetPosition()._y < 30);
        }
        assert(highlighted == 1);
        // Releasing buttons, or pressing B+A, must not change the engine.
        view.ProcessButtonMask(EPBM_A | EPBM_RIGHT, false);
        view.ProcessButtonMask(EPBM_B | EPBM_A | EPBM_RIGHT, true);
        assert(bank->GetInstrument(0)->GetType() == IT_SAMPLE);
        view.ProcessButtonMask(EPBM_A | EPBM_RIGHT, true);
        assert(bank->GetInstrument(0)->GetType() == IT_PLAITS);
        assert(!std::strcmp(Focused(view).GetString(), "Plaits"));
        view.OnFocus();
        assert(!std::strcmp(Focused(view).GetName(), "MODEL"));
        assert(view.GetFocus()->GetPosition()._y > selectorY);
        view.ProcessButtonMask(EPBM_A | EPBM_RIGHT, true);
        assert(bank->GetInstrument(0)->FindVariable("MODEL")->GetInt() == 9);
        TiXmlElement saved("INSTRUMENTBANK");
        bank->SaveContent(&saved);
        assert(
            !std::strcmp(saved.FirstChildElement()->Attribute("TYPE"), "PLTS"));

        // Repeated switches rebuild fields without retaining a deleted
        // variable.
        view.ProcessButtonMask(EPBM_UP, true);
        for (int i = 0; i < 8; ++i) {
            view.ProcessButtonMask(EPBM_A | EPBM_LEFT, true);
            assert(bank->GetInstrument(0)->GetType() == IT_SAMPLE);
            view.ProcessButtonMask(EPBM_DOWN, true);
            assert(Focused(view).GetID() == SIP_SAMPLE);
            view.ProcessButtonMask(EPBM_UP, true);
            view.ProcessButtonMask(EPBM_A | EPBM_RIGHT, true);
            assert(bank->GetInstrument(0)->GetType() == IT_PLAITS);
        }
        // Simulate another view replacing the selected slot while hidden.
        assert(bank->SetType(0, IT_SAMPLE));
        view.OnFocus();
        assert(Focused(view).GetID() == SIP_SAMPLE);
        view.ProcessButtonMask(EPBM_UP, true);
        assert(!std::strcmp(Focused(view).GetString(), "Sampler"));
        CheckFieldBindings(view, *bank);
        data.currentInstrument_ = MAX_SAMPLEINSTRUMENT_COUNT;
        view.OnFocus();
        assert(!std::strcmp(Focused(view).GetName(), "channel"));
        assert(!bank->SetType(MAX_SAMPLEINSTRUMENT_COUNT, IT_PLAITS));
        assert(!bank->SetType(-1, IT_PLAITS));
        assert(!bank->SetType(0, IT_MIDI));
    }

    // Verify that active voices, cached instruments and old table automation
    // cannot retain the replaced engine; unrelated channels continue playing.
    PlayerMixer mixer;
    PlaitsInstrument old, replacement, unrelated;
    mixer.StartInstrument(0, &old, 60, true);
    mixer.StartInstrument(1, &unrelated, 72, true);
    mixer.StartInstrument(2, &old, 64, true);
    mixer.StopInstrument(2); // Last-instrument cache survives note-off.
    Table &table = TableHolder::GetInstance()->GetTable(0);
    TablePlayback::GetTablePlayback(0).Start(&old, table, true);
    TablePlayback::GetTablePlayback(1).Start(&unrelated, table, true);
    mixer.ReplaceInstrument(&old, &replacement);
    assert(!mixer.GetInstrument(0));
    assert(mixer.GetLastInstrument(0) == &replacement);
    assert(mixer.GetLastInstrument(2) == &replacement);
    assert(mixer.GetInstrument(1) == &unrelated);
    assert(!TablePlayback::GetTablePlayback(0).GetTable());
    assert(TablePlayback::GetTablePlayback(1).GetTable());
    mixer.StartInstrument(0, mixer.GetLastInstrument(0), 67, false);
    assert(mixer.GetInstrument(0) == &replacement);
    mixer.StopInstrument(0);
    mixer.StopInstrument(1);
    std::puts("Engine selector, GUI rebuild, persistence and playback "
              "replacement passed (headless)");
}
