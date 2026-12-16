#include "TableView.h"
#include "Application/Controllers/Shortcuts.h"
#include "Application/Instruments/CommandList.h"
#include "Application/Player/TablePlayback.h"
#include "Application/Utils/HelpLegend.h"
#include "Application/Utils/char.h"
#include "Application/Views/CommandSelectorCommon.h"
#include "Application/Views/ModalDialogs/CommandSelectorModal.h"
#include "SelectionMove.h"

#define FCC_EDIT MAKE_FOURCC('T', 'B', 'E', 'D')

static void CommandSelectorCallback(View &v, ModalView &d) {
    ((TableView &)v).onCommandSelectorResult(d);
}

static void CommandSelectorPreviewCallback(View &v, ModalView &d) {
    ((TableView &)v).onCommandSelectorPreview(d);
}

TableView::TableView(GUIWindow &w, ViewData *viewData)
    : View(w, viewData), cmdEdit_("edit", FCC_EDIT, 0) {
    row_ = 0;
    col_ = 0;
    GUIPoint pos(0, 10);
    cmdEditField_ =
        new UIBigHexVarField(pos, cmdEdit_, 4, "%4.4X", 0, 0xFFFF, 16, true);

    lastVol_ = 0;
    lastTick_ = 0;
    lastTsp_ = 0;
    lastCmd_ = I_CMD_NONE;
    lastParam_ = 0;
    commandSelectorModalActive_ = false;

    clipboard_.active_ = false;
    clipboard_.width_ = 0;
    clipboard_.height_ = 0;
}

TableView::~TableView() {}

void TableView::OnFocus() {
    clipboard_.active_ = false;
    viewMode_ = VM_NORMAL;
    lastPosition_[0] = lastPosition_[1] = lastPosition_[2] = 0;
    updateCursor(0, 0);
};

void TableView::cutPosition() {

    clipboard_.active_ = true;
    clipboard_.row_ = row_;
    clipboard_.col_ = col_;
    saveRow_ = row_;
    saveCol_ = col_;

    if ((col_ == 0) || (col_ == 2) || (col_ == 4))
        col_ += 1; // This way, A+B on note cuts
                   // the instruments too and parameters get cut with commands
    cutSelection();
};

GUIRect TableView::getSelectionRect() {
    GUIRect r(clipboard_.col_, clipboard_.row_, col_, row_);
    r.Normalize();
    return r;
};

void TableView::fillClipboardData() {

    // Get Current normalized selection rect

    GUIRect selRect = getSelectionRect();

    // Get size & store in clipboard

    clipboard_.width_ = selRect.Width() + 1;
    clipboard_.height_ = selRect.Height() + 1;
    clipboard_.row_ = selRect.Top();
    clipboard_.col_ = selRect.Left();

    // Copy the data

    Table &table =
        TableHolder::GetInstance()->GetTable(viewData_->currentTable_);

    uint *src1 = table.cmd1_;
    uint *dst1 = clipboard_.cmd1_;
    ushort *src2 = table.param1_;
    ushort *dst2 = clipboard_.param1_;
    uint *src3 = table.cmd2_;
    uint *dst3 = clipboard_.cmd2_;
    ushort *src4 = table.param2_;
    ushort *dst4 = clipboard_.param2_;
    uint *src5 = table.cmd3_;
    uint *dst5 = clipboard_.cmd3_;
    ushort *src6 = table.param3_;
    ushort *dst6 = clipboard_.param3_;

    for (int i = 0; i < clipboard_.height_; i++) {
        dst1[i] = src1[clipboard_.row_ + i];
        dst2[i] = src2[clipboard_.row_ + i];
        dst3[i] = src3[clipboard_.row_ + i];
        dst4[i] = src4[clipboard_.row_ + i];
        dst5[i] = src5[clipboard_.row_ + i];
        dst6[i] = src6[clipboard_.row_ + i];
    };
    updateCursor(0, 0);
};

