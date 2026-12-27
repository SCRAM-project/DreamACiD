#include <xmmintrin.h>
#include <pmmintrin.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"

TD3MOAudioProcessor::TD3MOAudioProcessor()
: AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
apvts(*this, nullptr, "PARAMETERS", createParameterLayout()) {
    pWaveform_    = apvts.getRawParameterValue("waveform");
    pSlideTime_   = apvts.getRawParameterValue("slideTime");
    pSubLevel_    = apvts.getRawParameterValue("subLevel");
    pSubOctave_   = apvts.getRawParameterValue("subOctave");
    pCutoff_      = apvts.getRawParameterValue("cutoff");
    pResonance_   = apvts.getRawParameterValue("resonance");
    pEnvMod_      = apvts.getRawParameterValue("envMod");
    pNormDecay_   = apvts.getRawParameterValue("normDecay");
    pAccDecay_    = apvts.getRawParameterValue("accDecay");
    pAccentAmt_   = apvts.getRawParameterValue("accentAmt");
    pAccResBoost_ = apvts.getRawParameterValue("accResBoost");
    pFilterFM_    = apvts.getRawParameterValue("filterFM");
    pFmEnv_       = apvts.getRawParameterValue("fmEnv");
    pMuffler_     = apvts.getRawParameterValue("muffler");
    pDrive_       = apvts.getRawParameterValue("drive");
    pTone_        = apvts.getRawParameterValue("tone");
    pMasterVol_   = apvts.getRawParameterValue("masterVol");
    pTranspose_   = apvts.getRawParameterValue("transpose");
    apvts.addParameterListener("transpose", this);

    pOsc2Wave_    = apvts.getRawParameterValue("osc2Wave");
    pOsc2Level_   = apvts.getRawParameterValue("osc2Level");
    pOsc2Semi_    = apvts.getRawParameterValue("osc2Semi");
    pOsc2Fine_    = apvts.getRawParameterValue("osc2Fine");
    pOsc2Ring_    = apvts.getRawParameterValue("osc2Ring");
    pOsc3Level_   = apvts.getRawParameterValue("osc3Level");
    pOsc3Morph_   = apvts.getRawParameterValue("osc3Morph");
    pOsc3Semi_    = apvts.getRawParameterValue("osc3Semi");
    pOsc3Fine_    = apvts.getRawParameterValue("osc3Fine");
    pOsc4Level_   = apvts.getRawParameterValue("osc4Level");
    pOsc4Morph_   = apvts.getRawParameterValue("osc4Morph");
    pOsc4Semi_    = apvts.getRawParameterValue("osc4Semi");
    pOsc4Fine_    = apvts.getRawParameterValue("osc4Fine");

    pLfoWave_     = apvts.getRawParameterValue("lfoWave");
    pLfoRate_     = apvts.getRawParameterValue("lfoRate");
    pLfoSync_     = apvts.getRawParameterValue("lfoSync");
    pLfoRetrig_   = apvts.getRawParameterValue("lfoRetrig");

    pChorusMix_   = apvts.getRawParameterValue("chorusMix");
    pChorusRate_  = apvts.getRawParameterValue("chorusRate");
    pDelayMix_    = apvts.getRawParameterValue("delayMix");
    pDelayTime_   = apvts.getRawParameterValue("delayTime");
    pDelayFb_     = apvts.getRawParameterValue("delayFb");
    pReverbMix_  = apvts.getRawParameterValue("reverbMix");
    pReverbSize_ = apvts.getRawParameterValue("reverbSize");
    pStepSkip_   = apvts.getRawParameterValue("stepSkipMode");

    for (int i = 0; i < 3; ++i) {
        pModDest_[i] = apvts.getRawParameterValue("modDest" + juce::String(i + 1));
        pModAmt_[i]  = apvts.getRawParameterValue("modAmt" + juce::String(i + 1));
    }
    heldNotes_.reserve(16);

    initFactoryPresets();
    scanUserPresets();
    initDefaultSequence();
    loadAutoSession();
}

juce::AudioProcessorValueTreeState::ParameterLayout TD3MOAudioProcessor::createParameterLayout() {
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{"waveform", 1}, "Waveform", juce::StringArray{"Saw", "Square"}, 0));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"slideTime", 1}, "Slide Time", juce::NormalisableRange<float>(5.0f, 250.0f, 0.1f, 0.5f), 60.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"subLevel", 1}, "Sub Osc Level", 0.0f, 1.0f, 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{"subOctave", 1}, "Sub Octave", juce::StringArray{"-1 Oct", "-2 Oct"}, 0));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"cutoff", 1}, "Cutoff", 0.0f, 1.0f, 0.45f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"resonance", 1}, "Resonance", 0.0f, 1.0f, 0.35f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"envMod", 1}, "Env Mod", 0.0f, 1.0f, 0.5f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"normDecay", 1}, "Normal Decay", juce::NormalisableRange<float>(15.0f, 3000.0f, 1.0f, 0.4f), 250.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"accDecay", 1}, "Accent Decay", juce::NormalisableRange<float>(15.0f, 2000.0f, 1.0f, 0.4f), 120.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"accentAmt", 1}, "Accent", 0.0f, 1.0f, 0.5f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"accResBoost", 1}, "Acc Res Boost", 0.0f, 1.0f, 0.25f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"filterFM", 1}, "Filter FM", 0.0f, 1.0f, 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{"fmEnv", 1}, "FM Env Mode", juce::StringArray{"Direct", "Env"}, 0));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"muffler", 1}, "Muffler", 0.0f, 1.0f, 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"drive", 1}, "Overdrive", 0.0f, 1.0f, 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"tone", 1}, "Tone", 0.0f, 1.0f, 0.5f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"masterVol", 1}, "Volume", 0.0f, 1.5f, 0.7f));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{"osc2Wave", 1}, "Osc 2 Wave", juce::StringArray{"Saw", "Square", "Triangle", "Sine"}, 3));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"osc2Level", 1}, "Osc 2 Mix", 0.0f, 1.0f, 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"osc2Semi", 1}, "Osc 2 Semi", -24.0f, 24.0f, -12.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"osc2Fine", 1}, "Osc 2 Fine", -50.0f, 50.0f, 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"osc2Ring", 1}, "Osc 2 Ring", 0.0f, 1.0f, 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"osc3Level", 1}, "Osc 3 WT Mix", 0.0f, 1.0f, 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"osc3Morph", 1}, "Osc 3 WT Pos", 0.0f, 1.0f, 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"osc3Semi", 1}, "Osc 3 Semi", -24.0f, 24.0f, 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"osc3Fine", 1}, "Osc 3 Fine", -50.0f, 50.0f, 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"osc4Level", 1}, "Osc 4 WT Mix", 0.0f, 1.0f, 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"osc4Morph", 1}, "Osc 4 WT Pos", 0.0f, 1.0f, 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"osc4Semi", 1}, "Osc 4 Semi", -24.0f, 24.0f, 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"osc4Fine", 1}, "Osc 4 Fine", -50.0f, 50.0f, 0.0f));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{"lfoWave", 1}, "LFO Wave",
        juce::StringArray{"Sine", "Triangle", "Saw Down", "Saw Up", "Square", "S&H Random"}, 0));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"lfoRate", 1}, "LFO Rate",
        juce::NormalisableRange<float>(0.05f, 45.0f, 0.01f, 0.4f), 2.5f));
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{"lfoSync", 1}, "LFO Sync",
        juce::StringArray{"FREE", "1/1", "1/2", "1/4", "1/8", "1/16", "1/32", "1/8T", "1/16T"}, 0));
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{"lfoRetrig", 1}, "LFO Retrig", juce::StringArray{"Off", "On"}, 0));

    const juce::StringArray modDests{"OFF", "CUTOFF", "RESONANCE", "FILTER FM", "ENV MOD",
        "OSC1 PITCH", "OSC2 PITCH", "OSC2 MIX", "RING 2->1", "OVERDRIVE", "VOLUME", "WT A POS", "WT A PITCH", "WT A MIX", "WT B POS", "WT B PITCH", "WT B MIX"};
        for (int i = 1; i <= 3; ++i) {
            params.push_back(std::make_unique<juce::AudioParameterChoice>(
                juce::ParameterID{"modDest" + juce::String(i), 1}, "Mod Dest " + juce::String(i), modDests, 0));
            params.push_back(std::make_unique<juce::AudioParameterFloat>(
                juce::ParameterID{"modAmt" + juce::String(i), 1}, "Mod Amt " + juce::String(i), -1.0f, 1.0f, 0.0f));
        }

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{"chorusMix", 1}, "BBD Chorus Mix", 0.0f, 1.0f, 0.0f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{"chorusRate", 1}, "BBD Chorus Rate",
            juce::NormalisableRange<float>(0.1f, 6.0f, 0.01f, 0.5f), 0.65f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{"delayMix", 1}, "Tape Delay Mix", 0.0f, 1.0f, 0.0f));
        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID{"delayTime", 1}, "Tape Delay Time",
            juce::StringArray{"1/32", "1/16", "1/16D", "1/8", "1/8D", "1/4", "1/4D", "1/2"}, 4));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{"delayFb", 1}, "Tape Delay Feedback", 0.0f, 0.90f, 0.42f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{"reverbMix", 1}, "FDN Reverb Mix", 0.0f, 1.0f, 0.0f));
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{"reverbSize", 1}, "FDN Reverb Size", 0.0f, 1.0f, 0.68f));
        params.push_back(std::make_unique<juce::AudioParameterChoice>(
            juce::ParameterID{"stepSkipMode", 1}, "Step Skip Mode",
            juce::StringArray{"ODD MUTE", "ALL STEPS", "EVEN MUTE"}, 1));

        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{"transpose", 1}, "Transpose",
            juce::NormalisableRange<float>(-24.0f, 24.0f, 1.0f), 0.0f));
        return { params.begin(), params.end() };
}

