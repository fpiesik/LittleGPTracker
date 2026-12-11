#include "CommandSelectorModal.h"
#include "Application/Controllers/Shortcuts.h"
#include "Application/Utils/HelpLegend.h"
#include "Application/Utils/char.h"

static bool IsSequencerCommand(FourCC command) {
    switch (command) {
    case I_CMD_ARPG:
    case I_CMD_DLAY:
    case I_CMD_GROV:
    case I_CMD_HOP:
    case I_CMD_IRTG: // Handled by the player during table playback.
    case I_CMD_KILL:
    case I_CMD_LEGA:
    case I_CMD_PFIN:
    case I_CMD_PTCH:
    case I_CMD_RTRG:
    case I_CMD_STOP:
    case I_CMD_TABL:
    case I_CMD_TMPO:
        return true;
    default:
        return false;
    }
}

CommandSelectorModal::CommandSelectorModal(View &parentView, FourCC *liveTarget,
                                           ModalViewCallback previewCb,
                                           Layout layout)
    : ModalView(parentView), instrumentHeadingRow_(-1), selectedRow_(0),
      selectedCol_(0), selectedCommand_(I_CMD_NONE), parentView_(parentView),
      liveTarget_(liveTarget), savedCmd_(liveTarget ? *liveTarget : I_CMD_NONE),
      previewCb_(previewCb) {
    const bool groupCommands = layout == PhraseGroups;
    if (groupCommands) {
        cells_.resize(GRID_COLUMNS, I_CMD_NONE); // Seq FX heading
        for (int i = 1; i < CommandList::GetCount(); ++i) {
            FourCC command = CommandList::GetAt(i);
            if (IsSequencerCommand(command)) {
                cells_.push_back(command);
            }
        }
        instrumentHeadingRow_ = rowCount() + 1;
        cells_.resize((instrumentHeadingRow_ + 1) * GRID_COLUMNS, I_CMD_NONE);
    }

    for (int i = 1; i < CommandList::GetCount(); ++i) {
        FourCC command = CommandList::GetAt(i);
        if (!groupCommands || !IsSequencerCommand(command)) {
            cells_.push_back(command);
        }
    }

    moveToCommand(CommandList::IndexOf(savedCmd_) > 0 ? savedCmd_ : I_CMD_ARPG);
}

CommandSelectorModal::~CommandSelectorModal() {}

int CommandSelectorModal::rowCount() const {
    return (cells_.size() + GRID_COLUMNS - 1) / GRID_COLUMNS;
}

FourCC CommandSelectorModal::cellAtGridPos(int row, int col) const {
    size_t index = row * GRID_COLUMNS + col;
    return index < cells_.size() ? cells_[index] : I_CMD_NONE;
}

void CommandSelectorModal::moveToCommand(FourCC command) {
    for (size_t index = 0; index < cells_.size(); ++index) {
        if (cells_[index] == command) {
            selectedCommand_ = command;
            selectedRow_ = index / GRID_COLUMNS;
            selectedCol_ = index % GRID_COLUMNS;
            return;
        }
    }
}

void CommandSelectorModal::navigateGrid(int deltaRow, int deltaCol) {
    int rows = rowCount();

    int newRow = selectedRow_;
    int newCol = selectedCol_;
    int tries = rows * GRID_COLUMNS;

    while (tries-- > 0) {
        newRow += deltaRow;
        newCol += deltaCol;

        if (newRow < 0) {
            newRow = rows - 1;
        } else if (newRow >= rows) {
            newRow = 0;
        }

        if (newCol < 0) {
            newCol = GRID_COLUMNS - 1;
        } else if (newCol >= GRID_COLUMNS) {
            newCol = 0;
        }

        FourCC candidate = cellAtGridPos(newRow, newCol);
        if (candidate != I_CMD_NONE) {
            selectedRow_ = newRow;
            selectedCol_ = newCol;
            selectedCommand_ = candidate;
            if (previewCb_) {
                if (liveTarget_) {
                    *liveTarget_ = selectedCommand_;
                }
                previewCb_(parentView_, *this);
            }
            return;
        }
    }
}

void CommandSelectorModal::ProcessButtonMask(unsigned short mask,
                                             bool pressed) {
    if (!pressed) {
        return;
    }

    const Shortcuts &shortcuts = Shortcuts::Get();
    if (shortcuts.Matches(Shortcuts::CommandSelectorUp, mask, pressed)) {
        navigateGrid(-1, 0);
        isDirty_ = true;
    } else if (shortcuts.Matches(Shortcuts::CommandSelectorDown, mask,
                                 pressed)) {
        navigateGrid(1, 0);
        isDirty_ = true;
    } else if (shortcuts.Matches(Shortcuts::CommandSelectorLeft, mask,
                                 pressed)) {
        navigateGrid(0, -1);
        isDirty_ = true;
    } else if (shortcuts.Matches(Shortcuts::CommandSelectorRight, mask,
                                 pressed)) {
        navigateGrid(0, 1);
        isDirty_ = true;
    } else if (shortcuts.Matches(Shortcuts::CommandSelectorConfirm, mask,
                                 pressed)) {
        if (liveTarget_) {
            *liveTarget_ = selectedCommand_;
        }
        EndModal(1); // Confirm selection
    } else if (shortcuts.Matches(Shortcuts::CommandSelectorCancel, mask,
                                 pressed)) {
        if (previewCb_ && liveTarget_) {
            *liveTarget_ = savedCmd_;
        }
        EndModal(0); // Cancel
    }
}

void CommandSelectorModal::DrawView() {
    int rows = rowCount();
    int width = CommandSelectorCommon::getPopupInnerWidth();

    SetWindow(width, rows);

    GUITextProperties props;
    if (instrumentHeadingRow_ >= 0) {
        SetColor(CD_COL_TITLE);
        DrawString(0, 0, "Seq FX", props);
        DrawString(0, instrumentHeadingRow_, "Inst FX", props);
    }

    // Draw grid
    char cellStr[6];
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < GRID_COLUMNS; c++) {
            FourCC cmd = cellAtGridPos(r, c);
            if (cmd == I_CMD_NONE) {
                continue;
            }
            bool isSelected = (r == selectedRow_ && c == selectedCol_);

            fourCC2char(cmd, cellStr);
            cellStr[4] = 0;

            props.invert_ = isSelected;
            SetColor(isSelected ? CD_HILITE2 : CD_NORMAL);
            DrawString(c * CommandSelectorCommon::kCellPitch, r, cellStr,
                       props);
        }
    }

    props.invert_ = false;
    SetColor(CD_NORMAL);

    std::string *cmdStr = getHelpLegend(selectedCommand_);
    for (int i = 0; i < 3; i++) {
        // Clear legend area first so shorter lines don't leave stale text.
        View::DrawString(10, i, "                              ", props);
        View::DrawString(10, i, cmdStr[i].c_str(), props);
    }
}

void CommandSelectorModal::OnPlayerUpdate(PlayerEventType, unsigned int) {}
void CommandSelectorModal::OnFocus() {}