void TableView::extendSelection(bool cancelWhenFull) {
    GUIRect rect = getSelectionRect();
    if (rect.Left() > 0 || rect.Right() < 5) {
        if (col_ < clipboard_.col_) {
            col_ = 0;
            clipboard_.col_ = 5;
        } else {
            col_ = 5;
            clipboard_.col_ = 0;
        }
        isDirty_ = true;
    } else if (cancelWhenFull && rect.Top() == 0 && rect.Bottom() == 15) {
        clipboard_.active_ = false;
        viewMode_ = VM_NORMAL;
        col_ = saveCol_;
        row_ = saveRow_;
        isDirty_ = true;
    } else {
        if (row_ < clipboard_.row_) {
            row_ = 0;
            clipboard_.row_ = 15;
        } else {
            clipboard_.row_ = 0;
            row_ = 15;
        }
        isDirty_ = true;
    }
}

/******************************************************
 interpolateSelection:
        expands the lowest value of selection to the highest
 ******************************************************/
void TableView::interpolateSelection() {
    if (!clipboard_.active_) {
        return;
    }

    GUIRect rect = getSelectionRect();

    // Only interpolate if we're in param columns (1, 3, 5)
    int col = rect.Left();
    if (col != rect.Right() || (col != 1 && col != 3 && col != 5)) {
        return;
    }

    int startRow = rect.Top();
    int endRow = rect.Bottom();

    // Need at least 2 rows to interpolate
    if (endRow - startRow < 1) {
        return;
    }

    Table &table = TableHolder::GetInstance()->GetTable(viewData_->currentTable_);

    ushort *paramData;
    if (col == 1) {
        paramData = table.param1_;
    } else if (col == 3) {
        paramData = table.param2_;
    } else {
        paramData = table.param3_;
    }

    ushort startParam = paramData[startRow];
    ushort endParam = paramData[endRow];

    int numSteps = endRow - startRow;
    int paramDiff = (int)endParam - (int)startParam;

    for (int step = 0; step <= numSteps; step++) {
        int row = startRow + step;
        int value = startParam + (paramDiff * step) / (numSteps);
        paramData[row] = (ushort)value;
    }

    isDirty_ = true;
}

void TableView::copySelection() {

    // Keep up with row,col of selection coz
    // fillClipboardData will trash it

    fillClipboardData();

    clipboard_.active_ = false;
    viewMode_ = VM_NORMAL;
    row_ = saveRow_;
    col_ = saveCol_;

    isDirty_ = true;
};

void TableView::cutSelection() {

    // Keep up with row,col of selection coz
    // fillClipboardData will trash it

    fillClipboardData();

    // Loop over selection col, row & clear data inside it

    Table &table =
        TableHolder::GetInstance()->GetTable(viewData_->currentTable_);
    uint *dst1 = table.cmd1_;
    ushort *dst2 = table.param1_;
    uint *dst3 = table.cmd2_;
    ushort *dst4 = table.param2_;
    uint *dst5 = table.cmd3_;
    ushort *dst6 = table.param3_;

    for (int i = 0; i < clipboard_.width_; i++) {
        for (int j = 0; j < clipboard_.height_; j++) {
            switch (i + clipboard_.col_) {
            case 0:
                dst1[j + clipboard_.row_] = I_CMD_NONE;
                break;
            case 1:
                dst2[j + clipboard_.row_] = 0x0000;
                break;
            case 2:
                dst3[j + clipboard_.row_] = I_CMD_NONE;
                break;
            case 3:
                dst4[j + clipboard_.row_] = 0x0000;
                break;
            case 4:
                dst5[j + clipboard_.row_] = I_CMD_NONE;
                break;
            case 5:
                dst6[j + clipboard_.row_] = 0x0000;
                break;
            }
        }
    }

    // Clear selection, end selection process & reposition cursor

    clipboard_.active_ = false;
    viewMode_ = VM_NORMAL;
    row_ = saveRow_;
    col_ = saveCol_;
    updateCursor(0, 0);
    isDirty_ = true;
};

/******************************************************
 pasteClipboard:
        copies data in the clipboard to the current step
 ******************************************************/