void TD3MOAudioProcessor::initFactoryPresets() {
    presets_ = {
        { "01: Classic 303 Saw",      0, 62.0f, 0.00f, 0, 0.36f, 0.68f, 0.64f, 240.0f, 110.0f, 0.72f, 0.00f, 0.00f, 0.12f, 0.55f, 0.75f },
        { "02: Devil Fish Squelch",   0, 75.0f, 0.35f, 0, 0.28f, 0.88f, 0.82f, 320.0f, 95.0f,  0.92f, 0.18f, 0.25f, 0.38f, 0.62f, 0.72f },
        { "03: Hollow Square Acid",   1, 55.0f, 0.25f, 0, 0.42f, 0.74f, 0.68f, 210.0f, 120.0f, 0.80f, 0.05f, 0.15f, 0.22f, 0.50f, 0.75f },
        { "04: Sub Monster -2 Oct",   0, 48.0f, 0.85f, 1, 0.24f, 0.52f, 0.48f, 280.0f, 140.0f, 0.65f, 0.00f, 0.45f, 0.30f, 0.35f, 0.78f },
        { "05: Hard Rave Distortion", 0, 82.0f, 0.45f, 0, 0.32f, 0.84f, 0.78f, 190.0f, 85.0f,  0.95f, 0.28f, 0.35f, 0.78f, 0.72f, 0.68f },
        { "06: Rubber Liquid FM",     1, 90.0f, 0.20f, 0, 0.38f, 0.92f, 0.75f, 360.0f, 130.0f, 0.88f, 0.48f, 0.20f, 0.18f, 0.58f, 0.72f },
        { "07: Muffled Deep Bass",    1, 40.0f, 0.60f, 1, 0.22f, 0.40f, 0.38f, 220.0f, 115.0f, 0.55f, 0.00f, 0.75f, 0.15f, 0.30f, 0.80f },
        { "08: Screaming 303 Lead",   0, 68.0f, 0.15f, 0, 0.52f, 0.95f, 0.90f, 420.0f, 105.0f, 1.00f, 0.22f, 0.10f, 0.55f, 0.80f, 0.65f },
        { "09: DarkPsy FM Meat",      0, 88.0f, 0.40f, 0, 0.26f, 0.92f, 0.85f, 210.0f, 85.0f,  0.98f, 0.86f, 0.30f, 0.52f, 0.68f, 0.68f },
        { "10: Forest Acid Squelch",  1, 95.0f, 0.30f, 0, 0.31f, 0.96f, 0.88f, 340.0f, 110.0f, 0.95f, 0.72f, 0.22f, 0.34f, 0.56f, 0.70f },
        { "11: Rolling PsyBass 148",  0, 25.0f, 0.00f, 0, 0.19f, 0.42f, 0.76f, 135.0f, 95.0f,  0.85f, 0.04f, 0.20f, 0.28f, 0.45f, 0.82f, 3, 0.88f, -12.0f, 0.0f, 0.00f },
        { "12: DarkPsy Dual Ring",    0, 85.0f, 0.20f, 0, 0.28f, 0.90f, 0.84f, 220.0f, 90.0f,  0.96f, 0.65f, 0.25f, 0.48f, 0.66f, 0.70f, 1, 0.55f,   7.0f, 14.0f, 0.62f },
        { "13: Serum Acid Formant",   0, 72.0f, 0.25f, 0, 0.34f, 0.86f, 0.78f, 260.0f, 95.0f,  0.90f, 0.15f, 0.15f, 0.32f, 0.62f, 0.72f, 3, 0.00f, -12.0f, 0.0f, 0.00f },
        { "14: Dual WT Cyber Lead",   0, 65.0f, 0.00f, 0, 0.46f, 0.82f, 0.80f, 310.0f, 110.0f, 0.88f, 0.10f, 0.05f, 0.40f, 0.70f, 0.70f, 0, 0.35f,   7.0f, 8.0f, 0.00f },
        { "15: Neuro Reese Morph",    0, 80.0f, 0.55f, 1, 0.25f, 0.58f, 0.52f, 290.0f, 130.0f, 0.75f, 0.08f, 0.25f, 0.45f, 0.48f, 0.76f, 0, 0.60f,   0.0f, 18.0f, 0.00f },
        { "16: Crystal FM Bell 303",  1, 55.0f, 0.30f, 0, 0.48f, 0.76f, 0.72f, 380.0f, 120.0f, 0.85f, 0.20f, 0.00f, 0.22f, 0.74f, 0.70f, 3, 0.40f,  12.0f, 5.0f, 0.00f },
        { "17: Psytrance Squelch WT", 0, 90.0f, 0.20f, 0, 0.30f, 0.94f, 0.86f, 240.0f, 90.0f,  0.96f, 0.55f, 0.20f, 0.42f, 0.64f, 0.70f, 1, 0.45f, -12.0f, 0.0f, 0.35f },
        { "18: Hyperion Dual Morph",  1, 78.0f, 0.40f, 0, 0.38f, 0.84f, 0.78f, 340.0f, 105.0f, 0.92f, 0.24f, 0.12f, 0.36f, 0.66f, 0.70f, 2, 0.50f,  12.0f, -9.0f, 0.25f }
    };
}

