#include "Adapters/LINUX/System/LINUXSystem.h"
#include "Adapters/Unix/FileSystem/UnixFileSystem.h"
#include "Application/Controllers/ControlRoom.h"
#include <cassert>
#include <fstream>
#include <string>

class TestController : public ControllerSource {
  public:
    TestController()
        : ControllerSource("test", "pad"), shared("shared"),
          internal("internal"), external("external"), other("other") {}
    Channel *GetChannel(const char *name) {
        if (std::string(name) == "shared")
            return &shared;
        if (std::string(name) == "internal")
            return &internal;
        if (std::string(name) == "external")
            return &external;
        if (std::string(name) == "other")
            return &other;
        return 0;
    }
    bool IsRunning() { return true; }
    Channel shared, internal, external, other;
};

static void Check(TestController &pad, const char *path, const char *profile,
                  bool success, bool uconsole, bool other) {
    pad.shared.SetValue(0, false);
    pad.internal.SetValue(0, false);
    pad.external.SetValue(0, false);
    pad.other.SetValue(0, false);
    ControlRoom room;
    AssignableControlNode *up = room.GetControlNode("/event/up");
    AssignableControlNode *a = room.GetControlNode("/event/a");
    AssignableControlNode *b = room.GetControlNode("/event/b");
    AssignableControlNode *start = room.GetControlNode("/event/r");
    AssignableControlNode *select = room.GetControlNode("/event/l");
    assert(room.LoadMapping(path, profile) == success);
    assert(up->GetSourceChannel());
    assert((a->GetSourceChannel() != 0) == uconsole);
    assert((b->GetSourceChannel() != 0) == uconsole);
    assert((select->GetSourceChannel() != 0) == other);
    assert((start->GetSourceChannel() != 0) == other);
    pad.shared.SetValue(1);
    pad.shared.Trigger();
    assert(up->GetValue() == 1);
    if (uconsole) {
        pad.internal.SetValue(1);
        pad.internal.Trigger();
        pad.external.SetValue(1);
        pad.external.Trigger();
        assert(a->GetValue() == 1 && b->GetValue() == 1);
    }
    if (other) {
        pad.internal.SetValue(1);
        pad.internal.Trigger();
        pad.other.SetValue(1);
        pad.other.Trigger();
        assert(start->GetValue() == 1 && select->GetValue() == 1);
    }
}

int main(int argc, char **argv) {
    assert(argc == 2);
    System::Install(new LINUXSystem);
    FileSystem::Install(new UnixFileSystem);
    TestController *pad = new TestController;
    ControllerService::GetInstance()->Insert(pad);
    const char *path = argv[1];
    {
        std::ofstream file(path);
        file << "<MAPPINGS>"
                "<MAP src='test:0:shared' dst='/event/up'/>"
                "<PROFILE name='uconsole'>"
                "<MAP src='test:0:internal' dst='/event/a'/>"
                "<MAP src='test:0:external' dst='/event/b'/>"
                "</PROFILE><PROFILE name='rechner2'>"
                "<MAP src='test:0:other' dst='/event/r'/>"
                "<MAP src='test:0:internal' dst='/event/l'/>"
                "</PROFILE><PROFILE name='legacy'>"
                "<MAP src='test:0:other' dst='/event/start'/>"
                "<MAP src='test:0:internal' dst='/event/select'/>"
                "</PROFILE><PROFILE name='empty'/></MAPPINGS>";
    }
    Check(*pad, path, "uconsole", true, true, false);
    Check(*pad, path, "rechner2", true, false, true);
    Check(*pad, path, "legacy", true, false, true);
    Check(*pad, path, "empty", true, false, false);
    Check(*pad, path, 0, true, false, false);
    Check(*pad, path, "", true, false, false);
    Check(*pad, path, "missing", false, false, false);
    Check(*pad, path, "UCONSOLE", false, false, false);
    {
        std::ofstream file(path);
        file << "<MAPPINGS><MAP src='test:0:shared' "
                "dst='/event/up'/></MAPPINGS>";
    }
    Check(*pad, path, 0, true, false, false);
    {
        std::ofstream file(path);
        file << "<CONFIG/>";
    }
    ControlRoom room;
    assert(!room.LoadMapping(path, "uconsole"));
}