void TableView::pasteClipboard() {

    // Get number of row to paste

    int height = clipboard_.height_;
    /*    if (row_+height>16) {
            height=16-row_ ;
        }
      */
    Table &table =
        TableHolder::GetInstance()->GetTable(viewData_->currentTable_);

    uint *dst1 = table.cmd1_;
    uint *src1 = clipboard_.cmd1_;
    ushort *dst2 = table.param1_;
    ushort *src2 = clipboard_.param1_;
    uint *dst3 = table.cmd2_;
    uint *src3 = clipboard_.cmd2_;
    ushort *dst4 = table.param2_;
    ushort *src4 = clipboard_.param2_;
    uint *dst5 = table.cmd3_;
    uint *src5 = clipboard_.cmd3_;
    ushort *dst6 = table.param3_;
    ushort *src6 = clipboard_.param3_;

    uint *noCmd = (uint *)-1;
    ushort *noPrm = (ushort *)-1;
    uint *srcCmd[5] = {src1, noCmd, src3, noCmd, src5};
    ushort *srcPrm[6] = {noPrm, src2, noPrm, src4, noPrm, src6};
    uint *dstCmd[5] = {dst1, noCmd, dst3, noCmd, dst5};
    ushort *dstPrm[6] = {noPrm, dst2, noPrm, dst4, noPrm, dst6};

    bool wasUpdated = false;

    for (int i = 0; i < clipboard_.width_; i++) {
        for (int j = 0; j < height; j++) {
            switch (i + clipboard_.col_) {
            case 0:
            case 2:
            case 4:
                if ((col_ + i) == 0 || (col_ + i) == 2 ||
                    (col_ + i) == 4) { // Don't allow commands in params, etc
                    dstCmd[col_ + i][(row_ + j) % 16] =
                        srcCmd[clipboard_.col_ + i][j];
                    wasUpdated = true;
                }
                break;
            case 1:
            case 3:
            case 5:
                if ((col_ + i) == 1 || (col_ + i) == 3 || (col_ + i) == 5) {
                    dstPrm[col_ + i][(row_ + j) % 16] =
                        srcPrm[clipboard_.col_ + i][j];
                    wasUpdated = true;
                }
                break;
            }
        }
    }
    if (wasUpdated) {
        updateCursor(0x00, ((row_ + height) % 16 - row_));
        isDirty_ = true;
    }
};

void TableView::updateCursor(int dx, int dy) {

    col_ += dx;
    row_ += dy;
    if (col_ > 5)
        col_ = 5;
    if (col_ < 0)
        col_ = 0;
    if (row_ > 15)
        row_ = 15;
    if (row_ < 0)
        row_ = 0;

    Table &table =
        TableHolder::GetInstance()->GetTable(viewData_->currentTable_);

    GUIPoint anchor = GetGridAnchor();
    GUIPoint p(anchor);
    switch (col_) {
    case 1:
        p._x += 4;
        p._y += row_;
        cmdEditField_->SetPosition(p);
        cmdEdit_.SetInt(*(table.param1_ + row_));
        break;
    case 3:
        p._x += 13;
        p._y += row_;
        cmdEditField_->SetPosition(p);
        cmdEdit_.SetInt(*(table.param2_ + row_));
        break;
    case 5:
        p._x += 22;
        p._y += row_;
        cmdEditField_->SetPosition(p);
        cmdEdit_.SetInt(*(table.param3_ + row_));
        break;
    };

    isDirty_ = true;
};

void TableView::warpToNeighbour(int dir) {

    int current = viewData_->currentTable_ + dir;

    if (current >= TABLE_COUNT) {
        current -= TABLE_COUNT;
    }
    if (current < 0) {
        current += TABLE_COUNT;
    }
    viewData_->currentTable_ = current;
    updateCursor(0, 0);
    isDirty_ = true;
}