void TD3MOAudioProcessor::initDefaultSequence() {
    const juce::SpinLock::ScopedLockType sl(seqLock_);
    const int notes[16]   = { 0, 0, 12, 0, 3, 0, 7, 10, 0, 12, 0, 7, 5, 3, 7, 10 };
    const bool gates[16]  = { true, true, true, false, true, true, true, true, true, true, false, true, true, true, true, true };
    const bool acc[16]    = { true, false, true, false, false, false, true, false, true, false, false, true, false, false, true, true };
    const bool slides[16] = { false, true, false, false, false, true, false, false, false, true, false, false, true, false, false, true };

    for (int i = 0; i < kMaxSteps; ++i) {
        const int idx = i % 16;
        steps_[i].note = notes[idx] % 12;
        steps_[i].octave = (notes[idx] >= 12) ? 1 : 0;
        steps_[i].gate = gates[idx];
        steps_[i].accent = acc[idx];
        steps_[i].slide = slides[idx];
    }
}

void TD3MOAudioProcessor::scanUserPresets() {
    userPresetFiles_.clear();
    auto dir = juce::File::getSpecialLocation(juce::File::userHomeDirectory)
    .getChildFile(".config/TD3MO_Synth/UserPresets");
    dir.createDirectory();
    auto files = dir.findChildFiles(juce::File::findFiles, false, "*.xml");
    files.sort();
    userPresetFiles_ = files;
}

bool TD3MOAudioProcessor::isUserPreset(int index) const {
    return index >= static_cast<int>(presets_.size())
    && index < static_cast<int>(presets_.size()) + userPresetFiles_.size();
}

bool TD3MOAudioProcessor::saveUserPreset(const juce::String& rawName) {
    auto cleanName = juce::File::createLegalFileName(rawName.trim());
    if (cleanName.isEmpty()) return false;

    auto dir = juce::File::getSpecialLocation(juce::File::userHomeDirectory)
    .getChildFile(".config/TD3MO_Synth/UserPresets");
    dir.createDirectory();
    auto targetFile = dir.getChildFile(cleanName + ".xml");

    juce::MemoryBlock mb;
    getStateInformation(mb);
    if (auto xml = getXmlFromBinary(mb.getData(), static_cast<int>(mb.getSize()))) {
        if (xml->writeTo(targetFile)) {
            scanUserPresets();
            for (int i = 0; i < userPresetFiles_.size(); ++i) {
                if (userPresetFiles_[i] == targetFile) {
                    currentPresetIndex_ = static_cast<int>(presets_.size()) + i;
                    break;
                }
            }
            return true;
        }
    }
    return false;
}

bool TD3MOAudioProcessor::deleteUserPreset(int index) {
    if (!isUserPreset(index)) return false;
    const int uIdx = index - static_cast<int>(presets_.size());
    if (userPresetFiles_[uIdx].deleteFile()) {
        scanUserPresets();
        currentPresetIndex_ = 0;
        return true;
    }
    return false;
}

