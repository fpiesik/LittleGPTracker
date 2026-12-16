#include "Adapters/LINUX/System/LINUXSystem.h"
#include "Adapters/Unix/FileSystem/UnixFileSystem.h"
#include "Application/Controllers/Shortcuts.h"
#include "Application/Views/BaseClasses/View.h"
#include "Externals/TinyXML/tinyxml.h"
#include <cassert>
#include <fstream>
#include <sstream>

// Independent transcription of the old GrooveView branches. Compare every
// possible physical pad state, including overlapping/opposing directions.
static unsigned Legacy(unsigned mask, bool pressed) {
    unsigned actions = 0;
    if (!pressed)
        return actions;
    if (mask & 32) {
        if (mask & 1)
            actions |= 1 << 0;
        if (mask & 4)
            actions |= 1 << 1;
        if (mask & 2)
            actions |= 1 << 2;
        if (mask & 8)
            actions |= 1 << 3;
        if (mask & 64)
            actions |= 1 << 4;
    } else if (mask & 64) {
        if (mask & 1)
            actions |= 1 << 5;
        if (mask & 4)
            actions |= 1 << 6;
        if (mask & 2)
            actions |= 1 << 7;
        if (mask & 8)
            actions |= 1 << 8;
        if (mask == 64)
            actions |= 1 << 9;
    } else if (mask & 128) {
        if (mask & 2)
            actions |= 1 << 10;
        if (mask & 256)
            actions |= 1 << 11;
    } else {
        if (mask & 2)
            actions |= 1 << 12;
        if (mask & 8)
            actions |= 1 << 13;
        if (mask & 256)
            actions |= 1 << 14;
    }
    return actions;
}
static unsigned Resolve(const Shortcuts &s, unsigned mask, bool pressed) {
    unsigned actions = 0;
    for (int i = 0; i <= Shortcuts::GroovePlay; ++i)
        if (s.Matches(static_cast<Shortcuts::Action>(i), mask, pressed))
            actions |= 1 << i;
    return actions;
}
static bool Load(Shortcuts &s, const char *xml) {
    TiXmlDocument document;
    document.Parse(xml);
    assert(!document.Error());
    std::string error;
    return s.Load(document.RootElement(), error);
}

static void CheckGestures(Shortcuts &keys) {
    typedef ButtonGesture G;
    assert(Load(keys,
                "<SHORTCUTS version='3'>"
                "<GROUP action='selection_cancel' keys='B'/>"
                "<GROUP action='selection_copy' keys='B' event='double'/>"
                "<GROUP action='selection_cut' keys='B' event='triple'/>"
                "<BIND action='table.selection_cut' keys='B' event='long'/>"
                "<BIND action='groove.clear' keys='B+A' event='release'/>"
                "</SHORTCUTS>"));
    const unsigned song = keys.Events("song.", true, EPBM_B);
    const unsigned table = keys.Events("table.", true, EPBM_B);
    assert(song == ((1 << G::Short) | (1 << G::Double) | (1 << G::Triple)));
    assert(table == ((1 << G::Short) | (1 << G::Double) | (1 << G::Long)));
    assert(!keys.Events("song.", false, EPBM_B));
    assert(!keys.Matches(Shortcuts::SongSelectionCancel,
                         G::Encode(EPBM_B | EPBM_LEFT, G::Short), true));
    G g;
    g.Down(EPBM_B, table, 0);
    assert(!g.Poll(499));
    assert(keys.Matches(Shortcuts::TableSelectionCut, g.Poll(500), true));
    assert(!g.Poll(550) && !g.Up(600));
    g.Down(EPBM_B, table, 700);
    assert(!g.Up(950) && !g.Poll(1199));
    assert(keys.Matches(Shortcuts::TableSelectionCancel, g.Poll(1200), true));
    g.Down(EPBM_B, table, 1300);
    assert(!g.Up(1350));
    g.Down(EPBM_B, table, 1400);
    assert(keys.Matches(Shortcuts::TableSelectionCopy, g.Up(1450), true));
    for (unsigned i = 0; i < 2; ++i) {
        g.Down(EPBM_B, song, 1500 + i * 100);
        assert(!g.Up(1550 + i * 100));
    }
    G pair = g;
    assert(keys.Matches(Shortcuts::SongSelectionCopy, pair.Poll(1900), true));
    g.Down(EPBM_B, song, 1700);
    assert(keys.Matches(Shortcuts::SongSelectionCut, g.Up(1750), true));
    assert(!g.Poll(2000));
    const unsigned chord = EPBM_B | EPBM_A;
    g.Down(chord, keys.Events("groove.", false, chord), 2100);
    assert(keys.Matches(Shortcuts::GrooveClear, g.ReleaseMask(), true));
    assert(!g.Up(3000) && !g.ReleaseMask());
    g.Down(EPBM_B, table, 3100);
    assert(!g.Up(3110));
    g.Reset();
    assert(!g.Poll(4000));
    assert(!Load(keys, "<SHORTCUTS version='3'>"
                       "<GROUP action='play' keys='R' event='tripple'/>"
                       "</SHORTCUTS>"));
    assert(Load(keys,
                "<SHORTCUTS version='3'>"
                "<GROUP action='selection' keys='Y'/>"
                "<BIND action='mixer.mute_release' keys='X' event='release'/>"
                "</SHORTCUTS>"));
    assert(keys.Matches(Shortcuts::TableSelect, G::Encode(EPBM_L, G::Short),
                        true));
    assert(keys.Matches(Shortcuts::MixerMuteRelease,
                        G::Encode(EPBM_R, G::Release), true));
    assert(!keys.Matches(Shortcuts::MixerMuteRelease, EPBM_R, false));
    assert(Load(keys, "<SHORTCUTS version='2'>"
                      "<GROUP action='selection_cancel' keys='B'/>"
                      "</SHORTCUTS>"));
    assert(keys.Matches(Shortcuts::SongSelectionCancel, EPBM_B, true));
}