void TableView::updateCursorValue(int offset) {

    unsigned char *c = 0;
    unsigned char limit = 0;
    bool wrap = false;
    FourCC *cc;

    Table &table =
        TableHolder::GetInstance()->GetTable(viewData_->currentTable_);

    switch (col_) {
    case 0:
        cc = table.cmd1_ + row_;
        switch (offset) {
        case 0x01:
            *cc = CommandList::GetNext(*cc);
            break;
        case 0x10:
            *cc = CommandList::GetNextAlpha(*cc);
            break;
        case -0x01:
            *cc = CommandList::GetPrev(*cc);
            break;
        case -0x10:
            *cc = CommandList::GetPrevAlpha(*cc);
            break;
        }
        lastCmd_ = *cc;
        break;

    case 1:
        switch (offset) {
        case 0x01:
            cmdEditField_->ProcessArrow(EPBM_RIGHT);
            break;
        case 0x10:
            cmdEditField_->ProcessArrow(EPBM_UP);
            break;
        case -0x01:
            cmdEditField_->ProcessArrow(EPBM_LEFT);
            break;
        case -0x10:
            cmdEditField_->ProcessArrow(EPBM_DOWN);
            break;
        }
        *(table.param1_ + row_) = cmdEdit_.GetInt();
        lastParam_ = cmdEdit_.GetInt();
        break;

    case 2:
        cc = table.cmd2_ + row_;
        switch (offset) {
        case 0x01:
            *cc = CommandList::GetNext(*cc);
            break;
        case 0x10:
            *cc = CommandList::GetNextAlpha(*cc);
            break;
        case -0x01:
            *cc = CommandList::GetPrev(*cc);
            break;
        case -0x10:
            *cc = CommandList::GetPrevAlpha(*cc);
            break;
        }
        lastCmd_ = *cc;
        break;
    case 3:
        switch (offset) {
        case 0x01:
            cmdEditField_->ProcessArrow(EPBM_RIGHT);
            break;
        case 0x10:
            cmdEditField_->ProcessArrow(EPBM_UP);
            break;
        case -0x01:
            cmdEditField_->ProcessArrow(EPBM_LEFT);
            break;
        case -0x10:
            cmdEditField_->ProcessArrow(EPBM_DOWN);
            break;
        }
        *(table.param2_ + row_) = cmdEdit_.GetInt();
        lastParam_ = cmdEdit_.GetInt();
        break;
    case 4:
        cc = table.cmd3_ + row_;
        switch (offset) {
        case 0x01:
            *cc = CommandList::GetNext(*cc);
            break;
        case 0x10:
            *cc = CommandList::GetNextAlpha(*cc);
            break;
        case -0x01:
            *cc = CommandList::GetPrev(*cc);
            break;
        case -0x10:
            *cc = CommandList::GetPrevAlpha(*cc);
            break;
        }
        lastCmd_ = *cc;
        break;
    case 5:
        switch (offset) {
        case 0x01:
            cmdEditField_->ProcessArrow(EPBM_RIGHT);
            break;
        case 0x10:
            cmdEditField_->ProcessArrow(EPBM_UP);
            break;
        case -0x01:
            cmdEditField_->ProcessArrow(EPBM_LEFT);
            break;
        case -0x10:
            cmdEditField_->ProcessArrow(EPBM_DOWN);
            break;
        }
        *(table.param3_ + row_) = cmdEdit_.GetInt();
        lastParam_ = cmdEdit_.GetInt();
        break;
    }
    if (c) {
        updateData(c, offset, limit, wrap);
        switch (col_) {
        case 0:
            lastVol_ = *c;
            break;
        case 1:
            lastTick_ = *c;
            break;
        case 2:
            lastTsp_ = *c;
            break;
        }
    }
    isDirty_ = true;
}

bool TableView::isCommandColumn() const {
    return CommandSelectorCommon::isCommandColumn(col_, 0, 2, 4);
}

FourCC *TableView::getCurrentCommandPointer() {
    Table &table =
        TableHolder::GetInstance()->GetTable(viewData_->currentTable_);
    return CommandSelectorCommon::getCommandPointerByCol(
        col_, 0, table.cmd1_ + row_, 2, table.cmd2_ + row_, 4,
        table.cmd3_ + row_);
}

void TableView::enterCommandSelector() {
    FourCC *cmdPtr = getCurrentCommandPointer();
    if (!cmdPtr) return;
    commandSelectorModalActive_ = true;
    DoModal(new CommandSelectorModal(*this, cmdPtr, CommandSelectorPreviewCallback),
            CommandSelectorCallback);
}

void TableView::onCommandSelectorResult(ModalView &d) {
    commandSelectorModalActive_ = false;
    CommandSelectorModal &modal = (CommandSelectorModal &)d;
    if (modal.GetReturnCode() == 1) {
        FourCC *cmd = getCurrentCommandPointer();
        if (cmd) {
            lastCmd_ = *cmd;
        }
    }
    isDirty_ = true;
}

void TableView::onCommandSelectorPreview(ModalView &) { isDirty_ = true; }

