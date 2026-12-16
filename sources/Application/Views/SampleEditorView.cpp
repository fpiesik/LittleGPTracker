#include "SampleEditorView.h"
#include "Application/AppWindow.h"
#include "Application/Controllers/Shortcuts.h"
#include "Application/Instruments/SampleInstrument.h"
#include "Application/Instruments/SamplePool.h"
#include "Application/Mixer/MixerService.h"
#include "Application/Player/SyncMaster.h"
#include "ModalDialogs/MessageBox.h"
#include "Services/Audio/Audio.h"
#include "UIFramework/BasicDatas/FontConfig.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <new>
#include <utility>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#undef MessageBox
#endif

// TinyXML's legacy stdio aliases must not intercept native WAV file I/O.
#undef FILE
#undef fopen
#undef fclose

static const char *const operations[] = {"Crop",      "Delete",  "Duplicate",
                                         "Normalize", "Silence", "Reverse",
                                         "Invert",    "Fade In", "Fade Out"};
static const int operationCount = sizeof(operations) / sizeof(operations[0]);

// Beat positions use three hexadecimal fractional digits (1/4096 beat).
static long long beatUnits(int frame, int rate, int bpm) {
    return static_cast<long long>(frame * (double(bpm) * 4096 / (60.0 * rate)) +
                                  0.5);
}

static int wholeBeatDigits(long long units) {
    int digits = 4;
    for (long long whole = units / 4096; whole >= 0x10000; whole /= 16)
        ++digits;
    return digits;
}

static long long roundHexDigit(long long value, int digit) {
    const long long step = 1LL << (4 * digit);
    return (value + step / 2) / step * step;
}

SampleEditorView::SampleEditorView(GUIWindow &window, ViewData *data)
    : View(window, data), previewFirst_(0), previewLast_(0),
      previewProgress_(-1) {}

SampleInstrument &SampleEditorView::instrument() {
    return static_cast<SampleInstrument &>(
        *viewData_->project_->GetInstrumentBank()->GetInstrument(
            viewData_->currentInstrument_));
}

void SampleEditorView::OnFocus() {
    waveform_.clear();
    waveformFrom_ = waveformTo_ = -1;
    sliceEnds_.clear();
    undoSliceEnds_.clear();
    sliceCount_ = 1;
    marker_ = FULL_SAMPLE;
    markerDigit_ = 0;
    loopDigit_ = 0;
    beatDigit_ = 3; // Start on whole beats.
    displayedBpm_ = 0;
    action_ =
        SampleEditorAction(Config::GetInstance()->GetValue("SHORT_PRESS_MS"));
    first_ = last_ = row_ = digit_ = operation_ = nameCursor_ = 0;
    undoAvailable_ = undoAudio_ = dirty_ = false;
    zoom_ = ZOOM_FULL;
    status_.clear();

    sampleIndex_ = instrument().GetSampleIndex();
    SoundSource *source =
        sampleIndex_ < 0 ? 0
                         : SamplePool::GetInstance()->GetSource(sampleIndex_);
    original_ = instrument().GetFileName();
    name_ = original_.substr(0, original_.find_last_of('.')).substr(0, 11) +
            "_edit";
    name_.resize(16, ' ');
    // SoundFonts are deliberately excluded: overwrite must target a WAV file.
    if (!source || source->IsMulti() ||
        (original_.find(".wav") == std::string::npos &&
         original_.find(".WAV") == std::string::npos)) {
        status_ = "Select a WAV sample first";
        return;
    }
    int channels = source->GetChannelCount(-1);
    int rate = source->GetSampleRate(-1);
    int frames = source->GetSize(-1);
    if (frames <= 0 || rate <= 0 || (channels != 1 && channels != 2) ||
        !source->GetSampleBuffer(-1)) {
        status_ = "Unsupported or empty sample";
        return;
    }
    buffer_.channels = channels;
    buffer_.rate = rate;
    try {
        std::vector<int> ends = instrument().GetSliceEnds(frames);
        short *pcm = static_cast<short *>(source->GetSampleBuffer(-1));
        buffer_.pcm.assign(pcm, pcm + size_t(frames) * buffer_.channels);
        sliceEnds_.swap(ends);
        sliceCount_ = std::max(1, int(sliceEnds_.size()));
        last_ = frames;
    } catch (const std::bad_alloc &) {
        status_ = "Not enough memory";
    }
}

SampleEditorView::~SampleEditorView() {
    if (!previewPath_.empty())
        stopPreview();
}

void SampleEditorView::text(int x, int y, const char *s, bool selected) {
    GUITextProperties p;
    p.invert_ = selected;
    SetColor(selected ? CD_CURSOR : CD_NORMAL);
    DrawString(x, y, s, p);
}

void SampleEditorView::drawDigit(int x, int y, char value) {
    GUITextProperties props;
    props.invert_ = true;
    props.extendBackgroundTop1_ = true;
    SetColor(CD_NORMAL);
    const char digit[] = {value, 0};
    DrawString(x, y, digit, props);
}

int SampleEditorView::selectedFrame() {
    int frame = first_;
    if (row_ == SAMPLE_END || row_ == BEAT_END)
        frame = last_;
    else if (row_ == LOOP_START || row_ == LOOP_END)
        frame = instrument()
                    .FindVariable(row_ == LOOP_START ? SIP_LOOPSTART : SIP_END)
                    ->GetInt();
    else if ((row_ == SELECT_MARKER || row_ == MOVE_MARKER) && marker_ > 0)
        frame = sliceEnds_[marker_ - 1];
    return std::max(0, std::min(buffer_.GetSize(-1), frame));
}

void SampleEditorView::drawLoopMarker(int x, int y, char label, bool selected) {
    AppWindow &window = static_cast<AppWindow &>(w_);
    if (!window.SupportsPixelRects()) {
        const char value[] = {label, 0};
        text(x, y, value, selected);
        return;
    }
    const int charWidth = AppWindow::GetCharWidth();
    const int charHeight = AppWindow::GetCharHeight();
    const int width = std::max(1, charWidth * 3 / 4);
    const int height = std::max(1, charHeight * 3 / 4);
    // Reduce the active font, retaining thin strokes and leaving space below.
    for (int row = 0; row < height; ++row)
        for (int column = 0; column < width; ++column) {
            bool ink = false;
            for (int sy = row * 8 / height; sy < (row + 1) * 8 / height; ++sy)
                for (int sx = column * 8 / width; sx < (column + 1) * 8 / width;
                     ++sx)
                    ink = ink || !font[sy * FONT_WIDTH + label * 8 + sx];
            if (ink) {
                const int px = x * charWidth + column;
                const int py = y * charHeight + row;
                window.AddPixelRect(GUIRect(px, py, px + 1, py + 1),
                                    selected ? CD_HILITE2 : CD_NORMAL);
            }
        }
}

