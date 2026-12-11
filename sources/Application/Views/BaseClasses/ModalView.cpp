#include "ModalView.h"

ModalView::ModalView(View &v)
    : View(v.w_, v.viewData_), finished_(false), returnCode_(0), left_(0),
      top_(0), width_(0), height_(0){};

ModalView::~ModalView(){};

int ModalView::GetReturnCode() { return returnCode_; };

bool ModalView::IsFinished() { return finished_; };

void ModalView::EndModal(int returnCode) {
    returnCode_ = returnCode;
    finished_ = true;
};

void ModalView::ClearRect(int x, int y, int w, int h) {
    View::ClearRect(x + left_, y + top_, w, h);
}
void ModalView::DrawString(int x, int y, const char *txt,
                           GUITextProperties &props) {
    View::DrawString(x + left_, y + top_, txt, props);
};

bool ModalView::ContainsPoint(const GUIPoint &point) const {
    return width_ > 0 && point._x >= left_ - 2 && point._x <= left_ + width_ + 1 &&
           point._y >= top_ - 2 && point._y <= top_ + height_ + 1;
}

void ModalView::SetWindow(int width, int height) {

    if (width > 36) {
        width = 36;
    };
    if (height > 26) {
        height = 26;
    };

    width_ = width;
    height_ = height;
    left_ = 20 - width / 2;
    top_ = 10 - height / 2;
    if (top_ < 2) {
        top_ = 2;
    }
    ClearRect(-2, -2, width + 4, height + 4);

    SetColor(CD_BORDER);
    GUITextProperties props;
    props.invert_ = true;
    char line[41];
    memset(line, ' ', 40);
    line[width + 4] = 0;
    DrawString(-2, -2, line, props);
    DrawString(-2, height + 1, line, props);
    line[1] = 0;
    for (int i = 0; i < height + 2; i++) {
        DrawString(-2, i - 1, line, props);
        DrawString(width + 1, i - 1, line, props);
    }
};
