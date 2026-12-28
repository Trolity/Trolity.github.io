#include "AudioEngine.h"
#include <android/log.h>
#include <chrono>

#define TAG "TrollityAudioEngine"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, TAG, __VA_ARGS__)

namespace trollity {

AudioEngine::AudioEngine() {}

AudioEngine::~AudioEngine() {
    stop();
}

bool AudioEngine::openStreams() {
    oboe::AudioStreamBuilder inputBuilder;
    inputBuilder.setDirection(oboe::Direction::Input)
            ->setPerformanceMode(oboe::PerformanceMode::LowLatency)
            ->setSharingMode(oboe::SharingMode::Exclusive)
            ->setFormat(oboe::AudioFormat::Float)
            ->setChannelCount(oboe::ChannelCount::Mono)
            ->setInputPreset(oboe::InputPreset::VoiceCommunication)
            ->setCallback(this);

    oboe::Result result = inputBuilder.openStream(mInputStream);
    if (result != oboe::Result::OK) {
        LOGE("Failed to open input stream: %s", oboe::convertToText(result));
        return false;
    }

    mSampleRate = mInputStream->getSampleRate();
    mEffectChain = std::make_unique<EffectChain>(mSampleRate);
    mScratchBuffer.resize(4096);

    oboe::AudioStreamBuilder outputBuilder;
    outputBuilder.setDirection(oboe::Direction::Output)
            ->setPerformanceMode(oboe::PerformanceMode::LowLatency)
            ->setSharingMode(oboe::SharingMode::Exclusive)
            ->setFormat(oboe::AudioFormat::Float)
            ->setChannelCount(oboe::ChannelCount::Mono)
            ->setSampleRate(mSampleRate)
            ->setUsage(oboe::Usage::VoiceCommunication);

    result = outputBuilder.openStream(mOutputStream);
    if (result != oboe::Result::OK) {
        LOGE("Failed to open output stream: %s", oboe::convertToText(result));
        mInputStream->close();
        mInputStream.reset();
        return false;
    }

    return true;
}

void AudioEngine::closeStreams() {
    if (mInputStream) {
        mInputStream->stop();
        mInputStream->close();
        mInputStream.reset();
    }
    if (mOutputStream) {
        mOutputStream->stop();
        mOutputStream->close();
        mOutputStream.reset();
    }
}

bool AudioEngine::start() {
    if (mIsRunning.load()) return true;
    if (!openStreams()) return false;

    oboe::Result result = mOutputStream->requestStart();
    if (result != oboe::Result::OK) {
        LOGE("Failed to start output stream: %s", oboe::convertToText(result));
        closeStreams();
        return false;
    }
    result = mInputStream->requestStart();
    if (result != oboe::Result::OK) {
        LOGE("Failed to start input stream: %s", oboe::convertToText(result));
        closeStreams();
        return false;
    }
    mIsRunning.store(true);
    return true;
}

void AudioEngine::stop() {
    if (!mIsRunning.load()) return;
    mIsRunning.store(false);
    closeStreams();
}

void AudioEngine::setPreset(int presetOrdinal) {
    std::lock_guard<std::mutex> lock(mParamMutex);
    if (mEffectChain) {
        mEffectChain->setPreset(static_cast<VoicePreset>(presetOrdinal));
    }
}

void AudioEngine::setCustomPitchSemitones(float semitones) {
    std::lock_guard<std::mutex> lock(mParamMutex);
    if (mEffectChain) {
        mEffectChain->setCustomPitchSemitones(semitones);
    }
}

void AudioEngine::setProcessingEnabled(bool enabled) {
    mProcessingEnabled.store(enabled);
    std::lock_guard<std::mutex> lock(mParamMutex);
    if (mEffectChain) {
        mEffectChain->setEnabled(enabled);
    }
}

void AudioEngine::setMonitoringEnabled(bool enabled) {
    mMonitoringEnabled.store(enabled);
}

double AudioEngine::getLastCallbackLatencyMillis() const {
    return mLastLatencyMillis.load();
}

// This callback fires on the INPUT stream (since input is the "master" we
// attached the callback to isn't how Oboe duplex normally works for two
// separate streams -- here we drive processing from the input stream's
// callback and push resulting frames to the output stream via write()).
oboe::DataCallbackResult AudioEngine::onAudioReady(
        oboe::AudioStream *audioStream, void *audioData, int32_t numFrames) {
    auto startTime = std::chrono::steady_clock::now();

    auto *input = static_cast<float *>(audioData);

    if ((int32_t) mScratchBuffer.size() < numFrames) {
        mScratchBuffer.resize(numFrames);
    }

    {
        std::lock_guard<std::mutex> lock(mParamMutex);
        if (mEffectChain) {
            mEffectChain->process(input, mScratchBuffer.data(), numFrames);
        } else {
            std::copy(input, input + numFrames, mScratchBuffer.data());
        }
    }

    if (mMonitoringEnabled.load() && mOutputStream) {
        mOutputStream->write(mScratchBuffer.data(), numFrames, 0);
    }

    auto endTime = std::chrono::steady_clock::now();
    double ms = std::chrono::duration<double, std::milli>(endTime - startTime).count();
    mLastLatencyMillis.store(ms);

    return oboe::DataCallbackResult::Continue;
}

void AudioEngine::onErrorAfterClose(oboe::AudioStream *audioStream, oboe::Result error) {
    LOGE("Stream error after close: %s", oboe::convertToText(error));
    mIsRunning.store(false);
    // Attempt one automatic restart (handles headset plug/unplug, route changes).
    start();
}

} // namespace trollity