void SampleEditorView::drawField(Field field, int x, int y, const char *label) {
    fieldPositions_[field] = GUIPoint(x, y);
    text(x, y, label, row_ == field);
}

void SampleEditorView::moveVertical(int direction) {
    const GUIPoint current = fieldPositions_[row_];
    std::pair<int, int> nearest(AppWindow::SCREEN_ROWS, 0);
    int next = row_;
    for (int field = 0; field < FIELD_COUNT; ++field) {
        if (field == MOVE_MARKER && marker_ <= 0)
            continue;
        const GUIPoint &position = fieldPositions_[field];
        int rows = direction * (position._y - current._y);
        if (rows == 0)
            continue;
        if (rows < 0)
            rows += AppWindow::SCREEN_ROWS;
        // Keep the column on adjacent rows; start at the left after a gap.
        const std::pair<int, int> distance(
            rows, rows == 1 ? std::abs(int(position._x - current._x))
                            : int(position._x));
        if (distance < nearest) {
            nearest = distance;
            next = field;
        }
    }
    row_ = next;
}

static int waveformRow(int sample, int height) {
    return static_cast<long long>(32767 - sample) * (height - 1) / 65535;
}

void SampleEditorView::DrawView() {
    Clear();
    AppWindow &window = static_cast<AppWindow &>(w_);
    const GUIRect screen = window.GetRect();
    const int charWidth = AppWindow::GetCharWidth();
    const int charHeight = AppWindow::GetCharHeight();
    const bool largeText = UsesLargeText();
    const int columns = std::min(screen.Width() / charWidth,
                                 largeText ? int(largeTextColumns_)
                                           : int(AppWindow::SCREEN_COLUMNS));
    const int rows =
        std::min(screen.Height() / charHeight,
                 largeText ? int(largeTextRows_) : int(AppWindow::SCREEN_ROWS));
    const GUIPoint title = GetTitlePosition();
    const int waveformY = title._y + 3;
    const int controlsY = rows - 11;
    const int size = buffer_.GetSize(-1);
    displayedBpm_ = std::max(1, viewData_->project_->GetTempo());
    char tempoLabel[16];
    const int tempoWidth = sprintf(tempoLabel, "@%d", displayedBpm_);
    const int wholeDigits =
        wholeBeatDigits(beatUnits(size, buffer_.rate, displayedBpm_));
    const int valueWidth = wholeDigits + 4;
    const int inlineStartX = 9;
    const int inlineEndX = inlineStartX + 8 + valueWidth;
    const int tempoX = columns - tempoWidth;
    const bool wide = tempoX > inlineEndX + 4 + valueWidth;
    const int samplesY = controlsY - (wide ? 1 : 3);
    const int waveformRows = samplesY - waveformY - 1;
    text(title._x, title._y, dirty_ ? "SAMPLE EDIT *" : "SAMPLE EDIT");
    const char *zoomLabel[] = {"Zoom: Full", "Zoom: Selection", "Zoom: 1:1"};
    text(columns - strlen(zoomLabel[zoom_]), title._y, zoomLabel[zoom_]);

    const bool pixels = window.SupportsPixelRects();
    const int canvasWidth = pixels ? columns * charWidth : columns;
    int from = zoom_ == ZOOM_SELECTION ? first_ : 0;
    int to = zoom_ == ZOOM_SELECTION ? last_ : size;
    int width = canvasWidth;
    const int selected = selectedFrame();
    if (zoom_ == ZOOM_FRAME) {
        from = selected;
        width = std::min(size - from, canvasWidth);
        to = from + width;
    }
    int filenameColumns = columns;
    if (size) {
        int frame = selected;
        // End boundaries are exclusive; show the final frame at the sample end.
        frame = std::max(0, std::min(size - 1, frame));
        const size_t offset = size_t(frame) * buffer_.channels;
        const unsigned int left =
            static_cast<unsigned short>(buffer_.pcm[offset]);
        char value[16];
        if (buffer_.channels == 2) {
            const unsigned int right =
                static_cast<unsigned short>(buffer_.pcm[offset + 1]);
            sprintf(value, "L %04X R %04X", left, right);
        } else {
            sprintf(value, "PCM %04X", left);
        }
        const int valueX = columns - int(strlen(value));
        text(valueX, title._y + 1, value);
        filenameColumns = valueX - 1;
    }
    text(0, title._y + 1, original_.substr(0, filenameColumns).c_str());

    const int height = pixels ? waveformRows * charHeight : waveformRows;
    if (size && height > 0 && canvasWidth > 0) {
        const int zero = waveformRow(0, height);
        if (pixels) {
            const int y = waveformY * charHeight + zero;
            window.AddPixelRect(GUIRect(0, y, canvasWidth, y + 1), CD_BORDER);
        } else {
            text(0, waveformY + zero, std::string(columns, '-').c_str());
        }
    }
    const bool interpolateSelection =
        zoom_ == ZOOM_SELECTION && to > from && to - from <= width;
    const bool updateWaveform = static_cast<int>(waveform_.size()) != width ||
                                waveformFrom_ != from || waveformTo_ != to;
    if (updateWaveform && size && height > 0) {
        waveform_.resize(width);
        waveformFrom_ = from;
        waveformTo_ = to;
        // Scan each bin once per waveform change to preserve narrow transients.
        for (int x = 0; x < width; ++x) {
            int a = from + static_cast<long long>(to - from) * x / width;
            int b = from + static_cast<long long>(to - from) * (x + 1) / width;
            b = std::min(to, std::max(a + 1, b));
            WaveformColumn &column = waveform_[x];
            column.low = 32767;
            column.high = -32768;
            if (interpolateSelection) {
                // Spread the visible frames across the canvas and connect
                // them linearly, including selections smaller than its width.
                const int denominator = std::max(1, width - 1);
                const long long position =
                    static_cast<long long>(to - from - 1) * x;
                const int frame = from + int(position / denominator);
                const int next = std::min(frame + 1, to - 1);
                const int fraction = int(position % denominator);
                for (int c = 0; c < buffer_.channels; ++c) {
                    const int value =
                        buffer_.pcm[size_t(frame) * buffer_.channels + c];
                    const int following =
                        buffer_.pcm[size_t(next) * buffer_.channels + c];
                    const int interpolated =
                        value + static_cast<long long>(following - value) *
                                    fraction / denominator;
                    column.low = std::min(column.low, interpolated);
                    column.high = std::max(column.high, interpolated);
                }
                continue;
            }
            for (int f = a; f < b; ++f)
                for (int c = 0; c < buffer_.channels; ++c) {
                    int v = buffer_.pcm[size_t(f) * buffer_.channels + c];
                    column.low = std::min(column.low, v);
                    column.high = std::max(column.high, v);
                }
        }
    }
    for (int x = 0; size && height > 0 && x < width; ++x) {
        const int a = from + static_cast<long long>(to - from) * x / width;
        const int b =
            from + static_cast<long long>(to - from) * (x + 1) / width;
        const bool selected = a < last_ && std::max(a + 1, b) > first_;
        ColorDefinition color = selected ? CD_HILITE2 : CD_HILITE1;
        WaveformColumn column = waveform_[x];
        if (zoom_ == ZOOM_FRAME || zoom_ == ZOOM_SELECTION) {
            // Adjacent columns meet at the same interpolated value.
            const WaveformColumn &before = waveform_[std::max(0, x - 1)];
            const WaveformColumn &after = waveform_[std::min(width - 1, x + 1)];
            column.low = std::min(
                column.low, (column.low + std::min(before.low, after.low)) / 2);
            column.high =
                std::max(column.high,
                         (column.high + std::max(before.high, after.high)) / 2);
        }
        const int top = waveformRow(column.high, height);
        const int bottom = waveformRow(column.low, height);
        if (pixels) {
            int py = waveformY * charHeight;
            window.AddPixelRect(GUIRect(x, py + top, x + 1, py + bottom + 1),
                                color);
        } else {
            SetColor(color);
            GUITextProperties p;
            p.invert_ = true;
            for (int y = top; y <= bottom; ++y)
                DrawString(x, waveformY + y, " ", p);
        }
    }
    for (int i = 0;
         i + 1 < int(sliceEnds_.size()) && to > from && height > 0 && width > 0;
         ++i) {
        const int frame = sliceEnds_[i];
        if (frame < from || frame > to || (zoom_ == ZOOM_FRAME && frame == to))
            continue;
        const int x =
            std::min(width - 1, int(static_cast<long long>(frame - from) *
                                    width / (to - from)));
        const bool selected = marker_ == i + 1;
        const ColorDefinition color = selected ? CD_HILITE2 : CD_NORMAL;
        if (pixels) {
            const int y = waveformY * charHeight;
            window.AddPixelRect(GUIRect(x, y, x + 1, y + height), color);
            window.AddPixelRect(GUIRect(std::max(0, x - 2),
                                        y - (selected ? 6 : 3),
                                        std::min(width, x + 3), y),
                                color);
        } else {
            SetColor(color);
            GUITextProperties props;
            props.invert_ = selected;
            DrawString(x, waveformY - 1, "v", props);
            props.invert_ = false;
            for (int y = 0; y < height; ++y)
                DrawString(x, waveformY + y, "|", props);
        }
    }
    // Loop labels occupy the spare row directly below the waveform.
    int loopMarkerX[2] = {-1, -1};
    for (int boundary = 0; boundary < 2 && size && to >= from && height > 0;
         ++boundary) {
        const int frame = instrument()
                              .FindVariable(boundary ? SIP_END : SIP_LOOPSTART)
                              ->GetInt();
        if (frame < from || frame > to ||
            (zoom_ == ZOOM_FRAME && to > from && frame == to))
            continue;
        loopMarkerX[boundary] =
            std::min(columns - 1, int(static_cast<long long>(frame - from) *
                                      width / std::max(1, to - from)) /
                                      (pixels ? charWidth : 1));
    }
    if (loopMarkerX[0] >= 0 && loopMarkerX[0] == loopMarkerX[1] &&
        columns > 1) {
        // Keep both labels readable when they share a character column.
        if (loopMarkerX[1] == columns - 1)
            --loopMarkerX[0];
        else
            ++loopMarkerX[1];
    }
    for (int boundary = 0; boundary < 2; ++boundary)
        if (loopMarkerX[boundary] >= 0)
            drawLoopMarker(loopMarkerX[boundary], waveformY + waveformRows,
                           boundary ? 'E' : 'S',
                           row_ == (boundary ? LOOP_END : LOOP_START));
    const double previewFrame =
        previewFirst_ + (previewLast_ - previewFirst_) * previewProgress_;
    if (previewProgress_ >= 0 && to > from && height > 0 && width > 0 &&
        previewFrame >= from && previewFrame <= to &&
        (zoom_ != ZOOM_FRAME || previewFrame < to)) {
        const int x = std::min(
            width - 1, int((previewFrame - from) * width / (to - from)));
        if (pixels) {
            const int y = waveformY * charHeight;
            window.AddPixelRect(GUIRect(x, y, x + 1, y + height), CD_PLAY);
        } else {
            SetColor(CD_PLAY);
            GUITextProperties props;
            for (int y = 0; y < height; ++y)
                DrawString(x, waveformY + y, "|", props);
        }
    }
    char line[64];
    beatDigit_ = std::min(beatDigit_, wholeDigits + 2);
    const int startX = wide ? inlineStartX : 0;
    const int endX = wide ? inlineEndX : columns / 2;
    for (int mode = 0; mode < 2; ++mode) {
        const int labelY = samplesY + mode * (wide ? 1 : 2);
        const int y = labelY + (wide ? 0 : 1);
        text(0, labelY, mode ? "Sel Beat" : "Sel Samp");
        if (mode)
            drawField(TEMPO, tempoX, labelY, tempoLabel);
        for (int boundary = 0; boundary < 2; ++boundary) {
            const int frame = boundary ? last_ : first_;
            const int x = boundary ? endX : startX;
            const char *label = boundary ? "End" : "Start";
            const Field field = static_cast<Field>(mode * 2 + boundary);
            if (mode) {
                const unsigned long long beat =
                    beatUnits(frame, buffer_.rate, displayedBpm_);
                sprintf(line, "%s %0*llX.%03llX", label, wholeDigits,
                        beat / 4096, beat % 4096);
            } else {
                sprintf(line, "%s %08X", label, frame);
            }
            drawField(field, x, y, line);
            if (row_ == field) {
                int offset = int(strlen(label)) + 8 - digit_;
                if (mode)
                    offset = int(strlen(label)) + valueWidth - beatDigit_ -
                             (beatDigit_ >= 3 ? 1 : 0);
                drawDigit(x + offset, y, line[offset]);
            }
        }
    }
    const int loopY = controlsY + 2;
    for (int boundary = 0; boundary < 2; ++boundary) {
        const int x = boundary ? 20 : 0;
        sprintf(line, "%s %08X", boundary ? "End" : "Loop Start",
                instrument()
                    .FindVariable(boundary ? SIP_END : SIP_LOOPSTART)
                    ->GetInt());
        const Field field = boundary ? LOOP_END : LOOP_START;
        drawField(field, x, loopY, line);
        if (row_ == field) {
            const int offset = int(strlen(line)) - 1 - loopDigit_;
            drawDigit(x + offset, loopY, line[offset]);
        }
    }
    sprintf(line, "Loop Mode %s",
            instrument().FindVariable(SIP_LOOPMODE)->GetString());
    drawField(LOOP_MODE, 0, loopY + 1, line);
    const int sliceY = controlsY + 5;
    if (marker_ == MANUAL_RANGE)
        strcpy(line, "Mark MAN");
    else if (marker_ == FULL_SAMPLE)
        strcpy(line, "Mark ---");
    else
        sprintf(line, "Mark %02X", marker_);
    drawField(SELECT_MARKER, 0, sliceY, line);
    text(9, sliceY, "Pos");
    if (marker_ > 0) {
        sprintf(line, "%08X", sliceEnds_[marker_ - 1]);
        text(13, sliceY, line);
        fieldPositions_[MOVE_MARKER] = GUIPoint(13, sliceY);
        if (row_ == MOVE_MARKER) {
            const int offset = 7 - markerDigit_;
            drawDigit(13 + offset, sliceY, line[offset]);
        }
    } else
        text(13, sliceY, "--------");
    sprintf(line, "%02X", sliceCount_);
    text(22, sliceY, "Slice to:");
    drawField(SLICE_TO, 32, sliceY, line);
    text(0, controlsY + 6, "Process");
    drawField(PROCESS, 10, controlsY + 6, operations[operation_]);
    drawField(UNDO, std::min(26, columns - 7), controlsY + 6,
              undoAvailable_ ? "Undo" : "Undo --");
    text(0, rows - 2, "Name");
    drawField(NAME, 10, rows - 2, name_.c_str());
    if (row_ == NAME)
        drawDigit(10 + nameCursor_, rows - 2, name_[nameCursor_]);
    drawField(SAVE_AS, 0, rows - 1, "Save As");
    drawField(OVERWRITE, 12, rows - 1, "Overwrite");
    drawField(EXIT, std::min(27, columns - 4), rows - 1, "Exit");
    text(0, rows - 3, status_.substr(0, columns).c_str());
}

