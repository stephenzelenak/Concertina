#pragma once

#include <JuceHeader.h>
#include <atomic>
#include <string_view>
#include <vector>

// One button on the concertina; produces a different note depending on bellows
// direction.
struct ConcertinaButton
{
    int push_note; // MIDI note when bellows push out
    int pull_note; // MIDI note when bellows pull in
    std::string_view label;
    float x, y; // screen position (pixels)
    float r = 20.f; // radius (pixels)
    bool active = false;
};

enum class NoteSpelling
{
    Sharps = 0,
    Flats = 1
};

enum class LabelMode
{
    Note = 0,
    Button = 1
};

// ============================================================
//  ConcertinaProcessor  (AudioProcessor)
// ============================================================

class ConcertinaEditor; // forward declaration

class ConcertinaProcessor : public juce::AudioProcessor
{
public:
    ConcertinaProcessor();
    ~ConcertinaProcessor() override;

    void set_tuning_offset(int semitones);
    int get_tuning_offset() const;

    //--- AudioProcessor overrides ---
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;

    bool hasEditor() const override
    {
        return true;
    }

    const juce::String getName() const override
    {
        return "Concertina";
    }

    bool acceptsMidi() const override
    {
        return true;
    }

    bool producesMidi() const override
    {
        return false;
    }

    bool isMidiEffect() const override
    {
        return false;
    }

    double getTailLengthSeconds() const override
    {
        return 0.5;
    }

    int getNumPrograms() override
    {
        return 1;
    }

    int getCurrentProgram() override
    {
        return 0;
    }

    void setCurrentProgram(int) override
    {}

    const juce::String getProgramName(int) override
    {
        return "Default";
    }

    void changeProgramName(int, const juce::String&) override
    {}

    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void* data, int size_in_bytes) override;

    NoteSpelling get_note_spelling() const;
    void set_note_spelling(NoteSpelling spelling);

    LabelMode get_label_mode() const;
    void set_label_mode(LabelMode mode);

    bool get_draw_lh() const;
    bool get_draw_rh() const;

    void set_draw_lh(bool visible);
    void set_draw_rh(bool visible);

    //--- State read by the editor (thread-safe) ---
    std::atomic<bool> is_pushing{false};

    // Call from the message thread only (protected by lock)
    juce::SortedSet<int> get_held_notes() const
    {
        juce::ScopedLock sl(lock);
        return held_notes;
    }

private:
    std::atomic<int> tuning_offset = 0;
    std::atomic<NoteSpelling> note_spelling = NoteSpelling::Sharps;
    std::atomic<LabelMode> label_mode = LabelMode::Note;

    std::atomic<bool> draw_lh{true};
    std::atomic<bool> draw_rh{true};

    juce::Synthesiser synth;
    juce::SortedSet<int> held_notes;
    mutable juce::CriticalSection lock;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ConcertinaProcessor)
};

// ============================================================
//  ConcertinaEditor  (AudioProcessorEditor)
// ============================================================

class ConcertinaEditor : public juce::AudioProcessorEditor, public juce::Timer
{
public:
    explicit ConcertinaEditor(ConcertinaProcessor&);
    ~ConcertinaEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void timerCallback() override; // polls processor state at 30 fps

private:
    void build_layout();
    void update_hand_toggles();
    void update_label_controls();
    void update_active_buttons();
    void draw_side(juce::Graphics&, const std::vector<ConcertinaButton>& buttons);

    ConcertinaProcessor& proc;

    juce::Rectangle<float> lh_area;
    juce::Rectangle<float> rh_area;
    juce::Rectangle<float> bellows_area;

    juce::Rectangle<float> lh_label_area;
    juce::Rectangle<float> rh_label_area;

    std::vector<ConcertinaButton> right_buttons; // treble (right hand)
    std::vector<ConcertinaButton> left_buttons; // bass   (left  hand)

    bool pushing = false; // cached each frame so update_active_buttons and draw_side agree

    bool draw_lh = true;
    bool draw_rh = true;

    juce::TextButton toggle_btn{"PULL"};
    juce::TextButton toggle_rh_btn{"Hide Right"};
    juce::TextButton toggle_lh_btn{"Hide Left"};

    juce::ComboBox tuning_selector;
    juce::ToggleButton flats_toggle{"Prefer Flats"};

    juce::ToggleButton label_toggle{"Prefer Button Labels"};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ConcertinaEditor)
};
