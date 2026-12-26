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

    // A/B State Comparison & Soft Bypass
    void selectSlotAB(int slotIndex);
    void copyActiveSlotToOther();
    int  getActiveSlotAB() const noexcept { return activeSlotAB_; }

    void setSoftBypass(bool bypassed) noexcept { softBypass_.store(bypassed, std::memory_order_relaxed); }
    bool isSoftBypassed() const noexcept { return softBypass_.load(std::memory_order_relaxed); }

    // Thread-safe UI telemetry & 2D plate wavefield snapshot readout
    void getLatestWavefieldSnapshot(TeppanyakiDSP::WavefieldSnapshot& outSnap) const noexcept;
    float getInputLevelDbL() const noexcept  { return inDbL_.load(std::memory_order_relaxed); }
    float getInputLevelDbR() const noexcept  { return inDbR_.load(std::memory_order_relaxed); }
    float getOutputLevelDbL() const noexcept { return outDbL_.load(std::memory_order_relaxed); }
    float getOutputLevelDbR() const noexcept { return outDbR_.load(std::memory_order_relaxed); }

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

    std::atomic<bool>  softBypass_{ false };
    float              bypassCrossfade_ = 0.0f;

    // Double-buffered wavefield snapshot updated at ~60 Hz from audio thread
    std::array<TeppanyakiDSP::WavefieldSnapshot, 2> snapBuffers_{};
    std::atomic<int> latestSnapIdx_{ 0 };
    int samplesSinceSnap_ = 0;

    std::atomic<float> inDbL_{ -96.0f }, inDbR_{ -96.0f };
    std::atomic<float> outDbL_{ -96.0f }, outDbR_{ -96.0f };

    std::vector<float> dryCopyL_, dryCopyR_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TeppanyakiAudioProcessor)
};
