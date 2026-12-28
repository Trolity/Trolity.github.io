#ifndef TROLLITY_AUDIOENGINE_H
#define TROLLITY_AUDIOENGINE_H

#include <oboe/Oboe.h>
#include <memory>
#include <atomic>
#include <mutex>
#include "EffectChain.h"

namespace trollity {

// Manages a low-latency duplex audio path using Oboe:
//   mic input stream -> EffectChain -> speaker/output stream
// Runs entirely on the audio callback thread for minimal latency.
class AudioEngine : public oboe::AudioStreamDataCallback, public oboe::AudioStreamErrorCallback {
public:
    AudioEngine();
    ~AudioEngine() override;

    bool start();
    void stop();

    void setPreset(int presetOrdinal);
    void setCustomPitchSemitones(float semitones);
    void setProcessingEnabled(bool enabled);
    void setMonitoringEnabled(bool enabled); // whether processed audio is sent to speaker

    double getLastCallbackLatencyMillis() const;
    bool isRunning() const { return mIsRunning.load(); }

    // oboe::AudioStreamDataCallback
    oboe::DataCallbackResult onAudioReady(
            oboe::AudioStream *audioStream, void *audioData, int32_t numFrames) override;

    // oboe::AudioStreamErrorCallback
    void onErrorAfterClose(oboe::AudioStream *audioStream, oboe::Result error) override;

private:
    std::shared_ptr<oboe::AudioStream> mInputStream;
    std::shared_ptr<oboe::AudioStream> mOutputStream;
    std::unique_ptr<EffectChain> mEffectChain;

    std::mutex mParamMutex;
    std::atomic<bool> mIsRunning{false};
    std::atomic<bool> mProcessingEnabled{true};
    std::atomic<bool> mMonitoringEnabled{false};
    std::atomic<double> mLastLatencyMillis{0.0};

    std::vector<float> mScratchBuffer;
    int32_t mSampleRate = 48000;

    bool openStreams();
    void closeStreams();
};

} // namespace trollity

#endif // TROLLITY_AUDIOENGINE_H
