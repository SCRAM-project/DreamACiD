#include "DreamACiD_View.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <altivec.h>
#undef bool

extern "C" __attribute__((visibility("default"))) ComponentResult DreamACiD_ViewEntry(ComponentParameters *params, DreamACiD_View *obj) {
    return ComponentEntryPoint<DreamACiD_View>::Dispatch(params, obj);
}

struct PpcSkin {
    const char* name;
    float bgR, bgG, bgB;
    float cardR, cardG, cardB;
    float brdR, brdG, brdB;
    float lblR, lblG, lblB;
    float accR, accG, accB;
    float boxR, boxG, boxB;
    float txtR, txtG, txtB;
    float trR, trG, trB;
    bool isAmiga;
    bool isRus;
};
static const PpcSkin kPpcSkins[11] = {
    { "DARK",       0.08f,0.085f,0.10f, 0.10f,0.11f,0.13f, 0.22f,0.24f,0.28f, 0.90f,0.92f,0.95f, 1.00f,0.47f,0.20f, 0.08f,0.09f,0.11f, 0.95f,0.96f,0.98f, 1.00f,0.40f,0.00f, false, false },
    { "AMIGA",      0.56f,0.57f,0.60f,  0.65f,0.66f,0.69f, 0.95f,0.96f,0.98f, 0.04f,0.05f,0.07f, 0.55f,0.11f,0.00f, 0.04f,0.05f,0.06f, 0.22f,1.00f,0.08f, 0.22f,1.00f,0.08f, true,  false },
    { "RUS",        0.08f,0.085f,0.10f, 0.95f,0.96f,0.98f, 0.50f,0.54f,0.60f, 0.03f,0.04f,0.06f, 0.03f,0.04f,0.06f, 1.00f,1.00f,1.00f, 0.04f,0.05f,0.08f, 1.00f,0.40f,0.00f, false, true  },
    { "303 SILVER", 0.72f,0.74f,0.77f,  0.81f,0.83f,0.86f, 0.29f,0.31f,0.35f, 0.07f,0.08f,0.10f, 0.70f,0.21f,0.00f, 0.07f,0.08f,0.09f, 1.00f,0.69f,0.00f, 1.00f,0.69f,0.00f, false, false },
    { "ACID UV",    0.05f,0.03f,0.11f,  0.09f,0.05f,0.18f, 0.42f,0.13f,0.66f, 0.91f,0.84f,1.00f, 0.00f,1.00f,0.61f, 0.04f,0.02f,0.08f, 0.00f,1.00f,0.61f, 0.00f,1.00f,0.61f, false, false },
    { "SOVIET",     0.11f,0.13f,0.11f,  0.16f,0.18f,0.15f, 0.35f,0.40f,0.34f, 0.82f,0.87f,0.78f, 1.00f,0.67f,0.17f, 0.04f,0.07f,0.04f, 0.36f,1.00f,0.42f, 0.36f,1.00f,0.42f, false, false },
    { "CYBER 2077", 0.04f,0.05f,0.06f,  0.07f,0.08f,0.11f, 0.99f,0.93f,0.04f, 0.89f,0.91f,0.94f, 0.99f,0.93f,0.04f, 0.04f,0.04f,0.06f, 0.99f,0.93f,0.04f, 0.00f,0.94f,1.00f, false, false },
    { "TR-909",     0.76f,0.74f,0.69f,  0.85f,0.84f,0.78f, 0.36f,0.35f,0.31f, 0.10f,0.10f,0.09f, 0.85f,0.31f,0.00f, 0.11f,0.11f,0.09f, 1.00f,0.47f,0.13f, 1.00f,0.40f,0.00f, false, false },
    { "MS-DOS",     0.00f,0.00f,0.40f,  0.00f,0.00f,0.52f, 0.00f,0.67f,0.67f, 0.33f,1.00f,1.00f, 1.00f,1.00f,0.33f, 0.00f,0.00f,0.27f, 1.00f,1.00f,0.33f, 0.33f,1.00f,1.00f, false, false },
    { "GAMEBOY",    0.42f,0.55f,0.06f,  0.55f,0.67f,0.06f, 0.06f,0.22f,0.06f, 0.06f,0.22f,0.06f, 0.19f,0.38f,0.19f, 0.06f,0.22f,0.06f, 0.61f,0.74f,0.06f, 0.61f,0.74f,0.06f, false, false },
    { "SYNTHWAVE",  0.07f,0.03f,0.14f,  0.11f,0.05f,0.22f, 1.00f,0.16f,0.52f, 0.99f,0.91f,0.95f, 0.00f,0.96f,0.83f, 0.05f,0.02f,0.10f, 0.00f,0.96f,0.83f, 1.00f,0.16f,0.52f, false, false }
};
static const float kVirtW = 984.0f;
static const float kVirtH = 640.0f;
static const int   kWinW  = 860;
static const int   kWinH  = 560;

static void GetLocalVirtualMouse(ControlRef target, float& outX, float& outY) {
    WindowRef win = GetControlOwner(target);
    GrafPtr savePort = NULL;
    GetPort(&savePort);
    SetPortWindowPort(win);
    Point pt;
    GetGlobalMouse(&pt);
    GlobalToLocal(&pt);
    if (savePort) SetPort(savePort);

    Rect cb = {0,0,0,0};
    GetControlBounds(target, &cb);
    float w = static_cast<float>(cb.right - cb.left);
    float h = static_cast<float>(cb.bottom - cb.top);
    if (w < 10.0f) w = static_cast<float>(kWinW);
    if (h < 10.0f) h = static_cast<float>(kWinH);

    outX = (static_cast<float>(pt.h - cb.left) * kVirtW) / w;
    outY = (static_cast<float>(pt.v - cb.top)  * kVirtH) / h;
}

pascal OSStatus CanvasDrawHandler(EventHandlerCallRef, EventRef inEvent, void* inUserData) {
    DreamACiD_View* view = reinterpret_cast<DreamACiD_View*>(inUserData);
    ControlRef target = NULL;
    GetEventParameter(inEvent, kEventParamDirectObject, typeControlRef, NULL, sizeof(target), NULL, &target);
    if (!view || !target) return noErr;

    CGContextRef ctx = NULL;
    GetEventParameter(inEvent, kEventParamCGContextRef, typeCGContextRef, NULL, sizeof(ctx), NULL, &ctx);
    if (ctx) {
        HIRect bounds;
        HIViewGetBounds(target, &bounds);
        float w = (bounds.size.width > 10.0f) ? bounds.size.width : static_cast<float>(kWinW);
        float h = (bounds.size.height > 10.0f) ? bounds.size.height : static_cast<float>(kWinH);
        CGContextSaveGState(ctx);
        CGContextScaleCTM(ctx, w / kVirtW, h / kVirtH);
        view->Draw(ctx, static_cast<int>(kVirtW), static_cast<int>(kVirtH));
        CGContextRestoreGState(ctx);
    } else {
        WindowRef win = GetControlOwner(target);
        CGrafPtr port = GetWindowPort(win);
        Rect cBounds, pBounds;
        GetControlBounds(target, &cBounds);
        GetPortBounds(port, &pBounds);
        float w = static_cast<float>(cBounds.right - cBounds.left);
        float h = static_cast<float>(cBounds.bottom - cBounds.top);
        if (w < 10.0f) w = static_cast<float>(kWinW);
        if (h < 10.0f) h = static_cast<float>(kWinH);
        if (QDBeginCGContext(port, &ctx) == noErr && ctx) {
            CGContextSaveGState(ctx);
            float winH = static_cast<float>(pBounds.bottom - pBounds.top);
            CGContextTranslateCTM(ctx, static_cast<float>(cBounds.left), winH - static_cast<float>(cBounds.top));
            CGContextScaleCTM(ctx, w / kVirtW, -(h / kVirtH));
            view->Draw(ctx, static_cast<int>(kVirtW), static_cast<int>(kVirtH));
            CGContextRestoreGState(ctx);
            CGContextSynchronize(ctx);
            QDEndCGContext(port, &ctx);
        }
    }
    return noErr;
}

pascal ControlPartCode PaneHitTestProc(ControlRef, Point) {
    return kControlIndicatorPart;
}

