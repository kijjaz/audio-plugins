#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "DSP/BrocaEngine.h"
#include "Audio/BrocaPresets.h"

class BrocaAudioProcessor : public juce::AudioProcessor
{
public:
    BrocaAudioProcessor();
    ~BrocaAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Broca"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.05; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentPresetIndex_; }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // Custom .broca Profile Load / Export
    bool loadBrocaProfileFromFile(const juce::File& file);
    bool saveBrocaProfileToFile(const juce::File& file) const;
    juce::String getActiveModelName() const;
    bool hasCustomModelLoaded() const { return usingCustomModel_; }

    // A / B State Comparison
    bool isSlotBActive() const { return activeSlotB_; }
    void switchABSlot(bool selectB);
    void copyActiveToOtherSlot();

    const BrocaDSP::BrocaEngine& getEngine() const { return engine_; }
    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void syncEngineFromParameters();

    struct StateSlot
    {
        juce::String xmlString;
        juce::String customModelJson;
        bool usingCustom = false;
        int presetIdx = 0;
    };

    StateSlot captureCurrentSlot();
    void applySlot(const StateSlot& slot);

    BrocaDSP::BrocaEngine engine_;
    mutable juce::SpinLock modelLock_;
    BrocaDSP::BrocaModel customModel_;
    bool usingCustomModel_ = false;
    int lastVoiceChoiceIndex_ = -1;
    int currentPresetIndex_ = 0;

    bool activeSlotB_ = false;
    StateSlot slotA_;
    StateSlot slotB_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BrocaAudioProcessor)
};