void TableView::pasteLast() {
    uint *i = 0;

    Table &table =
        TableHolder::GetInstance()->GetTable(viewData_->currentTable_);

    switch (col_) {
    case 0:
        i = table.cmd1_ + row_;
        if (*i == I_CMD_NONE) {
            *i = lastCmd_;
            isDirty_ = true;
        } else {
            lastCmd_ = *i;
        }
        break;

    case 1:
        break;

    case 2:
        i = table.cmd2_ + row_;
        if (*i == I_CMD_NONE) {
            *i = lastCmd_;
            isDirty_ = true;
        } else {
            lastCmd_ = *i;
        }
        break;

    case 3:
        break;

    case 4:
        i = table.cmd3_ + row_;
        if (*i == I_CMD_NONE) {
            *i = lastCmd_;
            isDirty_ = true;
        } else {
            lastCmd_ = *i;
        }
        break;

    case 5:
        break;
    }
};

void TableView::ProcessButtonMask(unsigned short mask, bool pressed) {
    const Shortcuts &keys = Shortcuts::Get();
    if (clipboard_.active_ &&
        keys.Matches(Shortcuts::TableSelectionCancel, mask, pressed)) {
        const GUIRect selection = getSelectionRect();
        clipboard_.active_ = false;
        viewMode_ = VM_NORMAL;
        updateCursor(selection.Left() - col_, selection.Top() - row_);
        return;
    }

    const Shortcuts::Action selectAction = clipboard_.active_
                                               ? Shortcuts::TableSelectionExtend
                                               : Shortcuts::TableSelect;
    if ((ButtonGesture::Type(mask) != ButtonGesture::Press) &&
        keys.Matches(selectAction, mask, pressed)) {
        if (clipboard_.active_) {
            extendSelection(true);
            return;
        }
        viewMode_ = VM_SELECTION;
        mask = 0;
    }

    if (!pressed) {
        return;
    }
    if (viewMode_ == VM_SELECTION) {
        if (!clipboard_.active_) {
            clipboard_.active_ = true;
            isDirty_ = true;
            clipboard_.col_ = col_;
            clipboard_.row_ = row_;
            saveCol_ = col_;
            saveRow_ = row_;
        }
        processSelectionButtonMask(mask);
    } else {
        processNormalButtonMask(mask);
    };
}

void TableView::processNormalButtonMask(unsigned short mask) {
    const Shortcuts &shortcuts = Shortcuts::Get();
    Player *player = Player::GetInstance();
    if (shortcuts.Matches(Shortcuts::TablePrevious, mask, true)) {
        warpToNeighbour(-1);
    }
    if (shortcuts.Matches(Shortcuts::TableNext, mask, true)) {
        warpToNeighbour(1);
    }
    if (shortcuts.Matches(Shortcuts::TablePrevious16, mask, true)) {
        warpToNeighbour(-16);
    }
    if (shortcuts.Matches(Shortcuts::TableNext16, mask, true)) {
        warpToNeighbour(16);
    }
    if (shortcuts.Matches(Shortcuts::TableCut, mask, true)) {
        cutPosition();
    }
    if (shortcuts.Matches(Shortcuts::TableSelect, mask, true)) {
        viewMode_ = VM_SELECTION;
    }
    if (shortcuts.Matches(Shortcuts::TableDecreaseCoarse, mask, true)) {
        if (isCommandColumn())
            enterCommandSelector();
        else
            updateCursorValue(-16);
    }
    if (shortcuts.Matches(Shortcuts::TableIncreaseCoarse, mask, true)) {
        if (isCommandColumn())
            enterCommandSelector();
        else
            updateCursorValue(16);
    }
    if (shortcuts.Matches(Shortcuts::TableDecreaseFine, mask, true)) {
        updateCursorValue(-1);
    }
    if (shortcuts.Matches(Shortcuts::TableIncreaseFine, mask, true)) {
        updateCursorValue(1);
    }
    if (shortcuts.Matches(Shortcuts::TableInsert, mask, true)) {
        pasteLast();
    }
    if (shortcuts.Matches(Shortcuts::TablePaste, mask, true)) {
        pasteClipboard();
    }
    if (shortcuts.Matches(Shortcuts::TableParent, mask, true)) {
        ViewType vt = (viewType_ == VT_TABLE ? VT_PHRASE : VT_INSTRUMENT);
        ViewEvent ve(VET_SWITCH_VIEW, &vt);
        SetChanged();
        NotifyObservers(&ve);
    }
    if (shortcuts.Matches(Shortcuts::TableViewLeft, mask, true)) {
        ViewType vt = (viewType_ == VT_TABLE2 ? VT_TABLE : VT_MIXER);
        ViewEvent ve(VET_SWITCH_VIEW, &vt);
        SetChanged();
        NotifyObservers(&ve);
    }
    if (shortcuts.Matches(Shortcuts::TableViewRight, mask, true)) {
        if (viewType_ == VT_TABLE) {
            ViewType vt = VT_TABLE2;
            ViewEvent ve(VET_SWITCH_VIEW, &vt);
            SetChanged();
            NotifyObservers(&ve);
        }
    }
    const bool fromStart =
        shortcuts.Matches(Shortcuts::TablePlayFromStart, mask, true);
    if (fromStart) {
        player->OnStartButton(PM_PHRASE, viewData_->songX_, true,
                              viewData_->chainRow_);
    }
    if (shortcuts.Matches(Shortcuts::TableDown, mask, true)) {
        updateCursor(0, 1);
    }
    if (shortcuts.Matches(Shortcuts::TableUp, mask, true)) {
        updateCursor(0, -1);
    }
    if (shortcuts.Matches(Shortcuts::TableLeft, mask, true)) {
        updateCursor(-1, 0);
    }
    if (shortcuts.Matches(Shortcuts::TableRight, mask, true)) {
        updateCursor(1, 0);
    }
    if (!fromStart && shortcuts.Matches(Shortcuts::TablePlay, mask, true)) {
        player->OnStartButton(PM_PHRASE, viewData_->songX_, false,
                              viewData_->chainRow_);
    }
}