void TD3MOAudioProcessor::loadFactoryPreset(int index) {
    currentPresetIndex_ = index;
    if (isUserPreset(index)) {
        const int uIdx = index - static_cast<int>(presets_.size());
        if (auto xml = juce::XmlDocument::parse(userPresetFiles_[uIdx])) {
            juce::MemoryBlock mb;
            copyXmlToBinary(*xml, mb);
            setStateInformation(mb.getData(), static_cast<int>(mb.getSize()));
            currentPresetIndex_ = index;
        }
        return;
    }
    if (index < 0 || index >= static_cast<int>(presets_.size())) return;
    currentPresetIndex_ = index;
    const auto& p = presets_[static_cast<size_t>(index)];

    auto setParam = [this](const juce::String& id, float realVal) {
        if (auto* param = apvts.getParameter(id)) {
            param->setValueNotifyingHost(param->convertTo0to1(realVal));
        }
    };

    setParam("waveform",  static_cast<float>(p.waveform));
    setParam("slideTime", p.slideTime);
    setParam("subLevel",  p.subLevel);
    setParam("subOctave", static_cast<float>(p.subOctave));
    setParam("cutoff",    p.cutoff);
    setParam("resonance", p.resonance);
    setParam("envMod",    p.envMod);
    setParam("normDecay", p.normDecay);
    setParam("accDecay",  p.accDecay);
    setParam("accentAmt", p.accentAmt);
    setParam("filterFM",  p.filterFM);
    setParam("muffler",   p.muffler);
    setParam("drive",     p.drive);
    setParam("tone",      p.tone);
    setParam("masterVol", p.masterVol);
    setParam("osc2Wave",  static_cast<float>(p.osc2Wave));
    setParam("osc2Level", p.osc2Level);
    setParam("osc2Semi",  p.osc2Semi);
    setParam("osc2Fine",  p.osc2Fine);
        setParam("osc2Ring",  p.osc2Ring);

    // Сброс WT по умолчанию для классических пресетов 1..12
    setParam("osc3Level", 0.0f); setParam("osc3Morph", 0.0f); setParam("osc3Semi", 0.0f); setParam("osc3Fine", 0.0f);
    setParam("osc4Level", 0.0f); setParam("osc4Morph", 0.0f); setParam("osc4Semi", 0.0f); setParam("osc4Fine", 0.0f);

    auto tryLoadWt = [this](int oscNum, const juce::String& fileName) {
        juce::File candidates[] = {
            juce::File("/home/scram/Projects/TD3MO_Synth/Wavetables_v5").getChildFile(fileName),
            juce::File::getSpecialLocation(juce::File::currentExecutableFile).getParentDirectory().getChildFile("Wavetables_v5").getChildFile(fileName),
            juce::File::getSpecialLocation(juce::File::userHomeDirectory).getChildFile("Wavetables_v5").getChildFile(fileName)
        };
        for (const auto& f : candidates) {
            if (f.existsAsFile()) {
                if (oscNum == 3) loadOsc3WavetableFile(f);
                else loadOsc4WavetableFile(f);
                return;
            }
        }
    };

    if (index == 12) { // 13: Serum Acid Formant
        tryLoadWt(3, "01_Acid_Formant_64F.wav");
        setParam("osc3Level", 0.78f); setParam("osc3Morph", 0.25f); setParam("osc3Semi", 0.0f);
        setParam("modDest1", 11.0f); setParam("modAmt1", 0.55f); // LFO -> WT A POS
    } else if (index == 13) { // 14: Dual WT Cyber Lead
        tryLoadWt(3, "04_Psy_Squelch_64F.wav");
        tryLoadWt(4, "01_Acid_Formant_64F.wav");
        setParam("osc3Level", 0.68f); setParam("osc3Morph", 0.30f); setParam("osc3Semi", 0.0f); setParam("osc3Fine", -7.0f);
        setParam("osc4Level", 0.62f); setParam("osc4Morph", 0.65f); setParam("osc4Semi", 12.0f); setParam("osc4Fine", 7.0f);
        setParam("modDest1", 11.0f); setParam("modAmt1", 0.45f);
        setParam("modDest2", 14.0f); setParam("modAmt2", -0.45f);
    } else if (index == 14) { // 15: Neuro Reese Morph
        tryLoadWt(3, "03_Reese_Bass_64F.wav");
        tryLoadWt(4, "03_Reese_Bass_64F.wav");
        setParam("osc3Level", 0.85f); setParam("osc3Morph", 0.20f); setParam("osc3Semi", -12.0f); setParam("osc3Fine", -14.0f);
        setParam("osc4Level", 0.75f); setParam("osc4Morph", 0.55f); setParam("osc4Semi", 0.0f); setParam("osc4Fine", 14.0f);
        setParam("modDest1", 11.0f); setParam("modAmt1", 0.60f);
        setParam("modDest2", 14.0f); setParam("modAmt2", 0.40f);
    } else if (index == 15) { // 16: Crystal FM Bell 303
        tryLoadWt(3, "02_FM_Bell_64F.wav");
        tryLoadWt(4, "01_Acid_Formant_64F.wav");
        setParam("osc3Level", 0.72f); setParam("osc3Morph", 0.35f); setParam("osc3Semi", 12.0f);
        setParam("osc4Level", 0.45f); setParam("osc4Morph", 0.15f); setParam("osc4Semi", 19.0f);
        setParam("modDest1", 11.0f); setParam("modAmt1", 0.50f);
    } else if (index == 16) { // 17: Psytrance Squelch WT
        tryLoadWt(3, "04_Psy_Squelch_64F.wav");
        tryLoadWt(4, "02_FM_Bell_64F.wav");
        setParam("osc3Level", 0.82f); setParam("osc3Morph", 0.40f); setParam("osc3Semi", 0.0f);
        setParam("osc4Level", 0.52f); setParam("osc4Morph", 0.25f); setParam("osc4Semi", -12.0f);
        setParam("modDest1", 11.0f); setParam("modAmt1", 0.70f);
        setParam("modDest2", 1.0f);  setParam("modAmt2", 0.35f);
    } else if (index == 17) { // 18: Hyperion Dual Morph
        tryLoadWt(3, "01_Acid_Formant_64F.wav");
        tryLoadWt(4, "03_Reese_Bass_64F.wav");
        setParam("osc3Level", 0.74f); setParam("osc3Morph", 0.50f); setParam("osc3Semi", 0.0f); setParam("osc3Fine", 9.0f);
        setParam("osc4Level", 0.70f); setParam("osc4Morph", 0.50f); setParam("osc4Semi", 12.0f); setParam("osc4Fine", -9.0f);
        setParam("modDest1", 11.0f); setParam("modAmt1", 0.65f);
        setParam("modDest2", 14.0f); setParam("modAmt2", -0.65f);
    }
    stateNeedsUiSync_.store(true, std::memory_order_release);

}

juce::StringArray TD3MOAudioProcessor::getPresetNames() const {
    juce::StringArray arr;
    for (const auto& p : presets_) arr.add(p.name);
    for (const auto& f : userPresetFiles_) arr.add("[USER] " + f.getFileNameWithoutExtension());
    return arr;
}

int TD3MOAudioProcessor::getNumPrograms() {
    return static_cast<int>(presets_.size()) + userPresetFiles_.size();
}
void TD3MOAudioProcessor::setCurrentProgram(int index) {
    // Bitwig вызывает setCurrentProgram(0) сразу после setStateInformation при рестарте движка
    if (index == 0 && (juce::Time::getMillisecondCounter() - lastStateRestoreMs_) < 2500)
        return;
    loadFactoryPreset(index);
}
const juce::String TD3MOAudioProcessor::getProgramName(int index) {
    auto names = getPresetNames();
    return (index >= 0 && index < names.size()) ? names[index] : juce::String{};
}

SequencerStep TD3MOAudioProcessor::getStep(int idx) const {
    const juce::SpinLock::ScopedLockType sl(seqLock_);
    return steps_[static_cast<size_t>(std::clamp(idx, 0, kMaxSteps - 1))];
}

void TD3MOAudioProcessor::setStep(int idx, const SequencerStep& s) {
    {
        const juce::SpinLock::ScopedLockType sl(seqLock_);
        steps_[static_cast<size_t>(std::clamp(idx, 0, kMaxSteps - 1))] = s;
    }

}

void TD3MOAudioProcessor::duplicateFirst16ToAll() {
    {
        const juce::SpinLock::ScopedLockType sl(seqLock_);
        for (int i = 16; i < kMaxSteps; ++i) {
            steps_[i] = steps_[i % 16];
        }
    }

}

void TD3MOAudioProcessor::mutateSequence(float ratio) {
    const juce::SpinLock::ScopedLockType sl(seqLock_);
    auto& rng = juce::Random::getSystemRandom();
    static constexpr int scales[5][7] = {
        { 0, 1, 3, 5, 7, 8, 10 },
        { 0, 1, 3, 5, 6, 8, 10 },
        { 0, 1, 4, 5, 7, 8, 10 },
        { 0, 1, 2, 6, 7, 8, 11 },
        { 0, 2, 3, 5, 7, 8, 10 }
    };
    const int scIdx = std::clamp(scaleIndex_.load(std::memory_order_relaxed), 0, 4);
    const int patLen = std::clamp(patternLength_.load(std::memory_order_relaxed), 1, kMaxSteps);
    const int mutateCount = std::max(1, static_cast<int>(std::round(static_cast<float>(patLen) * std::clamp(ratio, 0.05f, 1.0f))));

    std::vector<int> indices(static_cast<size_t>(patLen));
    for (int i = 0; i < patLen; ++i) indices[static_cast<size_t>(i)] = i;
    for (int i = patLen - 1; i > 0; --i) {
        const int j = rng.nextInt(i + 1);
        std::swap(indices[static_cast<size_t>(i)], indices[static_cast<size_t>(j)]);
    }

    for (int m = 0; m < mutateCount; ++m) {
        const int idx = indices[static_cast<size_t>(m)];
        auto& st = steps_[static_cast<size_t>(idx)];
        const int mode = rng.nextInt(3);
        if (mode == 0) {
            st.note = scales[scIdx][rng.nextInt(7)];
        } else if (mode == 1) {
            const int rOct = rng.nextInt(100);
            st.octave = (rOct < 25) ? -1 : ((rOct > 72) ? 1 : 0);
        } else {
            if (rng.nextBool()) st.accent = !st.accent;
            else st.slide = !st.slide;
        }
    }

}
void TD3MOAudioProcessor::randomizeSequence() {
    const juce::SpinLock::ScopedLockType sl(seqLock_);
    auto& rng = juce::Random::getSystemRandom();
    static constexpr int scales[5][7] = {
        { 0, 1, 3, 5, 7, 8, 10 },
        { 0, 1, 3, 5, 6, 8, 10 },
        { 0, 1, 4, 5, 7, 8, 10 },
        { 0, 1, 2, 6, 7, 8, 11 },
        { 0, 2, 3, 5, 7, 8, 10 }
    };
    const int scIdx = std::clamp(scaleIndex_.load(std::memory_order_relaxed), 0, 4);

    for (int i = 0; i < kMaxSteps; ++i) {
        steps_[i].note = scales[scIdx][rng.nextInt(7)];
        const int rOct = rng.nextInt(100);
        steps_[i].octave = (rOct < 24) ? -1 : ((rOct > 72) ? 1 : 0);
        steps_[i].gate = (i % 4 == 0) ? (rng.nextFloat() < 0.94f) : (rng.nextFloat() < 0.74f);
        steps_[i].accent = steps_[i].gate && (rng.nextFloat() < 0.36f);
        steps_[i].slide = steps_[i].gate && (rng.nextFloat() < 0.32f);
    }

}

