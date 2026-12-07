#include "MainComponent.h"

// Chemnitzer Concertina note layout
// Source: 52-Button Chemnitzer keyboard diagram (Theodore Kloba, 2000)
// Each entry is { push_note, pull_note } in MIDI numbers (middle C = 60).
//
// Layout:
//   Right hand: 3 rows, 9 / 10 / 9 buttons
//   Left  hand: 4 rows, 5 / 6 / 7 / 6 buttons
//   Inner row is closest to the center bellows divider.

// ---- Right hand -------------------------------------------------------

//  [row][button] = { push_note, pull_note }
//  Col 0 (inner):  C/G pattern, covers main melody range
//  Col 1 (middle): D/A "sharp keys" pattern (fills chromatic gaps)
//  Col 2 (outer):  Bb/F chromatic extension
// Note encoding (MIDI, middle C = C4 = 60):
//   RH Capital = octave 3  (e.g. G = G3 = 55)
//   RH lowercase = octave 4  (e.g. g = G4 = 67)
//   RH backtick  = octave 5  (e.g. g` = G5 = 79)
//   LH is one octave lower throughout (Cap=2, lower=3, tick=4)
//
// Button labels are the physical markings on the instrument.
// Array order = left-to-right on screen (as listed by the player).
// Each entry = { push_note, pull_note }.
static const int RH[3][10][2] = {
    {
        // Row 0 — top (9 buttons):  +  2/0  1/0  1  2  3  4  0  16
        {65, 62}, // + :   F4 / D4
        {72, 79}, // 2/0:  C5 / G5
        {66, 67}, // 1/0:  F#4/ G4
        {67, 66}, // 1  :  G4 / F#4
        {71, 69}, // 2  :  B4 / A4
        {74, 72}, // 3  :  D5 / C5
        {79, 76}, // 4  :  G5 / E5
        {77, 84}, // 0  :  F5 / C6
        {84, 88}, // 16 :  C6 / E6
        {0, 0} // (padding)
    },
    {
        // Row 1 — middle (10 buttons):  *  4/0  3/0  5  6  7  8  9  15  18
        {62, 65}, // *  :  D4 / F4
        {68, 64}, // 4/0:  G#4/ E4
        {64, 70}, // 3/0:  E4 / A#4
        {69, 68}, // 5  :  A4 / G#4
        {73, 71}, // 6  :  C#5/ B4
        {76, 74}, // 7  :  E5 / D5
        {81, 78}, // 8  :  A5 / F#5
        {85, 80}, // 9  :  C#6/ G#5
        {82, 83}, // 15 :  A#5/ B5
        {89, 90} // 18 :  F6 / F#6
    },
    {
        // Row 2 — bottom (9 buttons):  ∅  6/0  5/0  10  11  12  13  14  17
        {61, 60}, // ∅  :  C#4/ C4
        {75, 77}, // 6/0:  D#5/ F5
        {78, 73}, // 5/0:  F#5/ C#5
        {70, 75}, // 10 :  A#4/ D#5
        {80, 63}, // 11 :  G#5/ D#4
        {83, 81}, // 12 :  B5 / A5
        {88, 85}, // 13 :  E6 / C#6
        {86, 86}, // 14 :  D6 / D6   (unisonoric)
        {87, 82}, // 17 :  D#6/ A#5
        {0, 0} // (padding)
    },
};

// ---- Left hand --------------------------------------------------------

