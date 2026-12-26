#include "DreamACiD_View.h"
#include <cmath>
#include <cstdio>
#include <cstring>

AUDIOCOMPONENT_ENTRY(AUCarbonViewFactory, DreamACiD_View)

static pascal OSStatus CanvasDrawHandler(EventHandlerCallRef, EventRef inEvent, void* inUserData) {
    DreamACiD_View* view = reinterpret_cast<DreamACiD_View*>(inUserData);
    CGContextRef ctx = NULL;
    GetEventParameter(inEvent, kEventParamCGContextRef, typeCGContextRef, NULL, sizeof(ctx), NULL, &ctx);
    HIViewRef target = NULL;
    GetEventParameter(inEvent, kEventParamDirectObject, typeControlRef, NULL, sizeof(target), NULL, &target);
    if (view && ctx && target) {
        HIRect bounds;
        HIViewGetBounds(target, &bounds);
        CGContextSaveGState(ctx);
        // Flip Quartz coordinates to top-left origin
        CGContextTranslateCTM(ctx, 0.0f, bounds.size.height);
        CGContextScaleCTM(ctx, 1.0f, -1.0f);
        view->Draw(ctx, static_cast<int>(bounds.size.width), static_cast<int>(bounds.size.height));
        CGContextRestoreGState(ctx);
    }
    return noErr;
}

static pascal OSStatus CanvasMouseHandler(EventHandlerCallRef, EventRef inEvent, void* inUserData) {
    DreamACiD_View* view = reinterpret_cast<DreamACiD_View*>(inUserData);
    if (!view) return eventNotHandledErr;

    UInt32 kind = GetEventKind(inEvent);
    HIPoint pt;
    GetEventParameter(inEvent, kEventParamMouseLocation, typeHIPoint, NULL, sizeof(pt), NULL, &pt);

    if (kind == kEventControlClick) {
        EventMouseButton btn = kEventMouseButtonPrimary;
        GetEventParameter(inEvent, kEventParamMouseButton, typeMouseButton, NULL, sizeof(btn), NULL, &btn);
        view->HandleMouseDown(pt.x, pt.y, btn == kEventMouseButtonSecondary);
        return noErr;
    } else if (kind == kEventControlTrack) {
        view->HandleMouseDrag(pt.x, pt.y);
        return noErr;
    }
    return eventNotHandledErr;
}

static pascal void ViewTimerCallback(EventLoopTimerRef, void* inUserData) {
    DreamACiD_View* view = reinterpret_cast<DreamACiD_View*>(inUserData);
    if (view) view->OnTimer();
}

DreamACiD_View::DreamACiD_View(AudioUnitCarbonView auv)
    : AUCarbonViewBase(auv), auPtr_(NULL), canvasView_(NULL), timerRef_(NULL),
      artImage_(NULL), activeKnob_(-1), draggingLen_(false), dragStartY_(0.0f), dragStartNorm_(0.0f),
      currentPage_(0), skinMode_(0), presetIdx_(0) {
    BuildLayout();
}

DreamACiD_View::~DreamACiD_View() {
    if (timerRef_) RemoveEventLoopTimer(timerRef_);
    if (artImage_) CGImageRelease(artImage_);
}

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
}