static void CheckGroups(Shortcuts &configured, const Shortcuts &defaults) {
    assert(Load(configured, "<SHORTCUTS version='2'>"
                            "<GROUP action='selection' keys='L'/>"
                            "<GROUP action='play' keys='R'/>"
                            "<BIND action='groove.clear' keys='Y+X' "
                            "exclude='L+R' event='press'/>"
                            "</SHORTCUTS>"));
    assert(configured.Matches(Shortcuts::TableSelect, EPBM_SELECT_TAP, true));
    assert(configured.Matches(Shortcuts::GroovePlay, EPBM_START, true));
    assert(!configured.Matches(Shortcuts::GroovePlay, EPBM_R, true));
    const unsigned short yx = EPBM_L | EPBM_R;
    assert(configured.Matches(Shortcuts::GrooveClear, yx, true));
    assert(!configured.Matches(Shortcuts::GrooveClear, yx | EPBM_START, true));
    assert(!configured.Matches(Shortcuts::GrooveClear, yx | EPBM_SELECT, true));

    assert(Load(configured,
                "<SHORTCUTS version='1'>"
                "<GROUP action='play' keys='SELECT'/>"
                "<GROUP action='play_from_start' keys='Y+SELECT'/>"
                "<BIND action='project.play' keys='A' event='press'/>"
                "</SHORTCUTS>"));
    assert(configured.KeyNames(Shortcuts::ProjectPlay) == "A");
    assert(configured.KeyNames(Shortcuts::SongSelectionPlay) == "R");
    assert(configured.KeyNames(Shortcuts::PhrasePlaySong) == "X+R");
    assert(configured.KeyNames(Shortcuts::GroovePlay) == "L");
    assert(configured.KeyNames(Shortcuts::MixerPlay) == "L");
    assert(configured.KeyNames(Shortcuts::FxPlay) == "L");
    assert(configured.KeyNames(Shortcuts::TablePlay) == "L");
    assert(configured.KeyNames(Shortcuts::ChainPlay) == "L");
    assert(configured.KeyNames(Shortcuts::InstrumentPlay) == "L");
    assert(configured.KeyNames(Shortcuts::SongPlay) == "L");
    assert(configured.KeyNames(Shortcuts::PhrasePlay) == "L");
    assert(configured.KeyNames(Shortcuts::GroovePlayFromStart) == "Y+L");
    assert(configured.KeyNames(Shortcuts::MixerPlayFromStart) == "Y+L");
    assert(configured.KeyNames(Shortcuts::FxPlayFromStart) == "Y+L");
    assert(configured.KeyNames(Shortcuts::TablePlayFromStart) == "Y+L");
    assert(configured.KeyNames(Shortcuts::ChainPlayFromStart) == "Y+L");
    assert(configured.KeyNames(Shortcuts::InstrumentPlayFromStart) == "Y+L");

    assert(Load(configured,
                "<SHORTCUTS version='1'>"
                "<GROUP action='clone' keys='X+A'/>"
                "<BIND action='song.deep_clone' keys='Y+B' event='press'/>"
                "</SHORTCUTS>"));
    const Shortcuts::Action clones[] = {
        Shortcuts::ChainClone, Shortcuts::SongClone,
        Shortcuts::PhraseCloneInstrument, Shortcuts::PhraseCloneTable,
        Shortcuts::InstrumentCloneTable};
    for (size_t i = 0; i < sizeof(clones) / sizeof(*clones); ++i) {
        assert(configured.Matches(clones[i], EPBM_R | EPBM_A, true));
        assert(!configured.Matches(clones[i], EPBM_L | EPBM_A, true));
    }
    assert(configured.KeyNames(Shortcuts::SongDeepClone) == "Y+B");

    assert(Load(configured, "<SHORTCUTS version='1'>"
                            "<GROUP action='selection' keys='B+L'/>"
                            "<GROUP action='selection_cancel' keys='A'/>"
                            "<GROUP action='selection_copy' keys='B'/>"
                            "<GROUP action='selection_cut' keys='A+L'/>"
                            "<GROUP action='selection_paste' keys='SELECT+A'/>"
                            "<GROUP action='selection_interpolate' keys='B+R'/>"
                            "<GROUP action='selection_move_up' keys='A+UP'/>"
                            "</SHORTCUTS>"));
    for (int i = 0; i < Shortcuts::Count; ++i) {
        const Shortcuts::Action action = static_cast<Shortcuts::Action>(i);
        for (unsigned mask = 0; mask < 1024; ++mask)
            for (int pressed = 0; pressed < 2; ++pressed)
                assert(configured.Matches(action, mask, pressed) ==
                       defaults.Matches(action, mask, pressed));
    }
    assert(configured.KeyNames(Shortcuts::SongSelectionCancel) == "A");
    assert(
        configured.Matches(Shortcuts::SongSelectionCancel, EPBM_A_TAP, true));
    assert(!configured.Matches(Shortcuts::SongSelectionCancel, EPBM_A, true));
    assert(!configured.Matches(Shortcuts::SongSelectionCancel, EPBM_A | EPBM_UP,
                               true));

    assert(Load(configured,
                "<SHORTCUTS version='1'>"
                "<BIND action='table.select' keys='R+SELECT' event='press'/>"
                "<GROUP action='selection' keys='B+SELECT'/>"
                "<GROUP action='selection_cancel' keys='SELECT'/>"
                "<BIND action='table.selection_cancel' keys='L+UP' "
                "event='press'/>"
                "<GROUP action='selection_copy' keys='R'/>"
                "<GROUP action='selection_play' keys='L+START'/>"
                "<GROUP action='stop' keys='SELECT+START'/>"
                "<GROUP action='play_song' keys='Y+START'/>"
                "<GROUP action='selection_cut' keys='A+SELECT'/>"
                "<GROUP action='selection_paste' keys='R+SELECT'/>"
                "<BIND action='song.paste' keys='L+A' event='press'/>"
                "<GROUP action='selection_interpolate' keys='L+UP'/>"
                "<GROUP action='selection_move_up' keys='SELECT+UP'/>"
                "<BIND action='table.selection_move_up' keys='R+UP' "
                "event='press'/>"
                "<BIND action='phrase.selection_copy' keys='B' event='press'/>"
                "</SHORTCUTS>"));

    assert(configured.KeyNames(Shortcuts::TableSelect) == "X+L");
    assert(configured.KeyNames(Shortcuts::TableSelectionExtend) == "B+L");
    assert(configured.KeyNames(Shortcuts::SongBeginCloneSelection) ==
           "B+L");
    assert(configured.KeyNames(Shortcuts::InstrumentBeginClone) == "Y+B");
    assert(configured.KeyNames(Shortcuts::PhraseSelectionCopy) == "B");
    assert(configured.KeyNames(Shortcuts::SongPaste) == "Y+A");
    assert(configured.KeyNames(Shortcuts::ChainPaste) == "X+L");
    assert(configured.KeyNames(Shortcuts::PhrasePaste) == "X+L");
    assert(configured.KeyNames(Shortcuts::TablePaste) == "X+L");
    assert(configured.KeyNames(Shortcuts::PhraseMute) == "B+X");
    const unsigned short play = EPBM_L | EPBM_START;
    assert(configured.Matches(Shortcuts::SongSelectionPlay, play, true));
    assert(configured.Matches(Shortcuts::ChainSelectionPlay, play, true));
    assert(configured.Matches(Shortcuts::PhraseSelectionPlay, play, true));
    assert(configured.Matches(Shortcuts::TableSelectionPlay, play, true));
    assert(configured.Matches(Shortcuts::MixerSelectionPlay, play, true));
    const unsigned short stop = EPBM_SELECT | EPBM_START;
    assert(configured.Matches(Shortcuts::SongStop, stop, true));
    assert(configured.Matches(Shortcuts::SongSelectionStop, stop, true));
    assert(!configured.Matches(Shortcuts::RecordStop, stop, true));
    assert(configured.Matches(Shortcuts::PhrasePlaySong, play, true));
    assert(configured.Matches(Shortcuts::PhraseSelectionPlaySong, play, true));
    assert(configured.Matches(Shortcuts::EditorPlaySong, play, true));
    assert(!configured.Matches(Shortcuts::EditorPlaySong, play | EPBM_A, true));
    assert(configured.Matches(Shortcuts::ChainSelectionCancel, EPBM_SELECT_TAP,
                              true));
    assert(
        !configured.Matches(Shortcuts::ChainSelectionCancel, EPBM_A_TAP, true));
    assert(configured.Matches(Shortcuts::TableSelectionCancel, EPBM_L | EPBM_UP,
                              true));
    const unsigned short moveUp = EPBM_SELECT | EPBM_UP;
    assert(configured.Matches(Shortcuts::SongSelectionMoveUp, moveUp, true));
    assert(configured.Matches(Shortcuts::ChainSelectionMoveUp, moveUp, true));
    assert(configured.Matches(Shortcuts::PhraseSelectionMoveUp, moveUp, true));
    assert(!configured.Matches(Shortcuts::TableSelectionMoveUp, moveUp, true));
    assert(configured.Matches(Shortcuts::TableSelectionMoveUp, EPBM_R | EPBM_UP,
                              true));
    assert(configured.Matches(Shortcuts::TableSelectionCopy, EPBM_R, true));
    assert(!configured.Matches(Shortcuts::TableSelectionCopy, EPBM_R | EPBM_L,
                               true));
    assert(configured.Matches(Shortcuts::ChainSelectionCopy, EPBM_R, true));
    assert(!configured.Matches(Shortcuts::ChainSelectionCopy, EPBM_R | EPBM_B,
                               true));
    const unsigned short cut = EPBM_A | EPBM_SELECT;
    assert(configured.Matches(Shortcuts::SongSelectionCut, cut, true));
    assert(
        !configured.Matches(Shortcuts::SongSelectionCut, cut | EPBM_B, true));
    assert(!configured.Matches(Shortcuts::SongSelectionCut, cut, false));
    assert(configured.RemainingButtons(Shortcuts::SongSelectionCut,
                                       cut | EPBM_UP) == EPBM_UP);
    assert(configured.Matches(Shortcuts::PhraseSelectionInterpolate,
                              EPBM_L | EPBM_UP, true));

    const char *badGroups[] = {
        "<GROUP keys='A'/>",
        "<GROUP action='unknown' keys='A'/>",
        "<GROUP action='selection'/>",
        "<GROUP action='selection' keys=''/>",
        "<GROUP action='selection' keys='A+A'/>",
        "<GROUP action='selection' keys='A' exclude='B'/>",
        "<GROUP action='selection' keys='A'><GROUP/></GROUP>",
        "<GROUP action='selection' keys='A'/><GROUP action='selection' "
        "keys='B'/>",
    };
    for (size_t i = 0; i < sizeof(badGroups) / sizeof(*badGroups); ++i) {
        const std::string xml = std::string("<SHORTCUTS version='1'>") +
                                badGroups[i] + "</SHORTCUTS>";
        assert(!Load(configured, xml.c_str()));
        assert(configured.KeyNames(Shortcuts::TableSelectionExtend) ==
               "B+L");
        assert(configured.KeyNames(Shortcuts::TableSelect) == "X+L");
    }
    assert(Load(configured, "<SHORTCUTS version='1'>"
                            "<GROUP action='selection' keys='SELECT'/>"
                            "</SHORTCUTS>"));
    const Shortcuts::Action selectionActions[] = {
        Shortcuts::SongBeginCloneSelection, Shortcuts::SongSelectionExtend,
        Shortcuts::ChainBeginCloneSelection, Shortcuts::ChainSelectionExtend,
        Shortcuts::PhraseBeginCloneSelection, Shortcuts::PhraseSelectionExtend,
        Shortcuts::TableSelect, Shortcuts::TableSelectionExtend,
    };
    for (size_t i = 0; i < sizeof(selectionActions) / sizeof(*selectionActions);
         ++i) {
        const Shortcuts::Action action = selectionActions[i];
        assert(!configured.Matches(action, EPBM_SELECT, true));
        assert(!configured.Matches(action, EPBM_SELECT | EPBM_A, true));
        assert(configured.Matches(action, EPBM_SELECT_TAP, true));
        assert(configured.KeyNames(action) == "L");
    }
}

