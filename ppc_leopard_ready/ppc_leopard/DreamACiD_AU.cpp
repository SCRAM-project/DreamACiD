#include "DreamACiD_AU.h"
#include <cstdlib>

extern "C" __attribute__((visibility("default"))) ComponentResult DreamACiD_AUEntry(ComponentParameters *params, DreamACiD_AU *obj) {
    return ComponentEntryPoint<DreamACiD_AU>::Dispatch(params, obj);
}

struct ParamDef {
    const char* name;
    float minVal;
    float maxVal;
    float defVal;
    AudioUnitParameterUnit unit;
};

static const ParamDef kParamDefs[kNumDreamACiDParams] = {
    { "Waveform",      0.0f,    1.0f,   0.0f, kAudioUnitParameterUnit_Indexed },
    { "Slide Time",    5.0f,  250.0f,  60.0f, kAudioUnitParameterUnit_Milliseconds },
    { "Sub Level",     0.0f,    1.0f,   0.0f, kAudioUnitParameterUnit_Generic },
    { "Sub Octave",    0.0f,    1.0f,   0.0f, kAudioUnitParameterUnit_Indexed },
    { "Cutoff",        0.0f,    1.0f,   0.45f,kAudioUnitParameterUnit_Generic },
    { "Resonance",     0.0f,    1.0f,   0.35f,kAudioUnitParameterUnit_Generic },
    { "Env Mod",       0.0f,    1.0f,   0.50f,kAudioUnitParameterUnit_Generic },
    { "Normal Decay", 15.0f, 3000.0f, 250.0f, kAudioUnitParameterUnit_Milliseconds },
    { "Accent Decay", 15.0f, 2000.0f, 120.0f, kAudioUnitParameterUnit_Milliseconds },
    { "Accent",        0.0f,    1.0f,   0.50f,kAudioUnitParameterUnit_Generic },
    { "Acc Res Boost", 0.0f,    1.0f,   0.25f,kAudioUnitParameterUnit_Generic },
    { "Filter FM",     0.0f,    1.0f,   0.0f, kAudioUnitParameterUnit_Generic },
    { "FM Env Mode",   0.0f,    1.0f,   0.0f, kAudioUnitParameterUnit_Indexed },
    { "Muffler",       0.0f,    1.0f,   0.0f, kAudioUnitParameterUnit_Generic },
    { "Overdrive",     0.0f,    1.0f,   0.0f, kAudioUnitParameterUnit_Generic },
    { "Tone",          0.0f,    1.0f,   0.50f,kAudioUnitParameterUnit_Generic },
    { "Volume",        0.0f,    1.5f,   0.70f,kAudioUnitParameterUnit_Generic },
    { "Osc 2 Wave",    0.0f,    3.0f,   3.0f, kAudioUnitParameterUnit_Indexed },
    { "Osc 2 Mix",     0.0f,    1.0f,   0.0f, kAudioUnitParameterUnit_Generic },
    { "Osc 2 Semi",  -24.0f,   24.0f, -12.0f, kAudioUnitParameterUnit_RelativeSemiTones },
    { "Osc 2 Fine",  -50.0f,   50.0f,   0.0f, kAudioUnitParameterUnit_Cents },
    { "Osc 2 Ring",    0.0f,    1.0f,   0.0f, kAudioUnitParameterUnit_Generic },
    { "LFO Wave",      0.0f,    5.0f,   0.0f, kAudioUnitParameterUnit_Indexed },
    { "LFO Rate",      0.05f,  45.0f,   2.5f, kAudioUnitParameterUnit_Hertz },
    { "LFO Sync",      0.0f,    8.0f,   0.0f, kAudioUnitParameterUnit_Indexed },
    { "LFO Retrig",    0.0f,    1.0f,   0.0f, kAudioUnitParameterUnit_Indexed },
    { "Mod 1 Dest",    0.0f,   10.0f,   0.0f, kAudioUnitParameterUnit_Indexed },
    { "Mod 1 Amt",    -1.0f,    1.0f,   0.0f, kAudioUnitParameterUnit_Generic },
    { "Mod 2 Dest",    0.0f,   10.0f,   0.0f, kAudioUnitParameterUnit_Indexed },
    { "Mod 2 Amt",    -1.0f,    1.0f,   0.0f, kAudioUnitParameterUnit_Generic },
    { "Mod 3 Dest",    0.0f,   10.0f,   0.0f, kAudioUnitParameterUnit_Indexed },
    { "Mod 3 Amt",    -1.0f,    1.0f,   0.0f, kAudioUnitParameterUnit_Generic },
    { "Chorus Mix",    0.0f,    1.0f,   0.0f, kAudioUnitParameterUnit_Generic },
    { "Chorus Rate",   0.1f,    6.0f,   0.65f,kAudioUnitParameterUnit_Hertz },
    { "Delay Mix",     0.0f,    1.0f,   0.0f, kAudioUnitParameterUnit_Generic },
    { "Delay Time",    0.0f,    7.0f,   4.0f, kAudioUnitParameterUnit_Indexed },
    { "Delay FB",      0.0f,    0.90f,  0.42f,kAudioUnitParameterUnit_Generic },
    { "Reverb Mix",    0.0f,    1.0f,   0.0f, kAudioUnitParameterUnit_Generic },
    { "Reverb Size",   0.0f,    1.0f,   0.68f,kAudioUnitParameterUnit_Generic },
    { "Transpose",   -24.0f,   24.0f,   0.0f, kAudioUnitParameterUnit_RelativeSemiTones }
};

