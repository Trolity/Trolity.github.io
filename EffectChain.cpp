#include "EffectChain.h"
#include <cmath>
#include <algorithm>

namespace trollity {

EffectChain::EffectChain(int sampleRate)
    : mSampleRate(sampleRate), mPitchShifter(sampleRate) {
    // ~250ms max delay for echo effect
    mDelayLine.assign((size_t) (sampleRate * 0.25), 0.0f);
    applyPresetParameters();
}

void EffectChain::setEnabled(bool enabled) { mEnabled = enabled; }

void EffectChain::setPreset(VoicePreset preset) {
    mPreset = preset;
    applyPresetParameters();
}

void EffectChain::setCustomPitchSemitones(float semitones) {
    mCustomSemitones = semitones;
    if (mPreset == VoicePreset::Custom) {
        applyPresetParameters();
    }
}

static float semitonesToRatio(float semitones) {
    return powf(2.0f, semitones / 12.0f);
}

void EffectChain::applyPresetParameters() {
    mModFreqHz = 0.0f;
    mModDepth = 0.0f;
    mDelayFeedback = 0.0f;
    mDelayMix = 0.0f;

    switch (mPreset) {
        case VoicePreset::Normal:
            mPitchShifter.setPitchRatio(1.0f);
            break;
        case VoicePreset::Deep:
            mPitchShifter.setPitchRatio(semitonesToRatio(-6.0f));
            break;
        case VoicePreset::High:
            mPitchShifter.setPitchRatio(semitonesToRatio(+7.0f));
            break;
        case VoicePreset::Robot:
            mPitchShifter.setPitchRatio(semitonesToRatio(-1.0f));
            mModFreqHz = 55.0f;   // carrier for ring-mod "robot" buzz
            mModDepth = 0.6f;
            break;
        case VoicePreset::Alien:
            mPitchShifter.setPitchRatio(semitonesToRatio(+4.0f));
            mModFreqHz = 18.0f;   // slow warble
            mModDepth = 0.8f;
            break;
        case VoicePreset::Echo:
            mPitchShifter.setPitchRatio(1.0f);
            mDelayFeedback = 0.45f;
            mDelayMix = 0.5f;
            break;
        case VoicePreset::Custom:
            mPitchShifter.setPitchRatio(semitonesToRatio(mCustomSemitones));
            break;
    }
}

void EffectChain::applyRingModulation(float *buffer, int32_t numFrames) {
    if (mModFreqHz <= 0.0f || mModDepth <= 0.0f) return;
    double phaseInc = 2.0 * M_PI * mModFreqHz / (double) mSampleRate;
    for (int32_t i = 0; i < numFrames; ++i) {
        float carrier = (float) sin(mModPhase);
        float modulated = buffer[i] * (1.0f - mModDepth + mModDepth * carrier);
        buffer[i] = modulated;
        mModPhase += phaseInc;
        if (mModPhase > 2.0 * M_PI) mModPhase -= 2.0 * M_PI;
    }
}

void EffectChain::applyEcho(float *buffer, int32_t numFrames) {
    if (mDelayMix <= 0.0f || mDelayLine.empty()) return;
    size_t delayLen = mDelayLine.size();
    for (int32_t i = 0; i < numFrames; ++i) {
        float delayed = mDelayLine[mDelayWritePos];
        float inSample = buffer[i];
        mDelayLine[mDelayWritePos] = inSample + delayed * mDelayFeedback;
        buffer[i] = inSample * (1.0f - mDelayMix) + delayed * mDelayMix;
        mDelayWritePos = (mDelayWritePos + 1) % delayLen;
    }
}

void EffectChain::process(const float *input, float *output, int32_t numFrames) {
    if (!mEnabled || mPreset == VoicePreset::Normal) {
        if (output != input) {
            std::copy(input, input + numFrames, output);
        }
        if (!mEnabled) return;
    } else {
        mPitchShifter.process(input, output, numFrames);
        applyRingModulation(output, numFrames);
        applyEcho(output, numFrames);
    }
}

} // namespace trollity