void SampleEditorView::AnimationUpdate() {
    if (displayedBpm_ != std::max(1, viewData_->project_->GetTempo())) {
        isDirty_ = true;
        Redraw();
    }
    if (previewProgress_ < 0)
        return;
    const double progress = Player::GetInstance()->GetStreamingProgress();
    if (progress == previewProgress_)
        return;
    if (progress < 0)
        stopPreview();
    else
        previewProgress_ = progress;
    isDirty_ = true;
    Redraw();
}

void SampleEditorView::stopPreview() {
    MixerService *mixer = MixerService::GetInstance();
    mixer->Lock();
    Player::GetInstance()->StopStreaming();
    mixer->Unlock();
    if (previewProgress_ >= 0)
        status_.clear();
    previewProgress_ = -1;
    if (!previewPath_.empty()) {
        std::remove(previewPath_.c_str());
        previewPath_.clear();
    }
}

void SampleEditorView::preview() {
    Player *player = Player::GetInstance();
    if (previewProgress_ >= 0) {
        const bool playing = player->GetStreamingProgress() >= 0;
        stopPreview();
        if (playing)
            return;
    }
    // Keep each preview in its own temporary file.
    static unsigned int serial = 0;
    do {
        char leaf[64];
        sprintf(leaf, "samples:.editor-preview-%u.tmp", ++serial);
        previewPath_ = Path(leaf).GetPath();
    } while (Path(previewPath_).Exists());
    // Keep the whole selection available so live loop edits can extend it.
    previewFirst_ = first_;
    previewLast_ = last_;
    AudioFileStreamLoop loop;
    if (!previewLoop(loop)) {
        const std::string error = status_;
        stopPreview();
        status_ = error;
        return;
    }
    FILE *file = fopen(previewPath_.c_str(), "wb");
    bool ok = buffer_.Write(file, previewFirst_, previewLast_,
                            Audio::GetInstance()->GetSampleRate());
    if (file && fclose(file))
        ok = false;
    if (!ok) {
        stopPreview();
        status_ = "Could not create preview";
        return;
    }
    MixerService *mixer = MixerService::GetInstance();
    const Path path(previewPath_);
    mixer->Lock();
    player->StartStreaming(path, loop);
    mixer->Unlock();
    previewProgress_ = 0;
    status_ = "Playing selection";
}

