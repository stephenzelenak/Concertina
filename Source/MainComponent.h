#pragma once
#include <JuceHeader.h>

// One button on the concertina; produces a different note depending on bellows
// direction.
struct ConcertinaButton
{
    int push_note; // MIDI note when bellows push out
    int pull_note; // MIDI note when bellows pull in
    float x, y; // screen position (pixels)
    float r = 20.f; // radius (pixels)
    bool active = false;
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

    void getStateInformation(juce::MemoryBlock&) override
    {}

    void setStateInformation(const void*, int) override
    {}

    //--- State read by the editor (thread-safe) ---
    std::atomic<bool> is_pushing{true};

    // Call from the message thread only (protected by lock)
    juce::SortedSet<int> get_held_notes() const
    {
        juce::ScopedLock sl(lock);
        return held_notes;
    }

private:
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
    void update_active_buttons();
    void draw_side(juce::Graphics&,
                   const std::vector<ConcertinaButton>& buttons);

    ConcertinaProcessor& proc;

    juce::Rectangle<float> lh_area;
    juce::Rectangle<float> rh_area;
    juce::Rectangle<float> bellows_area;

    juce::Rectangle<float> lh_label_area;
    juce::Rectangle<float> rh_label_area;

    std::vector<ConcertinaButton> right_buttons; // treble (right hand)
    std::vector<ConcertinaButton> left_buttons; // bass   (left  hand)

    bool pushing =
        true; // cached each frame so update_active_buttons and draw_side agree

    bool draw_lh = true;
    bool draw_rh = true;

    juce::TextButton toggle_btn{"PUSH"};
    juce::TextButton toggle_rh_btn{"Hide Right"};
    juce::TextButton toggle_lh_btn{"Hide Left"};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ConcertinaEditor)
};
