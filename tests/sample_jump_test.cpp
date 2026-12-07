#include "Adapters/LINUX/System/LINUXSystem.h"
#include "Adapters/Unix/FileSystem/UnixFileSystem.h"
#include "Application/Instruments/CommandList.h"
#include "Application/Instruments/InstrumentBank.h"
#include "Application/Instruments/SampleEditBuffer.h"
#include "Application/Instruments/SampleInstrument.h"
#include "Application/Instruments/SamplePool.h"
#include "Application/Persistency/PersistencyService.h"
#include "Application/Player/PlayerChannel.h"
#include "Application/Player/SyncMaster.h"
#include "Application/Utils/char.h"
#include "Services/Audio/Audio.h"
#include <cassert>
#include <cstdio>
#include <cstring>

class TestAudio : public Audio {
  public:
    TestAudio(AudioSettings &s) : Audio(s) {}
    void Init() {}
    void Close() {}
    int GetSampleRate() { return 48000; }
};

int main() {
    System::Install(new LINUXSystem());
    UnixFileSystem fs;
    FileSystem::Install(&fs);
    AudioSettings settings;
    settings.bufferSize_ = 256;
    settings.preBufferCount_ = 2;
    settings.sampleRate_ = 48000;
    TestAudio audio(settings);
    Audio::Install(&audio);
    SyncMaster::GetInstance()->SetTempo(120);
    SyncMaster::GetInstance()->Start();
    for (int channels = 1; channels <= 2; ++channels) {
        SampleEditBuffer *source = new SampleEditBuffer;
        source->channels = channels;
        source->rate = 48000;
        for (int frame = 0; frame < 4096; ++frame)
            for (int ch = 0; ch < channels; ++ch)
                source->pcm.push_back((frame < 2048 ? 10000 : -10000) *
                                      (ch ? -1 : 1));
        SamplePool::GetInstance()->InstallEditedSample(0, strdup("step"),
                                                       source);
        SampleInstrument instrument;
        instrument.AssignSample(0);
        instrument.FindVariable(SIP_LOOPMODE)->SetInt(SILM_LOOP);
        // A three-frame loop across the step must render +, +, - each cycle.
        instrument.FindVariable(SIP_START)->SetInt(2046);
        instrument.FindVariable(SIP_LOOPSTART)->SetInt(2046);
        instrument.FindVariable(SIP_END)->SetInt(2049);
        fixed loopOutput[12];
        assert(instrument.Start(0, 60));
        assert(instrument.Render(0, loopOutput, 6, 0));
        for (int ch = 0; ch < 2; ++ch) {
            assert(loopOutput[ch] == loopOutput[2 + ch]);
            assert(loopOutput[ch] * static_cast<long long>(loopOutput[4 + ch]) <
                   0);
        }
        assert(!memcmp(loopOutput, loopOutput + 6, 6 * sizeof(fixed)));
        instrument.Stop(0);
        assert(instrument.Start(0, 72));
        fixed octaveOutput[6];
        assert(instrument.Render(0, octaveOutput, 3, 0));
        for (int frame = 0; frame < 3; ++frame)
            assert(!memcmp(octaveOutput + 2 * frame,
                           loopOutput + 2 * ((2 * frame) % 3),
                           2 * sizeof(fixed)));
        instrument.Stop(0);
        // At half the output rate, the final half-frame lies halfway
        // between the negative loop tail and the positive loop head.
        source->rate = 24000;
        assert(instrument.Start(0, 60));
        fixed halfFrames[12];
        assert(instrument.Render(0, halfFrames, 5, 0));
        assert(instrument.Render(0, halfFrames + 10, 1, 0));
        assert(halfFrames[10] == 0 && halfFrames[11] == 0);
        instrument.Stop(0);
        source->rate = 48000;
        instrument.FindVariable(SIP_START)->SetInt(0);
        instrument.FindVariable(SIP_LOOPSTART)->SetInt(0);
        instrument.FindVariable(SIP_END)->SetInt(4096);
        PlayerChannel channel(0);
        fixed out[256];
        channel.StartInstrument(&instrument, 60, true);
        assert(channel.Render(out, 128));
        fixed previous[2] = {out[254], out[255]};
        instrument.ProcessCommand(0, I_CMD_PLOF, 0x8000);
        assert(channel.Render(out, 128));
        assert(out[0] == previous[0] && out[1] == previous[1]);
        assert(out[254] * static_cast<long long>(previous[0]) < 0);
        instrument.ProcessCommand(0, I_CMD_PLOF, 0);
        assert(!instrument.ConsumePositionJump(0));
        instrument.ProcessCommand(0, I_CMD_RTRG, 1);
        assert(!instrument.ConsumePositionJump(0)); // Setup is not a jump.
        assert(channel.Render(out, 1));
        previous[0] = out[0];
        previous[1] = out[1];
        assert(channel.Render(out, 128)); // First actual repeat.
        assert(out[0] == previous[0] && out[1] == previous[1]);
        assert(out[254] * static_cast<long long>(previous[0]) < 0);
        instrument.ProcessCommand(0, I_CMD_RTRG, 0);
        instrument.FindVariable(SIP_SLICES)->SetInt(2);
        previous[0] = out[254];
        previous[1] = out[255];
        channel.StartInstrument(&instrument, 13, false);
        assert(channel.Render(out, 128));
        assert(out[0] == previous[0] && out[1] == previous[1]);
        assert(out[254] * static_cast<long long>(previous[0]) < 0);
        channel.StopInstrument();
        assert(!channel.Render(out, 128));
        channel.StartInstrument(&instrument, 12, true);
        assert(channel.Render(out, 128));
        assert(out[0] == 0 && out[1] == 0); // No stale audio after silence.
    }

    InstrumentBank bank;
    SampleInstrument &instrument =
        *static_cast<SampleInstrument *>(bank.GetInstrument(0));
    instrument.AssignSample(0);
    instrument.FindVariable(SIP_SLICES)->SetInt(2);
    instrument.FindVariable(SIP_END)->SetInt(3001);
    const std::vector<int> legacy = instrument.GetSliceEnds(4096);
    assert(legacy.size() == 2 && legacy[0] == 1500 && legacy[1] == 3000);

    // Move the marker to the final frame, making the second slice one frame.
    std::vector<int> ends;
    ends.push_back(4095);
    ends.push_back(4096);
    const std::vector<int> expected = ends;
    instrument.SwapSliceEnds(ends);
    fixed out[8];
    for (int mode = SILM_ONESHOT; mode <= SILM_LOOP_PINGPONG; ++mode) {
        instrument.FindVariable(SIP_LOOPMODE)->SetInt(mode);
        assert(instrument.Start(0, NOTE_C0 + 1));
        assert(instrument.Render(0, out, 4, 0));
        assert(out[0] * static_cast<long long>(out[1]) < 0);
        assert(mode == SILM_ONESHOT ? out[2] == 0 && out[3] == 0
                                   : out[6] == out[0] && out[7] == out[1]);
        instrument.Stop(0);
    }

    const unsigned short clone = bank.Clone(0);
    assert(clone != NO_MORE_INSTRUMENT);
    assert(static_cast<SampleInstrument *>(bank.GetInstrument(clone))
               ->GetSliceEnds(4096) == expected);
    PersistencyDocument doc("");
    doc.version_ = 160;
    doc.InsertEndChild(TiXmlElement("INSTRUMENTBANK"));
    TiXmlElement *node = doc.FirstChildElement("INSTRUMENTBANK");
    bank.SaveContent(node);
    InstrumentBank restored;
    restored.RestoreContent(node);
    assert(static_cast<SampleInstrument *>(restored.GetInstrument(0))
               ->GetSliceEnds(4096) == expected);
    puts("PLOF, RTRG, slice playback and persistence passed (synthetic audio)");
}
