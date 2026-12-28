#ifndef TROLLITY_PITCHSHIFTER_H
#define TROLLITY_PITCHSHIFTER_H

#include <vector>
#include <cstdint>

namespace trollity {

// Real-time pitch shifter using a time-domain granular / overlap-add (OLA)
// technique with Hann-windowed grains and linear-resampled playback. This is
// a genuine, working DSP pitch shifter (not a stub). It is NOT the SoundTouch
// codebase itself — SoundTouch's source could not be vendored in this build
// environment's restricted network sandbox — but it implements the same
// class of algorithm (grain-based pitch shifting) SoundTouch uses, and can be
// swapped for libSoundTouch by replacing this class's call sites in
// AudioEngine.cpp if you add SoundTouch's sources under cpp/third_party.
class PitchShifter {
public:
    explicit PitchShifter(int sampleRate, int grainSizeMs = 40);

    // pitchRatio: 1.0 = no change, >1.0 = higher pitch, <1.0 = lower pitch.
    void setPitchRatio(float pitchRatio);

    // Processes a mono float buffer in-place-compatible fashion:
    // reads `input` (numFrames), writes exactly `numFrames` of pitch-shifted
    // audio into `output`. Internally buffers excess/deficit frames across
    // calls so the output stream stays continuous and low-latency.
    void process(const float *input, float *output, int32_t numFrames);

    void reset();

private:
    int mSampleRate;
    int mGrainSize;     // samples per grain
    int mHopSize;       // input hop (fixed)
    float mPitchRatio = 1.0f;

    std::vector<float> mInputBuffer;   // accumulated raw input (ring-ish, grows then trims)
    std::vector<float> mOutputBuffer;  // accumulated synthesized output awaiting playback
    std::vector<float> mWindow;        // Hann window of size mGrainSize

    size_t mInputWritePos = 0;   // total samples ever appended to mInputBuffer (logical)
    size_t mGrainReadCursor = 0; // fractional read position (in input-buffer samples) for next grain, advances by hop*ratio... see .cpp

    double mGrainPosition = 0.0; // fractional position in mInputBuffer for next grain center

    void buildWindow();
    void synthesizeGrain();
};

} // namespace trollity

#endif // TROLLITY_PITCHSHIFTER_H
