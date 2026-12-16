#include "ImportSampleDialog.h"
#include "Application/AppWindow.h"
#include "Application/Controllers/Shortcuts.h"
#include "Application/Instruments/SampleInstrument.h"
#include "Application/Instruments/SamplePool.h"
#include "Application/Views/ModalDialogs/MessageBox.h"
#include <algorithm>

bool ImportSampleDialog::initStatic_=false ;
Path ImportSampleDialog::sampleLib_("") ;
Path ImportSampleDialog::currentPath_("") ;

static const char *buttonText[3] = {"Listen", "Import", "Exit"};

ImportSampleDialog::ImportSampleDialog(View &view) : ModalView(view) {
    if (!initStatic_) {
        const char *slpath = SamplePool::GetInstance()->GetSampleLib();
        sampleLib_ = Path(slpath);
        currentPath_ = Path(slpath);
        initStatic_ = true;
    }
    const GUIRect screen = w_.GetRect();
    const bool large = view.UsesLargeText();
    columns_ = large ? int(largeTextColumns_)
                     : std::min(int(AppWindow::SCREEN_COLUMNS),
                                screen.Width() / AppWindow::GetCharWidth());
    const int rows =
        large ? int(largeTextRows_)
              : std::min(int(AppWindow::SCREEN_ROWS),
                         screen.Height() / AppWindow::GetCharHeight());
    listSize_ = rows - 1;
    selected_ = 0;
};

ImportSampleDialog::~ImportSampleDialog(){};

void ImportSampleDialog::DrawView() {
    Clear();
    GUITextProperties props;

    if (currentSample_ < topIndex_)
        topIndex_ = currentSample_;
    if (currentSample_ >= topIndex_ + listSize_)
        topIndex_ = currentSample_ - listSize_ + 1;

    IteratorPtr<Path> it(sampleList_.GetIterator());
    int index = 0;
    for (it->Begin(); !it->IsDone() && index < topIndex_ + listSize_;
         it->Next(), ++index) {
        if (index < topIndex_)
            continue;
        Path &entry = it->CurrentItem();
        const bool selected = index == currentSample_;
        SetColor(selected ? CD_CURSOR : CD_NORMAL);
        props.invert_ = selected || entry.Matches("*.sf2");
        std::string name = entry.GetName();
        if (entry.IsDirectory())
            name = "[" + name.substr(0, columns_ - 2) + "]";
        else if (name.size() > size_t(columns_))
            name.resize(columns_);
        DrawString(0, index - topIndex_, name.c_str(), props);
    }

    for (int i = 0; i < 3; ++i) {
        const char *text = buttonText[i];
        const int x = columns_ * (i + 1) / 4 - strlen(text) / 2;
        props.invert_ = i == selected_;
        SetColor(props.invert_ ? CD_CURSOR : CD_NORMAL);
        DrawString(x, listSize_, text, props);
    }
}

void ImportSampleDialog::warpToNextSample(int direction) {

    const int size = sampleList_.Size();
    if (direction == listSize_ || direction == -listSize_)
        topIndex_ =
            std::max(0, std::min(topIndex_ + direction, size - listSize_));
    currentSample_ += direction;
    if (currentSample_ < 0)
        currentSample_ = 0;
    if (currentSample_ >= size)
        currentSample_ = size - 1;
    endPreview();
    isDirty_ = true;
}

void ImportSampleDialog::OnPlayerUpdate(PlayerEventType ,unsigned int currentTick) {
} ;

void ImportSampleDialog::OnFocus() {
	Path current(currentPath_) ;
	setCurrentFolder(&current) ;
	toInstr_=viewData_->currentInstrument_ ;
} ;

void ImportSampleDialog::preview(Path &element) {
	Player::GetInstance()->StartStreaming(element) ;
}

void ImportSampleDialog::endPreview() {
	Player::GetInstance()->StopStreaming() ;
}

void ImportSampleDialog::import(Path &element) {

	SamplePool *pool=SamplePool::GetInstance() ;
	int sampleID=pool->ImportSample(element) ;
	if (sampleID>=0) {
		I_Instrument *instr=viewData_->project_->GetInstrumentBank()->GetInstrument(toInstr_) ;
		if (instr->GetType()==IT_SAMPLE) {
			SampleInstrument *sinstr=(SampleInstrument *)instr ;
			sinstr->AssignSample(sampleID) ;
			toInstr_=viewData_->project_->GetInstrumentBank()->GetNext() ;
		};
	} else {
        const char *err_str = (sampleID == -SLOAD_ERR_MAX_SAMPLES)
                                  ? "Maximum number of samples exceeded"
                              : (sampleID == -SLOAD_ERR_MAX_SOUNDFONTS)
                                  ? "Maximum number of SoundFonts exceeded"
                              : (sampleID == -SLOAD_ERR_INVALID_DIR)
                                  ? "Invalid directory"
                                  : "Unable to open file";
        Trace::Error(err_str);
        MessageBox *mb = new MessageBox(*this, err_str);
        View::DoModal(mb);
	};
	isDirty_=true ;
} ;