bool SampleEditorView::previewLoop(AudioFileStreamLoop &loop) {
    const int mode = instrument().FindVariable(SIP_LOOPMODE)->GetInt();
    const int loopStart = std::max(
        0, std::min(buffer_.GetSize(-1),
                    instrument().FindVariable(SIP_LOOPSTART)->GetInt()));
    const int loopEnd =
        std::max(0, std::min(buffer_.GetSize(-1),
                             instrument().FindVariable(SIP_END)->GetInt()));
    const int lower = std::min(loopStart, loopEnd);
    const int upper = std::max(loopStart, loopEnd);
    const int end =
        std::min(previewLast_, mode == SILM_ONESHOT ? loopEnd : upper);
    const int rate = Audio::GetInstance()->GetSampleRate();
    if (rate <= 0) {
        status_ = "Audio output unavailable";
        return false;
    }
    const int from =
        mode == SILM_ONESHOT ? previewFirst_ : std::max(previewFirst_, lower);
    if (end <= from) {
        status_ = "Loop outside selection";
        return false;
    }
    loop.end = std::ceil(double(end - previewFirst_) * rate / buffer_.rate);
    if (mode != SILM_ONESHOT) {
        // Match Write's rounded-up frame count at the output sample rate.
        loop.start =
            std::ceil(double(from - previewFirst_) * rate / buffer_.rate);
        loop.start = std::min(loop.start, loop.end - 1);
        loop.enabled = true;
        loop.pingPong = mode == SILM_LOOP_PINGPONG;
        if (mode == SILM_OSC) {
            loop.speed = 261.6255653006 * (loop.end - loop.start) / rate;
            loop.position = loop.start;
        } else if (mode == SILM_LOOPSYNC) {
            loop.speed =
                (loop.end - loop.start) /
                (SyncMaster::GetInstance()->GetTickSampleCount() * 6 * 16);
            loop.position = loop.start;
        }
        if (loopStart > loopEnd) {
            loop.speed = -loop.speed;
            loop.position = loop.end - 1;
        }
    }
    return true;
}