pascal ControlPartCode PaneTrackingProc(ControlRef inControl, Point, ControlActionUPP) {
    DreamACiD_View* view = reinterpret_cast<DreamACiD_View*>(GetControlReference(inControl));
    if (!view) return kControlNoPart;

    float lx = 0.0f, ly = 0.0f;
    GetLocalVirtualMouse(inControl, lx, ly);

    bool rightClick = (GetCurrentKeyModifiers() & controlKey) != 0;
    view->HandleMouseDown(lx, ly, rightClick);
    Draw1Control(inControl);

    MouseTrackingResult res = kMouseTrackingMouseDown;
    Point dummy;
    while (res != kMouseTrackingMouseUp) {
        TrackMouseLocation(NULL, &dummy, &res);
        if (res == kMouseTrackingMouseDragged || res == kMouseTrackingMouseMoved) {
            GetLocalVirtualMouse(inControl, lx, ly);
            view->HandleMouseDrag(lx, ly);
            Draw1Control(inControl);
        }
    }
    view->HandleMouseUp();
    Draw1Control(inControl);
    return kControlIndicatorPart;
}

pascal OSStatus CanvasMouseHandler(EventHandlerCallRef, EventRef inEvent, void* inUserData) {
    DreamACiD_View* view = reinterpret_cast<DreamACiD_View*>(inUserData);
    if (!view) return eventNotHandledErr;

    ControlRef target = NULL;
    GetEventParameter(inEvent, kEventParamDirectObject, typeControlRef, NULL, sizeof(target), NULL, &target);
    UInt32 kind = GetEventKind(inEvent);

    if (kind == kEventControlHitTest) {
        ControlPartCode part = kControlIndicatorPart;
        SetEventParameter(inEvent, kEventParamControlPart, typeControlPartCode, sizeof(part), &part);
        return noErr;
    }

    if (kind == kEventControlClick && target) {
        EventMouseButton btn = kEventMouseButtonPrimary;
        GetEventParameter(inEvent, kEventParamMouseButton, typeMouseButton, NULL, sizeof(btn), NULL, &btn);
        float lx = 0.0f, ly = 0.0f;
        GetLocalVirtualMouse(target, lx, ly);
        view->HandleMouseDown(lx, ly, btn == kEventMouseButtonSecondary || (GetCurrentKeyModifiers() & controlKey) != 0);
        Draw1Control(target);

        MouseTrackingResult res = kMouseTrackingMouseDown;
        Point dummy;
        while (res != kMouseTrackingMouseUp) {
            TrackMouseLocation(NULL, &dummy, &res);
            if (res == kMouseTrackingMouseDragged || res == kMouseTrackingMouseMoved) {
                GetLocalVirtualMouse(target, lx, ly);
                view->HandleMouseDrag(lx, ly);
                Draw1Control(target);
            }
        }
        view->HandleMouseUp();
        Draw1Control(target);
        return noErr;
    }
    return eventNotHandledErr;
}

pascal void ViewTimerCallback(EventLoopTimerRef, void* inUserData) {
    DreamACiD_View* view = reinterpret_cast<DreamACiD_View*>(inUserData);
    if (view) view->OnTimer();
}

DreamACiD_View::DreamACiD_View(AudioUnitCarbonView auv)
    : AUCarbonViewBase(auv), auPtr_(NULL), canvasView_(NULL), timerRef_(NULL),
      artImage_(NULL), morphedImage_(NULL), srcPixels_(NULL), dstPixels_(NULL), activeKnob_(-1), draggingLen_(false), dragStartY_(0.0f), dragStartNorm_(0.0f),
      currentPage_(0), skinMode_(0), presetIdx_(0), sizeMode_(0), animPhase_(0.0f), vuLevel_(0.0f) {
    for (int i = 0; i < 6; ++i) flashTimers_[i] = 0.0f;
    for (int i = 0; i < 16; ++i) stepGlow_[i] = 0.0f;
    {
        const char* home = std::getenv("HOME");
        if (home) {
            char sp[512];
            std::snprintf(sp, sizeof(sp), "%s/Library/Preferences/com.scram.dreamacid.skin", home);
            std::FILE* f = std::fopen(sp, "r");
            if (f) {
                int saved = 0;
                if (std::fscanf(f, "%d", &saved) == 1 && saved >= 0 && saved < 11) skinMode_ = saved;
                std::fclose(f);
            }
        }
    }
    BuildLayout();
}

DreamACiD_View::~DreamACiD_View() {
    if (timerRef_) RemoveEventLoopTimer(timerRef_);
    if (morphedImage_) CGImageRelease(morphedImage_);
    if (artImage_) CGImageRelease(artImage_);
    if (srcPixels_) std::free(srcPixels_);
    if (dstPixels_) std::free(dstPixels_);
}

void DreamACiD_View::ExportMidiPattern() {
    if (!auPtr_) return;
    const td3mo_ppc::SequencerEngine& seq = auPtr_->GetSequencer();
    const char* home = std::getenv("HOME");
    if (!home) return;

    const char* rawName = td3mo_ppc::SequencerEngine::getFactoryPreset(presetIdx_).name;
    char safeName[48];
    int j = 0;
    for (int i = 0; rawName[i] != 0 && j < 40; ++i) {
        unsigned char c = static_cast<unsigned char>(rawName[i]);
        if ((c >= 65 && c <= 90) || (c >= 97 && c <= 122) || (c >= 48 && c <= 57))
            safeName[j++] = static_cast<char>(c);
        else if (c == 32 || c == 45)
            safeName[j++] = 95;
    }
    safeName[j] = 0;
    if (j == 0) std::strcpy(safeName, "Pattern");

    char path[512];
    std::snprintf(path, sizeof(path), "%s/Desktop/DreamACiD_%s.mid", home, safeName);

    int numSteps = 16;
    for (int s = 16; s < 64; ++s) {
        if (seq.steps_[s].gate) {
            if (s >= 48) numSteps = 64;
            else if (s >= 32 && numSteps < 48) numSteps = 48;
            else if (numSteps < 32) numSteps = 32;
        }
    }

    unsigned char trk[2048]; int trkLen = 0;
    trk[trkLen++] = (0x00); trk[trkLen++] = (0xFF); trk[trkLen++] = (0x51); trk[trkLen++] = (0x03);
    trk[trkLen++] = (0x06); trk[trkLen++] = (0xC8); trk[trkLen++] = (0x1C);

    int pendingDelta = 0;
    int activeNote = -1;
    int noteRemTicks = 0;
    const int stepTicks = 24;

    for (int s = 0; s < numSteps; ++s) {
        const td3mo_ppc::SeqStep& st = seq.steps_[s];
        for (int t = 0; t < stepTicks; ++t) {
            if (t == 0 && st.gate) {
                int midiNote = td3mo_ppc::clampi(36 + st.note + st.octave * 12 + seq.transpose_, 12, 115);
                unsigned char vel = st.accent ? 118 : 84;
                if (pendingDelta >= 128) trk[trkLen++] = (static_cast<unsigned char>(0x80 | ((pendingDelta >> 7) & 0x7F)));
                trk[trkLen++] = (static_cast<unsigned char>(pendingDelta & 0x7F));
                trk[trkLen++] = (0x90);
                trk[trkLen++] = (static_cast<unsigned char>(midiNote));
                trk[trkLen++] = (vel);
                pendingDelta = 0;

                if (activeNote >= 0) {
                    trk[trkLen++] = (0x01);
                    trk[trkLen++] = (0x80);
                    trk[trkLen++] = (static_cast<unsigned char>(activeNote));
                    trk[trkLen++] = (0x00);
                    pendingDelta = 0;
                }
                activeNote = midiNote;
                noteRemTicks = st.slide ? (stepTicks + 2) : 13;
            }

            if (activeNote >= 0) {
                if (noteRemTicks <= 0) {
                    if (pendingDelta >= 128) trk[trkLen++] = (static_cast<unsigned char>(0x80 | ((pendingDelta >> 7) & 0x7F)));
                    trk[trkLen++] = (static_cast<unsigned char>(pendingDelta & 0x7F));
                    trk[trkLen++] = (0x80);
                    trk[trkLen++] = (static_cast<unsigned char>(activeNote));
                    trk[trkLen++] = (0x00);
                    pendingDelta = 0;
                    activeNote = -1;
                } else {
                    --noteRemTicks;
                }
            }
            ++pendingDelta;
        }
    }
    if (activeNote >= 0) {
        if (pendingDelta >= 128) trk[trkLen++] = (static_cast<unsigned char>(0x80 | ((pendingDelta >> 7) & 0x7F)));
        trk[trkLen++] = (static_cast<unsigned char>(pendingDelta & 0x7F));
        trk[trkLen++] = (0x80);
        trk[trkLen++] = (static_cast<unsigned char>(activeNote));
        trk[trkLen++] = (0x00);
        pendingDelta = 0;
    }
    trk[trkLen++] = (0x00); trk[trkLen++] = (0xFF); trk[trkLen++] = (0x2F); trk[trkLen++] = (0x00);

    std::FILE* f = std::fopen(path, "wb");
    if (f) {
        
        unsigned char hdr[22] = {
            77, 84, 104, 100, 0,0,0,6, 0,0, 0,1, 0,96,
            77, 84, 114, 107,
            static_cast<unsigned char>((trkLen >> 24) & 0xFF),
            static_cast<unsigned char>((trkLen >> 16) & 0xFF),
            static_cast<unsigned char>((trkLen >> 8) & 0xFF),
            static_cast<unsigned char>(trkLen & 0xFF)
        };
        std::fwrite(hdr, 1, 22, f);
        std::fwrite(trk, 1, trkLen, f);
        std::fclose(f);
        flashTimers_[5] = 1.0f;
    }
}

