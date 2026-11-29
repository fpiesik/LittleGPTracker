#ifndef AUDIO_FILE_STREAM_LOOP_H
#define AUDIO_FILE_STREAM_LOOP_H

#include <cmath>

// Frame positions refer to the preview WAV, after resampling and selection.
struct AudioFileStreamLoop {
    double start, end, position, speed;
    bool enabled, pingPong;
    AudioFileStreamLoop()
        : start(0), end(0), position(0), speed(1), enabled(false),
          pingPong(false) {}

    void Advance(double step) {
        position += step * speed;
        if (!enabled)
            return;
        const double length = end - start;
        if (pingPong) {
            // Reflect about the last actual frame, without repeating endpoints.
            const double span = length - 1;
            if (span <= 0) {
                if (position >= start || speed < 0)
                    position = start;
                return;
            }
            if (position > end - 1 || (position < start && speed < 0)) {
                double phase = std::fmod(position - start, 2 * span);
                if (phase < 0)
                    phase += 2 * span;
                position = start + (phase <= span ? phase : 2 * span - phase);
                speed =
                    std::fabs(speed) * ((phase < span) == (speed > 0) ? 1 : -1);
            }
        } else if (position >= end || (position < start && speed < 0)) {
            double phase = std::fmod(position - start, length);
            if (phase < 0)
                phase += length;
            position = start + phase;
        }
    }
};
#endif
