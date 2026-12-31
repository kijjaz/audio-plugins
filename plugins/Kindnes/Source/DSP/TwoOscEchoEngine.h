#pragma once

#include <array>
#include <cmath>
#include <cstdint>
#include <algorithm>

namespace KindnesDSP
{

/**
 * TwoOscEchoEngine: True 2-Oscillator Chiptune Artificial Echo (Pulse 1 -> Pulse 2).
 *
 * Recreates how 1980s NES sound programmers (Sunsoft, Konami, Capcom, Tim Follin)
 * created lush delays on monophonic hardware by dedicating Pulse 2 as a delayed
 * shadow voice of Pulse 1:
 * - Tempo-Synced Note Divisions (1/64 up to 1/4, dotted & triplet) OR Free Time (10..1000 ms).
 * - Optional strict 60Hz NTSC / 50Hz PAL VBlank frame delay snapping in Pure NES Mode.
 * - Full Note-On + Note-Off duration tracking with phrase-ID matching so staccato and legato
 *   articulations echo faithfully, and older Note-Offs never cut off newly stolen echo notes.
 * - 1..4 monophonic voice-stealing echo repeats with 4-bit stepped volume decay, independent
 *   Echo Duty (e.g. thin 12.5% echo behind a 50% lead), semitone shimmer offset, and fine detune.
 */
class TwoOscEchoEngine
{
public:
    enum class SyncMode
    {
        TempoSync = 0,
        TimeMs    = 1
    };

    enum class NoteDivision
    {
        Div_1_64  = 0,
        Div_1_32T = 1,
        Div_1_32  = 2,
        Div_1_16T = 3,
        Div_1_16  = 4,
        Div_1_16D = 5,
        Div_1_8T  = 6,
        Div_1_8   = 7,
        Div_1_8D  = 8,
        Div_1_4T  = 9,
        Div_1_4   = 10
    };

    enum class EchoDutySelect
    {
        MatchPulse1 = 0,
        Duty12_5    = 1,
        Duty25_0    = 2,
        Duty50_0    = 3,
        Duty75_0    = 4
    };

    struct EchoVoiceState
    {
        bool gateOpen{ false };
        bool retriggered{ false };
        bool released{ false };
        int midiNote{ 60 };
        float gain{ 0.0f };       // 0..1 relative gain (multiplied by Pulse 2 / Pulse 1 volume)
        int dutyIndex{ 1 };       // 0..3 (or 4 for Continuous PWM)
        float detuneCents{ 0.0f };
        uint32_t activePhraseId{ 0 };
        int activeTapIdx{ 0 };
    };

    TwoOscEchoEngine()
    {
        reset();
    }

    void setSampleRate(double sampleRate) noexcept
    {
        sampleRate_ = std::max(8000.0, sampleRate);
    }

    void reset() noexcept
    {
        for (auto& ev : queue_)
            ev.active = false;
        activePhraseByNote_.fill(0);
        voiceState_ = EchoVoiceState{};
        phraseCounter_ = 0;
    }

    void setParameters(bool enabled,
                       SyncMode syncMode,
                       NoteDivision noteDiv,
                       float delayMs,
                       double hostBpm,
                       float echoVolume,
                       int repeats,
                       EchoDutySelect echoDuty,
                       int pitchOffsetSemis,
                       float detuneCents,
                       bool nesFrameSnap = false,
                       bool isPalRegion = false) noexcept
    {
        if (!enabled && enabled_)
            reset();

        enabled_ = enabled;
        syncMode_ = syncMode;
        noteDiv_ = noteDiv;
        delayMs_ = std::clamp(delayMs, 10.0f, 1000.0f);
        hostBpm_ = std::clamp(hostBpm, 30.0, 300.0);
        echoVolume_ = std::clamp(echoVolume, 0.0f, 1.0f);
        repeats_ = std::clamp(repeats, 1, 4);
        echoDuty_ = echoDuty;
        pitchOffsetSemis_ = std::clamp(pitchOffsetSemis, -12, 12);
        detuneCents_ = std::clamp(detuneCents, -30.0f, 30.0f);
        nesFrameSnap_ = nesFrameSnap;
        isPal_ = isPalRegion;
    }

    [[nodiscard]] bool isEnabled() const noexcept { return enabled_; }
    [[nodiscard]] float getDetuneCents() const noexcept { return detuneCents_; }
    [[nodiscard]] const EchoVoiceState& getVoiceState() const noexcept { return voiceState_; }

