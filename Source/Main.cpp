#include "MainComponent.h"

namespace {
struct SineSound : public juce::SynthesiserSound
{
    bool appliesToNote(int) override
    {
        return true;
    }

    bool appliesToChannel(int) override
    {
        return true;
    }
};

struct SineVoice : public juce::SynthesiserVoice
{
    bool canPlaySound(juce::SynthesiserSound* s) override
    {
        return dynamic_cast<SineSound*>(s) != nullptr;
    }

    void startNote(int midi_note, float velocity, juce::SynthesiserSound*, int) override
    {
        phase = 0.0;
        level = velocity * 0.15;
        tail_off = 0.0;
        double hz = juce::MidiMessage::getMidiNoteInHertz(midi_note);
        phase_step = hz / getSampleRate() * juce::MathConstants<double>::twoPi;
    }

    void stopNote(float, bool allowTailOff) override
    {
        if (allowTailOff) {
            tail_off = 1.0;
        } else {
            clearCurrentNote();
            phase_step = 0.0;
        }
    }

    void renderNextBlock(juce::AudioBuffer<float>& buf, int start, int num) override
    {
        if (phase_step == 0.0) {
            return;
        }

        while (--num >= 0) {
            float s = (float)(std::sin(phase) * level * (tail_off > 0.0 ? tail_off : 1.0));
            for (int c = buf.getNumChannels(); --c >= 0;) {
                buf.addSample(c, start, s);
            }
            phase += phase_step;
            ++start;

            if (tail_off > 0.0) {
                tail_off *= 0.9997;
                if (tail_off <= 0.005) {
                    clearCurrentNote();
                    phase_step = 0.0;
                    break;
                }
            }
        }
    }

    void pitchWheelMoved(int) override
    {}

    void controllerMoved(int, int) override
    {}

    double phase = 0.0, phase_step = 0.0, level = 0.0, tail_off = 0.0;
};

} // namespace

ConcertinaProcessor::ConcertinaProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
    for (int i = 0; i < 16; ++i) {
        synth.addVoice(new SineVoice());
    }
    synth.addSound(new SineSound());
}

ConcertinaProcessor::~ConcertinaProcessor()
{}

void ConcertinaProcessor::set_tuning_offset(int semitones)
{
    if (semitones > 12 || semitones < -12) {
        return;
    }

    tuning_offset.store(semitones);
}

int ConcertinaProcessor::get_tuning_offset() const
{
    return tuning_offset.load();
}

void ConcertinaProcessor::prepareToPlay(double sampleRate, int /*block*/)
{
    synth.setCurrentPlaybackSampleRate(sampleRate);
}

void ConcertinaProcessor::releaseResources()
{}

void ConcertinaProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    buffer.clear();

    // Two dedicated bellows-direction keys (both swallowed — never reach the
    // synth):
    //   C2  (MIDI 36) = PULL  (bellows opening)
    //   C#2 (MIDI 37) = PUSH  (bellows closing)
    // These sit below the concertina's note range and are the lowest two keys
    // on a 61-key keyboard, so they won't clash with any playable notes.
    static constexpr int NOTE_PULL = 36; // C2
    static constexpr int NOTE_PUSH = 37; // C#2

    juce::MidiBuffer filtered; // everything except the control notes

    for (auto meta : midi) {
        auto msg = meta.getMessage();

        if (msg.isAllNotesOff() || msg.isAllSoundOff()) {
            {
                juce::ScopedLock sl(lock);
                held_notes.clear();
            }

            filtered.addEvent(msg, meta.samplePosition);
            continue;
        }

        if (!msg.isNoteOnOrOff()) {
            filtered.addEvent(msg, meta.samplePosition);
            continue;
        }

        const int note = msg.getNoteNumber();

        if (note == NOTE_PULL || note == NOTE_PUSH) {
            if (msg.isNoteOn()) {
                is_pushing = (note == NOTE_PUSH); // set directly, no toggling
            }
            // note-off swallowed too — nothing reaches the synth
        } else {
            {
                juce::ScopedLock sl(lock);
                if (msg.isNoteOn()) {
                    held_notes.add(note);
                } else if (msg.isNoteOff()) {
                    held_notes.removeValue(note);
                }
            }
            filtered.addEvent(msg, meta.samplePosition);
        }
    }

    synth.renderNextBlock(buffer, filtered, 0, buffer.getNumSamples());
}

juce::AudioProcessorEditor* ConcertinaProcessor::createEditor()
{
    return new ConcertinaEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ConcertinaProcessor();
}