void DreamACiD_View::BuildLayout() {
    const float rx = 250.0f;
    const float colW = 108.0f;

    // Row 1: 7 knobs (indices 0..6)
    const int r1Ids[7] = { kParam_Cutoff, kParam_Resonance, kParam_EnvMod, kParam_NormDecay, kParam_AccDecay, kParam_AccentAmt, kParam_AccResBoost };
    const char* r1Names[7] = { "CUTOFF", "RESONANCE", "ENV MOD", "NORM DECAY", "ACC DECAY", "ACCENT", "ACC RES" };
    for (int i = 0; i < 7; ++i) {
        knobs_[i].paramID = r1Ids[i];
        knobs_[i].title = r1Names[i];
        knobs_[i].x = rx + 82.0f + i * colW;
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
        knobs_[7 + i].x = rx + 82.0f + i * colW;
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
        knobs_[14 + i].x = rx + 86.0f + i * 94.0f;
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
    LoadArtImage();

    Rect bounds;
    bounds.left   = static_cast<short>(inXOffset);
    bounds.top    = static_cast<short>(inYOffset);
    bounds.right  = bounds.left + 1090;
    bounds.bottom = bounds.top + 680;

    HIViewRef root = NULL;
    HIViewFindByID(HIViewGetRoot(GetCarbonWindow()), kHIViewWindowContentID, &root);

    HIViewCreate(GetCarbonWindow(), &bounds, &canvasView_);
    HIViewAddSubview(mCarbonPane, canvasView_);
    SizeControl(mCarbonPane, 1090, 680);

    static const EventTypeSpec drawEvents[]  = { { kEventClassControl, kEventControlDraw } };
    static const EventTypeSpec mouseEvents[] = {
        { kEventClassControl, kEventControlClick },
        { kEventClassControl, kEventControlTrack }
    };
    InstallControlEventHandler(canvasView_, NewEventHandlerUPP(CanvasDrawHandler), 1, drawEvents, this, NULL);
    InstallControlEventHandler(canvasView_, NewEventHandlerUPP(CanvasMouseHandler), 2, mouseEvents, this, NULL);

    InstallEventLoopTimer(GetMainEventLoop(), 0.08, 0.08, NewEventLoopTimerUPP(ViewTimerCallback), this, &timerRef_);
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
    DrawLabel(ctx, "Dream ACiD v4.3 PPC", 14, 18, 14.5f, 1.0f, 1.0f, 1.0f);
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
    DrawBox(ctx, rx + 706, 16, 62, 26, th.boxR, th.boxG, th.boxB, 1.0f);
    DrawBorder(ctx, rx + 706, 16, 62, 26, th.brdR, th.brdG, th.brdB, 1.0f, 1.0f);
    DrawLabel(ctx, th.name, rx + 709, 23, 8.5f, th.txtR, th.txtG, th.txtB);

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
int dIdx = static_cast(GetParamNorm(kParam_DelayTime) * 7.0f + 0.5f);
dIdx = td3mo_ppc::clampi(dIdx, 0, 7);
DrawLabel(ctx, "DELAY TIME", rx + 530.0f, 368.0f, 9.5f, 1.0f, 1.0f, 1.0f);
DrawBox(ctx, rx + 528.0f, 384.0f, 76.0f, 22.0f, 0.08f, 0.09f, 0.11f, 1.0f);
DrawLabel(ctx, kDelayNames[dIdx], rx + 546.0f, 389.0f, 10.5f, 1.0f, 0.82f, 0.40f);
// 16-Step Sequencer Grid
if (auPtr_) {
td3mo_ppc::SequencerEngine& seq = auPtr_->GetSequencer();
static const char* kNotes[12] = { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" };
DrawBox(ctx, rx + 8, 468, 76, 22, seq.seqRunning_ ? 0.0f : 0.16f, seq.seqRunning_ ? 0.60f : 0.17f, seq.seqRunning_ ? 0.26f : 0.20f, 1.0f);
DrawLabel(ctx, "RUN/STOP", rx + 16, 473, 10.0f, 1.0f, 1.0f, 1.0f);
DrawBox(ctx, rx + 90, 468, 76, 22, seq.hostSync_ ? 0.85f : 0.16f, seq.hostSync_ ? 0.28f : 0.17f, 0.0f, 1.0f);
DrawLabel(ctx, "HOST SYNC", rx + 98, 473, 10.0f, 1.0f, 1.0f, 1.0f);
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
const bool isCur = (sIdx == seq.currentStep_);
char idxStr[8];
std::snprintf(idxStr, sizeof(idxStr), "%d", sIdx + 1);
DrawLabel(ctx, idxStr, sx + sw * 0.32f, 496, 9.5f, isCur ? 1.0f : 0.9f, isCur ? 0.85f : 0.9f, isCur ? 0.1f : 0.9f);
// Note
DrawBox(ctx, sx, 512, sw, 22, 0.10f, 0.11f, 0.14f, 1.0f);
DrawLabel(ctx, kNotes[td3mo_ppc::clampi(st.note, 0, 11)], sx + 12, 517, 10.5f, 1.0f, 1.0f, 1.0f);
// Octave
DrawBox(ctx, sx, 538, sw, 20, 0.15f, 0.16f, 0.20f, 1.0f);
DrawLabel(ctx, st.octave > 0 ? "+1" : (st.octave < 0 ? "-1" : "0"), sx + 14, 542, 10.0f, 0.9f, 0.9f, 0.9f);
// Gate
DrawBox(ctx, sx, 562, sw, 30, st.gate ? 0.0f : 0.12f, st.gate ? 0.60f : 0.13f, st.gate ? 0.26f : 0.16f, 1.0f);
DrawLabel(ctx, "G", sx + 16, 570, 11.0f, 1.0f, 1.0f, 1.0f);
// Accent
DrawBox(ctx, sx, 596, sw, 30, st.accent ? 1.0f : 0.12f, st.accent ? 0.33f : 0.13f, st.accent ? 0.0f : 0.16f, 1.0f);
DrawLabel(ctx, "A", sx + 16, 604, 11.0f, 1.0f, 1.0f, 1.0f);
// Slide
DrawBox(ctx, sx, 630, sw, 30, st.slide ? 0.0f : 0.12f, st.slide ? 0.53f : 0.13f, st.slide ? 0.80f : 0.16f, 1.0f);
DrawLabel(ctx, "S", sx + 16, 638, 11.0f, 1.0f, 1.0f, 1.0f);
}
}
}
void DreamACiD_View::HandleMouseDown(float x, float y, bool rightClick) {
const float rx = 248.0f;
const float rw = 834.0f;
// Header buttons
if (y >= 16 && y <= 42) {
if (x >= rx + 8 && x <= rx + 178 && auPtr_) {
presetIdx_ = (presetIdx_ + (rightClick ? -1 : 1) + td3mo_ppc::SequencerEngine::kNumPresets)
% td3mo_ppc::SequencerEngine::kNumPresets;
auPtr_->LoadPreset(presetIdx_);
} else if (x >= rx + 186 && x <= rx + 254 && auPtr_) {
auPtr_->GetSequencer().mutateSequence(0.25f);
} else if (x >= rx + 260 && x <= rx + 328 && auPtr_) {
auPtr_->GetSequencer().randomizeSequence();
} else if (x >= rx + 334 && x <= rx + 402 && auPtr_) {
auPtr_->RandomizeAll();
} else if (x >= rx + 408 && x <= rx + 464 && auPtr_) {
auPtr_->GetSequencer().duplicate16ToAll();
} else if (x >= rx + 470 && x <= rx + 526 && auPtr_) {
auPtr_->GetSequencer().clearSequence();
} else if (x >= rx + 764 && x <= rx + 824) {
skinMode_ = (skinMode_ + (rightClick ? 10 : 1)) % 11;
}
HIViewSetNeedsDisplay(canvasView_, true);
return;
}
// Delay Time Division selector
if (x >= rx + 528 && x <= rx + 604 && y >= 384 && y <= 406) {
int cur = static_cast(GetParamNorm(kParam_DelayTime) * 7.0f + 0.5f);
cur = (cur + (rightClick ? 7 : 1)) % 8;
SetParamNorm(kParam_DelayTime, static_cast(cur) / 7.0f);
HIViewSetNeedsDisplay(canvasView_, true);
return;
}
// Sequencer controls & step matrix
if (auPtr_ && y >= 468) {
td3mo_ppc::SequencerEngine& seq = auPtr_->GetSequencer();
if (y <= 490) {
if (x >= rx + 8 && x <= rx + 84) seq.seqRunning_ = !seq.seqRunning_;
else if (x >= rx + 90 && x <= rx + 166) seq.hostSync_ = !seq.hostSync_;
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
HIViewSetNeedsDisplay(canvasView_, true);
return;
}
const float stepW = (rw - 16.0f) / 16.0f;
const int col = static_cast((x - (rx + 8.0f)) / stepW);
if (col >= 0 && col < 16) {
td3mo_ppc::SeqStep& st = seq.steps_[currentPage_ * 16 + col];
if (y >= 512 && y <= 534) st.note = (st.note + (rightClick ? 11 : 1)) % 12;
else if (y >= 538 && y <= 558) st.octave = (st.octave == 0) ? 1 : ((st.octave == 1) ? -1 : 0);
else if (y >= 562 && y <= 592) st.gate = !st.gate;
else if (y >= 596 && y <= 626) st.accent = !st.accent;
else if (y >= 630 && y <= 660) st.slide = !st.slide;
HIViewSetNeedsDisplay(canvasView_, true);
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
if (activeKnob_ >= 0 && activeKnob_ < 26) {
const float delta = (dragStartY_ - y) / 140.0f;
SetParamNorm(knobs_[activeKnob_].paramID, dragStartNorm_ + delta);
HIViewSetNeedsDisplay(canvasView_, true);
}
}
void DreamACiD_View::HandleMouseUp() { activeKnob_ = -1; draggingLen_ = false; }
void DreamACiD_View::OnTimer() {
if (canvasView_) HIViewSetNeedsDisplay(canvasView_, true);
}