void TD3MOAudioProcessor::randomizeAll() {
    randomizeSequence();
    auto& rng = juce::Random::getSystemRandom();
    auto setNorm = [this](const juce::String& id, float normVal) {
        if (auto* param = apvts.getParameter(id)) {
            param->setValueNotifyingHost(std::clamp(normVal, 0.0f, 1.0f));
        }
    };

    setNorm("waveform",    rng.nextBool() ? 1.0f : 0.0f);
    setNorm("slideTime",   0.25f + rng.nextFloat() * 0.45f);
    setNorm("subLevel",    rng.nextFloat() < 0.6f ? rng.nextFloat() * 0.75f : 0.0f);
    setNorm("subOctave",   rng.nextBool() ? 1.0f : 0.0f);
    setNorm("cutoff",      0.18f + rng.nextFloat() * 0.45f);
    setNorm("resonance",   0.55f + rng.nextFloat() * 0.42f);
    setNorm("envMod",      0.45f + rng.nextFloat() * 0.50f);
    setNorm("normDecay",   0.15f + rng.nextFloat() * 0.45f);
    setNorm("accDecay",    0.10f + rng.nextFloat() * 0.35f);
    setNorm("accentAmt",   0.55f + rng.nextFloat() * 0.45f);
    setNorm("accResBoost", 0.25f + rng.nextFloat() * 0.70f);
    setNorm("filterFM",    rng.nextFloat() < 0.4f ? rng.nextFloat() * 0.45f : 0.0f);
    setNorm("muffler",     rng.nextFloat() < 0.5f ? rng.nextFloat() * 0.60f : 0.0f);
    setNorm("drive",       rng.nextFloat() * 0.65f);
    setNorm("tone",        0.35f + rng.nextFloat() * 0.45f);
}

void TD3MOAudioProcessor::clearSequence() {
    {
        const juce::SpinLock::ScopedLockType sl(seqLock_);
        for (int i = 0; i < kMaxSteps; ++i) {
            steps_[i] = { 0, 0, false, false, false };
        }
    }

}

void TD3MOAudioProcessor::prepareToPlay(double sampleRate, int /*samplesPerBlock*/) {
    sampleRate_ = (sampleRate > 0.0) ? sampleRate : 44100.0;
    synth_.setSampleRate(sampleRate_);
    heldNotes_.clear();
    mpeState_.reset();
    samplePhase_ = 0.0;
    wasRunning_ = false;
    activeSeqMidiNote_ = -1;
    externalMidiHoldSamples_ = 0;
    seqNoteGateOpen_ = false;
    prevStepSlide_ = false;
    synth_.allNotesOff();
    currentStep_.store(-1, std::memory_order_relaxed);
    gateActive_.store(false, std::memory_order_relaxed);
    accentActive_.store(false, std::memory_order_relaxed);
    updateSynthParameters();
}

bool TD3MOAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
    const auto& out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void TD3MOAudioProcessor::updateSynthParameters() {
    synth_.setWaveform(static_cast<int>(pWaveform_->load()));
    synth_.setSlideTimeMs(pSlideTime_->load());
    synth_.setSubLevel(pSubLevel_->load());
    synth_.setSubOctave(static_cast<int>(pSubOctave_->load()) == 1 ? -2 : -1);
    synth_.setCutoffNorm(pCutoff_->load());
    synth_.setResonance(pResonance_->load());
    synth_.setEnvMod(pEnvMod_->load());
    synth_.setNormalDecayMs(pNormDecay_->load());
    synth_.setAccentDecayMs(pAccDecay_->load());
    synth_.setAccentAmount(pAccentAmt_->load());
    synth_.setAccentResBoost(pAccResBoost_->load());
    synth_.setFilterFM(pFilterFM_->load());
    synth_.setFmEnvMode(static_cast<int>(pFmEnv_->load()) == 1);
    synth_.setMuffler(pMuffler_->load());
    synth_.setDrive(pDrive_->load());
    synth_.setTone(pTone_->load());
    synth_.setMasterVolume(pMasterVol_->load());
    if (pTranspose_ != nullptr) {
        const int hostTr = juce::roundToInt(pTranspose_->load());
        if (hostTr != lastHostTranspose_) {
            lastHostTranspose_ = hostTr;
            realtimeTranspose_.store(hostTr);
        }
    }
    const int rtTr = realtimeTranspose_.load();
    synth_.setTransposeSemitones(static_cast<float>(rtTr));
    synth_.setOsc2Waveform(static_cast<int>(pOsc2Wave_->load()));
    synth_.setOsc2Level(pOsc2Level_->load());
    synth_.setOsc2Semitones(pOsc2Semi_->load());
    synth_.setOsc2FineCents(pOsc2Fine_->load());
    synth_.setOsc2Ring(pOsc2Ring_->load());
    synth_.setOsc3Level(pOsc3Level_->load());
    synth_.setOsc3MorphPos(pOsc3Morph_->load());
    synth_.setOsc3Semitones(pOsc3Semi_->load());
    synth_.setOsc3FineCents(pOsc3Fine_->load());
    synth_.setOsc4Level(pOsc4Level_->load());
    synth_.setOsc4MorphPos(pOsc4Morph_->load());
    synth_.setOsc4Semitones(pOsc4Semi_->load());
    synth_.setOsc4FineCents(pOsc4Fine_->load());
    synth_.setLfoWaveform(static_cast<int>(pLfoWave_->load()));
    synth_.setLfoRateHz(pLfoRate_->load());
    synth_.setLfoSyncIndex(static_cast<int>(pLfoSync_->load()));
    synth_.setLfoRetrig(static_cast<int>(pLfoRetrig_->load()) == 1);
    synth_.setChorusMix(pChorusMix_->load());
    synth_.setChorusRate(pChorusRate_->load());
    synth_.setDelayMix(pDelayMix_->load());
    synth_.setDelayTimeIndex(static_cast<int>(pDelayTime_->load()));
    synth_.setDelayFeedback(pDelayFb_->load());
    if (pReverbMix_)  synth_.setReverbMix(pReverbMix_->load());
    if (pReverbSize_) synth_.setReverbSize(pReverbSize_->load());
    for (int i = 0; i < 3; ++i) {
        synth_.setModSlot(i, static_cast<int>(pModDest_[i]->load()), pModAmt_[i]->load());
    }
}

