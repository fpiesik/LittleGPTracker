
#ifndef _SONG_VIEW_H_
#define _SONG_VIEW_H_

#include "BaseClasses/View.h"

class SongView;
class RecordDialog;

class SongView : public View {
  public:
    SongView(GUIWindow &w, ViewData *viewData, const char *song);
    ~SongView();
    void CancelRecording();

    // View implementation
    virtual void ProcessButtonMask(unsigned short mask, bool pressed);
    virtual void DrawView();
    virtual void AnimationUpdate();
    virtual void OnPlayerUpdate(PlayerEventType, unsigned int tick = 0);
    virtual void OnFocus();

  protected:
    void processNormalButtonMask(unsigned int mask);
    void processSelectionButtonMask(unsigned int mask);

    void extendSelection(bool cancelWhenFull = false);
    void updateChain(int offset);
    void updateSongOffset(int offset);
    void updateCursor(int dx, int dy);
    void processMovement(unsigned int movements);
    void setChain(unsigned char);
    void cutPosition();
    bool clonePosition();
    void deepClonePosition();
    void pasteLast();
    bool fillClipboardData();
    GUIRect getSelectionRect();
    void copySelection();
    void pasteClipboard();
    void cutSelection();

    void unMuteAll();
    void toggleMute();
    void switchSoloMode();

    void processViewSwitch(unsigned int switches);
    void processPlayback(unsigned int transport);
    void onStart();
    void startCurrentRow();
    void startImmediate();
    void onStop();

    void jumpToNextSection(int dir);

  private:
#if defined(PLATFORM_X64)
    RecordDialog *recordDialog_;
    static void RecordClosed(View &view, ModalView &dialog);
#endif
    unsigned short
        pendingChain_;        // Reserve the final Chain number after editing.
    unsigned char lastChain_; // .Last chain clipboard

    int lastPlayedPosition_[SONG_CHANNEL_COUNT]; // .Last position played for
                                                 // song
                                                 //  used for drawing purpose

    int lastQueuedPosition_[SONG_CHANNEL_COUNT]; // .Last live queued position
                                                 // for song
                                                 //  used for drawing purpose

    struct {                  // .Clipboard structure
        bool active_;         // .If currently making a selection
        unsigned char *data_; // .Null if clipboard empty
        int x_;               // .Current selection positions
        int y_;               // .
        int offset_;          // .
        int width_;           // .Size of selection
        int height_;          // .
    } clipboard_;

    int saveX_;
    int saveY_;
    int saveOffset_;
    std::string songname_;
    bool invertBatt_;
    bool needClear_;
    unsigned short deepCloneChain_;
    void nudgeTempo(int direction);
    void DrawVuBars();   // Draw VU bars - called from both DrawView and
                         // AnimationUpdate
    uint8_t jumpLength_; // When jumping columns with B
    int vuBarHeightsL_[1]; // Master channel stereo VU meter
    int vuBarHeightsR_[1];
};

#endif
