#ifndef SAMPLE_EDITOR_VIEW_H
#define SAMPLE_EDITOR_VIEW_H
#include "Application/Instruments/SampleEditBuffer.h"
#include "BaseClasses/View.h"
#include "SampleEditorAction.h"
#include <string>

class SampleInstrument;

class SampleEditorView : public View {
  public:
    SampleEditorView(GUIWindow &window, ViewData *data);
    virtual ~SampleEditorView();
    virtual void DrawView();
    virtual void OnFocus();
    virtual void OnPlayerUpdate(PlayerEventType, unsigned int) {}
    virtual void AnimationUpdate();
    bool AllowsGesture(Shortcuts::Action action);
    virtual void ProcessButtonMask(unsigned short mask, bool pressed);

  private:
    static void ConfirmOverwrite(View &, ModalView &);
    static void ConfirmExit(View &, ModalView &);
    void closeEditor();
    void save(bool overwrite);
    void stopPreview();
    void preview();
    bool previewLoop(AudioFileStreamLoop &loop);
    void updatePreviewLoop();
    void clearField();
    void text(int x, int y, const char *s, bool selected = false);
    SampleInstrument &instrument();
    void saveUndo(bool withAudio);
    void applySliceEnds(std::vector<int> &ends);
    void sliceSelection();
    void addSliceMarker(int frame);
    void selectMarker(int marker);
    void remapSliceEnds(bool crop);

    enum Field {
        SAMPLE_START,
        SAMPLE_END,
        BEAT_START,
        BEAT_END,
        TEMPO,
        LOOP_START,
        LOOP_END,
        LOOP_MODE,
        SELECT_MARKER,
        MOVE_MARKER,
        SLICE_TO,
        PROCESS,
        UNDO,
        NAME,
        SAVE_AS,
        OVERWRITE,
        EXIT,
        FIELD_COUNT
    };

    void drawDigit(int x, int y, char value);
    int selectedFrame();
    void drawLoopMarker(int x, int y, char label, bool selected);
    void drawField(Field field, int x, int y, const char *label);
    void moveVertical(int direction);
    GUIPoint fieldPositions_[FIELD_COUNT];

    struct WaveformColumn {
        int low, high;
    };
    std::vector<WaveformColumn> waveform_;
    int waveformFrom_, waveformTo_;
    SampleEditorAction action_;
    SampleEditBuffer buffer_, undoBuffer_;
    std::vector<int> sliceEnds_, undoSliceEnds_;
    enum { MANUAL_RANGE = -2, FULL_SAMPLE = -1 };
    int sliceCount_, marker_, markerDigit_;
    int undoFirst_, undoLast_, undoMarker_;
    enum Zoom { ZOOM_FULL, ZOOM_SELECTION, ZOOM_FRAME };
    Zoom zoom_, undoZoom_;
    bool undoAvailable_, undoDirty_, undoAudio_;
    int first_, last_, row_, digit_, operation_, nameCursor_, sampleIndex_;
    bool dirty_;
    int displayedBpm_, beatDigit_, loopDigit_;
    int previewFirst_, previewLast_;
    double previewProgress_;
    std::string original_, name_, status_, previewPath_;
};
#endif