void TD3MOAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) {
    _MM_SET_FLUSH_ZERO_MODE(_MM_FLUSH_ZERO_ON);
    _MM_SET_DENORMALS_ZERO_MODE(_MM_DENORMALS_ZERO_ON);
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    updateSynthParameters();

    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    auto* left = buffer.getWritePointer(0);
    auto* right = (numChannels > 1) ? buffer.getWritePointer(1) : nullptr;

    double bpm = static_cast<double>(internalBpm_.load(std::memory_order_relaxed));
    bool running = seqRunning_.load(std::memory_order_relaxed);
    const bool sync = hostSync_.load(std::memory_order_relaxed);
    double hostPpq = -1.0;

    if (sync) {
        if (wrapperType != wrapperType_Standalone) if (auto* ph = getPlayHead()) {
            if (auto pos = ph->getPosition()) {
                if (auto hostBpm = pos->getBpm()) bpm = *hostBpm;
                running = pos->getIsPlaying();
                seqRunning_.store(running, std::memory_order_relaxed);
                if (auto ppq = pos->getPpqPosition()) hostPpq = *ppq;
            }
        }
    }

    const int patLen = std::clamp(patternLength_.load(std::memory_order_relaxed), 1, kMaxSteps);
    const int root = rootNote_.load(std::memory_order_relaxed);
    const double gateRatio = static_cast<double>(gateLength_.load(std::memory_order_relaxed));
    synth_.setLfoHostBpm(bpm);
    const double samplesPerStep = (sampleRate_ * 60.0) / (std::max(20.0, bpm) * 4.0);

    juce::MidiBuffer generatedMidi;
    for (const auto metadata : midiMessages) {
        const auto m = metadata.getMessage();
        if (m.isNoteOn() || m.isNoteOff()) {
            externalMidiHoldSamples_ = static_cast<int>(sampleRate_ * 0.5);
            break;
        }
    }

    if (running && !wasRunning_) {
        samplePhase_ = 0.0;
        prevStepSlide_ = false;
        if (sync && hostPpq >= 0.0) {
            const double totalSteps = hostPpq * 4.0;
            samplePhase_ = std::fmod(totalSteps, static_cast<double>(patLen)) * samplesPerStep;
        }
    } else if (!running && wasRunning_) {
        if (seqNoteGateOpen_ && activeSeqMidiNote_ >= 0) {
            generatedMidi.addEvent(juce::MidiMessage::noteOff(1, activeSeqMidiNote_), 0);
        }
        seqNoteGateOpen_ = false;
        activeSeqMidiNote_ = -1;
    externalMidiHoldSamples_ = 0;
        prevStepSlide_ = false;
        currentStep_.store(-1, std::memory_order_relaxed);
        if (heldNotes_.empty()) {
            synth_.allNotesOff();
            gateActive_.store(false, std::memory_order_relaxed);
            accentActive_.store(false, std::memory_order_relaxed);
        }
    }
    wasRunning_ = running;

    if (running) {
        const double totalLoopSamples = samplesPerStep * static_cast<double>(patLen);
        int prevStepIdx = currentStep_.load(std::memory_order_relaxed);

        for (int i = 0; i < numSamples; ++i) {
            const int stepIdx = static_cast<int>(samplePhase_ / samplesPerStep) % patLen;
            const double posInStep = std::fmod(samplePhase_, samplesPerStep) / samplesPerStep;

            if (stepIdx != prevStepIdx) {
                prevStepIdx = stepIdx;
                currentStep_.store(stepIdx, std::memory_order_relaxed);

                SequencerStep st;
                {
                    const juce::SpinLock::ScopedLockType sl(seqLock_);
                    st = steps_[static_cast<size_t>(std::clamp(stepIdx, 0, kMaxSteps - 1))];
                }

                if (!heldNotes_.empty() || externalMidiHoldSamples_ > 0) {
                    // Live MIDI from DAW track / ABL3 has priority over internal sequencer
                } else if (st.gate && !((pStepSkip_ != nullptr) &&
                    ((int(pStepSkip_->load()) == 0 && (stepIdx % 2) == 0) ||
                     (int(pStepSkip_->load()) == 2 && (stepIdx % 2) == 1)))) {
                    const int tr = realtimeTranspose_.load();
                    const int midiNote = std::clamp(root + st.octave * 12 + st.note + tr, 0, 127);
                    const float vel = st.accent ? 0.95f : 0.58f;
                    const bool doSlide = prevStepSlide_ && seqNoteGateOpen_;

                    if (!doSlide && seqNoteGateOpen_ && activeSeqMidiNote_ >= 0) {
                        generatedMidi.addEvent(juce::MidiMessage::noteOff(1, activeSeqMidiNote_), i);
                    }

                    synth_.noteOn(midiNote, vel, doSlide);
                    generatedMidi.addEvent(juce::MidiMessage::noteOn(1, midiNote, vel), i);

                    if (doSlide && seqNoteGateOpen_ && activeSeqMidiNote_ >= 0 && activeSeqMidiNote_ != midiNote) {
                        generatedMidi.addEvent(juce::MidiMessage::noteOff(1, activeSeqMidiNote_), i);
                    }

                    activeSeqMidiNote_ = midiNote;
                    seqNoteGateOpen_ = true;
                    prevStepSlide_ = st.slide;
                    gateActive_.store(true, std::memory_order_relaxed);
                    accentActive_.store(st.accent, std::memory_order_relaxed);
                } else {
                    if (seqNoteGateOpen_ && activeSeqMidiNote_ >= 0) {
                        synth_.noteOff(activeSeqMidiNote_);
                        generatedMidi.addEvent(juce::MidiMessage::noteOff(1, activeSeqMidiNote_), i);
                        seqNoteGateOpen_ = false;
                        activeSeqMidiNote_ = -1;
    externalMidiHoldSamples_ = 0;
                    }
                    prevStepSlide_ = false;
                    gateActive_.store(false, std::memory_order_relaxed);
                    accentActive_.store(false, std::memory_order_relaxed);
                }
            } else if (heldNotes_.empty() && externalMidiHoldSamples_ <= 0 && seqNoteGateOpen_ && !prevStepSlide_ && posInStep >= gateRatio) {
                if (activeSeqMidiNote_ >= 0) {
                    synth_.noteOff(activeSeqMidiNote_);
                    generatedMidi.addEvent(juce::MidiMessage::noteOff(1, activeSeqMidiNote_), i);
                }
                seqNoteGateOpen_ = false;
                activeSeqMidiNote_ = -1;
    externalMidiHoldSamples_ = 0;
                gateActive_.store(false, std::memory_order_relaxed);
                accentActive_.store(false, std::memory_order_relaxed);
            }

            if (externalMidiHoldSamples_ > 0) --externalMidiHoldSamples_;
            samplePhase_ += 1.0;
            if (samplePhase_ >= totalLoopSamples) samplePhase_ -= totalLoopSamples;
        }
    }

    int currentSample = 0;
    for (const auto metadata : midiMessages) {
        const int eventPos = std::clamp(metadata.samplePosition, 0, numSamples);
        while (currentSample < eventPos) {
            const auto [outL, outR] = synth_.processStereoSample();
            left[currentSample] = outL;
            if (right != nullptr) right[currentSample] = outR;
            ++currentSample;
        }

        const auto msg = metadata.getMessage();
        const int ch = msg.getChannel();
        if (msg.isNoteOn()) {
            if (seqNoteGateOpen_ && activeSeqMidiNote_ >= 0) {
                generatedMidi.addEvent(juce::MidiMessage::noteOff(1, activeSeqMidiNote_), currentSample);
                seqNoteGateOpen_ = false;
                activeSeqMidiNote_ = -1;
            }
            externalMidiHoldSamples_ = static_cast<int>(sampleRate_ * 0.35);
            const int trLive = (pTranspose_ != nullptr) ? static_cast<int>(pTranspose_->load()) : 0;
            const int note = std::clamp(msg.getNoteNumber() + trLive, 12, 115);
            const float vel = msg.getFloatVelocity();
            const bool slide = !heldNotes_.empty();
            heldNotes_.erase(std::remove_if(heldNotes_.begin(), heldNotes_.end(),
                [ch, note](const HeldNote& h) { return h.channel == ch && h.note == note; }), heldNotes_.end());
            heldNotes_.push_back({ ch, note });
            mpeState_.onNoteOn(ch, note);
            synth_.setMPEValues(mpeState_.pitchSemis, mpeState_.pressure, mpeState_.slideCC74);
            synth_.noteOn(std::clamp(note + realtimeTranspose_.load(), 12, 115), vel, slide);
            gateActive_.store(true, std::memory_order_relaxed);
            accentActive_.store(vel >= 0.78f, std::memory_order_relaxed);
        } else if (msg.isNoteOff()) {
            externalMidiHoldSamples_ = static_cast<int>(sampleRate_ * 0.35);
            const int trLive = (pTranspose_ != nullptr) ? static_cast<int>(pTranspose_->load()) : 0;
            const int note = std::clamp(msg.getNoteNumber() + trLive, 12, 115);
            heldNotes_.erase(std::remove_if(heldNotes_.begin(), heldNotes_.end(),
                [ch, note](const HeldNote& h) { return h.channel == ch && h.note == note; }), heldNotes_.end());
            const int fbCh = heldNotes_.empty() ? -1 : heldNotes_.back().channel;
            const int fbNote = heldNotes_.empty() ? -1 : heldNotes_.back().note;
            mpeState_.onNoteOff(ch, note, fbCh, fbNote);
            synth_.setMPEValues(mpeState_.pitchSemis, mpeState_.pressure, mpeState_.slideCC74);
            if (heldNotes_.empty()) {
                synth_.noteOff(std::clamp(note + realtimeTranspose_.load(), 12, 115));
                gateActive_.store(false, std::memory_order_relaxed);
                accentActive_.store(false, std::memory_order_relaxed);
            } else {
                synth_.noteOn(std::clamp(heldNotes_.back().note + realtimeTranspose_.load(), 12, 115), 0.5f, true);
            }
        } else if (msg.isAllNotesOff() || msg.isAllSoundOff()) {
            heldNotes_.clear();
            mpeState_.reset();
            synth_.setMPEValues(0.0f, 0.0f, 0.0f);
            synth_.allNotesOff();
            gateActive_.store(false, std::memory_order_relaxed);
            accentActive_.store(false, std::memory_order_relaxed);
        } else {
            mpeState_.processMessage(msg);
            synth_.setMPEValues(mpeState_.pitchSemis, mpeState_.pressure, mpeState_.slideCC74);
        }
    }
    while (currentSample < numSamples) {
const auto [outL, outR] = synth_.processStereoSample();
left[currentSample] = outL;
if (right != nullptr) right[currentSample] = outR;
++currentSample;
}
lfoOutput_.store(synth_.getLfoOutput(), std::memory_order_relaxed);
    if (numSamples > 0 && buffer.getNumChannels() > 0) {
        const float* ch0 = buffer.getReadPointer(0);
        const int step = std::max(1, numSamples / 32);
        int wp = scopeWritePos_.load(std::memory_order_relaxed);
        for (int i = 0; i < numSamples; i += step) { scopeBuffer_[size_t(wp & (kScopeSize - 1))] = ch0[i]; ++wp; }
        scopeWritePos_.store(wp, std::memory_order_relaxed);
    }
midiMessages.clear();
if (midiOutEnabled_.load(std::memory_order_relaxed)) {
midiMessages.addEvents(generatedMidi, 0, numSamples, 0);
}
}
juce::AudioProcessorEditor* TD3MOAudioProcessor::createEditor() {
return new TD3MOAudioProcessorEditor(*this);
}
void TD3MOAudioProcessor::saveAutoSession() {
    auto dir = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                   .getChildFile("DreamACiD");
    dir.createDirectory();
    juce::MemoryBlock mb;
    getStateInformation(mb);
    dir.getChildFile("autosave_v5.bin").replaceWithData(mb.getData(), mb.getSize());
}