    /**
     * Returns current single-tap echo delay in milliseconds for UI/DSP display.
     */
    [[nodiscard]] float getEffectiveDelayMs() const noexcept
    {
        return (static_cast<float>(computeSingleTapDelaySamples()) / static_cast<float>(sampleRate_)) * 1000.0f;
    }

    /**
     * Called when Pulse 1 triggers a new note.
     */
    void pushNoteOn(int midiNote, float velocity, int pulse1DutyIndex) noexcept
    {
        if (!enabled_ || echoVolume_ <= 0.005f)
            return;

        midiNote = std::clamp(midiNote, 0, 127);
        velocity = std::clamp(velocity, 0.05f, 1.0f);

        ++phraseCounter_;
        if (phraseCounter_ == 0)
            phraseCounter_ = 1;
        activePhraseByNote_[static_cast<size_t>(midiNote)] = phraseCounter_;

        const int tapSamples = computeSingleTapDelaySamples();
        float tapGain = echoVolume_;

        for (int tap = 1; tap <= repeats_; ++tap)
        {
            if (tapGain < 0.04f)
                break;

            ScheduledEvent ev;
            ev.active = true;
            ev.isNoteOn = true;
            ev.samplesRemaining = tapSamples * tap;
            ev.midiNote = std::clamp(midiNote + (pitchOffsetSemis_ * tap), 0, 127);
            ev.gain = std::clamp(velocity * tapGain, 0.0f, 1.0f);
            ev.dutyIndex = resolveEchoDuty(pulse1DutyIndex);
            ev.phraseId = phraseCounter_;
            ev.tapIdx = tap;
            enqueueEvent(ev);

            tapGain *= echoVolume_;
        }
    }

    /**
     * Called when Pulse 1 releases a note so Pulse 2 mirrors the exact gate length.
     */
    void pushNoteOff(int midiNote) noexcept
    {
        if (!enabled_)
            return;

        midiNote = std::clamp(midiNote, 0, 127);
        const uint32_t pid = activePhraseByNote_[static_cast<size_t>(midiNote)];
        if (pid == 0)
            return;

        const int tapSamples = computeSingleTapDelaySamples();
        float tapGain = echoVolume_;

        for (int tap = 1; tap <= repeats_; ++tap)
        {
            if (tapGain < 0.04f)
                break;

            ScheduledEvent ev;
            ev.active = true;
            ev.isNoteOn = false;
            ev.samplesRemaining = tapSamples * tap;
            ev.midiNote = std::clamp(midiNote + (pitchOffsetSemis_ * tap), 0, 127);
            ev.phraseId = pid;
            ev.tapIdx = tap;
            enqueueEvent(ev);

            tapGain *= echoVolume_;
        }

        activePhraseByNote_[static_cast<size_t>(midiNote)] = 0;
    }

    /**
     * Advances the echo delay queue by 1 audio sample and updates EchoVoiceState.
     */
    const EchoVoiceState& processSample() noexcept
    {
        voiceState_.retriggered = false;
        voiceState_.released = false;
        voiceState_.detuneCents = detuneCents_;

        if (!enabled_)
        {
            voiceState_.gateOpen = false;
            return voiceState_;
        }

        // Process NoteOffs BEFORE NoteOns on the exact same sample boundary so back-to-back
        // legato/quantized notes never cancel the new tap's gate!
        for (auto& ev : queue_)
        {
            if (!ev.active)
                continue;
            --ev.samplesRemaining;
        }

        for (auto& ev : queue_)
        {
            if (!ev.active || ev.samplesRemaining > 0 || ev.isNoteOn)
                continue;

            if (voiceState_.gateOpen
                && voiceState_.activePhraseId == ev.phraseId
                && voiceState_.activeTapIdx == ev.tapIdx)
            {
                voiceState_.gateOpen = false;
                voiceState_.released = true;
            }
            ev.active = false;
        }

        for (auto& ev : queue_)
        {
            if (!ev.active || ev.samplesRemaining > 0 || !ev.isNoteOn)
                continue;

            // Monophonic tracker voice steal: newer tap cleanly takes over Pulse 2
            if (!voiceState_.gateOpen || ev.phraseId >= voiceState_.activePhraseId)
            {
                voiceState_.gateOpen = true;
                voiceState_.retriggered = true;
                voiceState_.midiNote = ev.midiNote;
                voiceState_.gain = ev.gain;
                voiceState_.dutyIndex = ev.dutyIndex;
                voiceState_.activePhraseId = ev.phraseId;
                voiceState_.activeTapIdx = ev.tapIdx;
            }
            ev.active = false;
        }

        return voiceState_;
    }

private:
    struct ScheduledEvent
    {
        bool active{ false };
        bool isNoteOn{ true };
        int samplesRemaining{ 0 };
        int midiNote{ 60 };
        float gain{ 0.5f };
        int dutyIndex{ 1 };
        uint32_t phraseId{ 0 };
        int tapIdx{ 1 };
    };

