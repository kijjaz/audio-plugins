#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "DSP/MultibandEngine.h"
#include "DSP/FriedTofuMBPresets.h"
#include <array>

class FriedTofuMBAudioProcessor : public juce::AudioProcessor
{
public:
    FriedTofuMBAudioProcessor();
    ~FriedTofuMBAudioProcessor() override;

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
    FriedTofuDSP::MultibandEngine& getEngine() { return mbEngine; }

    void loadPreset(int index);

    // A/B state compare & persisted zoom
    int getActiveSlot() const noexcept { return activeSlot; }
    void switchSlot(int slot);
    void copyActiveToOtherSlot();
    int getUiZoomPercent() const noexcept { return uiZoomPercent; }
    void setUiZoomPercent(int z) noexcept { uiZoomPercent = juce::jlimit(80, 140, z); }

    static constexpr int ScopeBufferSize = 1024;
    void getScopeSamples(float* wetDst, float* dryDst, int numSamples);

    int getBandDiodeA(int band) const noexcept;
    int getBandDiodeB(int band) const noexcept;
    float getBandNetworkZ(int band) const noexcept;
    float getBandDriveDb(int band) const noexcept;
    bool getBandMuted(int band) const noexcept;
    bool getBandSoloed(int band) const noexcept;
    bool getBandBypassed(int band) const noexcept;

private:
    juce::AudioProcessorValueTreeState apvts;
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    FriedTofuDSP::MultibandParams readParamsFromApvts() const noexcept;

    FriedTofuDSP::MultibandEngine mbEngine;

    int currentProgram = 0;
    int activeSlot = 0;
    juce::ValueTree slotStates[2];
    int uiZoomPercent = 100;
    int lastReportedLatency = -1;

    juce::AbstractFifo scopeFifo { ScopeBufferSize };
    std::array<float, ScopeBufferSize> scopeBuffer {};
    std::array<float, ScopeBufferSize> dryScopeBuffer {};

    std::atomic<float>* pMasterDrive = nullptr;
    std::atomic<float>* pMasterTrim  = nullptr;
    std::atomic<float>* pMasterMix   = nullptr;
    std::atomic<float>* pXoverLow    = nullptr;
    std::atomic<float>* pXoverHigh   = nullptr;
    std::atomic<float>* pOversample    = nullptr;
    std::atomic<float>* pCrossoverMode = nullptr;
    std::atomic<float>* pHqOffline     = nullptr;
    std::atomic<float>* pAutoGain      = nullptr;
    std::atomic<float>* pSoftBypass    = nullptr;
    std::atomic<float>* pDeltaMode     = nullptr;
    std::atomic<float>* pBandLink      = nullptr;

    struct BandParams
    {
        std::atomic<float>* drive    = nullptr;
        std::atomic<float>* networkZ = nullptr;
        std::atomic<float>* capPf    = nullptr;
        std::atomic<float>* diodeA   = nullptr;
        std::atomic<float>* diodeB   = nullptr;
        std::atomic<float>* gain     = nullptr;
        std::atomic<float>* width    = nullptr;
        std::atomic<float>* tone     = nullptr;
        std::atomic<float>* routing  = nullptr;
        std::atomic<float>* dynEnv   = nullptr;
        std::atomic<float>* mute     = nullptr;
        std::atomic<float>* solo     = nullptr;
        std::atomic<float>* bypass   = nullptr;
    };
    std::array<BandParams, 3> bandParams;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FriedTofuMBAudioProcessor)
};