void TD3MOAudioProcessor::loadAutoSession() {
    auto file = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                    .getChildFile("DreamACiD")
                    .getChildFile("autosave_v5.bin");
    if (file.existsAsFile()) {
        juce::MemoryBlock mb;
        if (file.loadFileAsData(mb) && mb.getSize() > 0) {
            setStateInformation(mb.getData(), static_cast<int>(mb.getSize()));
        }
    }
}

void TD3MOAudioProcessor::getStateInformation(juce::MemoryBlock& destData) {
    auto state = apvts.copyState();
    state.setProperty("patternLength", patternLength_.load(), nullptr);
    state.setProperty("hostSync", hostSync_.load(), nullptr);
    state.setProperty("midiOutEnabled", midiOutEnabled_.load(), nullptr);
    state.setProperty("internalBpm", internalBpm_.load(), nullptr);
    state.setProperty("rootNote", rootNote_.load(), nullptr);
    state.setProperty("gateLength", gateLength_.load(), nullptr);

    std::array<SequencerStep, kMaxSteps> localSteps;
    {
        const juce::SpinLock::ScopedLockType sl(seqLock_);
        localSteps = steps_;
    }
    juce::String seqStr;
    for (int i = 0; i < kMaxSteps; ++i) {
        seqStr += juce::String(localSteps[i].note) + ","
                + juce::String(localSteps[i].octave) + ","
                + (localSteps[i].gate ? "1" : "0") + ","
                + (localSteps[i].accent ? "1" : "0") + ","
                + (localSteps[i].slide ? "1" : "0") + ";";
    }
    state.setProperty("seqData", seqStr, nullptr);
        state.setProperty("presetIdx", currentPresetIndex_, nullptr);
    state.setProperty("wt3Path", wt3FilePath_, nullptr);
    state.setProperty("wt4Path", wt4FilePath_, nullptr);

    auto xml = state.createXml();
    copyXmlToBinary(*xml, destData);
}

