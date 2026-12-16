#ifndef _COMMAND_SELECTOR_MODAL_H_
#define _COMMAND_SELECTOR_MODAL_H_

#include "Application/Instruments/CommandList.h"
#include "Application/Views/BaseClasses/ModalView.h"
#include "Application/Views/BaseClasses/View.h"
#include "Application/Views/CommandSelectorCommon.h"
#include <vector>

class CommandSelectorModal : public ModalView {
  public:
    const char *ShortcutContext() const { return "command_selector."; }
    enum Layout { Flat, PhraseGroups };

    CommandSelectorModal(View &parentView, FourCC *liveTarget,
                         ModalViewCallback previewCb = 0, Layout layout = Flat);
    virtual ~CommandSelectorModal();

    virtual void ProcessButtonMask(unsigned short mask, bool pressed);
    virtual void DrawView();
    virtual void OnPlayerUpdate(PlayerEventType, unsigned int tick = 0);
    virtual void OnFocus();

  private:
    void navigateGrid(int deltaRow, int deltaCol);
    void moveToCommand(FourCC command);
    FourCC cellAtGridPos(int row, int col) const;

    int rowCount() const;

    std::vector<FourCC> cells_;
    int instrumentHeadingRow_;
    int selectedRow_;
    int selectedCol_;
    FourCC selectedCommand_;
    View &parentView_;
    FourCC *liveTarget_;
    FourCC savedCmd_;
    ModalViewCallback previewCb_;

    static const int GRID_COLUMNS = CommandSelectorCommon::kColumns;
};

#endif
