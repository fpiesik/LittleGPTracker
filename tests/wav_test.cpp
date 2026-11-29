#include "Adapters/LINUX/System/LINUXSystem.h"
#include "Adapters/Unix/FileSystem/UnixFileSystem.h"
#include "Application/Audio/AudioFileStreamer.h"
#include "Services/Audio/Audio.h"
#include <cassert>
#include <cmath>
#include <cstdio>

class TestAudio : public Audio {
  public:
    TestAudio(AudioSettings &s) : Audio(s) {}
    void Init() {}
    void Close() {}
    int GetSampleRate() { return 48000; }
};
int main(int argc, char **argv) {
    assert(argc == 2);
    System::Install(new LINUXSystem());
    UnixFileSystem fs;
    FileSystem::Install(&fs);
    AudioSettings settings;
    settings.bufferSize_ = 256;
    settings.preBufferCount_ = 2;
    settings.sampleRate_ = 48000;
    TestAudio audio(settings);
    Audio::Install(&audio);
    std::string base = std::string(argv[1]) + "/";
    WavFile *w = WavFile::Open((base + "stereo.wav").c_str());
    assert(w && w->GetSize(-1) == 3 && w->GetChannelCount(-1) == 2);
    assert(w->GetBuffer(0, 3));
    short expected[] = {-32768, 32512, 0, -16384, 16384, 256};
    short *pcm = static_cast<short *>(w->GetSampleBuffer(-1));
    for (int i = 0; i < 6; ++i)
        assert(pcm[i] == expected[i]);
    assert(!w->GetBuffer(-1, 1) && !w->GetBuffer(2, 2));
    delete w;
    const char *invalid[] = {"truncated", "channels", "rate",    "align",
                             "missing",   "empty",    "oversize"};
    for (unsigned i = 0; i < sizeof(invalid) / sizeof(*invalid); ++i)
        assert(!WavFile::Open((base + invalid[i] + ".wav").c_str()));
    // A 24 kHz ramp becomes six frames at 48 kHz, including the held last
    // frame.
    AudioFileStreamer stream;
    stream.Start(Path(base + "ramp.wav"));
    fixed output[8];
    assert(stream.Render(output, 2));
    assert(std::fabs(fp2fl(output[0])) < 0.01);
    assert(std::fabs(fp2fl(output[2]) - 125) < 0.01);
    assert(stream.Render(output, 4));
    float want[] = {250, 375, 500, 500};
    for (int i = 0; i < 4; ++i) {
        assert(std::fabs(fp2fl(output[2 * i]) - want[i]) < 0.01);
        assert(output[2 * i] == output[2 * i + 1]);
    }
    assert(!stream.Render(output, 1));
    int rates[] = {44100, 96000};
    for (int r = 0; r < 2; ++r) {
        char name[32];
        sprintf(name, "%d.wav", rates[r]);
        stream.Start(Path(base + name));
        int total = int(ceil(100.0 * 48000 / rates[r]));
        for (int offset = 0; offset < total; offset += 4) {
            assert(stream.Render(output, 4));
            for (int i = 0; i < 4; ++i) {
                double position = double(offset + i) * rates[r] / 48000;
                double expected = offset + i < total
                                      ? (position < 99 ? position : 99) * 25
                                      : 0;
                assert(std::fabs(fp2fl(output[2 * i]) - expected) < 0.01);
            }
        }
        assert(!stream.Render(output, 1));
    }
    // Loop previews cross render blocks, preserving the intro and both
    // channels.
    AudioFileStreamLoop loop;
    loop.enabled = true;
    loop.start = 2;
    loop.end = 6;
    stream.Start(Path(base + "preview.wav"), loop);
    float forward[] = {0, 125, 250, 375, 500, 500, 250, 375, 500, 500};
    for (int i = 0; i < 10; ++i) {
        assert(stream.Render(output, 1));
        assert(std::fabs(fp2fl(output[0]) - forward[i]) < 0.01);
        assert(output[0] == output[1]);
    }
    assert(stream.GetProgress() >= 0);
    stream.Start(Path(base + "preview.wav"), loop);
    for (int offset = 0; offset < 12; offset += 4) {
        assert(stream.Render(output, 4));
        for (int i = 0; i < 4; ++i) {
            int frame = offset + i;
            int index = frame < 6 ? frame : 2 + (frame - 6) % 4;
            assert(std::fabs(fp2fl(output[2 * i]) - forward[index]) < 0.01);
        }
    }
    loop.pingPong = true;
    stream.Start(Path(base + "preview.wav"), loop);
    float pingPong[] = {0, 125, 250, 375, 500, 500, 500, 375, 250, 375};
    for (int i = 0; i < 10; ++i) {
        assert(stream.Render(output, 1));
        assert(std::fabs(fp2fl(output[0]) - pingPong[i]) < 0.01);
    }
    loop.pingPong = false;
    loop.position = 5;
    loop.speed = -1;
    stream.Start(Path(base + "preview.wav"), loop);
    float reverse[] = {500, 500, 375, 250, 500, 500};
    for (int i = 0; i < 6; ++i) {
        assert(stream.Render(output, 1));
        assert(std::fabs(fp2fl(output[0]) - reverse[i]) < 0.01);
    }
    // Single-frame loops, high oscillator speeds and fractional sync speeds.
    loop.start = 2;
    loop.end = 3;
    loop.position = 2;
    loop.speed = 99.5;
    loop.pingPong = true;
    stream.Start(Path(base + "preview.wav"), loop);
    assert(stream.Render(output, 4));
    for (int i = 0; i < 4; ++i)
        assert(std::fabs(fp2fl(output[2 * i]) - 250) < 0.01);
    loop.speed = -99.5;
    stream.Start(Path(base + "preview.wav"), loop);
    assert(stream.Render(output, 4));
    for (int i = 0; i < 4; ++i)
        assert(std::fabs(fp2fl(output[2 * i]) - 250) < 0.01);
    loop.end = 6;
    loop.speed = 0.5;
    loop.pingPong = false;
    stream.Start(Path(base + "preview.wav"), loop);
    assert(stream.Render(output, 4));
    float slow[] = {250, 312.5, 375, 437.5};
    for (int i = 0; i < 4; ++i)
        assert(std::fabs(fp2fl(output[2 * i]) - slow[i]) < 0.01);
    // Live bounds preserve the playhead and can extend beyond the old end.
    loop = AudioFileStreamLoop();
    loop.enabled = true;
    loop.start = 1;
    loop.end = 4;
    stream.Start(Path(base + "preview.wav"), loop);
    assert(stream.Render(output, 2));
    loop.start = 2;
    loop.end = 6;
    stream.UpdateLoop(loop);
    assert(std::fabs(stream.GetProgress() - 2.0 / 6) < 0.0001);
    assert(stream.Render(output, 4));
    float extended[] = {250, 375, 500, 500};
    for (int i = 0; i < 4; ++i)
        assert(std::fabs(fp2fl(output[2 * i]) - extended[i]) < 0.01);
    // Shrinking across the playhead wraps without stopping.
    loop.end = 3;
    stream.UpdateLoop(loop);
    assert(stream.Render(output, 4));
    for (int i = 0; i < 4; ++i)
        assert(std::fabs(fp2fl(output[2 * i]) - 250) < 0.01);
    // Empty live ranges leave the previous valid loop playing.
    loop.end = loop.start;
    stream.UpdateLoop(loop);
    assert(stream.Render(output, 1));
    assert(std::fabs(fp2fl(output[0]) - 250) < 0.01);
    // Ping pong retains its current direction during a live bounds change.
    loop.end = 6;
    loop.position = 5;
    loop.speed = -1;
    loop.pingPong = true;
    stream.Start(Path(base + "preview.wav"), loop);
    assert(stream.Render(output, 1));
    loop.start = 1;
    loop.speed = 1;
    stream.UpdateLoop(loop);
    assert(stream.Render(output, 2));
    assert(std::fabs(fp2fl(output[0]) - 500) < 0.01);
    assert(std::fabs(fp2fl(output[2]) - 375) < 0.01);
    // One-shot end is independent of the file size and can also be extended.
    loop = AudioFileStreamLoop();
    loop.end = 3;
    stream.Start(Path(base + "preview.wav"), loop);
    assert(stream.Render(output, 2));
    loop.end = 5;
    stream.UpdateLoop(loop);
    assert(stream.Render(output, 4));
    assert(std::fabs(fp2fl(output[0]) - 250) < 0.01);
    assert(std::fabs(fp2fl(output[4]) - 500) < 0.01);
    assert(output[6] == 0 && output[7] == 0);
    assert(stream.GetProgress() < 0);
    loop.enabled = true;
    // An invalid range stops safely, and a normal prelisten clears loop state.
    loop.end = 7;
    stream.Start(Path(base + "preview.wav"), loop);
    assert(!stream.Render(output, 1));
    stream.Start(Path(base + "preview.wav"));
    assert(stream.Render(output, 4));
    assert(stream.Render(output, 4));
    assert(stream.GetProgress() < 0);
    puts("WAV tests passed (synthetic files/audio, no hardware)");
}