void SampleEditorView::updatePreviewLoop() {
    if (previewProgress_ < 0)
        return;
    AudioFileStreamLoop loop;
    // Keep playing the previous range while the edited range is empty.
    if (!previewLoop(loop))
        return;
    MixerService *mixer = MixerService::GetInstance();
    mixer->Lock();
    Player::GetInstance()->UpdateStreamingLoop(loop);
    mixer->Unlock();
    status_ = "Playing selection";
}

void SampleEditorView::ConfirmOverwrite(View &v, ModalView &d) {
    SampleEditorView &editor = static_cast<SampleEditorView &>(v);
    if (d.GetReturnCode() == MBL_YES) {
        try {
            editor.save(true);
        } catch (const std::bad_alloc &) {
            editor.status_ = "Not enough memory";
        }
    }
}
void SampleEditorView::ConfirmExit(View &v, ModalView &d) {
    if (d.GetReturnCode() == MBL_YES)
        static_cast<SampleEditorView &>(v).closeEditor();
}

void SampleEditorView::closeEditor() {
    std::vector<short>().swap(buffer_.pcm);
    std::vector<short>().swap(undoBuffer_.pcm);
    ViewType type = VT_INSTRUMENT;
    ViewEvent event(VET_SWITCH_VIEW, &type);
    SetChanged();
    NotifyObservers(&event);
}

void SampleEditorView::saveUndo(bool withAudio) {
    std::vector<int> ends(sliceEnds_);
    undoSliceEnds_.swap(ends);
    undoFirst_ = first_;
    undoLast_ = last_;
    undoMarker_ = marker_;
    undoDirty_ = dirty_;
    undoZoom_ = zoom_;
    undoAudio_ = withAudio;
    undoAvailable_ = true;
    if (!withAudio)
        std::vector<short>().swap(undoBuffer_.pcm);
}

void SampleEditorView::applySliceEnds(std::vector<int> &ends) {
    if (ends == sliceEnds_)
        return;
    // AppWindow holds the mixer lock while dispatching editor input.
    std::vector<int> instrumentEnds;
    if (!dirty_) {
        instrumentEnds = ends;
    }
    saveUndo(false);
    if (!dirty_) {
        instrument().SwapSliceEnds(instrumentEnds);
    }
    sliceEnds_.swap(ends);
    if (marker_ >= 0)
        selectMarker(marker_);
}

void SampleEditorView::selectMarker(int marker) {
    const int markerCount = int(sliceEnds_.size()) - 1;
    marker_ = std::max(int(FULL_SAMPLE), std::min(marker, markerCount));
    const int first = marker_ > 0 ? sliceEnds_[marker_ - 1] : 0;
    const int last = marker_ >= 0 && marker_ < markerCount
                         ? sliceEnds_[marker_]
                         : buffer_.GetSize(-1);
    if (first != first_ || last != last_) {
        stopPreview();
        first_ = first;
        last_ = last;
        if (zoom_ != ZOOM_FULL)
            waveform_.clear();
    }
}

void SampleEditorView::sliceSelection() {
    if (sliceCount_ == 1) {
        status_ = "Selection unchanged";
        return;
    }
    const int length = last_ - first_;
    if (length < sliceCount_) {
        status_ = "No room for more markers";
        return;
    }

    std::vector<int> ends(sliceEnds_);
    if (ends.empty())
        ends.push_back(buffer_.GetSize(-1));
    else
        ends.back() = buffer_.GetSize(-1); // Final entry is the endpoint.
    int firstAdded = -1;
    for (int i = 1; i < sliceCount_; ++i) {
        const int frame =
            first_ + static_cast<long long>(length) * i / sliceCount_;
        std::vector<int>::iterator position =
            std::lower_bound(ends.begin(), ends.end(), frame);
        if (position != ends.end() && *position == frame)
            continue;
        if (ends.size() >= SampleInstrument::MAX_SLICES) {
            status_ = "Slice limit reached";
            return;
        }
        if (firstAdded < 0)
            firstAdded = int(position - ends.begin()) + 1;
        ends.insert(position, frame);
    }
    if (firstAdded < 0) {
        status_ = "Markers already present";
        return;
    }
    applySliceEnds(ends);
    selectMarker(firstAdded);
    status_ = "Markers added";
}

void SampleEditorView::addSliceMarker(int frame) {
    if (frame <= 0 || frame >= buffer_.GetSize(-1)) {
        status_ = "Marker must be inside sample";
        return;
    }
    std::vector<int> ends(sliceEnds_);
    if (ends.empty())
        ends.push_back(buffer_.GetSize(-1));
    std::vector<int>::iterator position =
        std::lower_bound(ends.begin(), ends.end(), frame);
    if (position != ends.end() && *position == frame) {
        status_ = "Marker already present";
        return;
    }
    if (ends.size() >= SampleInstrument::MAX_SLICES) {
        status_ = "Slice limit reached";
        return;
    }
    ends.insert(position, frame);
    applySliceEnds(ends);
    status_ = "Marker added";
}