int main(int argc, char **argv) {
    // Linked application globals free their paths through the System factory.
    System::Install(new LINUXSystem);
    FileSystem::Install(new UnixFileSystem);
    assert(argc == 2);
    Path::SetAlias("bin", argv[1]);
    const Shortcuts &startup = Shortcuts::Get();
    assert(startup.Matches(Shortcuts::SongBeginCloneSelection,
                           EPBM_B | EPBM_SELECT, true));
    assert(!startup.Matches(Shortcuts::SongBeginCloneSelection,
                            EPBM_B | EPBM_L, true));
    Shortcuts defaults, configured;
    std::ifstream file("projects/shortcuts.xml");
    assert(file.good());
    std::ostringstream xml;
    xml << file.rdbuf();
    assert(Load(configured, xml.str().c_str()));
    const Shortcuts::Action doubles[] = {
        Shortcuts::InstrumentImportSample, Shortcuts::InstrumentNewTable,
        Shortcuts::SongNextUnused,         Shortcuts::ChainNextUnused,
        Shortcuts::PhraseNextInstrument,   Shortcuts::PhraseNextTable,
        Shortcuts::EditorAddSlice,         Shortcuts::EditorSetLoopBoundary};
    for (unsigned i = 0; i < sizeof(doubles) / sizeof(*doubles); ++i) {
        assert(!configured.RequiresPrefix(doubles[i]));
        assert(!configured.Matches(doubles[i], EPBM_A, true));
        assert(configured.Matches(
            doubles[i], ButtonGesture::Encode(EPBM_A, ButtonGesture::Double),
            true));
    }
    assert(configured.Matches(Shortcuts::EditorTap, EPBM_A_TAP, true));
    assert(!configured.IsBound(Shortcuts::InstrumentBeginNew));
    assert(configured.RequiresPrefix(Shortcuts::PhraseCloneTable));
    assert(configured.RequiresPrefix(Shortcuts::SongDeepClone));
    assert(configured.Matches(Shortcuts::RecordOptionsBackAlt, EPBM_B, true));
    assert(configured.Matches(Shortcuts::MixerMuteRelease, EPBM_R, false));
    assert(!Load(
        configured,
        "<SHORTCUTS version='3'>"
        "<BIND action='song.clone' keys='B' event='short' after='insert'/>"
        "</SHORTCUTS>"));
    assert(!Load(configured, "<SHORTCUTS version='3'>"
                             "<GROUP action='clone' keys='A' after='bad'/>"
                             "</SHORTCUTS>"));
    for (unsigned mask = 0; mask < 1024; ++mask)
        for (int pressed = 0; pressed < 2; ++pressed) {
            assert(Resolve(defaults, mask, pressed) == Legacy(mask, pressed));
            assert(Resolve(startup, mask, pressed) == Legacy(mask, pressed));
            assert(Resolve(configured, mask, pressed) == Legacy(mask, pressed));
        }
    // B is reserved; only the complete B+A chord clears editor fields.
    for (unsigned mask = 0; mask < 1024; ++mask) {
        const bool clear = mask == (32 | 64);
        assert(defaults.Matches(Shortcuts::EditorClear, mask, true) == clear);
        assert(configured.Matches(Shortcuts::EditorClear, mask, true) == clear);
        assert(!defaults.Matches(Shortcuts::EditorClear, mask, false));
        const bool back = mask == (128 | 1);
        assert(defaults.Matches(Shortcuts::EditorBack, mask, true) == back);
        assert(configured.Matches(Shortcuts::EditorBack, mask, true) == back);
        assert(!defaults.Matches(Shortcuts::EditorBack, mask, false));
        assert(defaults.Matches(Shortcuts::SampleBrowserParentAlt, mask,
                                true) == back);
        assert(configured.Matches(Shortcuts::SampleBrowserParentAlt, mask,
                                  true) == back);
    }
    CheckGestures(configured);
    CheckGroups(configured, defaults);
    // An obsolete exit binding must not discard other custom bindings.
    assert(Load(configured,
                "<SHORTCUTS version='1'>"
                "<BIND action='sample_editor.exit' keys='B' event='press'/>"
                "<BIND action='sample_editor.clear' keys='L+A' event='press'/>"
                "</SHORTCUTS>"));
    assert(configured.Matches(Shortcuts::EditorClear, 16 | 64, true));
    assert(!configured.Matches(Shortcuts::EditorClear, 32 | 64, true));
    assert(Load(configured,
                "<SHORTCUTS version='1'><BIND action='groove.clear' "
                "keys='L+A' exclude='B' event='press'/></SHORTCUTS>"));
    assert(configured.Matches(Shortcuts::GrooveClear, 16 | 64, true));
    assert(!configured.Matches(Shortcuts::GrooveClear, 32 | 64, true));
    assert(!configured.Matches(Shortcuts::GrooveClear, 16 | 64, false));
    // Existing shortcut files can still contain the removed Print FX binding.
    assert(Load(configured,
                "<SHORTCUTS version='1'>"
                "<BIND action='instrument.print_fx' keys='A' event='press'/>"
                "<BIND action='groove.clear' keys='L+A' event='press'/>"
                "</SHORTCUTS>"));
    assert(configured.Matches(Shortcuts::GrooveClear, 16 | 64, true));
    assert(!configured.Matches(Shortcuts::GrooveClear, 32 | 64, true));
    // Invalid edits do not replace any part of the active configuration.
    const char *bad[] = {"<SHORTCUTS/>",
                         "<SHORTCUTS version='4'/>",
                         "<SHORTCUTS version='1'><BIND action='unknown' "
                         "keys='A' event='press'/></SHORTCUTS>",
                         "<SHORTCUTS version='1'><BIND action='groove.clear' "
                         "keys='A+' event='press'/></SHORTCUTS>",
                         "<SHORTCUTS version='1'><BIND action='groove.clear' "
                         "keys='A+A' event='press'/></SHORTCUTS>",
                         "<SHORTCUTS version='1'><BIND action='groove.clear' "
                         "keys='A' exclude='A' event='press'/></SHORTCUTS>",
                         "<SHORTCUTS version='1'><BIND action='groove.clear' "
                         "keys='A' event='pres'/></SHORTCUTS>",
                         "<SHORTCUTS version='1'><BIND action='groove.clear' "
                         "keys='A' event='press' typo='B'/></SHORTCUTS>",
                         "<SHORTCUTS version='1'><BIND action='groove.clear' "
                         "keys='A' event='press'/><BIND action='groove.clear' "
                         "keys='B' event='press'/></SHORTCUTS>"};
    for (unsigned i = 0; i < sizeof(bad) / sizeof(bad[0]); ++i) {
        assert(!Load(configured, bad[i]));
        assert(configured.Matches(Shortcuts::GrooveClear, 16 | 64, true));
        assert(!configured.Matches(Shortcuts::GrooveClear, 32 | 64, true));
    }
    // Release matches the buttons STILL held, as supplied by AppWindow.
    assert(Load(configured,
                "<SHORTCUTS version='1'><BIND action='groove.clear' "
                "keys='L' exclude='A' event='release'/></SHORTCUTS>"));
    assert(!configured.Matches(Shortcuts::GrooveClear, 16 | 64, true));
    assert(configured.Matches(Shortcuts::GrooveClear, 16, false));
    assert(!configured.Matches(Shortcuts::GrooveClear, 0, false));
    // Loading a new document resets omitted entries to their defaults.
    assert(Load(configured, "<SHORTCUTS version='1'/>"));
    assert(configured.Matches(Shortcuts::GrooveClear, 32 | 64, true));
    return 0;
}
