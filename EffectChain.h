#ifndef TROLLITY_EFFECTCHAIN_H
#define TROLLITY_EFFECTCHAIN_H

#include <vector>
#include <cstdint>
#include "PitchShifter.h"

namespace trollity {

enum class VoicePreset {
    Normal = 0,
    Deep = 1,
    High = 2,
    Robot = 3,
    Alien = 4,
    Echo = 5,
    Custom = 6
};

// Owns the full per-sample effect pipeline: pitch shift -> modulation -> delay.
class EffectChain {
public:
    explicit EffectChain(int sampleRate);

    void setPreset(VoicePreset preset);
    void setCustomPitchSemitones(float semitones);
    void setEnabled(bool enabled);

    // In-place-friendly: input and output buffers may be the same pointer.
    void process(const float *input, float *output, int32_t numFrames);

private:
    int mSampleRate;
    bool mEnabled = true;
    VoicePreset mPreset = VoicePreset::Normal;
    float mCustomSemitones = 0.0f;

    PitchShifter mPitchShifter;

    // Robot/alien ring-modulator state
    double mModPhase = 0.0;
    float mModFreqHz = 0.0f;
    float mModDepth = 0.0f;

    // Echo delay line
    std::vector<float> mDelayLine;
    size_t mDelayWritePos = 0;
    float mDelayFeedback = 0.0f;
    float mDelayMix = 0.0f;

    void applyPresetParameters();
    void applyRingModulation(float *buffer, int32_t numFrames);
    void applyEcho(float *buffer, int32_t numFrames);
};

} // namespace trollity

#endif // TROLLITY_EFFECTCHAIN_H