void TableView::processSelectionButtonMask(unsigned short mask) {
    GUIPoint delta =
        SelectionMoveDirection(Shortcuts::TableSelectionMoveLeft, mask);
    if (delta._x || delta._y) {
        Table &table =
            TableHolder::GetInstance()->GetTable(viewData_->currentTable_);
        const SelectionColumn columns[] = {
            SelectionColumn(table.cmd1_, FourCC(I_CMD_NONE)),
            SelectionColumn(table.param1_, ushort(0)),
            SelectionColumn(table.cmd2_, FourCC(I_CMD_NONE)),
            SelectionColumn(table.param2_, ushort(0)),
            SelectionColumn(table.cmd3_, FourCC(I_CMD_NONE)),
            SelectionColumn(table.param3_, ushort(0)),
        };
        delta._x *= 2;
        if (MoveSelection(getSelectionRect(), columns, 6, TABLE_STEPS, delta)) {
            clipboard_.col_ += delta._x;
            clipboard_.row_ += delta._y;
            updateCursor(delta._x, delta._y);
        }
        return;
    }

    const Shortcuts &shortcuts = Shortcuts::Get();
    Player *player = Player::GetInstance();
    if (shortcuts.Matches(Shortcuts::TableSelectionExtend, mask, true)) {
        extendSelection();
        return;
    }
    if (shortcuts.Matches(Shortcuts::TableSelectionInterpolate, mask, true)) {
        interpolateSelection();
        return;
    }
    if (shortcuts.Matches(Shortcuts::TableSelectionCopy, mask, true)) {
        copySelection();
        return;
    }
    if (shortcuts.Matches(Shortcuts::TableSelectionCut, mask, true)) {
        cutSelection();
        return;
    }
    if (shortcuts.Matches(Shortcuts::TableSelectionParent, mask, true)) {
        ViewType vt = VT_PHRASE;
        ViewEvent ve(VET_SWITCH_VIEW, &vt);
        SetChanged();
        NotifyObservers(&ve);
    }
    if (shortcuts.Matches(Shortcuts::TableSelectionPlayFromStart, mask, true)) {
        player->OnStartButton(PM_PHRASE, viewData_->songX_, true,
                              viewData_->chainRow_);
    }
    if (shortcuts.Matches(Shortcuts::TableSelectionDown, mask, true)) {
        updateCursor(0, 1);
    }
    if (shortcuts.Matches(Shortcuts::TableSelectionUp, mask, true)) {
        updateCursor(0, -1);
    }
    if (shortcuts.Matches(Shortcuts::TableSelectionLeft, mask, true)) {
        updateCursor(-1, 0);
    }
    if (shortcuts.Matches(Shortcuts::TableSelectionRight, mask, true)) {
        updateCursor(1, 0);
    }
    if (shortcuts.Matches(Shortcuts::TableSelectionPlay, mask, true)) {
        player->OnStartButton(PM_PHRASE, viewData_->songX_, false,
                              viewData_->chainRow_);
    }
}

