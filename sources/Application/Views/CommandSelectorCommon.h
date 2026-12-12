#ifndef _COMMAND_SELECTOR_COMMON_H_
#define _COMMAND_SELECTOR_COMMON_H_

#include "Application/Instruments/CommandList.h"
#include "Application/Views/BaseClasses/View.h"

namespace CommandSelectorCommon {

inline const char *commandLabel(FourCC command) {
    switch (command) {
    case I_CMD_ARPG:
        return "ARP";
    case I_CMD_DLAY:
        return "DLY";
    case I_CMD_GROV:
        return "GRV";
    case I_CMD_HOP:
        return "HOP";
    case I_CMD_IRTG:
        return "IRT";
    case I_CMD_KILL:
        return "KIL";
    case I_CMD_LEGA:
        return "LEG";
    case I_CMD_PFIN:
        return "PFN";
    case I_CMD_PTCH:
        return "PIT";
    case I_CMD_RTRG:
        return "RTG";
    case I_CMD_STOP:
        return "STP";
    case I_CMD_TABL:
        return "TBL";
    case I_CMD_TMPO:
        return "BPM";
    case I_CMD_CRSH:
        return "CRS";
    case I_CMD_FBMX:
        return "FBM";
    case I_CMD_FBTN:
        return "FBT";
    case I_CMD_FCUT:
        return "CUT";
    case I_CMD_FLTR:
        return "FLT";
    case I_CMD_FRES:
        return "RES";
    case I_CMD_LPOF:
        return "LOF";
    case I_CMD_MCHD:
        return "MCH";
    case I_CMD_MDCC:
        return "MCC";
    case I_CMD_MDPG:
        return "MPG";
    case I_CMD_MVEL:
        return "MVL";
    case I_CMD_PAN_:
        return "PAN";
    case I_CMD_PLOF:
        return "POF";
    case I_CMD_VOLM:
        return "VOL";
    case I_CMD_FBTU:
        return "FTU";
    case I_CMD_FBAM:
        return "FBA";
    case I_CMD_SLCE:
        return "SLC";
    case I_CMD_NONE:
        return "---";
    default:
        return "???";
    }
}

static const int kColumns = 5;

static const int kCellPitch = 4;
static const int kScreenCenterX = 20;
inline int getPopupInnerWidth() { return kColumns * kCellPitch; }
inline int getPopupStartX() { return kScreenCenterX - (getPopupInnerWidth() / 2); }
inline int getDisplayCount() { return CommandList::GetCount() - 1; }

inline int getRows() {
    int count = getDisplayCount();
    return (count + kColumns - 1) / kColumns;
}

inline int getPopupStartY(const GUIPoint &anchor) {
    int startY = anchor._y + (16 - getRows()) / 2;
    if (startY < anchor._y) {
        startY = anchor._y;
    }
    return startY;
}

/*
* Used to not overwrite the popup with the play cursor
*/
inline bool popupContainsPoint(const GUIPoint &anchor, int x, int y) {
    int startX = getPopupStartX() - 1;
    int endX = getPopupStartX() + getPopupInnerWidth();
    int startY = getPopupStartY(anchor) - 4; // Magic number for top border
    int endY = getPopupStartY(anchor) + getRows() - 1; // Magic number for bottom border
    return x >= startX && x <= endX && y >= startY && y <= endY;
}

inline bool isCommandColumn(int col, int c1, int c2) {
    return col == c1 || col == c2;
}

inline bool isCommandColumn(int col, int c1, int c2, int c3) {
    return col == c1 || col == c2 || col == c3;
}

inline FourCC *getCommandPointerByCol(int col, int c1, FourCC *p1, int c2,
                                      FourCC *p2) {
    if (col == c1) {
        return p1;
    }
    if (col == c2) {
        return p2;
    }
    return 0;
}

inline FourCC *getCommandPointerByCol(int col, int c1, FourCC *p1, int c2,
                                      FourCC *p2, int c3, FourCC *p3) {
    if (col == c1) {
        return p1;
    }
    if (col == c2) {
        return p2;
    }
    if (col == c3) {
        return p3;
    }
    return 0;
}

} // namespace CommandSelectorCommon

#endif
