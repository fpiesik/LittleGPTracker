#ifndef LGPT_BUTTON_GESTURE_H
#define LGPT_BUTTON_GESTURE_H

// Keep the low ten bits available to views that inspect individual buttons.
// The upper bits carry the event through the existing ProcessButton interface.
class ButtonGesture {
  public:
    enum Event {
        Press,
        Release,
        Short,
        Long,
        Double,
        Triple,
        HeldAfterRelease
    };
    static unsigned short Encode(unsigned short keys, Event event) {
        return keys | (event << 10);
    }
    static Event Type(unsigned short mask) { return Event(mask >> 10); }
    static unsigned short Keys(unsigned short mask) { return mask & 1023; }

    ButtonGesture(unsigned shortMs = 250, unsigned longMs = 500,
                  unsigned multiMs = 250)
        : shortMs_(shortMs), longMs_(longMs), multiMs_(multiMs) {
        Reset();
    }

    void Reset() {
        chord_ = pending_ = release_ = 0;
        events_ = count_ = started_ = released_ = 0;
    }

    // Only physical transitions reach here. Adding a button replaces the
    // candidate chord. Releasing it must never re-arm a remaining modifier.
    void Down(unsigned short held, unsigned events, unsigned now) {
        release_ = events & (1 << Release) ? held : 0;
        chord_ = held;
        events_ = events;
        started_ = now;
        if ((pending_ & held) != held)
            pending_ = count_ = 0;
    }

    unsigned short ReleaseMask() {
        unsigned short chord = release_;
        release_ = 0;
        return chord ? Encode(chord, Release) : 0;
    }

    unsigned short Up(unsigned now) {
        unsigned short chord = chord_;
        chord_ = 0;
        if (!chord)
            return 0;
        if (now - started_ > shortMs_) {
            Reset();
            return 0;
        }
        count_ = pending_ == chord ? count_ + 1 : 1;
        pending_ = chord;
        released_ = now;
        const unsigned needed = events_ & (1 << Triple)   ? 3
                                : events_ & (1 << Double) ? 2
                                                          : 1;
        return count_ == needed ? Finish() : 0;
    }

    unsigned short Poll(unsigned now, unsigned short next = 0) {
        if (chord_) {
            if ((events_ & (1 << Long)) && now - started_ >= longMs_) {
                unsigned short result = Encode(chord_, Long);
                chord_ = pending_ = 0;
                return result;
            }
        } else if (pending_ &&
                   (now - released_ >= multiMs_ || (next & ~pending_))) {
            return Finish();
        }
        return 0;
    }

    unsigned Delay() const {
        if (chord_)
            return events_ & (1 << Long) ? longMs_ : 0;
        return pending_ ? multiMs_ : 0;
    }

  private:
    unsigned short Finish() {
        Event event = count_ == 1 ? Short : count_ == 2 ? Double : Triple;
        unsigned short result =
            events_ & (1 << event) ? Encode(pending_, event) : 0;
        Reset();
        return result;
    }

    unsigned short chord_, pending_, release_;
    unsigned events_, count_, started_, released_;
    unsigned shortMs_, longMs_, multiMs_;
};
#endif