void DreamACiD_View::ApplyWindowSize() {
    static const int kWidths[3]  = { 860, 774, 688 };
    static const int kHeights[3] = { 560, 504, 448 };
    const int targetW = kWidths[sizeMode_ % 3];
    const int targetH = kHeights[sizeMode_ % 3];

    if (mCarbonPane) {
        WindowRef win = GetControlOwner(mCarbonPane);
        Rect oldCtrl = {0,0,0,0};
        GetControlBounds(mCarbonPane, &oldCtrl);
        int oldW = oldCtrl.right - oldCtrl.left;
        int oldH = oldCtrl.bottom - oldCtrl.top;

        SizeControl(mCarbonPane, static_cast<short>(targetW), static_cast<short>(targetH));
        mBottomRight.h = static_cast<short>(mXOffset + targetW);
        mBottomRight.v = static_cast<short>(mYOffset + targetH);

        if (win && oldW > 10 && oldH > 10) {
            Rect wBounds = {0,0,0,0};
            GetWindowBounds(win, kWindowContentRgn, &wBounds);
            int padW = (wBounds.right - wBounds.left) - oldW;
            int padH = (wBounds.bottom - wBounds.top) - oldH;
            if (padW < 0) padW = 0;
            if (padH < 0) padH = 0;
            SizeWindow(win, static_cast<short>(targetW + padW), static_cast<short>(targetH + padH), true);
        }
        if (IsCompositWindow()) HIViewSetNeedsDisplay(mCarbonPane, true);
        else Draw1Control(mCarbonPane);
    }
}

static const int kMorphW = 128;
static const int kMorphH = 256;

void DreamACiD_View::LoadArtImage() {
    CFBundleRef bundle = CFBundleGetBundleWithIdentifier(CFSTR("com.scram.td3mo.audiounit"));
    if (!bundle) return;
    CFURLRef url = CFBundleCopyResourceURL(bundle, CFSTR("LSD"), CFSTR("jpg"), NULL);
    if (!url) return;
    CGImageSourceRef src = CGImageSourceCreateWithURL(url, NULL);
    if (src) {
        artImage_ = CGImageSourceCreateImageAtIndex(src, 0, NULL);
        CFRelease(src);
    }
    CFRelease(url);

    if (artImage_) {
        srcPixels_ = static_cast<unsigned int*>(std::malloc(kMorphW * kMorphH * sizeof(unsigned int)));
        dstPixels_ = static_cast<unsigned int*>(std::malloc(kMorphW * kMorphH * sizeof(unsigned int)));
        if (srcPixels_ && dstPixels_) {
            std::memset(srcPixels_, 0, kMorphW * kMorphH * sizeof(unsigned int));
            CGColorSpaceRef cs = CGColorSpaceCreateDeviceRGB();
            CGContextRef bmp = CGBitmapContextCreate(srcPixels_, kMorphW, kMorphH, 8, kMorphW * 4, cs,
                                                     kCGImageAlphaNoneSkipFirst | kCGBitmapByteOrder32Big);
            if (bmp) {
                CGContextDrawImage(bmp, CGRectMake(0, 0, kMorphW, kMorphH), artImage_);
                CGContextRelease(bmp);
            }
            CGColorSpaceRelease(cs);
            std::memcpy(dstPixels_, srcPixels_, kMorphW * kMorphH * sizeof(unsigned int));
        }
    }
}

void DreamACiD_View::UpdateMorphedArt() {
    if (!srcPixels_ || !dstPixels_) return;

    const float energy = 0.35f + vuLevel_ * 1.45f;
    const float t1 = animPhase_;
    const float t2 = animPhase_ * 1.7f;

    int waveX[kMorphW];
    int waveY[kMorphH];
    for (int x = 0; x < kMorphW; ++x) {
        waveX[x] = static_cast<int>((std::sin(t1 + x * 0.085f) + 0.45f * std::cos(t2 * 1.3f - x * 0.14f)) * (6.2f * energy));
    }
    for (int y = 0; y < kMorphH; ++y) {
        waveY[y] = static_cast<int>((std::cos(t2 + y * 0.055f) + 0.45f * std::sin(t1 * 1.2f + y * 0.09f)) * (7.2f * energy));
    }

    // Oldschool Amiga Copper / AltiVec SIMD color cycling + plasma warp (4 pixels per vector op)
    const unsigned char cShiftR = static_cast<unsigned char>((0.5f + 0.5f * std::sin(t1 * 1.3f)) * 42.0f * vuLevel_);
    const unsigned char cShiftG = static_cast<unsigned char>((0.5f + 0.5f * std::sin(t1 * 0.9f + 2.1f)) * 34.0f * vuLevel_);
    const unsigned char cShiftB = static_cast<unsigned char>((0.5f + 0.5f * std::cos(t1 * 1.5f + 4.2f)) * 48.0f * vuLevel_);

    const vector unsigned char vAdd = (vector unsigned char){
        0, cShiftR, cShiftG, cShiftB,
        0, cShiftR, cShiftG, cShiftB,
        0, cShiftR, cShiftG, cShiftB,
        0, cShiftR, cShiftG, cShiftB
    };
    const unsigned char dim = static_cast<unsigned char>((1.0f - vuLevel_) * 18.0f);
    const vector unsigned char vSub = (vector unsigned char){
        0, dim, dim, dim,
        0, dim, dim, dim,
        0, dim, dim, dim,
        0, dim, dim, dim
    };

    for (int y = 0; y < kMorphH; ++y) {
        const int wy = waveY[y];
        unsigned int* rowOut = dstPixels_ + y * kMorphW;
        for (int x = 0; x < kMorphW; x += 4) {
            unsigned int tmp[4] __attribute__((aligned(16)));
            for (int k = 0; k < 4; ++k) {
                int sx = (x + k + wy + waveX[(x + k + y) & (kMorphW - 1)]) & (kMorphW - 1);
                int sy = (y + waveX[x + k] + (wy >> 1)) & (kMorphH - 1);
                tmp[k] = srcPixels_[sy * kMorphW + sx];
            }
            vector unsigned char vPix = vec_ld(0, reinterpret_cast<unsigned char*>(tmp));
            vPix = vec_subs(vPix, vSub);
            vPix = vec_adds(vPix, vAdd);
            vec_st(vPix, 0, reinterpret_cast<unsigned char*>(rowOut + x));
        }
    }

    if (morphedImage_) {
        CGImageRelease(morphedImage_);
        morphedImage_ = NULL;
    }
    CGDataProviderRef prov = CGDataProviderCreateWithData(NULL, dstPixels_, kMorphW * kMorphH * 4, NULL);
    if (prov) {
        CGColorSpaceRef cs = CGColorSpaceCreateDeviceRGB();
        morphedImage_ = CGImageCreate(kMorphW, kMorphH, 8, 32, kMorphW * 4, cs,
                                      kCGImageAlphaNoneSkipFirst | kCGBitmapByteOrder32Big,
                                      prov, NULL, true, kCGRenderingIntentDefault);
        CGColorSpaceRelease(cs);
        CGDataProviderRelease(prov);
    }
}

