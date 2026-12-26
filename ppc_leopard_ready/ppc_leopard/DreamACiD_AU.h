#ifndef DREAMACID_AU_H
#define DREAMACID_AU_H

#include "MusicDeviceBase.h"
#include "TD3MODSP_PPC.hpp"
#include "DreamACiD_Sequencer.hpp"
#include <vector>

enum {
    kParam_Waveform = 0,
    kParam_SlideTime,
    kParam_SubLevel,
    kParam_SubOctave,
    kParam_Cutoff,
    kParam_Resonance,
    kParam_EnvMod,
    kParam_NormDecay,
    kParam_AccDecay,
    kParam_AccentAmt,
    kParam_AccResBoost,
    kParam_FilterFM,
    kParam_FmEnv,
    kParam_Muffler,
    kParam_Drive,
    kParam_Tone,
    kParam_MasterVol,
    kParam_Osc2Wave,
    kParam_Osc2Level,
    kParam_Osc2Semi,
    kParam_Osc2Fine,
    kParam_Osc2Ring,
    kParam_LfoWave,
    kParam_LfoRate,
    kParam_LfoSync,
    kParam_LfoRetrig,
    kParam_ModDest1,
    kParam_ModAmt1,
    kParam_ModDest2,
    kParam_ModAmt2,
    kParam_ModDest3,
    kParam_ModAmt3,
    kParam_ChorusMix,
    kParam_ChorusRate,
    kParam_DelayMix,
    kParam_DelayTime,
    kParam_DelayFb,
    kParam_ReverbMix,
    kParam_ReverbSize,
    kParam_Transpose,
    kNumDreamACiDParams
};

class DreamACiD_AU : public MusicDeviceBase {
public:
    DreamACiD_AU(ComponentInstance inComponentInstance);
    virtual ~DreamACiD_AU();

    virtual ComponentResult Initialize();
    virtual void Cleanup();
    virtual ComponentResult Reset(AudioUnitScope inScope, AudioUnitElement inElement);

    virtual ComponentResult GetParameterInfo(AudioUnitScope inScope,
                                             AudioUnitParameterID inParameterID,
                                             AudioUnitParameterInfo& outParameterInfo);

    virtual ComponentResult GetPropertyInfo(AudioUnitPropertyID inID,
                                            AudioUnitScope inScope,
                                            AudioUnitElement inElement,
                                            UInt32& outDataSize,
                                            Boolean& outWritable);

    virtual ComponentResult GetProperty(AudioUnitPropertyID inID,
                                        AudioUnitScope inScope,
                                        AudioUnitElement inElement,
                                        void* outData);

    virtual OSStatus HandleNoteOn(UInt8 inChannel, UInt8 inNoteNumber, UInt8 inVelocity, UInt32 inStartFrame);
    virtual OSStatus HandleNoteOff(UInt8 inChannel, UInt8 inNoteNumber, UInt8 inVelocity, UInt32 inStartFrame);
    virtual OSStatus HandleAllNotesOff(UInt8 inChannel);
    virtual OSStatus HandlePitchWheel(UInt8 inChannel, UInt8 inPitch1, UInt8 inPitch2, UInt32 inStartFrame);
    virtual OSStatus HandleChannelPressure(UInt8 inChannel, UInt8 inValue, UInt32 inStartFrame);
    virtual OSStatus HandlePolyPressure(UInt8 inChannel, UInt8 inKey, UInt8 inValue, UInt32 inStartFrame);
    virtual OSStatus HandleControlChange(UInt8 inChannel, UInt8 inController, UInt8 inValue, UInt32 inStartFrame);

    virtual ComponentResult StartNote(MusicDeviceInstrumentID inInstrument, MusicDeviceGroupID inGroupID, NoteInstanceID *outNoteInstanceID, UInt32 inOffsetSampleFrame, const MusicDeviceNoteParams &inParams) {
        if (outNoteInstanceID) *outNoteInstanceID = static_cast<NoteInstanceID>(inParams.mPitch);
        return HandleNoteOn(static_cast<UInt8>(inGroupID), static_cast<UInt8>(inParams.mPitch), static_cast<UInt8>(inParams.mVelocity), inOffsetSampleFrame);
    }
    virtual ComponentResult StopNote(MusicDeviceGroupID inGroupID, NoteInstanceID inNoteInstanceID, UInt32 inOffsetSampleFrame) {
        return HandleNoteOff(static_cast<UInt8>(inGroupID), static_cast<UInt8>(inNoteInstanceID), 0, inOffsetSampleFrame);
    }

    virtual OSStatus Render(AudioUnitRenderActionFlags& ioActionFlags,
                            const AudioTimeStamp& inTimeStamp,
                            UInt32 inNumberFrames);

    virtual bool StreamFormatWritable(AudioUnitScope scope, AudioUnitElement element) { return true; }
    virtual ComponentResult Version() { return 0x00040400; }
    virtual UInt32 SupportedNumChannels(const AUChannelInfo** outInfo) const {
        static const AUChannelInfo info = { 0, 2 };
        if (outInfo) *outInfo = &info;
        return 1;
    }
    virtual int GetNumCustomUIComponents() { return 1; }
    virtual void GetUIComponentDescs(ComponentDescription* inDescArray);

    void LoadPreset(int index);
    void RandomizeAll();
    td3mo_ppc::SequencerEngine& GetSequencer() { return seq_; }
    float scopeBuf_[64];
    int scopePos_;
    const td3mo_ppc::TD3MOSynth& GetSynth() const { return synth_; }

public:
    int GetCurrentPreset() const { return currentPreset_; }
private:
    void SyncParametersToDSP();

    td3mo_ppc::TD3MOSynth synth_;
    td3mo_ppc::SequencerEngine seq_;
    struct HeldNote { UInt8 channel; int note; };
    std::vector<HeldNote> heldNotes_;
    int activeMpeChannel_, activeMpeNote_, externalMidiHoldSamples_;
    float mpePitchSemis_, mpePressure_, mpeSlideCC74_;
    int currentPreset_;
};

#endif
