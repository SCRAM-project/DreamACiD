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
      artImage_(NULL), activeKnob_(-1), dragStartY_(0.0f), dragStartNorm_(0.0f),
      currentPage_(0), tricolorSkin_(false), presetIdx_(0) {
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
    const int r4Ids[4] = { kParam_ChorusMix, kParam_ChorusRate, kParam_DelayMix, kParam_DelayFb };
    const char* r4Names[4] = { "CHORUS MIX", "CHORUS RATE", "DELAY MIX", "DELAY FB" };
    const float r4X[4] = { rx + 180.0f, rx + 290.0f, rx + 430.0f, rx + 650.0f };
    for (int i = 0; i < 4; ++i) {
        knobs_[22 + i].paramID = r4Ids[i];
        knobs_[22 + i].title = r4Names[i];
        knobs_[22 + i].x = r4X[i];
        knobs_[22 + i].y = 376.0f;
        knobs_[22 + i].w = 68.0f;
        knobs_[22 + i].h = 68.0f;
        knobs_[22 + i].isAccent = (i == 0 || i == 2);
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
    DrawBox(ctx, 0, 0, float(width), float(height), 0.08f, 0.085f, 0.10f, 1.0f);

    // Left Art Column (LSD.jpg)
    DrawBox(ctx, 8, 8, 232, 664, 0.05f, 0.05f, 0.06f, 1.0f);
    if (artImage_) {
        CGContextSaveGState(ctx);
        CGContextTranslateCTM(ctx, 10, 670);
        CGContextScaleCTM(ctx, 1.0f, -1.0f);
        CGContextDrawImage(ctx, CGRectMake(0, 0, 228, 660), artImage_);
        CGContextRestoreGState(ctx);
    }
    DrawBorder(ctx, 8, 8, 232, 664, 1.0f, 0.33f, 0.0f, 1.0f, 1.5f);

    // Title Badge
    DrawBox(ctx, 14, 14, 220, 48, 0.04f, 0.045f, 0.06f, 0.86f);
    DrawBorder(ctx, 14, 14, 220, 48, 1.0f, 0.33f, 0.0f, 0.9f, 1.2f);
    DrawLabel(ctx, "Dream ACiD v4.0 PPC", 22, 18, 17.0f, 1.0f, 1.0f, 1.0f);
    DrawLabel(ctx, "sCRAM pROJECT (c) 2027", 22, 40, 10.0f, 1.0f, 0.72f, 0.02f);

    // Right Console Background: DARK or RUS Tricolor
    const float rx = 248.0f;
    const float rw = 834.0f;
    if (tricolorSkin_) {
DrawBox(ctx, rx, 8.0f,   rw, 266.0f, 0.95f, 0.96f, 0.98f, 1.0f); // White
DrawBox(ctx, rx, 274.0f, rw, 186.0f, 0.0f,  0.22f, 0.65f, 1.0f); // Blue
DrawBox(ctx, rx, 460.0f, rw, 212.0f, 0.83f, 0.14f, 0.10f, 1.0f); // Red
DrawBorder(ctx, rx, 8.0f, rw, 664.0f, 0.50f, 0.54f, 0.60f, 1.0f, 1.8f);
} else {
DrawBox(ctx, rx, 8.0f, rw, 664.0f, 0.10f, 0.11f, 0.13f, 1.0f);
DrawBorder(ctx, rx, 8.0f, rw, 664.0f, 0.22f, 0.24f, 0.28f, 1.0f, 1.2f);
}
// Header Action Buttons
DrawBox(ctx, rx + 8, 16, 170, 26, 0.12f, 0.13f, 0.16f, 1.0f);
DrawLabel(ctx, td3mo_ppc::SequencerEngine::getFactoryPreset(presetIdx_).name, rx + 14, 22, 11.0f, 1.0f, 1.0f, 1.0f);
DrawBox(ctx, rx + 186, 16, 68, 26, 0.0f, 0.36f, 0.71f, 1.0f);
DrawLabel(ctx, "MUTATE", rx + 196, 22, 11.0f, 1.0f, 1.0f, 1.0f);
DrawBox(ctx, rx + 260, 16, 68, 26, 0.18f, 0.20f, 0.24f, 1.0f);
DrawLabel(ctx, "RND SEQ", rx + 268, 22, 11.0f, 1.0f, 1.0f, 1.0f);
DrawBox(ctx, rx + 334, 16, 68, 26, 0.80f, 0.26f, 0.0f, 1.0f);
DrawLabel(ctx, "RND ALL", rx + 342, 22, 11.0f, 1.0f, 1.0f, 1.0f);
DrawBox(ctx, rx + 408, 16, 56, 26, 0.17f, 0.30f, 0.37f, 1.0f);
DrawLabel(ctx, "DUP16", rx + 416, 22, 11.0f, 1.0f, 1.0f, 1.0f);
DrawBox(ctx, rx + 470, 16, 56, 26, 0.15f, 0.16f, 0.20f, 1.0f);
DrawLabel(ctx, "CLEAR", rx + 478, 22, 11.0f, 1.0f, 1.0f, 1.0f);
DrawBox(ctx, rx + 764, 16, 60, 26, tricolorSkin_ ? 0.0f : 0.18f, tricolorSkin_ ? 0.22f : 0.20f, tricolorSkin_ ? 0.65f : 0.24f, 1.0f);
DrawLabel(ctx, tricolorSkin_ ? "RUS" : "DARK", rx + 778, 22, 11.0f, 1.0f, 1.0f, 1.0f);
// Draw all 26 Knobs
for (int i = 0; i < 26; ++i) {
const KnobRect& k = knobs_[i];
const float norm = GetParamNorm(k.paramID);
const float cx = k.x + k.w * 0.5f;
const float cy = k.y + k.h * 0.5f + 6.0f;
const float rad = k.w * 0.36f;
const bool darkText = (tricolorSkin_ && i < 14);
DrawLabel(ctx, k.title, k.x + 4.0f, k.y - 8.0f, 9.5f,
darkText ? 0.04f : 0.95f, darkText ? 0.05f : 0.95f, darkText ? 0.08f : 0.95f);
CGContextSetRGBFillColor(ctx, 0.09f, 0.10f, 0.12f, 1.0f);
CGContextFillEllipseInRect(ctx, CGRectMake(cx - rad, cy - rad, rad * 2.0f, rad * 2.0f));
CGContextSetRGBStrokeColor(ctx, k.isAccent ? 1.0f : 1.0f, k.isAccent ? 0.35f : 0.75f, 0.05f, 1.0f);
CGContextSetLineWidth(ctx, 2.0f);
CGContextStrokeEllipseInRect(ctx, CGRectMake(cx - rad, cy - rad, rad * 2.0f, rad * 2.0f));
// Pointer line (-135 deg to +135 deg)
const float ang = (-2.35619f) + norm * 4.71238f;
CGContextSetRGBStrokeColor(ctx, 1.0f, 1.0f, 1.0f, 1.0f);
CGContextSetLineWidth(ctx, 2.5f);
CGContextMoveToPoint(ctx, cx, cy);
CGContextAddLineToPoint(ctx, cx + std::sin(ang) * (rad * 0.85f), cy - std::cos(ang) * (rad * 0.85f));
CGContextStrokePath(ctx);
// Value readout box
char valBuf[16];
std::snprintf(valBuf, sizeof(valBuf), "%.2f", norm);
if (darkText) {
DrawBox(ctx, cx - 22.0f, cy + rad + 3.0f, 44.0f, 13.0f, 1.0f, 1.0f, 1.0f, 1.0f);
DrawBorder(ctx, cx - 22.0f, cy + rad + 3.0f, 44.0f, 13.0f, 0.08f, 0.10f, 0.14f, 1.0f, 1.0f);
DrawLabel(ctx, valBuf, cx - 14.0f, cy + rad + 4.0f, 9.0f, 0.04f, 0.05f, 0.08f);
} else {
DrawBox(ctx, cx - 22.0f, cy + rad + 3.0f, 44.0f, 13.0f, 0.08f, 0.09f, 0.11f, 1.0f);
DrawLabel(ctx, valBuf, cx - 14.0f, cy + rad + 4.0f, 9.0f, 0.95f, 0.96f, 0.98f);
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
tricolorSkin_ = !tricolorSkin_;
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
else {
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
for (int i = 0; i < 26; ++i) {
const KnobRect& k = knobs_[i];
if (x >= k.x && x <= k.x + k.w && y >= k.y && y <= k.y + k.h + 16.0f) {
activeKnob_ = i;
dragStartY_ = y;
dragStartNorm_ = GetParamNorm(k.paramID);
return;
}
}
}
void DreamACiD_View::HandleMouseDrag(float, float y) {
if (activeKnob_ >= 0 && activeKnob_ < 26) {
const float delta = (dragStartY_ - y) / 140.0f;
SetParamNorm(knobs_[activeKnob_].paramID, dragStartNorm_ + delta);
HIViewSetNeedsDisplay(canvasView_, true);
}
}
void DreamACiD_View::HandleMouseUp() { activeKnob_ = -1; }
void DreamACiD_View::OnTimer() {
if (canvasView_) HIViewSetNeedsDisplay(canvasView_, true);
}
