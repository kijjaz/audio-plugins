#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include <mutex>
#include "DSP/TeppanyakiEngine.h"
#include "DSP/TeppanyakiPresets.h"

class TeppanyakiAudioProcessor : public juce::AudioProcessor
{
public:
    TeppanyakiAudioProcessor();
    ~TeppanyakiAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram_; }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts_; }

    // A/B State Comparison, Mix Lock & Soft Bypass
    void selectSlotAB(int slotIndex);
    void copyActiveSlotToOther();
    int  getActiveSlotAB() const noexcept { return activeSlotAB_; }

    void setMixLocked(bool locked) noexcept { mixLocked_.store(locked, std::memory_order_relaxed); }
    bool isMixLocked() const noexcept { return mixLocked_.load(std::memory_order_relaxed); }

    void setSoftBypass(bool bypassed) noexcept { softBypass_.store(bypassed, std::memory_order_relaxed); }
    bool isSoftBypassed() const noexcept { return softBypass_.load(std::memory_order_relaxed); }

    double getHostBpm() const noexcept { return hostBpm_.load(std::memory_order_relaxed); }

    // Persisted UI Zoom Scale (80% .. 140%, default 100% @ 1120x700)
    void  setUiScale(float s) noexcept { uiScale_.store(juce::jlimit(0.80f, 1.40f, s), std::memory_order_relaxed); }
    float getUiScale() const noexcept  { return uiScale_.load(std::memory_order_relaxed); }

    // Thread-safe UI telemetry, ballistic peak-hold & 2D plate wavefield snapshot readout
    void getLatestWavefieldSnapshot(TeppanyakiDSP::WavefieldSnapshot& outSnap) const noexcept;
    float getInputLevelDbL() const noexcept     { return inDbL_.load(std::memory_order_relaxed); }
    float getInputLevelDbR() const noexcept     { return inDbR_.load(std::memory_order_relaxed); }
    float getOutputLevelDbL() const noexcept    { return outDbL_.load(std::memory_order_relaxed); }
    float getOutputLevelDbR() const noexcept    { return outDbR_.load(std::memory_order_relaxed); }
    float getInputPeakHoldDbL() const noexcept  { return inHoldDbL_.load(std::memory_order_relaxed); }
    float getInputPeakHoldDbR() const noexcept  { return inHoldDbR_.load(std::memory_order_relaxed); }
    float getOutputPeakHoldDbL() const noexcept { return outHoldDbL_.load(std::memory_order_relaxed); }
    float getOutputPeakHoldDbR() const noexcept { return outHoldDbR_.load(std::memory_order_relaxed); }
    bool  hasOutputClipped() const noexcept     { return outClipped_.load(std::memory_order_relaxed); }
    void  clearOutputClip() noexcept            { outClipped_.store(false, std::memory_order_relaxed); }

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    TeppanyakiDSP::TeppanyakiParameters readParametersFromAPVTS() const noexcept;
    void applyPresetParameters(const TeppanyakiDSP::TeppanyakiParameters& p);

    juce::AudioProcessorValueTreeState apvts_;
    TeppanyakiDSP::TeppanyakiEngine    engine_;

    int currentProgram_ = 0;
    int activeSlotAB_   = 0;
    juce::ValueTree slotStateA_;
    juce::ValueTree slotStateB_;
    bool slotsInitialized_ = false;

    std::atomic<bool>   mixLocked_{ false };
    std::atomic<bool>   softBypass_{ false };
    std::atomic<double> hostBpm_{ 120.0 };
    std::atomic<float>  uiScale_{ 1.00f };
    float               bypassCrossfade_ = 0.0f;

    // Double-buffered wavefield snapshot updated at ~60 Hz from audio thread
    std::array<TeppanyakiDSP::WavefieldSnapshot, 2> snapBuffers_{};
    std::atomic<int> latestSnapIdx_{ 0 };
    int samplesSinceSnap_ = 0;

    std::atomic<float> inDbL_{ -96.0f }, inDbR_{ -96.0f };
    std::atomic<float> outDbL_{ -96.0f }, outDbR_{ -96.0f };
    std::atomic<float> inHoldDbL_{ -96.0f }, inHoldDbR_{ -96.0f };
    std::atomic<float> outHoldDbL_{ -96.0f }, outHoldDbR_{ -96.0f };
    std::atomic<bool>  outClipped_{ false };
    int inHoldTimerL_ = 0, inHoldTimerR_ = 0;
    int outHoldTimerL_ = 0, outHoldTimerR_ = 0;

    std::vector<float> dryCopyL_, dryCopyR_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TeppanyakiAudioProcessor)
};