void TableView::setTextProps(GUITextProperties &props, int row, int col,
                             bool restore) {

    bool invert = false;

    if (clipboard_.active_) {
        GUIRect selRect = getSelectionRect();
        if ((row >= selRect.Left()) && (row <= selRect.Right()) &&
            (col >= selRect.Top()) && (col <= selRect.Bottom())) {
            invert = true;
        }
    } else {
        if ((col_ == row) && (row_ == col)) {
            invert = true;
        }
    }

    if (invert) {
        if (restore) {
            SetColor(CD_NORMAL);
            props.invert_ = false;
            props.extendBackgroundTop1_ = false;
        } else {
            SetColor(clipboard_.active_ ? CD_HILITE2 : CD_CURSOR);
            props.invert_ = true;
            props.extendBackgroundTop1_ = true;
        }
    }
}

void TableView::DrawView() {

    Clear();

    GUITextProperties props;
    GUIPoint pos = GetGridTitlePosition();

    Table &table =
        TableHolder::GetInstance()->GetTable(viewData_->currentTable_);

    // Draw title

    char title[20];
    SetColor(CD_NORMAL);
    sprintf(title, "Table %2.2x", viewData_->currentTable_);
    DrawString(pos._x, pos._y, title, props);

    // Compute song grid location

    GUIPoint anchor = GetGridAnchor();

    // Draw column titles
    pos = anchor;
    pos._y -= 1;
    SetColor(CD_COL_TITLE);
    DrawString(pos._x, pos._y, "FX1", props);
    DrawString(pos._x + 9, pos._y, "FX2", props);
    DrawString(pos._x + 18, pos._y, "FX3", props);

    // Display row numbers
    char buffer[6];
    pos = anchor;
    pos._x -= 3;
    for (int j = 0; j < 16; j++) {
        ((j / altRowNumber_) % 2) ? SetColor(CD_ROW) : SetColor(CD_ROW2);
        hex2char(j, buffer);
        DrawString(pos._x, pos._y, buffer, props);
        pos._y++;
    }

    SetColor(CD_NORMAL);

    // Draw command 1

    pos = anchor;

    FourCC *f = table.cmd1_;

    for (int j = 0; j < 16; j++) {
        FourCC command = *f++;
        setTextProps(props, 0, j, false);
        DrawString(pos._x, pos._y, CommandSelectorCommon::commandLabel(command),
                   props);
        setTextProps(props, 0, j, true);
        pos._y++;
        if (j == row_ && col_ == 0) {
            printHelpLegend(command, props);
        }
    }

    // Draw commands params 1

    pos = anchor;
    pos._x += 4;

    ushort *param = table.param1_;
    buffer[5] = 0;

    for (int j = 0; j < 16; j++) {
        ushort p = *param++;
        setTextProps(props, 1, j, false);
        hexshort2char(p, buffer);
        DrawString(pos._x, pos._y, buffer, props);
        setTextProps(props, 1, j, true);
        pos._y++;
    }

    // Draw commands 2

    pos = anchor;
    pos._x += 9;

    f = table.cmd2_;

    for (int j = 0; j < 16; j++) {
        FourCC command = *f++;
        setTextProps(props, 2, j, false);
        DrawString(pos._x, pos._y, CommandSelectorCommon::commandLabel(command),
                   props);
        setTextProps(props, 2, j, true);
        pos._y++;
        if (j == row_ && col_ == 2) {
            printHelpLegend(command, props);
        }
    }

    // Draw commands params

    pos = anchor;
    pos._x += 13;

    param = table.param2_;
    buffer[5] = 0;

    for (int j = 0; j < 16; j++) {
        ushort p = *param++;
        setTextProps(props, 3, j, false);
        hexshort2char(p, buffer);
        DrawString(pos._x, pos._y, buffer, props);
        setTextProps(props, 3, j, true);
        pos._y++;
    }

    // Draw command 3

    pos = anchor;
    pos._x += 18;

    f = table.cmd3_;

    for (int j = 0; j < 16; j++) {
        FourCC command = *f++;
        setTextProps(props, 4, j, false);
        DrawString(pos._x, pos._y, CommandSelectorCommon::commandLabel(command),
                   props);
        setTextProps(props, 4, j, true);
        pos._y++;
        if (j == row_ && col_ == 5) {
            printHelpLegend(command, props);
        }
    }

    // Draw commands params 3

    pos = anchor;
    pos._x += 22;

    param = table.param3_;
    buffer[5] = 0;

    for (int j = 0; j < 16; j++) {
        ushort p = *param++;
        setTextProps(props, 5, j, false);
        hexshort2char(p, buffer);
        DrawString(pos._x, pos._y, buffer, props);
        setTextProps(props, 5, j, true);
        pos._y++;
    }

    if ((viewMode_ != VM_SELECTION) &&
        ((col_ == 1) || (col_ == 3) || (col_ == 5))) {
        cmdEditField_->SetFocus();
        cmdEditField_->Draw(w_);
    };

    drawMap(true);
    drawNotes();

    Player *player = Player::GetInstance();

    if (player->IsRunning()) {
        OnPlayerUpdate(PET_UPDATE);
    };
}