//  Col 0 (inner):  upper bass range
//  Col 1:          mid-upper bass
//  Col 2:          main bass range (most buttons)
//  Col 3 (outer):  lower bass
static const int LH[4][7][2] = {
    {// Row 0 — top (5 buttons):  1/2  2/3  3/4  4/0  +
     {55, 50}, // 1/2:  G3 / D3   ← D3 = one octave below RH + pull (D4)
     {51, 60}, // 2/3:  D#3/ C4
     {65, 56}, // 3/4:  F4 / G#3
     {54, 70}, // 4/0:  F#3/ A#4
     {59, 63}, // +  :  B3 / D#4
     {0, 0},
     {0, 0}},
    {// Row 1 — top middle (6 buttons):  1  2  3  4  0  2/0
     {48, 55}, // 1  :  C3 / G3
     {60, 62}, // 2  :  C4 / D4
     {64, 65}, // 3  :  E4 / F4
     {67, 69}, // 4  :  G4 / A4
     {70, 53}, // 0  :  A#4/ F3
     {46, 48}, // 2/0:  A#2/ C3
     {0, 0}},
    {
        // Row 2 — bottom middle (7 buttons):  5  6  7  8  9  1/0  0/0
        {50, 57}, // 5  :  D3 / A3
        {57, 61}, // 6  :  A3 / C#4
        {62, 64}, // 7  :  D4 / E4
        {66, 67}, // 8  :  F#4/ G4
        {69, 71}, // 9  :  A4 / B4
        {63, 59}, // 1/0:  D#4/ B3
        {61, 58} // 0/0:  C#4/ A#3
    },
    {// Row 3 — bottom / outer (6 buttons):  10  11  12  13  14  3/0
     {45, 52}, // 10 :  A2 / E3
     {69, 71}, // 11 :  A4 / B4
     {73, 74}, // 12 :  C#5/ D5
     {64, 68}, // 13 :  E4 / G#4
     {58, 66}, // 14 :  A#3/ F#4
     {53, 54}, // 3/0:  F3 / F#3
     {0, 0}},
};

// Each row on screen corresponds to one row of buttons on the physical
// instrument. Inner row is closest to the centre bellows divider.

static constexpr float BTN_R = 20.0f; // button radius (px)

// Bellows divider centre is halfway between the two innermost column anchors.
static constexpr float RH_X = 672.0f;
static constexpr float LH_X = 608.0f;

ConcertinaEditor::ConcertinaEditor(ConcertinaProcessor& p)
    : AudioProcessorEditor(p),
      proc(p)
{
    setSize(1280, 720);
    build_layout();

    addAndMakeVisible(toggle_btn);
    toggle_btn.onClick = [this] {
        proc.is_pushing = !proc.is_pushing.load();
    };

    startTimerHz(30);
}

ConcertinaEditor::~ConcertinaEditor()
{
    stopTimer();
}

void ConcertinaEditor::build_layout()
{
    right_buttons.clear();
    left_buttons.clear();

    static constexpr float BTN_DX = 60.0f; // horizontal spacing between buttons
    static constexpr float ROW_DY = 54.0f; // vertical spacing between rows

    // right hand: 3 rows, 9 / 10 / 9
    const int rh_row_count[3] = {9, 10, 9};

    const float rh_anchor_x = 970.0f;
    const float rh_start_y = 320.0f;

    for (int row = 0; row < 3; ++row) {
        const int count = rh_row_count[row];
        const float y = rh_start_y + row * ROW_DY;

        float x_start = 0.0f;

        if ((count % 2) == 1) {
            // Odd row: center button sits on rh_anchor_x
            const int middle_index = count / 2;
            x_start = rh_anchor_x - middle_index * BTN_DX;
        } else {
            // Even row: center GAP sits on rh_anchor_x
            x_start = rh_anchor_x - ((count / 2) - 0.5f) * BTN_DX;
        }

        for (int i = 0; i < count; ++i) {
            ConcertinaButton b;
            b.push_note = RH[row][i][0];
            b.pull_note = RH[row][i][1];

            float center_index = (count - 1) * 0.5f;
            float dist_from_center = (float)i - center_index;
            float curve_y = dist_from_center * dist_from_center -
                            center_index * center_index;

            b.x = x_start + i * BTN_DX;
            b.y = y + curve_y;

            right_buttons.push_back(b);
        }
    }

    // left hand: 4 rows, 5 / 6 / 7 / 6
    const int lh_row_count[4] = {5, 6, 7, 6};

    const float lh_anchor_x = 300.0f;
    const float lh_start_y = 300.0f;

    for (int row = 0; row < 4; ++row) {
        const int count = lh_row_count[row];
        const float y = lh_start_y + row * ROW_DY;

        float x_start = 0.0f;

        if ((count % 2) == 1) {
            // Odd row: center button sits on lh_anchor_x
            const int middle_index = count / 2;
            x_start = lh_anchor_x - middle_index * BTN_DX;
        } else {
            // Even row: center GAP sits on lh_anchor_x
            x_start = lh_anchor_x - ((count / 2) - 0.5f) * BTN_DX;
        }

        for (int i = 0; i < count; ++i) {
            ConcertinaButton b;
            b.push_note = LH[row][i][0];
            b.pull_note = LH[row][i][1];

            float center_index = (count - 1) * 0.5f;
            float dist_from_center = (float)i - center_index;
            float curve_y = dist_from_center * dist_from_center -
                            center_index * center_index;

            b.x = x_start + i * BTN_DX;
            b.y = y + curve_y;

            left_buttons.push_back(b);
        }
    }
}