DreamACiD_AU::DreamACiD_AU(ComponentInstance inComponentInstance)
    : MusicDeviceBase(inComponentInstance, 0, 1), currentPreset_(0), scopePos_(0), activeMpeChannel_(-1), activeMpeNote_(-1), externalMidiHoldSamples_(0), mpePitchSemis_(0.0f), mpePressure_(0.0f), mpeSlideCC74_(0.0f) {
    CreateElements();
    Globals()->UseIndexedParameters(kNumDreamACiDParams);
    for (int i = 0; i < kNumDreamACiDParams; ++i) {
        Globals()->SetParameter(i, kParamDefs[i].defVal);
    }
    heldNotes_.reserve(16);
}

DreamACiD_AU::~DreamACiD_AU() {}

ComponentResult DreamACiD_AU::Initialize() {
    ComponentResult res = MusicDeviceBase::Initialize();
    if (res == noErr) {
        const double sr = GetOutput(0)->GetStreamFormat().mSampleRate;
        synth_.setSampleRate(sr);
        seq_.setSampleRate(sr);
        SyncParametersToDSP();
    }
    return res;
}

void DreamACiD_AU::Cleanup() {
    heldNotes_.clear(); activeMpeChannel_ = -1; activeMpeNote_ = -1; externalMidiHoldSamples_ = 0;
    mpePitchSemis_ = mpePressure_ = mpeSlideCC74_ = 0.0f;
    synth_.setMPEValues(0.0f, 0.0f, 0.0f); synth_.allNotesOff();
    MusicDeviceBase::Cleanup();
}

ComponentResult DreamACiD_AU::Reset(AudioUnitScope inScope, AudioUnitElement inElement) {
    heldNotes_.clear(); activeMpeChannel_ = -1; activeMpeNote_ = -1; externalMidiHoldSamples_ = 0;
    mpePitchSemis_ = mpePressure_ = mpeSlideCC74_ = 0.0f;
    synth_.setMPEValues(0.0f, 0.0f, 0.0f); synth_.allNotesOff();
    return MusicDeviceBase::Reset(inScope, inElement);
}

ComponentResult DreamACiD_AU::GetParameterInfo(AudioUnitScope inScope,
                                               AudioUnitParameterID inParameterID,
                                               AudioUnitParameterInfo& outParameterInfo) {
    if (inScope != kAudioUnitScope_Global || inParameterID >= kNumDreamACiDParams)
        return kAudioUnitErr_InvalidParameter;

    outParameterInfo.flags = kAudioUnitParameterFlag_IsWritable | kAudioUnitParameterFlag_IsReadable;
    CFStringRef cfName = CFStringCreateWithCString(NULL, kParamDefs[inParameterID].name, kCFStringEncodingUTF8);
    AUBase::FillInParameterName(outParameterInfo, cfName, true);
    outParameterInfo.unit = kParamDefs[inParameterID].unit;
    outParameterInfo.minValue = kParamDefs[inParameterID].minVal;
    outParameterInfo.maxValue = kParamDefs[inParameterID].maxVal;
    outParameterInfo.defaultValue = kParamDefs[inParameterID].defVal;
    return noErr;
}