    static constexpr size_t kQueueCapacity = 256;

    void enqueueEvent(const ScheduledEvent& ev) noexcept
    {
        // 1. Find free slot
        for (auto& slot : queue_)
        {
            if (!slot.active)
            {
                slot = ev;
                return;
            }
        }

        // 2. Steal oldest/furthest-out tail event if ring is full
        size_t stealIdx = 0;
        int maxTap = -1;
        for (size_t i = 0; i < queue_.size(); ++i)
        {
            if (queue_[i].tapIdx > maxTap)
            {
                maxTap = queue_[i].tapIdx;
                stealIdx = i;
            }
        }
        queue_[stealIdx] = ev;
    }

    [[nodiscard]] int resolveEchoDuty(int p1Duty) const noexcept
    {
        switch (echoDuty_)
        {
            case EchoDutySelect::MatchPulse1: return std::clamp(p1Duty, 0, 4);
            case EchoDutySelect::Duty12_5:    return 0;
            case EchoDutySelect::Duty25_0:    return 1;
            case EchoDutySelect::Duty50_0:    return 2;
            case EchoDutySelect::Duty75_0:    return 3;
        }
        return std::clamp(p1Duty, 0, 4);
    }

    [[nodiscard]] int computeSingleTapDelaySamples() const noexcept
    {
        double delaySec = static_cast<double>(delayMs_) * 0.001;

        if (syncMode_ == SyncMode::TempoSync)
        {
            const double quarterSec = 60.0 / std::max(30.0, hostBpm_);
            double quarterMult = 0.5; // Default 1/8 note

            switch (noteDiv_)
            {
                case NoteDivision::Div_1_64:  quarterMult = 0.0625; break;
                case NoteDivision::Div_1_32T: quarterMult = 0.125 * (2.0 / 3.0); break;
                case NoteDivision::Div_1_32:  quarterMult = 0.125; break;
                case NoteDivision::Div_1_16T: quarterMult = 0.25 * (2.0 / 3.0); break;
                case NoteDivision::Div_1_16:  quarterMult = 0.25; break;
                case NoteDivision::Div_1_16D: quarterMult = 0.25 * 1.5; break;
                case NoteDivision::Div_1_8T:  quarterMult = 0.5 * (2.0 / 3.0); break;
                case NoteDivision::Div_1_8:   quarterMult = 0.5; break;
                case NoteDivision::Div_1_8D:  quarterMult = 0.5 * 1.5; break;
                case NoteDivision::Div_1_4T:  quarterMult = 1.0 * (2.0 / 3.0); break;
                case NoteDivision::Div_1_4:   quarterMult = 1.0; break;
            }
            delaySec = quarterSec * quarterMult;
        }

        if (nesFrameSnap_)
        {
            const double frameHz = isPal_ ? 50.0070 : 60.0988;
            const double frames = std::max(1.0, std::round(delaySec * frameHz));
            delaySec = frames / frameHz;
        }

        return std::max(1, static_cast<int>(std::round(delaySec * sampleRate_)));
    }

    double sampleRate_{ 44100.0 };
    double hostBpm_{ 120.0 };

    bool enabled_{ false };
    SyncMode syncMode_{ SyncMode::TempoSync };
    NoteDivision noteDiv_{ NoteDivision::Div_1_8D };
    float delayMs_{ 180.0f };
    float echoVolume_{ 0.55f };
    int repeats_{ 2 };
    EchoDutySelect echoDuty_{ EchoDutySelect::Duty12_5 };
    int pitchOffsetSemis_{ 0 };
    float detuneCents_{ 3.0f };
    bool nesFrameSnap_{ false };
    bool isPal_{ false };

    uint32_t phraseCounter_{ 0 };
    std::array<uint32_t, 128> activePhraseByNote_{};
    std::array<ScheduledEvent, kQueueCapacity> queue_{};
    EchoVoiceState voiceState_{};
};

} // namespace KindnesDSP