void TD3MOAudioProcessor::setStateInformation(const void* data, int sizeInBytes) {
    auto xmlState = getXmlFromBinary(data, sizeInBytes);
    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType())) {
        auto tree = juce::ValueTree::fromXml(*xmlState);
        apvts.replaceState(tree);
        const auto& st = apvts.state;

        patternLength_.store(std::clamp(int(st.getProperty("patternLength", 16)), 1, kMaxSteps));
        hostSync_.store(bool(st.getProperty("hostSync", true)));
        midiOutEnabled_.store(bool(st.getProperty("midiOutEnabled", true)));
        internalBpm_.store(float(st.getProperty("internalBpm", 135.0f)));
        rootNote_.store(int(st.getProperty("rootNote", 36)));
        gateLength_.store(float(st.getProperty("gateLength", 0.55f)));

        const juce::String seqStr = st.getProperty("seqData", "").toString();
        if (seqStr.isNotEmpty()) {
            std::array<SequencerStep, kMaxSteps> parsedSteps;
            {
                const juce::SpinLock::ScopedLockType sl(seqLock_);
                parsedSteps = steps_;
            }
            juce::StringArray tokens;
            tokens.addTokens(seqStr, ";", "");
            for (int i = 0; i < std::min(kMaxSteps, tokens.size()); ++i) {
                juce::StringArray vals;
                vals.addTokens(tokens[i], ",", "");
                if (vals.size() == 5) {
                    parsedSteps[i].note   = std::clamp(vals[0].getIntValue(), 0, 11);
                    parsedSteps[i].octave = std::clamp(vals[1].getIntValue(), -1, 1);
                    parsedSteps[i].gate   = (vals[2].getIntValue() != 0);
                    parsedSteps[i].accent = (vals[3].getIntValue() != 0);
                    parsedSteps[i].slide  = (vals[4].getIntValue() != 0);
                }
            }
            const juce::SpinLock::ScopedLockType sl(seqLock_);
            steps_ = parsedSteps;
        }
        currentPresetIndex_ = int(st.getProperty("presetIdx", currentPresetIndex_));

        const juce::String savedWt3 = st.getProperty("wt3Path", "").toString();
        if (savedWt3.isNotEmpty()) {
            juce::File f3(savedWt3);
            if (f3.existsAsFile()) loadOsc3WavetableFile(f3, false);
        }
        const juce::String savedWt4 = st.getProperty("wt4Path", "").toString();
        if (savedWt4.isNotEmpty()) {
            juce::File f4(savedWt4);
            if (f4.existsAsFile()) loadOsc4WavetableFile(f4, false);
        }
        lastStateRestoreMs_ = juce::Time::getMillisecondCounter();
        stateNeedsUiSync_.store(true, std::memory_order_release);
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new TD3MOAudioProcessor();
}

juce::File TD3MOAudioProcessor::exportSequenceToTempMidiFile() const {
    juce::MidiMessageSequence seq;
    constexpr int tpq = 480;
    constexpr int stepTicks = tpq / 4;

    const int patLen = std::clamp(patternLength_.load(std::memory_order_relaxed), 1, kMaxSteps);
    const int root = rootNote_.load(std::memory_order_relaxed);
    const double gateRatio = double(gateLength_.load(std::memory_order_relaxed));

    std::array<SequencerStep, kMaxSteps> localSteps;
    {
        const juce::SpinLock::ScopedLockType sl(seqLock_);
        localSteps = steps_;
    }

    for (int i = 0; i < patLen; ++i) {
        const auto& st = localSteps[size_t(i)];
        if (!st.gate) continue;

        const int tr = realtimeTranspose_.load();
        const int midiNote = std::clamp(root + st.octave * 12 + st.note + tr, 0, 127);
        const float vel = st.accent ? 0.95f : 0.58f;
        const double startTick = double(i * stepTicks);
        const double durTicks = st.slide ? (stepTicks * 1.08) : (stepTicks * gateRatio);

        seq.addEvent(juce::MidiMessage::noteOn(1, midiNote, vel), startTick);
        seq.addEvent(juce::MidiMessage::noteOff(1, midiNote), startTick + durTicks);
    }
    seq.updateMatchedPairs();

    juce::MidiFile midiFile;
    midiFile.setTicksPerQuarterNote(tpq);
    midiFile.addTrack(seq);

    auto tempDir = juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("TD3MO_Patterns");
    tempDir.createDirectory();
    static int dragCounter = 0;
    auto outFile = tempDir.getChildFile("TD3MO_Patt_" + juce::String(++dragCounter) + "_" + juce::String(patLen) + "st.mid");
    if (outFile.existsAsFile()) outFile.deleteFile();

    if (auto stream = outFile.createOutputStream()) {
        midiFile.writeTo(*stream);
        stream->flush();
    }
    return outFile;
}

void TD3MOAudioProcessor::parameterChanged(const juce::String& parameterID, float newValue) {
    if (parameterID == "transpose") {
        realtimeTranspose_.store(juce::roundToInt(newValue));
    }
}

// MinGW ComCtl32 v6 TaskDialogIndirect runtime resolver
#if defined(_WIN32) && defined(__MINGW32__)
#include <windows.h>
#include <commctrl.h>
extern "C" HRESULT WINAPI TaskDialogIndirect(const TASKDIALOGCONFIG* pTaskConfig,
                                             int* pnButton,
                                             int* pnRadioButton,
                                             BOOL* pfVerificationFlagChecked) {
    typedef HRESULT (WINAPI *FnTaskDialogIndirect)(const TASKDIALOGCONFIG*, int*, int*, BOOL*);
    if (HMODULE hMod = LoadLibraryW(L"comctl32.dll")) {
        if (auto fn = reinterpret_cast<FnTaskDialogIndirect>(GetProcAddress(hMod, "TaskDialogIndirect")))
            return fn(pTaskConfig, pnButton, pnRadioButton, pfVerificationFlagChecked);
    }
    const wchar_t* title = (pTaskConfig && pTaskConfig->pszWindowTitle) ? pTaskConfig->pszWindowTitle : L"Dream ACiD";
    const wchar_t* body  = (pTaskConfig && pTaskConfig->pszMainInstruction) ? pTaskConfig->pszMainInstruction : L"";
    int res = MessageBoxW(pTaskConfig ? pTaskConfig->hwndParent : nullptr, body, title, MB_OK | MB_ICONINFORMATION);
    if (pnButton) *pnButton = res;
    return S_OK;
}
extern "C" decltype(&TaskDialogIndirect) __imp_TaskDialogIndirect = &TaskDialogIndirect;
#endif
