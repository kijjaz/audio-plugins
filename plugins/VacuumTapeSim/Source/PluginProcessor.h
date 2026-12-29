#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "DSP/TapeDSP.h"
#include "DSP/VacuumTapePresets.h"

class VacuumTapeSimAudioProcessor : public juce::AudioProcessor
{
public:
    VacuumTapeSimAudioProcessor();
    ~VacuumTapeSimAudioProcessor() override;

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

    void loadPreset(int index);

    // A/B State Comparison & Persisted UI Zoom
    int getActiveSlot() const noexcept { return activeSlot; }
    void switchSlot(int newSlot);
    void copyActiveToOtherSlot();

    int getUiZoomPercent() const noexcept { return uiZoomPercent; }
    void setUiZoomPercent(int zoomPct) noexcept { uiZoomPercent = juce::jlimit(80, 140, zoomPct); }

    juce::AudioProcessorValueTreeState apvts;
    vts::StereoTapeEngine tapeEngine;

private:
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    vts::TapeParams readParamsFromApvts() const noexcept;

    int currentProgram = 0;
    int activeSlot = 0; // 0 = A, 1 = B
    juce::ValueTree slotStates[2];
    int uiZoomPercent = 100;
    int lastReportedLatency = -1;

    // Cached atomic parameter pointers (zero string lookup on RT audio thread)
    std::atomic<float>* pDrive = nullptr;
    std::atomic<float>* pSag = nullptr;
    std::atomic<float>* pIps = nullptr;
    std::atomic<float>* pWow = nullptr;
    std::atomic<float>* pFlutter = nullptr;
    std::atomic<float>* pBias = nullptr;
    std::atomic<float>* pAsym = nullptr;
    std::atomic<float>* pEqMode = nullptr;
    std::atomic<float>* pAutoGain = nullptr;
    std::atomic<float>* pOutput = nullptr;
    std::atomic<float>* pMix = nullptr;
    std::atomic<float>* pHiss = nullptr;
    std::atomic<float>* pFormula = nullptr;
    std::atomic<float>* pOversample = nullptr;
    std::atomic<float>* pHqOffline = nullptr;
    std::atomic<float>* pStereoLink = nullptr;
    std::atomic<float>* pScrape = nullptr;
    std::atomic<float>* pCrosstalk = nullptr;
    std::atomic<float>* pSoftBypass = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VacuumTapeSimAudioProcessor)
};