void DreamACiD_AU::GetUIComponentDescs(ComponentDescription* inDescArray) {
    inDescArray[0].componentType = 'auvw';
    inDescArray[0].componentSubType = 'Td3m';
    inDescArray[0].componentManufacturer = 'Scrm';
    inDescArray[0].componentFlags = 0;
    inDescArray[0].componentFlagsMask = 0;
}

ComponentResult DreamACiD_AU::GetPropertyInfo(AudioUnitPropertyID inID,
                                              AudioUnitScope inScope,
                                              AudioUnitElement inElement,
                                              UInt32& outDataSize,
                                              Boolean& outWritable) {
    if (inScope == kAudioUnitScope_Global && inID == 'DrAc') {
        outDataSize = sizeof(void*);
outWritable = false;
return noErr;
}
return MusicDeviceBase::GetPropertyInfo(inID, inScope, inElement, outDataSize, outWritable);
}
ComponentResult DreamACiD_AU::GetProperty(AudioUnitPropertyID inID,
AudioUnitScope inScope,
AudioUnitElement inElement,
void* outData) {
if (inScope == kAudioUnitScope_Global && inID == 'DrAc') {
*reinterpret_cast<DreamACiD_AU**>(outData) = this;
return noErr;
}
return MusicDeviceBase::GetProperty(inID, inScope, inElement, outData);
}
void DreamACiD_AU::LoadPreset(int index) {
currentPreset_ = td3mo_ppc::clampi(index, 0, td3mo_ppc::SequencerEngine::kNumPresets - 1);
const td3mo_ppc::FactoryPreset& p = td3mo_ppc::SequencerEngine::getFactoryPreset(currentPreset_);
SetParameter(kParam_Waveform, kAudioUnitScope_Global, 0, static_cast<float>(p.waveform), 0);
SetParameter(kParam_SlideTime, kAudioUnitScope_Global, 0, p.slideTime, 0);
SetParameter(kParam_SubLevel, kAudioUnitScope_Global, 0, p.subLevel, 0);
SetParameter(kParam_SubOctave, kAudioUnitScope_Global, 0, static_cast<float>(p.subOctave), 0);
SetParameter(kParam_Cutoff, kAudioUnitScope_Global, 0, p.cutoff, 0);
SetParameter(kParam_Resonance, kAudioUnitScope_Global, 0, p.resonance, 0);
SetParameter(kParam_EnvMod, kAudioUnitScope_Global, 0, p.envMod, 0);
SetParameter(kParam_NormDecay, kAudioUnitScope_Global, 0, p.normDecay, 0);
SetParameter(kParam_AccDecay, kAudioUnitScope_Global, 0, p.accDecay, 0);
SetParameter(kParam_AccentAmt, kAudioUnitScope_Global, 0, p.accentAmt, 0);
SetParameter(kParam_FilterFM, kAudioUnitScope_Global, 0, p.filterFM, 0);
SetParameter(kParam_Muffler, kAudioUnitScope_Global, 0, p.muffler, 0);
SetParameter(kParam_Drive, kAudioUnitScope_Global, 0, p.drive, 0);
SetParameter(kParam_Tone, kAudioUnitScope_Global, 0, p.tone, 0);
SetParameter(kParam_MasterVol, kAudioUnitScope_Global, 0, p.masterVol, 0);
SetParameter(kParam_Osc2Wave, kAudioUnitScope_Global, 0, static_cast<float>(p.osc2Wave), 0);
SetParameter(kParam_Osc2Level, kAudioUnitScope_Global, 0, p.osc2Level, 0);
SetParameter(kParam_Osc2Semi, kAudioUnitScope_Global, 0, p.osc2Semi, 0);
SetParameter(kParam_Osc2Fine, kAudioUnitScope_Global, 0, p.osc2Fine, 0);
SetParameter(kParam_Osc2Ring, kAudioUnitScope_Global, 0, p.osc2Ring, 0);
}
void DreamACiD_AU::RandomizeAll() {
seq_.randomizeSequence();

SetParameter(kParam_Waveform, kAudioUnitScope_Global, 0, seq_.nextInt(2) ? 1.0f : 0.0f, 0);
SetParameter(kParam_SlideTime, kAudioUnitScope_Global, 0, 40.0f + (static_cast<float>(seq_.nextInt(1000)) * 0.001f) * 110.0f, 0);
SetParameter(kParam_SubLevel, kAudioUnitScope_Global, 0, seq_.nextInt(10) < 6 ? (static_cast<float>(seq_.nextInt(1000)) * 0.001f) * 0.75f : 0.0f, 0);
SetParameter(kParam_Cutoff, kAudioUnitScope_Global, 0, 0.18f + (static_cast<float>(seq_.nextInt(1000)) * 0.001f) * 0.45f, 0);
SetParameter(kParam_Resonance, kAudioUnitScope_Global, 0, 0.55f + (static_cast<float>(seq_.nextInt(1000)) * 0.001f) * 0.42f, 0);
SetParameter(kParam_EnvMod, kAudioUnitScope_Global, 0, 0.45f + (static_cast<float>(seq_.nextInt(1000)) * 0.001f) * 0.50f, 0);
SetParameter(kParam_NormDecay, kAudioUnitScope_Global, 0, 120.0f + (static_cast<float>(seq_.nextInt(1000)) * 0.001f) * 550.0f, 0);
SetParameter(kParam_AccDecay, kAudioUnitScope_Global, 0, 70.0f + (static_cast<float>(seq_.nextInt(1000)) * 0.001f) * 220.0f, 0);
SetParameter(kParam_AccentAmt, kAudioUnitScope_Global, 0, 0.55f + (static_cast<float>(seq_.nextInt(1000)) * 0.001f) * 0.45f, 0);
SetParameter(kParam_AccResBoost, kAudioUnitScope_Global, 0, 0.25f + (static_cast<float>(seq_.nextInt(1000)) * 0.001f) * 0.70f, 0);
SetParameter(kParam_FilterFM, kAudioUnitScope_Global, 0, seq_.nextInt(10) < 4 ? (static_cast<float>(seq_.nextInt(1000)) * 0.001f) * 0.45f : 0.0f, 0);
SetParameter(kParam_Muffler, kAudioUnitScope_Global, 0, seq_.nextInt(10) < 5 ? (static_cast<float>(seq_.nextInt(1000)) * 0.001f) * 0.60f : 0.0f, 0);
SetParameter(kParam_Drive, kAudioUnitScope_Global, 0, (static_cast<float>(seq_.nextInt(1000)) * 0.001f) * 0.65f, 0);
}
void DreamACiD_AU::SyncParametersToDSP() {
synth_.setWaveform(static_cast<int>(Globals()->GetParameter(kParam_Waveform)));
synth_.setSlideTimeMs(Globals()->GetParameter(kParam_SlideTime));
synth_.setSubLevel(Globals()->GetParameter(kParam_SubLevel));
synth_.setSubOctave(static_cast<int>(Globals()->GetParameter(kParam_SubOctave)) == 1 ? -2 : -1);
synth_.setCutoffNorm(Globals()->GetParameter(kParam_Cutoff));
synth_.setResonance(Globals()->GetParameter(kParam_Resonance));
synth_.setEnvMod(Globals()->GetParameter(kParam_EnvMod));
synth_.setNormalDecayMs(Globals()->GetParameter(kParam_NormDecay));
synth_.setAccentDecayMs(Globals()->GetParameter(kParam_AccDecay));
synth_.setAccentAmount(Globals()->GetParameter(kParam_AccentAmt));
synth_.setAccentResBoost(Globals()->GetParameter(kParam_AccResBoost));
synth_.setFilterFM(Globals()->GetParameter(kParam_FilterFM));
synth_.setFmEnvMode(static_cast<int>(Globals()->GetParameter(kParam_FmEnv)) == 1);
synth_.setMuffler(Globals()->GetParameter(kParam_Muffler));
synth_.setDrive(Globals()->GetParameter(kParam_Drive));
synth_.setTone(Globals()->GetParameter(kParam_Tone));
synth_.setMasterVolume(Globals()->GetParameter(kParam_MasterVol));
synth_.setOsc2Waveform(static_cast<int>(Globals()->GetParameter(kParam_Osc2Wave)));
synth_.setOsc2Level(Globals()->GetParameter(kParam_Osc2Level));
synth_.setOsc2Semitones(Globals()->GetParameter(kParam_Osc2Semi));
synth_.setOsc2FineCents(Globals()->GetParameter(kParam_Osc2Fine));
synth_.setOsc2Ring(Globals()->GetParameter(kParam_Osc2Ring));
synth_.setLfoWaveform(static_cast<int>(Globals()->GetParameter(kParam_LfoWave)));
synth_.setLfoRateHz(Globals()->GetParameter(kParam_LfoRate));
synth_.setLfoSyncIndex(static_cast<int>(Globals()->GetParameter(kParam_LfoSync)));
synth_.setLfoRetrig(static_cast<int>(Globals()->GetParameter(kParam_LfoRetrig)) == 1);
synth_.setModSlot(0, static_cast<int>(Globals()->GetParameter(kParam_ModDest1)), Globals()->GetParameter(kParam_ModAmt1));
synth_.setModSlot(1, static_cast<int>(Globals()->GetParameter(kParam_ModDest2)), Globals()->GetParameter(kParam_ModAmt2));
synth_.setModSlot(2, static_cast<int>(Globals()->GetParameter(kParam_ModDest3)), Globals()->GetParameter(kParam_ModAmt3));
synth_.setChorusMix(Globals()->GetParameter(kParam_ChorusMix));
synth_.setChorusRate(Globals()->GetParameter(kParam_ChorusRate));
synth_.setDelayMix(Globals()->GetParameter(kParam_DelayMix));
synth_.setDelayTimeIndex(static_cast<int>(Globals()->GetParameter(kParam_DelayTime)));
synth_.setDelayFeedback(Globals()->GetParameter(kParam_DelayFb));
    synth_.setReverbMix(Globals()->GetParameter(kParam_ReverbMix));
    synth_.setReverbSize(Globals()->GetParameter(kParam_ReverbSize));
const float tr = Globals()->GetParameter(kParam_Transpose);
synth_.setTransposeSemitones(tr);
seq_.transpose_ = static_cast<int>(tr);
}
OSStatus DreamACiD_AU::HandleNoteOn(UInt8 inChannel, UInt8 inNoteNumber, UInt8 inVelocity, UInt32) {
    if (inVelocity == 0) return HandleNoteOff(inChannel, inNoteNumber, 0, 0);
    const int note = td3mo_ppc::clampi(static_cast<int>(inNoteNumber), 12, 115);
    const float vel = static_cast<float>(inVelocity) / 127.0f;
    const bool slide = !heldNotes_.empty();
    for (size_t i = 0; i < heldNotes_.size(); ++i) {
        if (heldNotes_[i].channel == inChannel && heldNotes_[i].note == note) { heldNotes_.erase(heldNotes_.begin() + i); break; }
    }
    HeldNote hn; hn.channel = inChannel; hn.note = note;
    heldNotes_.push_back(hn);
    activeMpeChannel_ = static_cast<int>(inChannel); activeMpeNote_ = note;
    externalMidiHoldSamples_ = static_cast<int>(GetOutput(0)->GetStreamFormat().mSampleRate * 0.35);
    synth_.setMPEValues(mpePitchSemis_, mpePressure_, mpeSlideCC74_);
    synth_.noteOn(note, vel, slide);
    return noErr;
}
OSStatus DreamACiD_AU::HandleNoteOff(UInt8 inChannel, UInt8 inNoteNumber, UInt8, UInt32) {
    const int note = td3mo_ppc::clampi(static_cast<int>(inNoteNumber), 12, 115);
    for (size_t i = 0; i < heldNotes_.size(); ++i) {
        if (heldNotes_[i].channel == inChannel && heldNotes_[i].note == note) { heldNotes_.erase(heldNotes_.begin() + i); break; }
    }
    externalMidiHoldSamples_ = static_cast<int>(GetOutput(0)->GetStreamFormat().mSampleRate * 0.35);
    if (heldNotes_.empty()) {
        activeMpeChannel_ = -1; activeMpeNote_ = -1; mpePressure_ = 0.0f;
        synth_.setMPEValues(mpePitchSemis_, mpePressure_, mpeSlideCC74_);
        synth_.noteOff(note);
    } else {
        activeMpeChannel_ = static_cast<int>(heldNotes_.back().channel); activeMpeNote_ = heldNotes_.back().note;
        synth_.setMPEValues(mpePitchSemis_, mpePressure_, mpeSlideCC74_);
        synth_.noteOn(heldNotes_.back().note, 0.5f, true);
    }
    return noErr;
}
OSStatus DreamACiD_AU::HandleAllNotesOff(UInt8) {
    heldNotes_.clear(); activeMpeChannel_ = -1; activeMpeNote_ = -1; externalMidiHoldSamples_ = 0;
    mpePitchSemis_ = mpePressure_ = mpeSlideCC74_ = 0.0f;
    synth_.setMPEValues(0.0f, 0.0f, 0.0f); synth_.allNotesOff();
    return noErr;
}
OSStatus DreamACiD_AU::HandlePitchWheel(UInt8 inChannel, UInt8 inPitch1, UInt8 inPitch2, UInt32) {
    const int ch = static_cast<int>(inChannel);
    if (ch == activeMpeChannel_ || ch == 0 || activeMpeChannel_ == -1) {
        const int raw14 = (static_cast<int>(inPitch2) << 7) | static_cast<int>(inPitch1);
        mpePitchSemis_ = td3mo_ppc::clampf(((static_cast<float>(raw14) - 8192.0f) / 8192.0f) * 48.0f, -48.0f, 48.0f);
        synth_.setMPEValues(mpePitchSemis_, mpePressure_, mpeSlideCC74_);
    }
    return noErr;
}
OSStatus DreamACiD_AU::HandleChannelPressure(UInt8 inChannel, UInt8 inValue, UInt32) {
    const int ch = static_cast<int>(inChannel);
    if (ch == activeMpeChannel_ || ch == 0 || activeMpeChannel_ == -1) {
        mpePressure_ = td3mo_ppc::clampf(static_cast<float>(inValue) / 127.0f, 0.0f, 1.0f);
        synth_.setMPEValues(mpePitchSemis_, mpePressure_, mpeSlideCC74_);
    }
    return noErr;
}
OSStatus DreamACiD_AU::HandlePolyPressure(UInt8, UInt8 inKey, UInt8 inValue, UInt32) {
    if (static_cast<int>(inKey) == activeMpeNote_ || activeMpeNote_ == -1) {
        mpePressure_ = td3mo_ppc::clampf(static_cast<float>(inValue) / 127.0f, 0.0f, 1.0f);
        synth_.setMPEValues(mpePitchSemis_, mpePressure_, mpeSlideCC74_);
    }
    return noErr;
}
OSStatus DreamACiD_AU::HandleControlChange(UInt8 inChannel, UInt8 inController, UInt8 inValue, UInt32) {
    const int ch = static_cast<int>(inChannel);
    if (inController == 74 && (ch == activeMpeChannel_ || ch == 0 || activeMpeChannel_ == -1)) {
        mpeSlideCC74_ = td3mo_ppc::clampf(static_cast<float>(inValue) / 127.0f, 0.0f, 1.0f);
        synth_.setMPEValues(mpePitchSemis_, mpePressure_, mpeSlideCC74_);
    }
    return noErr;
}
OSStatus DreamACiD_AU::Render(AudioUnitRenderActionFlags&,
const AudioTimeStamp&,
UInt32 inNumberFrames) {
const double curSr = GetOutput(0)->GetStreamFormat().mSampleRate;
static double lastSr = 0.0;
if (curSr > 1000.0 && curSr != lastSr) {
    lastSr = curSr;
    synth_.setSampleRate(curSr);
    seq_.setSampleRate(curSr);
}
SyncParametersToDSP();
AudioBufferList& bufList = GetOutput(0)->GetBufferList();
float* outL = static_cast<float*>(bufList.mBuffers[0].mData);
float* outR = (bufList.mNumberBuffers > 1) ? static_cast<float*>(bufList.mBuffers[1].mData) : outL;
Float64 hostBpm = 135.0;
Float64 hostBeat = -1.0;
Boolean hostPlaying = false;
if (CallHostBeatAndTempo(&hostBeat, &hostBpm) != noErr) hostBpm = 135.0;
Boolean isPlaying = false;
if (CallHostTransportState(&isPlaying, NULL, NULL, NULL, NULL, NULL) == noErr) {
    hostPlaying = isPlaying;
}
for (UInt32 i = 0; i < inNumberFrames; ++i) {
        if ((i & 7) == 0) { scopeBuf_[scopePos_ & 63] = outL[i]; ++scopePos_; }
if (!heldNotes_.empty() || externalMidiHoldSamples_ > 0) { if (externalMidiHoldSamples_ > 0) --externalMidiHoldSamples_; } else { seq_.advanceSample(synth_, hostBpm, hostPlaying != 0, hostBeat); }
float l = 0.0f, r = 0.0f;
synth_.processStereoSample(l, r);
outL[i] = l;
if (outR != outL) outR[i] = r;
}
return noErr;
}