void ConcertinaEditor::update_active_buttons()
{
    auto held = proc.get_held_notes();

    for (auto& b : right_buttons) {
        b.active = held.contains(pushing ? b.push_note : b.pull_note);
    }

    for (auto& b : left_buttons) {
        b.active = held.contains(pushing ? b.push_note : b.pull_note);
    }
}

void ConcertinaEditor::timerCallback()
{
    pushing = proc.is_pushing.load();
    toggle_btn.setButtonText(pushing ? "PUSH" : "PULL");
    update_active_buttons();
    repaint();
}

void ConcertinaEditor::draw_side(juce::Graphics& g,
                                 const std::vector<ConcertinaButton>& buttons)
{

    for (const auto& b : buttons) {
        int note = pushing ? b.push_note : b.pull_note;
        if (note == 0) {
            continue;
        }

        g.setColour(b.active ? juce::Colour(220, 80, 40)
                             : juce::Colour(60, 60, 60));
        g.fillEllipse(b.x - BTN_R, b.y - BTN_R, BTN_R * 2.0f, BTN_R * 2.0f);

        g.setColour(b.active ? juce::Colours::white
                             : juce::Colour(120, 120, 120));
        g.drawEllipse(b.x - BTN_R, b.y - BTN_R, BTN_R * 2.0f, BTN_R * 2.0f,
                      1.5f);

        g.setColour(juce::Colours::white);
        g.setFont(10.0f);
        g.drawText(juce::MidiMessage::getMidiNoteName(note, true, false, 4),
                   (int)(b.x - BTN_R), (int)(b.y - 7), (int)(BTN_R * 2.0f), 14,
                   juce::Justification::centred);
    }
}

void ConcertinaEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(25, 25, 25));

    // Hand labels
    g.setColour(juce::Colour(160, 160, 160));
    g.setFont(16.0f);
    g.drawText("LEFT HAND  (Bass)", 30, 50, 550, 24,
               juce::Justification::centred);
    g.drawText("RIGHT HAND (Treble)", 700, 50, 550, 24,
               juce::Justification::centred);

    // Centre bellows indicator
    const int cx = (int)((LH_X + RH_X) / 2.0f);
    g.setColour(juce::Colour(45, 45, 45));
    g.fillRect(cx - 22, 80, 44, 580);

    g.setColour(pushing ? juce::Colour(80, 140, 220)
                        : juce::Colour(220, 160, 60));
    g.setFont(juce::Font(13.0f, juce::Font::bold));
    juce::String arrow = pushing ? "><" : "<>";
    for (int y = 100; y < 640; y += 28) {
        g.drawText(arrow, cx - 16, y, 32, 20, juce::Justification::centred);
    }

    draw_side(g, left_buttons);
    draw_side(g, right_buttons);
}

void ConcertinaEditor::resized()
{
    toggle_btn.setBounds(getWidth() / 2 - 60, getHeight() - 50, 120, 36);
}