void DreamACiD_View::BuildLayout() {
    const float rx = 204.0f;
    const float colW = 100.0f;

    // Row 1: 7 knobs (indices 0..6)
    const int r1Ids[7] = { kParam_Cutoff, kParam_Resonance, kParam_EnvMod, kParam_NormDecay, kParam_AccDecay, kParam_AccentAmt, kParam_AccResBoost };
    const char* r1Names[7] = { "CUTOFF", "RESONANCE", "ENV MOD", "NORM DECAY", "ACC DECAY", "ACCENT", "ACC RES" };
    for (int i = 0; i < 7; ++i) {
        knobs_[i].paramID = r1Ids[i];
        knobs_[i].title = r1Names[i];
        knobs_[i].x = rx + 36.0f + i * colW;
        knobs_[i].y = 66.0f;
        knobs_[i].w = 78.0f;
        knobs_[i].h = 78.0f;
        knobs_[i].isAccent = (i != 3);
    }

    // Row 2: 7 knobs (indices 7..13)
    const int r2Ids[7] = { kParam_SlideTime, kParam_SubLevel, kParam_FilterFM, kParam_Muffler, kParam_Drive, kParam_Tone, kParam_MasterVol };
    const char* r2Names[7] = { "SLIDE TIME", "SUB LEVEL", "FILTER FM", "MUFFLER", "OVERDRIVE", "TONE", "VOLUME" };
    for (int i = 0; i < 7; ++i) {
        knobs_[7 + i].paramID = r2Ids[i];
        knobs_[7 + i].title = r2Names[i];
        knobs_[7 + i].x = rx + 36.0f + i * colW;
        knobs_[7 + i].y = 176.0f;
        knobs_[7 + i].w = 78.0f;
        knobs_[7 + i].h = 78.0f;
        knobs_[7 + i].isAccent = (i >= 1 && i <= 4);
    }

    // Row 3: Dual VCO + LFO + 3 Mod Slots (indices 14..21)
    const int r3Ids[8] = { kParam_Osc2Level, kParam_Osc2Semi, kParam_Osc2Fine, kParam_Osc2Ring, kParam_LfoRate, kParam_ModAmt1, kParam_ModAmt2, kParam_ModAmt3 };
    const char* r3Names[8] = { "OSC2 MIX", "OSC2 SEMI", "OSC2 FINE", "RING 2->1", "LFO RATE", "MOD 1", "MOD 2", "MOD 3" };
    for (int i = 0; i < 8; ++i) {
        knobs_[14 + i].paramID = r3Ids[i];
        knobs_[14 + i].title = r3Names[i];
        knobs_[14 + i].x = rx + 30.0f + i * 88.0f;
        knobs_[14 + i].y = 286.0f;
        knobs_[14 + i].w = 66.0f;
        knobs_[14 + i].h = 66.0f;
        knobs_[14 + i].isAccent = (i == 0 || i == 3 || i == 4);
    }

    // Row 4: Stereo BBD Chorus & Tape Delay (indices 22..25)
    const int r4Ids[6] = { kParam_ChorusMix, kParam_ChorusRate, kParam_DelayMix, kParam_DelayFb, kParam_ReverbMix, kParam_ReverbSize };
    const char* r4Names[6] = { "CHORUS MIX", "CHORUS RATE", "DELAY MIX", "DELAY FB", "REV MIX", "REV SIZE" };
    const float r4X[6] = { rx + 36.0f, rx + 136.0f, rx + 236.0f, rx + 436.0f, rx + 536.0f, rx + 636.0f };
    for (int i = 0; i < 6; ++i) {
        knobs_[22 + i].paramID = r4Ids[i];
        knobs_[22 + i].title = r4Names[i];
        knobs_[22 + i].x = r4X[i];
        knobs_[22 + i].y = 376.0f;
        knobs_[22 + i].w = 68.0f;
        knobs_[22 + i].h = 68.0f;
        knobs_[22 + i].isAccent = (i == 0 || i == 2 || i == 4);
    }
}

OSStatus DreamACiD_View::CreateUI(Float32 inXOffset, Float32 inYOffset) {
    UInt32 propSize = sizeof(DreamACiD_AU*);
    AudioUnitGetProperty(GetEditAudioUnit(), 'DrAc', kAudioUnitScope_Global, 0, &auPtr_, &propSize);
    if (auPtr_) presetIdx_ = auPtr_->GetCurrentPreset();
    LoadArtImage();

    Rect bounds;
    bounds.left   = static_cast<short>(inXOffset);
    bounds.top    = static_cast<short>(inYOffset);
    bounds.right  = bounds.left + kWinW;
    bounds.bottom = bounds.top + kWinH;

    canvasView_ = mCarbonPane;
    mBottomRight.h = static_cast<short>(inXOffset + kWinW);
    mBottomRight.v = static_cast<short>(inYOffset + kWinH);
    SizeControl(mCarbonPane, kWinW, kWinH);

    static const EventTypeSpec drawEvents[]  = { { kEventClassControl, kEventControlDraw } };
    static const EventTypeSpec mouseEvents[] = {
        { kEventClassControl, kEventControlHitTest },
        { kEventClassControl, kEventControlClick },
        { kEventClassControl, kEventControlTrack }
    };
    SetControlReference(mCarbonPane, reinterpret_cast<SInt32>(this));
    ControlUserPaneHitTestUPP hitUPP = NewControlUserPaneHitTestUPP(PaneHitTestProc);
    ControlUserPaneTrackingUPP trackUPP = NewControlUserPaneTrackingUPP(PaneTrackingProc);
    SetControlData(mCarbonPane, kControlEntireControl, kControlUserPaneHitTestProcTag, sizeof(hitUPP), &hitUPP);
    SetControlData(mCarbonPane, kControlEntireControl, kControlUserPaneTrackingProcTag, sizeof(trackUPP), &trackUPP);
    InstallControlEventHandler(mCarbonPane, NewEventHandlerUPP(CanvasDrawHandler), 1, drawEvents, this, NULL);
    InstallControlEventHandler(mCarbonPane, NewEventHandlerUPP(CanvasMouseHandler), 3, mouseEvents, this, NULL);

    InstallEventLoopTimer(GetMainEventLoop(), 0.018, 0.018, NewEventLoopTimerUPP(ViewTimerCallback), this, &timerRef_);
    if (IsCompositWindow()) HIViewSetNeedsDisplay(mCarbonPane, true);
    else Draw1Control(mCarbonPane);
    return noErr;
}

float DreamACiD_View::GetParamNorm(int paramID) const {
    AudioUnitParameterInfo info;
    UInt32 sz = sizeof(info);
    if (AudioUnitGetProperty(GetEditAudioUnit(), kAudioUnitProperty_ParameterInfo,
                             kAudioUnitScope_Global, paramID, &info, &sz) != noErr) return 0.0f;
    Float32 val = 0.0f;
    AudioUnitGetParameter(GetEditAudioUnit(), paramID, kAudioUnitScope_Global, 0, &val);
    const float span = info.maxValue - info.minValue;
    return (span > 0.0f) ? td3mo_ppc::clampf((val - info.minValue) / span, 0.0f, 1.0f) : 0.0f;
}

void DreamACiD_View::SetParamNorm(int paramID, float norm) {
    AudioUnitParameterInfo info;
    UInt32 sz = sizeof(info);
    if (AudioUnitGetProperty(GetEditAudioUnit(), kAudioUnitProperty_ParameterInfo,
                             kAudioUnitScope_Global, paramID, &info, &sz) != noErr) return;
    norm = td3mo_ppc::clampf(norm, 0.0f, 1.0f);
    const Float32 val = info.minValue + norm * (info.maxValue - info.minValue);
    AudioUnitSetParameter(GetEditAudioUnit(), paramID, kAudioUnitScope_Global, 0, val, 0);
}

static void DrawBox(CGContextRef ctx, float x, float y, float w, float h, float r, float g, float b, float a) {
    CGContextSetRGBFillColor(ctx, r, g, b, a);
    CGContextFillRect(ctx, CGRectMake(x, y, w, h));
}

static void DrawBorder(CGContextRef ctx, float x, float y, float w, float h, float r, float g, float b, float a, float lw) {
    CGContextSetRGBStrokeColor(ctx, r, g, b, a);
    CGContextSetLineWidth(ctx, lw);
    CGContextStrokeRect(ctx, CGRectMake(x, y, w, h));
}

