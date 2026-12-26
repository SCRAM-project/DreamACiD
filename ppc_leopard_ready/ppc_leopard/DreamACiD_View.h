#ifndef DREAMACID_VIEW_H
#define DREAMACID_VIEW_H

#include "AUCarbonViewBase.h"
#include "DreamACiD_AU.h"

class DreamACiD_View : public AUCarbonViewBase {
public:
    DreamACiD_View(AudioUnitCarbonView auv);
    virtual ~DreamACiD_View();

    virtual OSStatus CreateUI(Float32 inXOffset, Float32 inYOffset);

    void Draw(CGContextRef ctx, int width, int height);
    void HandleMouseDown(float x, float y, bool rightClick);
    void HandleMouseDrag(float x, float y);
    void HandleMouseUp();
    void OnTimer();

private:
    struct KnobRect {
        int paramID;
        const char* title;
        float x, y, w, h;
        bool isAccent;
    };

    void BuildLayout();
    void LoadArtImage();
    void UpdateMorphedArt();
    void ApplyWindowSize();
    void ExportMidiPattern();
    void SetParamNorm(int paramID, float norm);
    float GetParamNorm(int paramID) const;

    DreamACiD_AU* auPtr_;
    HIViewRef canvasView_;
    EventLoopTimerRef timerRef_;
    CGImageRef artImage_;
    CGImageRef morphedImage_;
    unsigned int* srcPixels_;
    unsigned int* dstPixels_;

    KnobRect knobs_[26];
    int activeKnob_;
    bool draggingLen_;
    float dragStartY_;
    float dragStartNorm_;
    int currentPage_;
    int skinMode_;
    int presetIdx_;
    int sizeMode_;
    float animPhase_;
    float flashTimers_[6];
    float stepGlow_[16];
    float vuLevel_;
};

#endif
