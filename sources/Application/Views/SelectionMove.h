#ifndef LGPT_SELECTION_MOVE_H
#define LGPT_SELECTION_MOVE_H

#include "Application/Controllers/Shortcuts.h"
#include "UIFramework/BasicDatas/GUIRect.h"
#include <cstring>

class SelectionColumn {
  public:
    SelectionColumn() : data_(0), size_(0), stride_(0), notes_(0), empty_() {}

    template <class T>
    SelectionColumn(T *data, T empty, int stride = 1,
                    const unsigned char *notes = 0)
        : data_(reinterpret_cast<unsigned char *>(data)), size_(sizeof(T)),
          stride_(stride * sizeof(T)), notes_(notes), empty_() {
        std::memcpy(empty_, &empty, size_);
    }

    bool IsEmpty(int row) const {
        // A velocity is present whenever its note is present.
        return notes_ ? notes_[row] == 0xff
                      : std::memcmp(Cell(row), empty_, size_) == 0;
    }

    void Move(int row, const SelectionColumn &target, int targetRow) const {
        std::memcpy(target.Cell(targetRow), Cell(row), size_);
        std::memcpy(Cell(row), empty_, size_);
    }

  private:
    unsigned char *Cell(int row) const { return data_ + row * stride_; }

    unsigned char *data_;
    std::size_t size_;
    std::size_t stride_;
    const unsigned char *notes_;
    unsigned char empty_[sizeof(unsigned int)];
};

inline GUIPoint SelectionMoveDirection(Shortcuts::Action left,
                                       unsigned short mask) {
    const Shortcuts &keys = Shortcuts::Get();
    const GUIPoint directions[] = {GUIPoint(-1, 0), GUIPoint(1, 0),
                                   GUIPoint(0, -1), GUIPoint(0, 1)};
    for (int i = 0; i < 4; ++i)
        if (keys.Matches(static_cast<Shortcuts::Action>(left + i), mask, true))
            return directions[i];
    return GUIPoint(0, 0);
}

// Find the first offset that fits the entire selection. Overlap with its own
// source is allowed. Horizontal steps must lead to matching column types.
inline bool MoveSelection(GUIRect source, const SelectionColumn *columns,
                          int width, int height, GUIPoint &delta,
                          int firstColumn = 0) {
    if (source.Left() < firstColumn || source.Right() >= width)
        return false;

    const GUIPoint step = delta;
    for (;; delta._x += step._x, delta._y += step._y) {
        GUIRect target = source;
        target.Translate(delta);
        if (target.Left() < firstColumn || target.Right() >= width ||
            target.Top() < 0 || target.Bottom() >= height)
            return false;

        bool fits = true;
        for (int y = target.Top(); fits && y <= target.Bottom(); ++y)
            for (int x = target.Left(); fits && x <= target.Right(); ++x) {
                GUIPoint cell(x, y);
                fits = source.Contains(cell) || columns[x].IsEmpty(y);
            }
        if (!fits)
            continue;

        // Start at the leading edge so each overlapping source is read before
        // being overwritten by its neighbor.
        for (int row = 0; row <= source.Height(); ++row) {
            int y = delta._y > 0 ? source.Bottom() - row : source.Top() + row;
            for (int col = 0; col <= source.Width(); ++col) {
                int x =
                    delta._x > 0 ? source.Right() - col : source.Left() + col;
                columns[x].Move(y, columns[x + delta._x], y + delta._y);
            }
        }
        return true;
    }
}

#endif