void SampleEditorView::remapSliceEnds(bool crop) {
    const int length = last_ - first_;
    size_t output = 0;
    for (size_t i = 0; i < sliceEnds_.size(); ++i) {
        const int end = sliceEnds_[i];
        const int offset = std::max(0, std::min(end - first_, length));
        const int shifted = crop ? offset : end - offset;
        if (shifted > (output ? sliceEnds_[output - 1] : 0))
            sliceEnds_[output++] = shifted;
    }
    sliceEnds_.resize(output > 1 ? output : 0);
    sliceCount_ = std::max(1, int(sliceEnds_.size()));
}

void SampleEditorView::save(bool overwrite) {
    stopPreview();
    std::string name = name_;
    name.erase(name.find_last_not_of(' ') + 1);
    if (!overwrite &&
        (name.empty() ||
         name.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrst"
                                "uvwxyz0123456789_- ") != std::string::npos)) {
        status_ = "Use letters, digits, _ or -";
        return;
    }
    name = overwrite ? original_ : name + ".wav";
    Path target(std::string("samples:") + name);
    if (!overwrite && target.Exists()) {
        status_ = "Name exists; choose another name";
        return;
    }
    SamplePool *pool = SamplePool::GetInstance();
    if (!overwrite && pool->GetNameListSize() >= MAX_PIG_SAMPLES) {
        status_ = "Sample pool is full";
        return;
    }
    std::auto_ptr<SampleEditBuffer> saved(new SampleEditBuffer(buffer_));
    std::vector<int> ends(sliceEnds_);
    std::string temporary = target.GetPath() + ".edit-tmp";
    if (Path(temporary).Exists()) {
        status_ = "Temporary file already exists";
        return;
    }
    char *savedName = static_cast<char *>(SYS_MALLOC(name.size() + 1));
    if (!savedName) {
        status_ = "Not enough memory";
        return;
    }
    strcpy(savedName, name.c_str());
    FILE *file = fopen(temporary.c_str(), "wb");
    bool ok = buffer_.Write(file, 0, buffer_.GetSize(-1));
    if (file && fclose(file))
        ok = false;
    if (ok) {
#ifdef _WIN32
        ok = MoveFileExA(temporary.c_str(), target.GetPath().c_str(),
                         overwrite ? MOVEFILE_REPLACE_EXISTING : 0) != 0;
#else
        ok = std::rename(temporary.c_str(), target.GetPath().c_str()) == 0;
#endif
    }
    if (!ok) {
        std::remove(temporary.c_str());
        SAFE_FREE(savedName);
        status_ = "Save failed; original retained";
        return;
    }
    Player::GetInstance()->Stop();
    MixerService *mixer = MixerService::GetInstance();
    mixer->Lock();
    int index = overwrite ? sampleIndex_ : pool->GetNameListSize();
    const bool sameLength =
        overwrite && pool->GetSource(index)->GetSize(-1) == buffer_.GetSize(-1);
    pool->InstallEditedSample(index, savedName, saved.release());
    InstrumentBank *bank = viewData_->project_->GetInstrumentBank();
    for (int i = 0; i < MAX_INSTRUMENT_COUNT; ++i) {
        I_Instrument *base = bank->GetInstrument(i);
        if (base->GetType() != IT_SAMPLE)
            continue;
        SampleInstrument *instrument = static_cast<SampleInstrument *>(base);
        if (i == viewData_->currentInstrument_) {
            instrument->AssignSample(index);
            instrument->SwapSliceEnds(ends);
        } else if (overwrite && instrument->GetSampleIndex() == index)
            instrument->AssignSample(index, sameLength);
    }
    mixer->Unlock();
    sampleIndex_ = index;
    original_ = name;
    dirty_ = false;
    undoAvailable_ = false;
    std::vector<short>().swap(undoBuffer_.pcm);
    status_ = "Saved (16-bit PCM WAV)";
}

void SampleEditorView::clearField() {
    if (row_ <= BEAT_END) {
        const bool end = row_ % 2;
        int &boundary = end ? last_ : first_;
        long long target = roundHexDigit(boundary, digit_);
        if (row_ >= BEAT_START) {
            const int bpm = std::max(1, viewData_->project_->GetTempo());
            target = roundHexDigit(beatUnits(boundary, buffer_.rate, bpm),
                                   beatDigit_);
            target = static_cast<long long>(
                target * (60.0 * buffer_.rate / (4096.0 * bpm)) + 0.5);
        }
        const int frame = std::max<long long>(
            end ? first_ + 1 : 0,
            std::min<long long>(end ? buffer_.GetSize(-1) : last_ - 1, target));
        if (boundary != frame) {
            stopPreview();
            boundary = frame;
            marker_ = MANUAL_RANGE;
            if (zoom_ != ZOOM_FULL)
                waveform_.clear();
        }
    } else if (row_ == TEMPO) {
        Project &project = *viewData_->project_;
        Variable &tempo = *project.FindVariable(VAR_TEMPO);
        tempo.Reset();
        tempo.SetInt(tempo.GetInt());
        SyncMaster::GetInstance()->SetTempo(project.GetTempo());
    } else if (row_ == LOOP_START || row_ == LOOP_END) {
        Variable &value = *instrument().FindVariable(
            row_ == LOOP_START ? SIP_LOOPSTART : SIP_END);
        value.SetInt(std::max(
            0LL,
            std::min<long long>(buffer_.GetSize(-1),
                                roundHexDigit(value.GetInt(), loopDigit_))));
        updatePreviewLoop();
    } else if (row_ == LOOP_MODE) {
        instrument().FindVariable(SIP_LOOPMODE)->SetInt(0);
        updatePreviewLoop();
    } else if (row_ == MOVE_MARKER && marker_ > 0) {
        const int index = marker_ - 1;
        const int lower = index ? sliceEnds_[index - 1] + 1 : 1;
        const int upper = sliceEnds_[index + 1] - 1;
        const int frame = std::max<long long>(
            lower, std::min<long long>(
                       upper, roundHexDigit(sliceEnds_[index], markerDigit_)));
        if (frame != sliceEnds_[index]) {
            std::vector<int> ends(sliceEnds_);
            ends[index] = frame;
            applySliceEnds(ends);
        }
    } else if (row_ == SLICE_TO) {
        std::vector<int> ends;
        applySliceEnds(ends);
        sliceCount_ = 1;
        selectMarker(FULL_SAMPLE);
    } else if (row_ == SELECT_MARKER && marker_ > 0) {
        const int marker = marker_;
        std::vector<int> ends(sliceEnds_);
        ends.erase(ends.begin() + marker - 1);
        if (ends.size() == 1)
            ends.clear();
        applySliceEnds(ends);
        sliceCount_ = std::max(1, int(sliceEnds_.size()));
        if (marker_ <= 0)
            row_ = SELECT_MARKER;
    } else if (row_ == PROCESS) {
        operation_ = 0;
    } else if (row_ == NAME) {
        name_.assign(16, ' ');
        nameCursor_ = 0;
    }
}

