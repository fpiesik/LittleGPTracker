
#include "GrooveView.h"
#include "Application/Controllers/Shortcuts.h"
#include "Application/Model/Groove.h"
#include "Application/Utils/char.h"

GrooveView::GrooveView(GUIWindow &w,ViewData *viewData):View(w,viewData) {
	position_=0 ;
	lastPosition_=0 ;
}

GrooveView::~GrooveView() {
} 

void GrooveView::updateCursor(int dir) {
	position_+=dir ;
	if (position_<0) position_+=16 ;
	if (position_>15) position_-=16 ;
	isDirty_=true;
} ;

void GrooveView::updateCursorValue(int delta) {
    unsigned char &step = Groove::GetInstance()->GetGrooveData(
        viewData_->currentGroove_)[position_];
    const int value = step == NO_GROOVE_DATA ? 1 : step;
    const int updated = value + delta;
    step = updated >= 1 && updated <= 0xFF ? updated : value;
    isDirty_ = true;
}

void GrooveView::warpGroove(int dir) {
	int current=viewData_->currentGroove_ ;
	current+=dir ;
	if (current>=MAX_GROOVES) {
		current-=MAX_GROOVES ;
	} ;
	if (current<0) {
		current+=MAX_GROOVES ;
	} ;
	viewData_->currentGroove_=current ;
	isDirty_=true ;
} ;

void GrooveView::initCursorValue() {
	unsigned char *grooveData=Groove::GetInstance()->GetGrooveData(viewData_->currentGroove_) ;
	if (grooveData[position_]==NO_GROOVE_DATA) {
		grooveData[position_]=1 ;
	} ;
	isDirty_=true ;
} ;

void GrooveView::clearCursorValue() {
	unsigned char *grooveData=Groove::GetInstance()->GetGrooveData(viewData_->currentGroove_) ;
	grooveData[position_]=NO_GROOVE_DATA ;
	isDirty_=true ;
}

void GrooveView::ProcessButtonMask(unsigned short mask, bool pressed) {
    const Shortcuts &shortcuts = Shortcuts::Get();
    Player *player = Player::GetInstance();
    if (shortcuts.Matches(Shortcuts::GroovePrevious, mask, pressed)) {
        warpGroove(-1);
    }
    if (shortcuts.Matches(Shortcuts::GrooveNext, mask, pressed)) {
        warpGroove(1);
    }
    if (shortcuts.Matches(Shortcuts::GroovePrevious16, mask, pressed)) {
        warpGroove(-0x10);
    }
    if (shortcuts.Matches(Shortcuts::GrooveNext16, mask, pressed)) {
        warpGroove(0x10);
    }
    if (shortcuts.Matches(Shortcuts::GrooveClear, mask, pressed)) {
        clearCursorValue();
    }
    if (shortcuts.Matches(Shortcuts::GrooveDecrease, mask, pressed)) {
        updateCursorValue(-1);
    }
    if (shortcuts.Matches(Shortcuts::GrooveIncrease, mask, pressed)) {
        updateCursorValue(1);
    }
    if (shortcuts.Matches(Shortcuts::GrooveDecreaseSync, mask, pressed)) {
        updateCursorValue(-0x10);
    }
    if (shortcuts.Matches(Shortcuts::GrooveIncreaseSync, mask, pressed)) {
        updateCursorValue(0x10);
    }
    if (shortcuts.Matches(Shortcuts::GrooveInsert, mask, pressed)) {
        initCursorValue();
    }
    if (shortcuts.Matches(Shortcuts::GroovePhrase, mask, pressed)) {
        ViewType vt = VT_PHRASE;
        ViewEvent ve(VET_SWITCH_VIEW, &vt);
        SetChanged();
        NotifyObservers(&ve);
    }
    const bool fromStart =
        shortcuts.Matches(Shortcuts::GroovePlayFromStart, mask, pressed);
    if (fromStart) {
        player->OnStartButton(PM_PHRASE, viewData_->songX_, true,
                              viewData_->chainRow_);
    }
    if (shortcuts.Matches(Shortcuts::GrooveDown, mask, pressed)) {
        updateCursor(1);
    }
    if (shortcuts.Matches(Shortcuts::GrooveUp, mask, pressed)) {
        updateCursor(-1);
    }
    if (!fromStart && shortcuts.Matches(Shortcuts::GroovePlay, mask, pressed)) {
        player->OnStartButton(PM_PHRASE, viewData_->songX_, false,
                              viewData_->chainRow_);
    }
}

void GrooveView::DrawView() {

    Clear();

    GUITextProperties props;
    GUIPoint pos=GetGridTitlePosition() ;

// Draw title

	char title[40] ;

	SetColor(CD_NORMAL) ;

	sprintf(title,"Groove: %2.2x",viewData_->currentGroove_) ;
	DrawString(pos._x,pos._y,title,props) ;

// Compute song grid location

	GUIPoint anchor=GetGridAnchor() ;

    // Draw column titles
    pos = anchor;
    pos._y -= 1;
    SetColor(CD_COL_TITLE);
    DrawString(pos._x, pos._y, "Tk", props);
	
// Display row numbers

    SetColor(CD_NORMAL);
    char buffer[6];
    pos=anchor ;
	pos._x-=3 ;
	for (int j=0;j<16;j++) {
		((j/altRowNumber_)%2)?SetColor(CD_ROW):SetColor(CD_ROW2);
		hex2char(j,buffer) ;
		DrawString(pos._x,pos._y,buffer,props) ;
		pos._y++ ;
	}


// Display current groove

	pos=anchor ;

	SetColor(CD_NORMAL) ;

	unsigned char *grooveData=Groove::GetInstance()->GetGrooveData(viewData_->currentGroove_) ;
	for (int j=0;j<16;j++) {
		if (grooveData[j]!=NO_GROOVE_DATA) {
			hex2char(grooveData[j],buffer) ;
			buffer[3]=0 ;
		} else {
			strcpy(buffer,"--") ;
		} ;
        props.invert_ = (j == position_);
        SetColor(props.invert_ ? CD_CURSOR : CD_NORMAL);
        DrawString(pos._x,pos._y,buffer,props) ;
		pos._y++ ;
	}

    drawMap(true);
    drawNotes();
};

void GrooveView::OnPlayerUpdate(PlayerEventType ,unsigned int tick) {

	GUITextProperties props ;
	GUIPoint anchor=GetGridAnchor() ;
	GUIPoint pos ;

	pos._x=anchor._x-1 ;
	pos._y=anchor._y+lastPosition_ ;
	DrawString(pos._x,pos._y," ",props) ;
		
	Groove *gr=Groove::GetInstance() ;
	// Get current channel
	int channel=viewData_->songX_ ;

	int groove ;
	int groovepos ;

	gr->GetChannelData(channel,&groove,&groovepos) ;

	if (groove==viewData_->currentGroove_ &&
		viewData_->playMode_ != PM_AUDITION) {
		lastPosition_=groovepos ;
		pos._x=anchor._x-1 ;
		pos._y=anchor._y+lastPosition_ ;
        SetColor(CD_PLAY);
        DrawString(pos._x,pos._y,">",props);
        SetColor(CD_NORMAL);
	} ;

    drawNotes() ;
} ;

void GrooveView::OnFocus() {
} ;
