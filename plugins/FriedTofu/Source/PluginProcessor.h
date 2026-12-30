#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "DSP/FriedTofuEngine.h"
#include "DSP/FriedTofuPresets.h"
#include <array>

class FriedTofuAudioProcessor : public juce::AudioProcessor
{
public:
    FriedTofuAudioProcessor();
    ~FriedTofuAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() { return apvts; }
    FriedTofuDSP::FriedTofuEngine& getEngine() { return engine; }

    void loadPreset(int index);

    // A/B compare & persisted UI zoom
    int getActiveSlot() const noexcept { return activeSlot; }
    void switchSlot(int slot);
    void copyActiveToOtherSlot();
    int getUiZoomPercent() const noexcept { return uiZoomPercent; }
    void setUiZoomPercent(int z) noexcept { uiZoomPercent = juce::jlimit(80, 140, z); }

    // Dual-trace oscilloscope FIFO (wet & dry)
    static constexpr int ScopeBufferSize = 1024;
    void getScopeSamples(float* wetDst, float* dryDst, int numSamples);

    int getDiodeIndexA() const noexcept;
    int getDiodeIndexB() const noexcept;
    float getNetworkZOhms() const noexcept;
    float getDriveLinear() const noexcept;

private:
    juce::AudioProcessorValueTreeState apvts;
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    FriedTofuDSP::FriedTofuParams readParamsFromApvts() const noexcept;

    FriedTofuDSP::FriedTofuEngine engine;

    int currentProgram = 0;
    int activeSlot = 0;
    juce::ValueTree slotStates[2];
    int uiZoomPercent = 100;
    int lastReportedLatency = -1;

    juce::AbstractFifo scopeFifo { ScopeBufferSize };
    std::array<float, ScopeBufferSize> wetScopeBuf {};
    std::array<float, ScopeBufferSize> dryScopeBuf {};

    std::atomic<float>* pDrive = nullptr;
    std::atomic<float>* pNetworkZ = nullptr;
    std::atomic<float>* pDiodeA = nullptr;
    std::atomic<float>* pDiodeB = nullptr;
    std::atomic<float>* pTone = nullptr;
    std::atomic<float>* pMix = nullptr;
    std::atomic<float>* pTrim = nullptr;
    std::atomic<float>* pOversample = nullptr;
    std::atomic<float>* pCapPf = nullptr;
    std::atomic<float>* pTightHz = nullptr;
    std::atomic<float>* pRouting = nullptr;
    std::atomic<float>* pAutoGain = nullptr;
    std::atomic<float>* pHqOffline = nullptr;
    std::atomic<float>* pSoftBypass = nullptr;
    std::atomic<float>* pDynEnv = nullptr;
    std::atomic<float>* pDeltaMode = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FriedTofuAudioProcessor)
};