bool SampleEditorView::AllowsGesture(Shortcuts::Action action) {
    if (action == Shortcuts::EditorAddSlice)
        return row_ <= BEAT_END;
    if (action == Shortcuts::EditorSetLoopBoundary)
        return row_ == LOOP_START || row_ == LOOP_END;
    if (action == Shortcuts::EditorTap)
        return row_ >= SLICE_TO;
    return true;
}

void SampleEditorView::ProcessButtonMask(unsigned short mask, bool pressed) {
    const Shortcuts &keys = Shortcuts::Get();
    const bool up = keys.Matches(Shortcuts::EditorEditUp, mask, pressed);
    const bool down = keys.Matches(Shortcuts::EditorEditDown, mask, pressed);
    const bool left = keys.Matches(Shortcuts::EditorEditLeft, mask, pressed);
    const bool right = keys.Matches(Shortcuts::EditorEditRight, mask, pressed);
    const bool editing = up || down || left || right;
    const bool clear = keys.Matches(Shortcuts::EditorClear, mask, pressed);
    const bool back = keys.Matches(Shortcuts::EditorBack, mask, pressed);
    const bool listen = keys.Matches(Shortcuts::EditorPreview, mask, pressed);
    const bool playSong =
        keys.Matches(Shortcuts::EditorPlaySong, mask, pressed);
    const bool zoom = keys.Matches(Shortcuts::EditorZoom, mask, pressed);
    bool click = keys.Matches(Shortcuts::EditorTap, mask, pressed);
    bool applyBoundary =
        row_ <= BEAT_END
            ? keys.Matches(Shortcuts::EditorAddSlice, mask, pressed)
            : (row_ == LOOP_START || row_ == LOOP_END) &&
                  keys.Matches(Shortcuts::EditorSetLoopBoundary, mask, pressed);
    if (!keys.IsBound(Shortcuts::EditorAddSlice)) {
        // Old files arm a click on press and wait for the final chord release.
        const bool tapHeld = keys.Matches(Shortcuts::EditorTap, mask, true);
        const bool onlyTapKeys =
            !keys.RemainingButtons(Shortcuts::EditorTap, mask);
        const bool other =
            editing || clear || back || listen || playSong || zoom;
        const uint32_t now = SDL_GetTicks();
        click = action_.UpdateChord(tapHeld, onlyTapKeys, mask, pressed, other,
                                    now);
        applyBoundary = action_.DoubleTap(
            click, onlyTapKeys && !other,
            row_ <= BEAT_END || row_ == LOOP_START || row_ == LOOP_END ? row_
                                                                       : -1,
            now);
    }
    if (!pressed && !click)
        return;
    isDirty_ = true;
    try {
        if (back || (click && row_ == EXIT)) {
            stopPreview();
            if (dirty_)
                DoModal(new MessageBox(*this, "Discard unsaved edits?",
                                       MBBF_YES | MBBF_NO),
                        ConfirmExit);
            else
                closeEditor();
            return;
        }
        if (playSong) {
            Player::GetInstance()->OnStartButton(PM_SONG, viewData_->songX_,
                                                 true, viewData_->chainRow_);
            return;
        }
        if (buffer_.pcm.empty())
            return;
        if (clear) {
            clearField();
            return;
        }
        if (listen) {
            preview();
            return;
        }
        if (zoom) {
            zoom_ = zoom_ == ZOOM_FULL        ? ZOOM_SELECTION
                    : zoom_ == ZOOM_SELECTION ? ZOOM_FRAME
                                              : ZOOM_FULL;
            waveform_.clear();
            return;
        }
        if (editing || applyBoundary || click) {
            int direction = up ? 1 : down ? -1 : 0;
            if (row_ <= BEAT_END) {
                if (applyBoundary)
                    addSliceMarker(row_ % 2 ? last_ : first_);
                const bool musical = row_ >= BEAT_START;
                const bool end = row_ % 2;
                int &digit = musical ? beatDigit_ : digit_;
                const int bpm = std::max(1, viewData_->project_->GetTempo());
                if (left) {
                    const int limit =
                        musical ? wholeBeatDigits(beatUnits(
                                      buffer_.GetSize(-1), buffer_.rate, bpm)) +
                                      2
                                : 7;
                    digit = std::min(limit, digit + 1);
                }
                if (right)
                    digit = std::max(0, digit - 1);
                if (direction) {
                    stopPreview();
                    const int frame = end ? last_ : first_;
                    long long value = frame + direction * (1LL << (4 * digit_));
                    if (musical) {
                        const long long step = 1LL << (4 * beatDigit_);
                        const long long target =
                            std::max(0LL, beatUnits(frame, buffer_.rate, bpm) +
                                              direction * step);
                        value = static_cast<long long>(
                            target * (60.0 * buffer_.rate / (4096.0 * bpm)) +
                            0.5);
                        // A beat fraction can be shorter than one source frame.
                        if (value == frame)
                            value += direction;
                    }
                    int minimum = end ? first_ + 1 : 0;
                    int maximum = end ? buffer_.GetSize(-1) : last_ - 1;
                    int &boundary = end ? last_ : first_;
                    const int framePosition = std::max(
                        static_cast<long long>(minimum),
                        std::min(static_cast<long long>(maximum), value));
                    if (boundary != framePosition) {
                        boundary = framePosition;
                        marker_ = MANUAL_RANGE;
                    }
                    if (zoom_ != ZOOM_FULL)
                        waveform_.clear();
                }
            } else if (row_ == LOOP_START || row_ == LOOP_END) {
                loopDigit_ =
                    std::max(0, std::min(7, loopDigit_ + left - right));
                if (applyBoundary || direction) {
                    Variable &value = *instrument().FindVariable(
                        row_ == LOOP_START ? SIP_LOOPSTART : SIP_END);
                    const long long target =
                        applyBoundary
                            ? (row_ == LOOP_START ? first_ : last_)
                            : value.GetInt() +
                                  direction * (1LL << (4 * loopDigit_));
                    value.SetInt(std::max(
                        0LL, std::min<long long>(buffer_.GetSize(-1), target)));
                    updatePreviewLoop();
                }
            } else if (row_ == LOOP_MODE && editing) {
                Variable &value = *instrument().FindVariable(SIP_LOOPMODE);
                value.SetInt(std::max(
                    0, std::min(int(SILM_LAST) - 1,
                                value.GetInt() + direction + right - left)));
                updatePreviewLoop();
            } else if (row_ == TEMPO && editing) {
                Project &project = *viewData_->project_;
                Variable &tempo = *project.FindVariable(VAR_TEMPO);
                const long long value = static_cast<long long>(tempo.GetInt()) +
                                        10 * direction + right - left;
                tempo.SetInt(std::max<long long>(
                    Project::MIN_EDIT_TEMPO,
                    std::min<long long>(Project::MAX_EDIT_TEMPO, value)));
                SyncMaster::GetInstance()->SetTempo(project.GetTempo());
            } else if (row_ == SLICE_TO) {
                const int limit =
                    std::max(1, std::min(int(SampleInstrument::MAX_SLICES),
                                         last_ - first_));
                sliceCount_ =
                    std::max(1, std::min(limit, sliceCount_ + 16 * direction +
                                                    right - left));
                if (click)
                    sliceSelection();
            } else if (row_ == SELECT_MARKER) {
                const int step = direction ? 4 * direction : right - left;
                if (step)
                    selectMarker(std::max(int(FULL_SAMPLE), marker_) + step);
            } else if (row_ == MOVE_MARKER && marker_ > 0) {
                markerDigit_ =
                    std::max(0, std::min(7, markerDigit_ + left - right));
                if (direction) {
                    const int index = marker_ - 1;
                    const int lower = index ? sliceEnds_[index - 1] + 1 : 1;
                    const int upper = sliceEnds_[index + 1] - 1;
                    const long long target =
                        sliceEnds_[index] +
                        direction * (1LL << (4 * markerDigit_));
                    const int frame = std::max<long long>(
                        lower, std::min<long long>(upper, target));
                    if (frame != sliceEnds_[index]) {
                        std::vector<int> ends(sliceEnds_);
                        ends[index] = frame;
                        applySliceEnds(ends);
                    }
                }
            } else if (row_ == PROCESS) {
                if (left || right)
                    operation_ = (operation_ + operationCount + right - left) %
                                 operationCount;
                if (click) {
                    stopPreview();
                    const SampleEditBuffer::Operation operation =
                        static_cast<SampleEditBuffer::Operation>(operation_);
                    SampleEditBuffer edited(buffer_);
                    if (edited.Process(operation, first_, last_)) {
                        saveUndo(true);
                        undoBuffer_.channels = buffer_.channels;
                        undoBuffer_.rate = buffer_.rate;
                        undoBuffer_.pcm.swap(buffer_.pcm);
                        buffer_.pcm.swap(edited.pcm);
                        waveform_.clear();
                        dirty_ = true;
                        if (operation == SampleEditBuffer::CROP ||
                            operation == SampleEditBuffer::DELETE) {
                            remapSliceEnds(operation == SampleEditBuffer::CROP);
                            selectMarker(FULL_SAMPLE);
                        } else if (operation == SampleEditBuffer::DUPLICATE) {
                            const int length = last_ - first_;
                            for (size_t i = 0; i < sliceEnds_.size(); ++i)
                                if (sliceEnds_[i] >= last_)
                                    sliceEnds_[i] += length;
                            marker_ = MANUAL_RANGE;
                        }
                        status_ = "Selection processed";
                    } else
                        status_ = operation == SampleEditBuffer::DELETE
                                      ? "Cannot delete the entire sample"
                                      : "Sample too long to duplicate";
                }
            } else if (row_ == UNDO && click) {
                if (undoAvailable_) {
                    std::vector<int> instrumentEnds;
                    if (!undoDirty_)
                        instrumentEnds = undoSliceEnds_;
                    stopPreview();
                    if (undoAudio_)
                        buffer_.pcm.swap(undoBuffer_.pcm);
                    sliceEnds_.swap(undoSliceEnds_);
                    if (!undoDirty_)
                        instrument().SwapSliceEnds(instrumentEnds);
                    sliceCount_ = std::max(1, int(sliceEnds_.size()));
                    marker_ = undoMarker_;
                    waveform_.clear();
                    std::vector<short>().swap(undoBuffer_.pcm);
                    first_ = undoFirst_;
                    last_ = undoLast_;
                    dirty_ = undoDirty_;
                    zoom_ = undoZoom_;
                    undoAvailable_ = false;
                    status_ = "Last edit undone";
                }
            } else if (row_ == NAME) {
                if (left)
                    nameCursor_ = std::max(0, nameCursor_ - 1);
                if (right)
                    nameCursor_ = std::min(15, nameCursor_ + 1);
                const char *alphabet = " ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijkl"
                                       "mnopqrstuvwxyz0123456789_-";
                const char *p = strchr(alphabet, name_[nameCursor_]);
                int n = p ? p - alphabet : 0;
                if (direction)
                    name_[nameCursor_] =
                        alphabet[(n + direction + strlen(alphabet)) %
                                 strlen(alphabet)];
            } else if (click && row_ == SAVE_AS)
                save(false);
            else if (click && row_ == OVERWRITE)
                DoModal(new MessageBox(*this, "Overwrite sample file?",
                                       MBBF_YES | MBBF_NO),
                        ConfirmOverwrite);
        } else {
            if (keys.Matches(Shortcuts::EditorDown, mask, pressed))
                moveVertical(1);
            else if (keys.Matches(Shortcuts::EditorRight, mask, pressed))
                row_ = marker_ <= 0 && row_ == SELECT_MARKER
                           ? SLICE_TO
                           : (row_ + 1) % FIELD_COUNT;
            if (keys.Matches(Shortcuts::EditorUp, mask, pressed))
                moveVertical(-1);
            else if (keys.Matches(Shortcuts::EditorLeft, mask, pressed))
                row_ = marker_ <= 0 && row_ == SLICE_TO
                           ? SELECT_MARKER
                           : (row_ + FIELD_COUNT - 1) % FIELD_COUNT;
        }
    } catch (const std::bad_alloc &) {
        status_ = "Not enough memory";
    }
}
