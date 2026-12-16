
#ifndef _PHRASE_VIEW_H_
#define _PHRASE_VIEW_H_

#include "BaseClasses/UIBigHexVarField.h"
#include "BaseClasses/View.h"
#include "ViewData.h"

#define FCC_EDIT MAKE_FOURCC('V', 'O', 'L', 'M')

class PhraseView : public View {

  public:
    PhraseView(GUIWindow &w, ViewData *viewData);
    ~PhraseView();
    virtual void ProcessButtonMask(unsigned short mask, bool pressed);
    virtual void DrawView();
    virtual void OnPlayerUpdate(PlayerEventType, unsigned int tick = 0);
    virtual void OnFocus();
    bool AllowsGesture(Shortcuts::Action action);
    void onCommandSelectorResult(ModalView &d);

  protected:
    void switchView(ViewType destination);
    void processViewSwitches(unsigned short mask, bool selection);
    void processValueEdits(unsigned short mask, bool selection);
    void processPlayback(unsigned short mask, bool selection);
    void processNavigation(unsigned short mask, bool selection);
    void updateCursor(int dx, int dy);
    void stopAudition();
    void updateCursorValue(ViewUpdateDirection offset, int xOffset = 0,
                           int yOffset = 0);
    enum { firstFxX = gridDataX + 11, fxWidth = 9 };
    static int parameterX(int lane);
    bool isCommandColumn() const;
    FourCC *getCurrentCommandPointer();
    ushort *currentTableParameter();
    void updateSelectionValue(ViewUpdateDirection direction);
    void warpToNeighbour(int offset);
    void warpInChain(int offset);
    void cutPosition();
    void pasteLast();

    void extendSelection(bool cancelWhenFull = false);

    GUIRect getSelectionRect();
    void fillClipboardData();
    void interpolateSelection();
    void copySelection();
    void cutSelection();
    void pasteClipboard();

    void unMuteAll();
    void toggleMute();
    void switchSoloMode();

    void processNormalButtonMask(unsigned short mask);
    void processSelectionButtonMask(unsigned short mask);

    void setTextProps(GUITextProperties &props, int row, int col, bool restore);

  private:
    int row_;
    int col_;
    int lastNote_;
    int lastVelocity_;
    int lastInstr_;
    int lastCmd_;
    int lastParam_;
    ModalView *commandSelectorModal_;
    Phrase *phrase_;
    int lastPlayingPos_;
    Variable cmdEdit_;
    UIBigHexVarField *cmdEditField_;
    void printHelpLegend(FourCC command, GUITextProperties props);
    void enterCommandSelector();
    int findClosestInstrumentFor(int);
    struct clipboard {
        bool active_;
        int col_;
        int row_;
        int width_;
        int height_;
        uchar note_[16];
        uchar velocity_[16];
        uchar instr_[16];
        FourCC commands_[Phrase::FX_COUNT][16];
        ushort parameters_[Phrase::FX_COUNT][16];
    } clipboard_;

    int saveCol_;
    int saveRow_;

    static short offsets_[3][4];
};

#endif