void ImportSampleDialog::ProcessButtonMask(unsigned short mask, bool pressed) {
    if (!pressed)
        return;
    const Shortcuts &s = Shortcuts::Get();
    if (s.Matches(Shortcuts::SampleBrowserParent, mask, pressed) ||
        s.Matches(Shortcuts::SampleBrowserParentAlt, mask, pressed)) {
        Path parent("..");
        enterFolder(parent);
        return;
    }
    bool pageUp = s.Matches(Shortcuts::SampleBrowserPageUp, mask, pressed);
    bool pageDown = s.Matches(Shortcuts::SampleBrowserPageDown, mask, pressed);
    if (pageUp || pageDown) {
        if (pageUp)
            warpToNextSample(-listSize_);
        if (pageDown)
            warpToNextSample(listSize_);
        return;
    }

    bool previous =
        s.Matches(Shortcuts::SampleBrowserActivatePrevious, mask, pressed);
    bool next = s.Matches(Shortcuts::SampleBrowserActivateNext, mask, pressed);
    if (previous || next ||
        s.Matches(Shortcuts::SampleBrowserActivate, mask, pressed)) {
        if (previous)
            warpToNextSample(-1);
        if (next)
            warpToNextSample(1);
        if (selected_ == 2) {
            endPreview();
            EndModal(0);
            return;
        }
        Path *element = getImportElement();
        if (!element)
            return;
        if (element->IsDirectory()) {
            if (!previous && !next)
                enterFolder(*element);
        } else if (selected_ == 1) {
            import(*element);
        } else if (!element->Matches("*.sf2")) {
            preview(*element);
        }
        return;
    }

    previous =
        s.Matches(Shortcuts::SampleBrowserPreviewPrevious, mask, pressed);
    next = s.Matches(Shortcuts::SampleBrowserPreviewNext, mask, pressed);
    bool load = s.Matches(Shortcuts::SampleBrowserLoad, mask, pressed);
    if (previous || next || load ||
        s.Matches(Shortcuts::SampleBrowserPreview, mask, pressed)) {
        if (previous)
            warpToNextSample(-1);
        if (next)
            warpToNextSample(1);
        Path *element = getImportElement();
        if (element && !element->IsDirectory()) {
            preview(*element);
            if (load) {
                endPreview();
                import(*element);
            }
        }
        if (element && element->IsDirectory() && selected_ != 2 && !previous &&
            !next) {
            enterFolder(*element);
        }
        return;
    }
    if (s.Matches(Shortcuts::SampleBrowserPrevious, mask, pressed))
        warpToNextSample(-1);
    if (s.Matches(Shortcuts::SampleBrowserNext, mask, pressed))
        warpToNextSample(1);
    if (s.Matches(Shortcuts::SampleBrowserLeft, mask, pressed)) {
        selected_ = (selected_ + 2) % 3;
        isDirty_ = true;
    }
    if (s.Matches(Shortcuts::SampleBrowserRight, mask, pressed)) {
        selected_ = (selected_ + 1) % 3;
        isDirty_ = true;
    }
}

bool ImportSampleDialog::isSampleLibRoot() {
    // GetParent omits the trailing slash allowed in SAMPLELIB.
    return currentPath_.Descend("").GetCanonicalPath() ==
           sampleLib_.Descend("").GetCanonicalPath();
};

Path *ImportSampleDialog::getImportElement() {
    IteratorPtr<Path> it(sampleList_.GetIterator());
    int count = 0;
    for (it->Begin(); !it->IsDone(); it->Next()) {
        if (count++ == currentSample_) {
            return &it->CurrentItem();
        }
    }
    return 0;
}

void ImportSampleDialog::enterFolder(Path &entry) {
    if (entry.GetName() == ".." && isSampleLibRoot())
        return;
    // Changing directories replaces the list that owns entry.
    Path folder = entry.GetName() == ".." ? currentPath_.GetParent() : entry;
    setCurrentFolder(&folder);
}

void ImportSampleDialog::setCurrentFolder(Path *path) {

    Path formerPath(currentPath_);

    topIndex_ = 0;
    currentSample_=0 ;

	currentPath_=Path(*path) ;
	sampleList_.Empty() ;
	if (path) {
		int count=0 ;
		I_Dir *dir=FileSystem::GetInstance()->Open(path->GetPath().c_str()) ;	
		if (dir) {
			dir->GetContent("*") ;
			dir->Sort() ;
			IteratorPtr<Path>it(dir->GetIterator()) ;
			for (it->Begin();!it->IsDone();it->Next()) {
				Path &current=it->CurrentItem() ;
		 		if (current.IsDirectory()) {
					if (current.GetName().substr(0,1)!="." || current.GetName()=="..") {
						Path *sample=new Path(current) ;
						sampleList_.Insert(sample) ;
						if (!formerPath.Compare(current)) {
							currentSample_=count ;
						}
						count++ ;
					}
				}
			}
			for (it->Begin();!it->IsDone();it->Next()) {
                Path &current = it->CurrentItem();
                if (!current.IsDirectory()) {
                                  if ((current.Matches("*.wav") || current.Matches("*.sf2")) && current.GetName()[0]!='.') {
						Path *sample=new Path(current) ;
						sampleList_.Insert(sample) ;
					}
				};
			}
		}
	}
    isDirty_ = true;
};