void TableView::OnPlayerUpdate(PlayerEventType eventType, unsigned int tick) {

    GUITextProperties props;
    GUIPoint anchor = GetGridAnchor();
    GUIPoint pos;

    pos._x = anchor._x - 1;
    pos._y = anchor._y + lastPosition_[0];
    if (!commandSelectorModalActive_ ||
        !CommandSelectorCommon::popupContainsPoint(anchor, pos._x, pos._y)) {
        DrawString(pos._x, pos._y, " ", props);
    }

    pos._x += 9;
    pos._y = anchor._y + lastPosition_[1];
    if (!commandSelectorModalActive_ ||
        !CommandSelectorCommon::popupContainsPoint(anchor, pos._x, pos._y)) {
        DrawString(pos._x, pos._y, " ", props);
    }

    pos._x += 9;
    pos._y = anchor._y + lastPosition_[2];
    if (!commandSelectorModalActive_ ||
        !CommandSelectorCommon::popupContainsPoint(anchor, pos._x, pos._y)) {
        DrawString(pos._x, pos._y, " ", props);
    }

    TableHolder *th = TableHolder::GetInstance();
    // Get current channel
    int channel = viewData_->songX_;
    // Table associated to the channel playerpb
    TablePlayback &tpb = TablePlayback::GetTablePlayback(channel);
    Table *playbackTable = tpb.GetTable();
    // Table we're viewing
    Table &viewTable = th->GetTable(viewData_->currentTable_);
    if (playbackTable == &viewTable && viewData_->playMode_ != PM_AUDITION) {

        lastPosition_[0] = tpb.GetPlaybackPosition(0);
        lastPosition_[1] = tpb.GetPlaybackPosition(1);
        lastPosition_[2] = tpb.GetPlaybackPosition(2);

        pos._x = anchor._x - 1;
        pos._y = anchor._y + lastPosition_[0];
        if (!commandSelectorModalActive_ ||
            !CommandSelectorCommon::popupContainsPoint(anchor, pos._x,
                                                       pos._y)) {
            SetColor(CD_PLAY);
            DrawString(pos._x, pos._y, ">", props);
        }

        pos._x += 9;
        pos._y = anchor._y + lastPosition_[1];
        if (!commandSelectorModalActive_ ||
            !CommandSelectorCommon::popupContainsPoint(anchor, pos._x,
                                                       pos._y)) {
            DrawString(pos._x, pos._y, ">", props);
        }

        pos._x += 9;
        pos._y = anchor._y + lastPosition_[2];
        if (!commandSelectorModalActive_ ||
            !CommandSelectorCommon::popupContainsPoint(anchor, pos._x,
                                                       pos._y)) {
            DrawString(pos._x, pos._y, ">", props);
        }
    };
    drawNotes();
}

void TableView::printHelpLegend(FourCC command, GUITextProperties props) {
    std::string *cmdStr = getHelpLegend(command);
    DrawString(gridMargin + 10, 0, cmdStr[0].c_str(), props);
    DrawString(gridMargin + 10, 1, cmdStr[1].c_str(), props);
    DrawString(gridMargin + 10, 2, cmdStr[2].c_str(), props);
}
