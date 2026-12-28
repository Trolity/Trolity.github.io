#include "PitchShifter.h"
#include <cmath>
#include <algorithm>

namespace trollity {

PitchShifter::PitchShifter(int sampleRate, int grainSizeMs) : mSampleRate(sampleRate) {
    mGrainSize = std::max(64, (sampleRate * grainSizeMs) / 1000);
    // make grain size even
    if (mGrainSize % 2 != 0) mGrainSize++;
    mHopSize = mGrainSize / 2; // 50% overlap
    buildWindow();
    reset();
}

void PitchShifter::buildWindow() {
    mWindow.resize(mGrainSize);
    for (int i = 0; i < mGrainSize; ++i) {
        mWindow[i] = 0.5f - 0.5f * cosf(2.0f * (float)M_PI * i / (float)(mGrainSize - 1));
    }
}

void PitchShifter::setPitchRatio(float pitchRatio) {
    mPitchRatio = std::clamp(pitchRatio, 0.25f, 4.0f);
}

void PitchShifter::reset() {
    mInputBuffer.clear();
    mOutputBuffer.clear();
    mGrainPosition = 0.0;
    mInputWritePos = 0;
}

void PitchShifter::synthesizeGrain() {
    // Read a grain of length mGrainSize from mInputBuffer starting at
    // mGrainPosition (fractional, linear-interpolated), window it, and
    // overlap-add it into mOutputBuffer at the next output hop.
    size_t needed = (size_t) std::ceil(mGrainPosition) + mGrainSize + 2;
    if (mInputBuffer.size() < needed) {
        return; // not enough input buffered yet; caller will feed more
    }

    // Ensure output buffer has room for this grain starting at current tail.
    size_t outStart = mOutputBuffer.size() >= (size_t) mHopSize
                       ? mOutputBuffer.size() - mHopSize
                       : 0;
    size_t requiredOutLen = outStart + mGrainSize;
    if (mOutputBuffer.size() < requiredOutLen) {
        mOutputBuffer.resize(requiredOutLen, 0.0f);
    }

    double pos = mGrainPosition;
    for (int i = 0; i < mGrainSize; ++i) {
        double p = pos + i;
        size_t idx0 = (size_t) p;
        double frac = p - (double) idx0;
        size_t idx1 = std::min(idx0 + 1, mInputBuffer.size() - 1);
        float s0 = mInputBuffer[std::min(idx0, mInputBuffer.size() - 1)];
        float s1 = mInputBuffer[idx1];
        float sample = (float) (s0 + (s1 - s0) * frac);
        mOutputBuffer[outStart + i] += sample * mWindow[i];
    }

    // Advance read position by hop * pitchRatio (this is what changes pitch:
    // faster read-advance = higher pitch, slower = lower pitch) while the
    // write/output hop stays constant, which is the core OLA pitch-shift trick.
    mGrainPosition += (double) mHopSize * mPitchRatio;
}

void PitchShifter::process(const float *input, float *output, int32_t numFrames) {
    // Append new input samples.
    mInputBuffer.insert(mInputBuffer.end(), input, input + numFrames);

    // Generate grains until we have enough synthesized output queued.
    while (true) {
        size_t have = mOutputBuffer.size();
        if (have >= (size_t) numFrames + mGrainSize) break;
        size_t beforeSize = mInputBuffer.size();
        synthesizeGrain();
        if (mOutputBuffer.size() == have) {
            // Not enough input to make another grain right now.
            break;
        }
        (void) beforeSize;
    }

    // Emit numFrames of output.
    int32_t available = (int32_t) std::min((size_t) numFrames, mOutputBuffer.size());
    for (int32_t i = 0; i < available; ++i) {
        output[i] = mOutputBuffer[i];
    }
    for (int32_t i = available; i < numFrames; ++i) {
        output[i] = 0.0f; // underrun guard (startup only)
    }

    // Drop consumed samples from output buffer.
    if (available > 0) {
        mOutputBuffer.erase(mOutputBuffer.begin(), mOutputBuffer.begin() + available);
        // shift grain position back by the same amount so cursor stays relative
        mGrainPosition -= available;
        if (mGrainPosition < 0) mGrainPosition = 0;
    }

    // Trim input buffer so it doesn't grow unbounded: drop samples that are
    // fully behind the current read cursor.
    size_t safeToDrop = (size_t) std::max(0.0, std::floor(mGrainPosition) - mGrainSize);
    if (safeToDrop > 0 && safeToDrop < mInputBuffer.size()) {
        mInputBuffer.erase(mInputBuffer.begin(), mInputBuffer.begin() + safeToDrop);
        mGrainPosition -= (double) safeToDrop;
    }
}

} // namespace trollity