static void DrawLabel(CGContextRef ctx, const char* text, float x, float y, float size, float r, float g, float b) {
    CGContextSetRGBFillColor(ctx, r, g, b, 1.0f);
    CGContextSelectFont(ctx, "Helvetica-Bold", size, kCGEncodingMacRoman);
    CGContextSetTextMatrix(ctx, CGAffineTransformMakeScale(1.0f, -1.0f));
    CGContextShowTextAtPoint(ctx, x, y + size, text, std::strlen(text));
}

void DreamACiD_View::Draw(CGContextRef ctx, int width, int height) {
    const PpcSkin& th = kPpcSkins[skinMode_ % 11];
    DrawBox(ctx, 0, 0, float(width), float(height), th.bgR, th.bgG, th.bgB, 1.0f);

    DrawBox(ctx, 8, 8, 188, 434, 0.05f, 0.05f, 0.06f, 1.0f);
    if (artImage_) {
        CGContextSaveGState(ctx);
        CGContextTranslateCTM(ctx, 10, 440);
        CGContextScaleCTM(ctx, 1.0f, -1.0f);
        CGContextSetInterpolationQuality(ctx, kCGInterpolationNone);
        CGContextDrawImage(ctx, CGRectMake(0, 0, 184, 430), morphedImage_ ? morphedImage_ : artImage_);
        CGContextRestoreGState(ctx);
    }
    DrawBorder(ctx, 8, 8, 188, 434, th.brdR, th.brdG, th.brdB, 1.0f, 1.5f);

    DrawBox(ctx, 8, 448, 188, 184, 0.03f, 0.04f, 0.03f, 1.0f);
    DrawBorder(ctx, 8, 448, 188, 184, th.trR, th.trG, th.trB, 1.0f, 1.5f);
    DrawLabel(ctx, "PAULA // CRT SCOPE", 14, 452, 9.0f, th.trR, th.trG, th.trB);
    for (int gx = 1; gx < 6; ++gx) {
        DrawBox(ctx, 8.0f + gx * (188.0f / 6.0f), 468.0f, 1.0f, 158.0f, th.trR * 0.25f, th.trG * 0.25f, th.trB * 0.25f, 0.6f);
    }
    for (int gy = 1; gy < 4; ++gy) {
        DrawBox(ctx, 12.0f, 468.0f + gy * (158.0f / 4.0f), 180.0f, 1.0f, th.trR * 0.25f, th.trG * 0.25f, th.trB * 0.25f, 0.6f);
    }
    if (auPtr_) {
        CGContextSetRGBStrokeColor(ctx, th.trR, th.trG, th.trB, 1.0f);
        CGContextSetLineWidth(ctx, 1.6f);
        const int wp = auPtr_->scopePos_;
        for (int i = 0; i < 64; ++i) {
            float s = td3mo_ppc::clampf(auPtr_->scopeBuf_[(wp - 64 + i) & 63], -1.2f, 1.2f);
            float px = 12.0f + (float(i) / 63.0f) * 180.0f;
            float py = 547.0f - s * 66.0f;
            if (i == 0) CGContextMoveToPoint(ctx, px, py);
            else        CGContextAddLineToPoint(ctx, px, py);
        }
        CGContextStrokePath(ctx);
    }

    DrawBox(ctx, 11, 14, 182, 44, 0.04f, 0.045f, 0.06f, 0.86f);
    DrawBorder(ctx, 11, 14, 182, 44, th.trR, th.trG, th.trB, 0.9f, 1.2f);
    DrawLabel(ctx, "Dream ACiD v4.4 PPC", 14, 18, 14.5f, 1.0f, 1.0f, 1.0f);
    DrawLabel(ctx, "sCRAM pROJECT (c) 2027", 14, 38, 9.0f, th.trR, th.trG, th.trB);

    const float rx = 202.0f;
    const float rw = 774.0f;
    if (th.isRus) {
        DrawBox(ctx, rx, 8.0f,   rw, 266.0f, 0.95f, 0.96f, 0.98f, 1.0f);
        DrawBox(ctx, rx, 274.0f, rw, 186.0f, 0.0f,  0.22f, 0.65f, 1.0f);
        DrawBox(ctx, rx, 460.0f, rw, 172.0f, 0.83f, 0.14f, 0.10f, 1.0f);
        DrawBorder(ctx, rx, 8.0f, rw, 624.0f, 0.50f, 0.54f, 0.60f, 1.0f, 1.8f);
    } else {
        DrawBox(ctx, rx, 8.0f, rw, 624.0f, th.bgR * 0.85f, th.bgG * 0.85f, th.bgB * 0.85f, 1.0f);
        const float secY[6] = { 10.0f, 52.0f, 162.0f, 272.0f, 362.0f, 458.0f };
        const float secH[6] = { 38.0f, 106.0f, 106.0f, 86.0f, 92.0f, 174.0f };
        for (int s = 0; s < 6; ++s) {
            if (s == 3) {
                DrawBox(ctx, rx + 4.0f, secY[s], 364.0f, secH[s], th.cardR, th.cardG, th.cardB, 1.0f);
                DrawBox(ctx, rx + 372.0f, secY[s], rw - 376.0f, secH[s], th.cardR, th.cardG, th.cardB, 1.0f);
                if (th.isAmiga) {
                    DrawBox(ctx, rx + 4.0f, secY[s], 364.0f, 2.0f, 0.95f, 0.96f, 0.98f, 1.0f);
                    DrawBox(ctx, rx + 4.0f, secY[s], 2.0f, secH[s], 0.95f, 0.96f, 0.98f, 1.0f);
                    DrawBox(ctx, rx + 4.0f, secY[s] + secH[s] - 2.0f, 364.0f, 2.0f, 0.21f, 0.22f, 0.25f, 1.0f);
                    DrawBox(ctx, rx + 366.0f, secY[s], 2.0f, secH[s], 0.21f, 0.22f, 0.25f, 1.0f);
                    DrawBox(ctx, rx + 372.0f, secY[s], rw - 376.0f, 2.0f, 0.95f, 0.96f, 0.98f, 1.0f);
                    DrawBox(ctx, rx + 372.0f, secY[s], 2.0f, secH[s], 0.95f, 0.96f, 0.98f, 1.0f);
                    DrawBox(ctx, rx + 372.0f, secY[s] + secH[s] - 2.0f, rw - 376.0f, 2.0f, 0.21f, 0.22f, 0.25f, 1.0f);
                    DrawBox(ctx, rx + rw - 6.0f, secY[s], 2.0f, secH[s], 0.21f, 0.22f, 0.25f, 1.0f);
                } else {
                    DrawBorder(ctx, rx + 4.0f, secY[s], 364.0f, secH[s], th.brdR, th.brdG, th.brdB, 0.85f, 1.2f);
                    DrawBorder(ctx, rx + 372.0f, secY[s], rw - 376.0f, secH[s], th.brdR, th.brdG, th.brdB, 0.85f, 1.2f);
                }
            } else {
                DrawBox(ctx, rx + 4.0f, secY[s], rw - 8.0f, secH[s], th.cardR, th.cardG, th.cardB, 1.0f);
                if (th.isAmiga) {
                    DrawBox(ctx, rx + 4.0f, secY[s], rw - 8.0f, 2.0f, 0.95f, 0.96f, 0.98f, 1.0f);
                    DrawBox(ctx, rx + 4.0f, secY[s], 2.0f, secH[s], 0.95f, 0.96f, 0.98f, 1.0f);
                    DrawBox(ctx, rx + 4.0f, secY[s] + secH[s] - 2.0f, rw - 8.0f, 2.0f, 0.21f, 0.22f, 0.25f, 1.0f);
                    DrawBox(ctx, rx + rw - 6.0f, secY[s], 2.0f, secH[s], 0.21f, 0.22f, 0.25f, 1.0f);
                } else {
                    DrawBorder(ctx, rx + 4.0f, secY[s], rw - 8.0f, secH[s], th.brdR, th.brdG, th.brdB, 0.85f, 1.2f);
                }
            }
        }
    }
    DrawBox(ctx, rx + 8, 16, 22, 26, 0.22f, 0.25f, 0.30f, 1.0f);
    DrawBorder(ctx, rx + 8, 16, 22, 26, 0.55f, 0.60f, 0.68f, 1.0f, 1.0f);
    DrawLabel(ctx, "<", rx + 14, 21, 12.0f, 1.0f, 0.80f, 0.20f);
    DrawBox(ctx, rx + 32, 16, 122, 26, 0.14f, 0.16f, 0.20f, 1.0f);
    DrawBorder(ctx, rx + 32, 16, 122, 26, 0.35f, 0.40f, 0.48f, 1.0f, 1.0f);
    DrawLabel(ctx, td3mo_ppc::SequencerEngine::getFactoryPreset(presetIdx_).name, rx + 37, 22, 10.0f, 1.0f, 1.0f, 1.0f);
    DrawBox(ctx, rx + 156, 16, 22, 26, 0.22f, 0.25f, 0.30f, 1.0f);
    DrawBorder(ctx, rx + 156, 16, 22, 26, 0.55f, 0.60f, 0.68f, 1.0f, 1.0f);
    DrawLabel(ctx, ">", rx + 163, 21, 12.0f, 1.0f, 0.80f, 0.20f);
    DrawBox(ctx, rx + 186, 16, 68, 26, flashTimers_[0] * 0.95f, 0.36f + flashTimers_[0] * 0.3f, 0.71f * (1.0f - flashTimers_[0]), 1.0f);
    DrawLabel(ctx, "MUTATE", rx + 196, 22, 11.0f, 1.0f, 1.0f, 1.0f);
    DrawBox(ctx, rx + 260, 16, 68, 26, 0.18f + flashTimers_[1] * 0.75f, 0.20f + flashTimers_[1] * 0.25f, 0.24f * (1.0f - flashTimers_[1]), 1.0f);
    DrawLabel(ctx, "RND SEQ", rx + 268, 22, 11.0f, 1.0f, 1.0f, 1.0f);
    DrawBox(ctx, rx + 334, 16, 68, 26, 0.80f + flashTimers_[2] * 0.20f, 0.26f + flashTimers_[2] * 0.55f, flashTimers_[2] * 0.2f, 1.0f);
    DrawLabel(ctx, "RND ALL", rx + 342, 22, 11.0f, 1.0f, 1.0f, 1.0f);
    DrawBox(ctx, rx + 408, 16, 56, 26, 0.17f + flashTimers_[3] * 0.75f, 0.30f + flashTimers_[3] * 0.30f, 0.37f * (1.0f - flashTimers_[3]), 1.0f);
    DrawLabel(ctx, "DUP16", rx + 416, 22, 11.0f, 1.0f, 1.0f, 1.0f);
    DrawBox(ctx, rx + 470, 16, 56, 26, 0.15f + flashTimers_[4] * 0.80f, 0.16f, 0.20f, 1.0f);
    DrawLabel(ctx, "CLEAR", rx + 478, 22, 11.0f, 1.0f, 1.0f, 1.0f);
    DrawBox(ctx, rx + 534, 16, 76, 26, 0.08f, 0.42f + flashTimers_[5] * 0.50f, 0.24f + flashTimers_[5] * 0.20f, 1.0f);
    DrawBorder(ctx, rx + 534, 16, 76, 26, 0.25f, 0.75f, 0.45f, 1.0f, 1.0f);
    DrawLabel(ctx, "EXP MID", rx + 544, 22, 10.5f, 1.0f, 1.0f, 1.0f);
    static const char* kSizeLabels[3] = { "100%", "90%", "80%" };
    DrawBox(ctx, rx + 644, 16, 56, 26, 0.16f, 0.18f, 0.22f, 1.0f);
    DrawLabel(ctx, kSizeLabels[sizeMode_ % 3], rx + 656, 22, 11.0f, 0.95f, 0.85f, 0.40f);
    DrawBox(ctx, rx + 704, 16, 48, 26, th.boxR, th.boxG, th.boxB, 1.0f);
    DrawBorder(ctx, rx + 704, 16, 48, 26, th.brdR, th.brdG, th.brdB, 1.0f, 1.0f);
    DrawLabel(ctx, th.name, rx + 706, 23, 7.5f, th.txtR, th.txtG, th.txtB);
    DrawBox(ctx, rx + 754, 16, 16, 26, flashTimers_[6] * 0.90f, 0.25f + flashTimers_[6] * 0.70f, 0.20f, 1.0f);
    DrawBorder(ctx, rx + 754, 16, 16, 26, 0.45f, 0.85f, 0.45f, 1.0f, 1.0f);
    DrawLabel(ctx, "S", rx + 758, 22, 9.5f, 1.0f, 1.0f, 1.0f);

    for (int i = 0; i < 28; ++i) {
        const KnobRect& k = knobs_[i];
        const float norm = GetParamNorm(k.paramID);
        const float cx = k.x + k.w * 0.5f;
        const float cy = k.y + k.h * 0.5f + 6.0f;
        const float rad = k.w * 0.36f;
        const bool rusDark = (th.isRus && i < 14);
        const float lr = rusDark ? 0.04f : (th.isRus ? 1.0f : (k.isAccent ? th.accR : th.lblR));
        const float lg = rusDark ? 0.05f : (th.isRus ? 1.0f : (k.isAccent ? th.accG : th.lblG));
        const float lb = rusDark ? 0.08f : (th.isRus ? 1.0f : (k.isAccent ? th.accB : th.lblB));
        DrawLabel(ctx, k.title, k.x + 4.0f, k.y - 8.0f, 9.5f, lr, lg, lb);

        CGContextSetRGBFillColor(ctx, 0.09f, 0.10f, 0.12f, 1.0f);
        CGContextFillEllipseInRect(ctx, CGRectMake(cx - rad, cy - rad, rad * 2.0f, rad * 2.0f));
        CGContextSetRGBStrokeColor(ctx, k.isAccent ? th.trR : 1.0f, k.isAccent ? th.trG : 0.75f, k.isAccent ? th.trB : 0.05f, 1.0f);
        CGContextSetLineWidth(ctx, 2.0f);
        CGContextStrokeEllipseInRect(ctx, CGRectMake(cx - rad, cy - rad, rad * 2.0f, rad * 2.0f));

        const float ang = (-2.35619f) + norm * 4.71238f;
        CGContextSetRGBStrokeColor(ctx, 1.0f, 1.0f, 1.0f, 1.0f);
        CGContextSetLineWidth(ctx, 2.5f);
        CGContextMoveToPoint(ctx, cx, cy);
        CGContextAddLineToPoint(ctx, cx + std::sin(ang) * (rad * 0.85f), cy - std::cos(ang) * (rad * 0.85f));
        CGContextStrokePath(ctx);

        char valBuf[16];
        std::snprintf(valBuf, sizeof(valBuf), "%.2f", norm);
        if (th.isRus && i >= 14) {
            DrawBox(ctx, cx - 22.0f, cy + rad + 3.0f, 44.0f, 13.0f, 0.08f, 0.09f, 0.11f, 1.0f);
            DrawLabel(ctx, valBuf, cx - 14.0f, cy + rad + 4.0f, 9.0f, 0.95f, 0.96f, 0.98f);
        } else {
            DrawBox(ctx, cx - 22.0f, cy + rad + 3.0f, 44.0f, 13.0f, th.boxR, th.boxG, th.boxB, 1.0f);
            DrawBorder(ctx, cx - 22.0f, cy + rad + 3.0f, 44.0f, 13.0f, th.brdR, th.brdG, th.brdB, 1.0f, 0.9f);
            DrawLabel(ctx, valBuf, cx - 14.0f, cy + rad + 4.0f, 9.0f, th.txtR, th.txtG, th.txtB);
        }
    }
    // Delay Time Division Readout
static const char* kDelayNames[8] = { "1/32", "1/16", "1/16D", "1/8", "1/8D", "1/4", "1/4D", "1/2" };
int dIdx = static_cast<int>(GetParamNorm(kParam_DelayTime) * 7.0f + 0.5f);
dIdx = td3mo_ppc::clampi(dIdx, 0, 7);
DrawLabel(ctx, "DELAY TIME", rx + 336.0f, 368.0f, 9.5f, th.lblR, th.lblG, th.lblB);
DrawBox(ctx, rx + 334.0f, 384.0f, 76.0f, 22.0f, th.boxR, th.boxG, th.boxB, 1.0f);
DrawLabel(ctx, kDelayNames[dIdx], rx + 352.0f, 389.0f, 10.5f, th.txtR, th.txtG, th.txtB);
// 16-Step Sequencer Grid
if (auPtr_) {
td3mo_ppc::SequencerEngine& seq = auPtr_->GetSequencer();
static const char* kNotes[12] = { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" };
DrawBox(ctx, rx + 8, 468, 76, 22, seq.seqRunning_ ? 0.0f : 0.16f, seq.seqRunning_ ? 0.60f : 0.17f, seq.seqRunning_ ? 0.26f : 0.20f, 1.0f);
DrawLabel(ctx, "RUN/STOP", rx + 16, 473, 10.0f, 1.0f, 1.0f, 1.0f);
DrawBox(ctx, rx + 90, 468, 76, 22, seq.hostSync_ ? 0.85f : 0.16f, seq.hostSync_ ? 0.28f : 0.17f, 0.0f, 1.0f);
DrawLabel(ctx, "HOST SYNC", rx + 98, 473, 10.0f, 1.0f, 1.0f, 1.0f);

DrawBox(ctx, rx + 172, 468, 64, 22, 0.06f, 0.07f, 0.09f, 1.0f);
DrawBorder(ctx, rx + 172, 468, 64, 22, 0.24f, 0.28f, 0.34f, 1.0f, 1.0f);
float lfoVal = auPtr_->GetSynth().getLfoOutput();
float lfoNorm = td3mo_ppc::clampf(0.5f + 0.5f * lfoVal, 0.0f, 1.0f);
DrawLabel(ctx, "LFO", rx + 175, 473, 8.5f, 0.70f, 0.75f, 0.82f);
DrawBox(ctx, rx + 195, 474, 37, 10, 0.12f, 0.14f, 0.18f, 1.0f);
DrawBox(ctx, rx + 195 + lfoNorm * 29.0f, 473, 8, 12, 0.0f, 0.75f, 1.0f, 1.0f);

static const char* kScaleNames[5] = { "PHRYGIAN", "LOCRIAN", "HIJAZ", "CHROM", "MINOR" };
const int scIdx = td3mo_ppc::clampi(seq.scaleIndex_, 0, 4);
DrawBox(ctx, rx + 240, 468, 84, 22, 0.14f, 0.17f, 0.24f, 1.0f);
DrawBorder(ctx, rx + 240, 468, 84, 22, 0.35f, 0.65f, 0.95f, 1.0f, 1.0f);
DrawLabel(ctx, kScaleNames[scIdx], rx + 246, 473, 8.8f, 0.95f, 0.96f, 1.0f);

{
    static const char* kSkipNames[3] = { "ODD", "ALL", "EVEN" };
    const int sk = td3mo_ppc::clampi(seq.stepSkipMode_, 0, 2);
    for (int m = 0; m < 3; ++m) {
        const float bx = rx + 328.0f + m * 29.0f;
        const bool active = (sk == m);
        DrawBox(ctx, bx, 468.0f, 28.0f, 22.0f,
                active ? ((m == 1) ? 0.16f : 0.90f) : 0.14f,
                active ? ((m == 1) ? 0.62f : 0.22f) : 0.15f,
                active ? ((m == 1) ? 0.56f : 0.26f) : 0.18f, 1.0f);
        DrawBorder(ctx, bx, 468.0f, 28.0f, 22.0f, 0.45f, 0.50f, 0.58f, 1.0f, 1.0f);
        DrawLabel(ctx, kSkipNames[m], bx + (m == 2 ? 3.0f : 5.0f), 473.0f, 8.2f, 1.0f, 1.0f, 1.0f);
    }
}
for (int p = 0; p < 4; ++p) {
const float px = rx + 420 + p * 44;
DrawBox(ctx, px, 468, 40, 22, (currentPage_ == p) ? 1.0f : 0.15f, (currentPage_ == p) ? 0.33f : 0.16f, 0.0f, 1.0f);
char pLbl[8];
std::snprintf(pLbl, sizeof(pLbl), "%d-%d", p * 16 + 1, (p + 1) * 16);
DrawLabel(ctx, pLbl, px + 6, 473, 9.5f, 1.0f, 1.0f, 1.0f);
}
{
const int patLen = td3mo_ppc::clampi(seq.patternLength_, 1, 64);
const float lx = rx + 600.0f, lw = 166.0f;
DrawBox(ctx, lx, 468.0f, lw, 22.0f, 0.07f, 0.08f, 0.10f, 1.0f);
DrawBox(ctx, lx + 1.0f, 469.0f, (lw - 2.0f) * (float(patLen) / 64.0f), 20.0f, 0.95f, 0.35f, 0.02f, 0.85f);
DrawBorder(ctx, lx, 468.0f, lw, 22.0f, 0.35f, 0.38f, 0.44f, 1.0f, 1.0f);
for (int d = 1; d < 4; ++d) DrawBox(ctx, lx + lw * (float(d) * 0.25f), 469.0f, 1.0f, 20.0f, 0.25f, 0.27f, 0.32f, 0.8f);
char lenStr[24];
std::snprintf(lenStr, sizeof(lenStr), "STEPS: %d/64", patLen);
DrawLabel(ctx, lenStr, lx + 42.0f, 473.0f, 9.5f, 1.0f, 1.0f, 1.0f);
}
const float stepW = (rw - 16.0f) / 16.0f;
for (int c = 0; c < 16; ++c) {
const int sIdx = currentPage_ * 16 + c;
const td3mo_ppc::SeqStep& st = seq.steps_[sIdx];
const float sx = rx + 8.0f + c * stepW + 2.0f;
const float sw = stepW - 4.0f;
const bool isCur = (sIdx == seq.currentStep_ && seq.seqRunning_);
const float glow = stepGlow_[c];
DrawBox(ctx, sx, 493, sw, 16, 0.08f + glow * 0.85f, 0.09f + glow * 0.32f, 0.11f, 1.0f);
if (glow > 0.05f) {
    DrawBorder(ctx, sx, 493, sw, 16, 1.0f, 0.78f, 0.15f, glow, 1.2f);
}
char idxStr[8];
std::snprintf(idxStr, sizeof(idxStr), "%d", sIdx + 1);
DrawLabel(ctx, idxStr, sx + sw * 0.30f, 495, 9.5f, isCur ? 1.0f : 0.9f, isCur ? 0.95f : 0.9f, isCur ? 0.2f : 0.9f);
// Note
DrawBox(ctx, sx, 512, sw, 22, 0.10f, 0.11f, 0.14f, 1.0f);
DrawLabel(ctx, kNotes[td3mo_ppc::clampi(st.note, 0, 11)], sx + 12, 517, 10.5f, 1.0f, 1.0f, 1.0f);
// Octave
DrawBox(ctx, sx, 538, sw, 20, 0.15f, 0.16f, 0.20f, 1.0f);
DrawLabel(ctx, st.octave > 0 ? "+1" : (st.octave < 0 ? "-1" : "0"), sx + 14, 542, 10.0f, 0.9f, 0.9f, 0.9f);
// Gate
const bool isSk = (seq.stepSkipMode_ == 0 && (sIdx % 2) == 0) || (seq.stepSkipMode_ == 2 && (sIdx % 2) == 1);
DrawBox(ctx, sx, 560, sw, 22, st.gate ? (isSk ? 0.28f : 0.0f) : 0.12f, st.gate ? (isSk ? 0.14f : 0.60f) : 0.13f, st.gate ? (isSk ? 0.16f : 0.26f) : 0.16f, 1.0f);
DrawLabel(ctx, (st.gate && isSk) ? "X" : "G", sx + 13, 564, 11.0f, 1.0f, 1.0f, 1.0f);
// Accent
DrawBox(ctx, sx, 586, sw, 22, st.accent ? 1.0f : 0.12f, st.accent ? 0.33f : 0.13f, st.accent ? 0.0f : 0.16f, 1.0f);
DrawLabel(ctx, "A", sx + 13, 590, 11.0f, 1.0f, 1.0f, 1.0f);
// Slide
DrawBox(ctx, sx, 612, sw, 22, st.slide ? 0.0f : 0.12f, st.slide ? 0.53f : 0.13f, st.slide ? 0.80f : 0.16f, 1.0f);
DrawLabel(ctx, "S", sx + 13, 616, 11.0f, 1.0f, 1.0f, 1.0f);
}
}
}
void DreamACiD_View::HandleMouseDown(float x, float y, bool rightClick) {
const float rx = 202.0f;
const float rw = 774.0f;
// Header buttons
if (y >= 10 && y <= 48) {
if (x >= rx + 8 && x <= rx + 178 && auPtr_) {
bool stepBack = rightClick || (x <= rx + 30);
presetIdx_ = (presetIdx_ + (stepBack ? -1 : 1) + td3mo_ppc::SequencerEngine::kNumPresets)
% td3mo_ppc::SequencerEngine::kNumPresets;
auPtr_->LoadPreset(presetIdx_);
} else if (x >= rx + 182 && x <= rx + 256 && auPtr_) {
auPtr_->GetSequencer().mutateSequence(0.25f); flashTimers_[0] = 1.0f;
} else if (x >= rx + 258 && x <= rx + 330 && auPtr_) {
auPtr_->GetSequencer().randomizeSequence(); flashTimers_[1] = 1.0f;
} else if (x >= rx + 332 && x <= rx + 404 && auPtr_) {
auPtr_->RandomizeAll(); flashTimers_[2] = 1.0f;
} else if (x >= rx + 408 && x <= rx + 464 && auPtr_) {
auPtr_->GetSequencer().duplicate16ToAll(); flashTimers_[3] = 1.0f;
} else if (x >= rx + 470 && x <= rx + 526 && auPtr_) {
auPtr_->GetSequencer().clearSequence(); flashTimers_[4] = 1.0f;
} else if (x >= rx + 534 && x <= rx + 610 && auPtr_) {
ExportMidiPattern();
} else if (x >= rx + 644 && x <= rx + 700) {
sizeMode_ = (sizeMode_ + (rightClick ? 2 : 1)) % 3;
ApplyWindowSize();
} else if (x >= rx + 704 && x <= rx + 752) {
skinMode_ = (skinMode_ + (rightClick ? 10 : 1)) % 11;
} else if (x >= rx + 754 && x <= rx + 772) {
const char* home = std::getenv("HOME");
if (home) {
    char sp[512];
    std::snprintf(sp, sizeof(sp), "%s/Library/Preferences/com.scram.dreamacid.skin", home);
    std::FILE* f = std::fopen(sp, "w");
    if (f) { std::fprintf(f, "%d\n", skinMode_); std::fclose(f); flashTimers_[6] = 1.0f; }
}
}
if (IsCompositWindow()) HIViewSetNeedsDisplay(canvasView_, true); else Draw1Control(canvasView_);
return;
}
// Delay Time Division selector
if (x >= rx + 334 && x <= rx + 410 && y >= 384 && y <= 406) {
int cur = static_cast<int>(GetParamNorm(kParam_DelayTime) * 7.0f + 0.5f);
cur = (cur + (rightClick ? 7 : 1)) % 8;
SetParamNorm(kParam_DelayTime, static_cast<float>(cur) / 7.0f);
if (IsCompositWindow()) HIViewSetNeedsDisplay(canvasView_, true); else Draw1Control(canvasView_);
return;
}
// Sequencer controls & step matrix
if (auPtr_ && y >= 462) {
td3mo_ppc::SequencerEngine& seq = auPtr_->GetSequencer();
if (y <= 502) {
if (x >= rx + 4 && x <= rx + 86) seq.seqRunning_ = !seq.seqRunning_;
else if (x >= rx + 88 && x <= rx + 170) { seq.hostSync_ = !seq.hostSync_; if (seq.hostSync_) seq.seqRunning_ = true; }
else if (x >= rx + 240 && x <= rx + 324) { seq.scaleIndex_ = (seq.scaleIndex_ + (rightClick ? 4 : 1)) % 5; }
else if (x >= rx + 328 && x <= rx + 356) { seq.stepSkipMode_ = 0; }
else if (x >= rx + 357 && x <= rx + 385) { seq.stepSkipMode_ = 1; }
else if (x >= rx + 386 && x <= rx + 415) { seq.stepSkipMode_ = 2; }
else if (x >= rx + 600.0f && x <= rx + 766.0f) {
if (rightClick) {
int cur = seq.patternLength_;
seq.patternLength_ = (cur < 16) ? 16 : ((cur < 32) ? 32 : ((cur < 48) ? 48 : ((cur < 64) ? 64 : 16)));
} else {
draggingLen_ = true;
float norm = td3mo_ppc::clampf((x - (rx + 600.0f)) / 166.0f, 0.0f, 1.0f);
seq.patternLength_ = td3mo_ppc::clampi(int(norm * 63.0f + 0.5f) + 1, 1, 64);
}
} else {
for (int p = 0; p < 4; ++p) {
const float px = rx + 420 + p * 44;
if (x >= px && x <= px + 40) currentPage_ = p;
}
}
if (IsCompositWindow()) HIViewSetNeedsDisplay(canvasView_, true); else Draw1Control(canvasView_);
return;
}
const float stepW = (rw - 16.0f) / 16.0f;
const int col = static_cast<int>((x - (rx + 8.0f)) / stepW);
if (col >= 0 && col < 16) {
td3mo_ppc::SeqStep& st = seq.steps_[currentPage_ * 16 + col];
if (y >= 512 && y <= 534) st.note = (st.note + (rightClick ? 11 : 1)) % 12;
else if (y >= 538 && y <= 558) st.octave = (st.octave == 0) ? 1 : ((st.octave == 1) ? -1 : 0);
else if (y >= 560 && y <= 582) st.gate = !st.gate;
else if (y >= 586 && y <= 608) st.accent = !st.accent;
else if (y >= 612 && y <= 634) st.slide = !st.slide;
if (IsCompositWindow()) HIViewSetNeedsDisplay(canvasView_, true); else Draw1Control(canvasView_);
return;
}
}
// Knobs hit test
for (int i = 0; i < 28; ++i) {
const KnobRect& k = knobs_[i];
if (x >= k.x && x <= k.x + k.w && y >= k.y && y <= k.y + k.h + 16.0f) {
activeKnob_ = i;
dragStartY_ = y;
dragStartNorm_ = GetParamNorm(k.paramID);
return;
}
}
}
void DreamACiD_View::HandleMouseDrag(float x, float y) {
if (draggingLen_ && auPtr_) {
const float rx = 202.0f;
float norm = td3mo_ppc::clampf((x - (rx + 600.0f)) / 166.0f, 0.0f, 1.0f);
auPtr_->GetSequencer().patternLength_ = td3mo_ppc::clampi(int(norm * 63.0f + 0.5f) + 1, 1, 64);
if (IsCompositWindow()) HIViewSetNeedsDisplay(canvasView_, true); else Draw1Control(canvasView_);
return;
}
if (activeKnob_ >= 0 && activeKnob_ < 28) {
const float delta = (dragStartY_ - y) / 140.0f;
SetParamNorm(knobs_[activeKnob_].paramID, dragStartNorm_ + delta);
if (IsCompositWindow()) HIViewSetNeedsDisplay(canvasView_, true); else Draw1Control(canvasView_);
}
}
void DreamACiD_View::HandleMouseUp() { activeKnob_ = -1; draggingLen_ = false; }
void DreamACiD_View::OnTimer() {
    animPhase_ += 0.085f;
    if (animPhase_ > 6.283185f) animPhase_ -= 6.283185f;
    for (int i = 0; i < 6; ++i) {
        if (flashTimers_[i] > 0.0f) {
            flashTimers_[i] -= 0.09f;
            if (flashTimers_[i] < 0.0f) flashTimers_[i] = 0.0f;
        }
    }
    if (auPtr_) {
        td3mo_ppc::SequencerEngine& seq = auPtr_->GetSequencer();
        int curLocal = seq.currentStep_ - currentPage_ * 16;
        for (int c = 0; c < 16; ++c) {
            if (seq.seqRunning_ && c == curLocal) stepGlow_[c] = 1.0f;
            else stepGlow_[c] *= 0.86f;
        }
        float targetVu = seq.seqRunning_ ? (0.35f + 0.65f * stepGlow_[(curLocal >= 0 && curLocal < 16) ? curLocal : 0]) : 0.05f;
        vuLevel_ += (targetVu - vuLevel_) * 0.35f;
    }
    UpdateMorphedArt();
    if (canvasView_) {
        if (IsCompositWindow()) HIViewSetNeedsDisplay(canvasView_, true);
        else Draw1Control(canvasView_);
    }
}
