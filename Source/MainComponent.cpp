#include "MainComponent.h"

#include "juce_graphics/juce_graphics.h"
#include "juce_gui_extra/misc/juce_PushNotifications.h"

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
//   RH Capital = octave 4  (e.g. G = G4 = 67)
//   RH lowercase = octave 5  (e.g. g = G5 = 79)
//   RH backtick  = octave 6  (e.g. g` = G6 = 91)
//   LH is one octave lower throughout (Cap=3, lower=4, tick=5)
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
     {62, 57}, // 1/2:  d  / A   = D4 / A3
     {58, 67}, // 2/3:  A# / g   = A#3/ G4
     {72, 63}, // 3/4:  c` / d#  = C5 / D#4
     {61, 77}, // 4/0:  c# / f`  = C#4/ F5
     {66, 70}, // +  :  f# / a#  = F#4/ A#4
     {0, 0},
     {0, 0}},
    {// Row 1 — upper middle (6 buttons):  1  2  3  4  0  2/0
     {55, 62}, // 1  :  G  / d   = G3 / D4
     {67, 69}, // 2  :  g  / a   = G4 / A4
     {71, 72}, // 3  :  b  / c`  = B4 / C5
     {74, 76}, // 4  :  d` / e`  = D5 / E5
     {77, 60}, // 0  :  f` / c   = F5 / C4
     {53, 55}, // 2/0:  F  / G   = F3 / G3
     {0, 0}},
    {
        // Row 2 — lower middle (7 buttons):  5  6  7  8  9  1/0  0/0
        {57, 64}, // 5  :  A  / e   = A3 / E4
        {64, 68}, // 6  :  e  / g#  = E4 / G#4
        {69, 71}, // 7  :  a  / b   = A4 / B4
        {73, 74}, // 8  :  c#`/ d`  = C#5/ D5
        {76, 78}, // 9  :  e` / f#` = E5 / F#5
        {70, 66}, // 1/0:  a# / f#  = A#4/ F#4
        {68, 65} // 0/0:  g# / f   = G#4/ F4
    },
    {// Row 3 — bottom / outer (6 buttons):  10  11  12  13  14  3/0
     {52, 59}, // 10 :  E  / B   = E3 / B3
     {76, 78}, // 11 :  e` / f#` = E5 / F#5
     {80, 81}, // 12 :  g#`/ a`  = G#5/ A5
     {71, 75}, // 13 :  b  / d#` = B4 / D#5
     {65, 73}, // 14 :  f  / c#` = F4 / C#5
     {60, 61}, // 3/0:  c  / c#  = C4 / C#4
     {0, 0}},
};

// Each row on screen corresponds to one row of buttons on the physical
// instrument. Inner row is closest to the centre bellows divider.

// Bellows divider centre is halfway between the two innermost column anchors.
static constexpr float RH_X = 672.0f;
static constexpr float LH_X = 608.0f;

ConcertinaEditor::ConcertinaEditor(ConcertinaProcessor& p)
    : AudioProcessorEditor(p),
      proc(p)
{
    setSize(1280, 720);
    setResizable(true, true);
    setResizeLimits(400, 300, 4096, 2160);
    build_layout();

    addAndMakeVisible(toggle_btn);
    toggle_btn.onClick = [this] {
        proc.is_pushing = !proc.is_pushing.load();
    };

    addAndMakeVisible(toggle_lh_btn);
    toggle_lh_btn.onClick = [this] {
        draw_lh = !draw_lh;
    };

    addAndMakeVisible(toggle_rh_btn);
    toggle_rh_btn.onClick = [this] {
        draw_rh = !draw_rh;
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

    const float scale = std::min(area.getWidth() / natural_w,
                                 area.getHeight() / natural_h);

    button_radius = button_radius * scale;

    float btn_dx = 60.0f * scale; // horizontal spacing between buttons
    float row_dy = 54.0f * scale; // vertical spacing between rows

    // right hand: 3 rows, 9 / 10 / 9
    const int rh_row_count[3] = {9, 10, 9};

    const float rh_anchor_x = rh_area.getCentreX();
    const float rh_start_y = rh_area.getY() + rh_area.getHeight() * 0.3f;

    for (int row = 0; row < 3; ++row) {
        const int count = rh_row_count[row];
        const float y = rh_start_y + row * row_dy;

        float x_start = 0.0f;

        if ((count % 2) == 1) {
            // Odd row: center button sits on rh_anchor_x
            const int middle_index = count / 2;
            x_start = rh_anchor_x - middle_index * btn_dx;
        } else {
            // Even row: center GAP sits on rh_anchor_x
            x_start = rh_anchor_x - ((count / 2) - 0.5f) * btn_dx;
        }

        for (int i = 0; i < count; ++i) {
            ConcertinaButton b;
            b.push_note = RH[row][i][0];
            b.pull_note = RH[row][i][1];

            float center_index = (count - 1) * 0.5f;
            float dist_from_center = (float)i - center_index;
            float curve_y = (dist_from_center * dist_from_center -
                             center_index * center_index) *
                            scale;

            b.x = x_start + i * btn_dx;
            b.y = y + curve_y;

            right_buttons.push_back(b);
        }
    }

    // left hand: 4 rows, 5 / 6 / 7 / 6
    const int lh_row_count[4] = {5, 6, 7, 6};

    const float lh_anchor_x = lh_area.getCentreX();
    const float lh_start_y = lh_area.getY() + lh_area.getHeight() * 0.3f;

    for (int row = 0; row < 4; ++row) {
        const int count = lh_row_count[row];
        const float y = lh_start_y + row * row_dy;

        float x_start = 0.0f;

        if ((count % 2) == 1) {
            // Odd row: center button sits on lh_anchor_x
            const int middle_index = count / 2;
            x_start = lh_anchor_x - middle_index * btn_dx;
        } else {
            // Even row: center GAP sits on lh_anchor_x
            x_start = lh_anchor_x - ((count / 2) - 0.5f) * btn_dx;
        }

        for (int i = 0; i < count; ++i) {
            ConcertinaButton b;
            b.push_note = LH[row][i][0];
            b.pull_note = LH[row][i][1];

            float center_index = (count - 1) * 0.5f;
            float dist_from_center = (float)i - center_index;
            float curve_y = (dist_from_center * dist_from_center -
                             center_index * center_index) *
                            scale;

            b.x = x_start + i * btn_dx;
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
        g.fillEllipse(b.x - button_radius, b.y - button_radius,
                      button_radius * 2.0f, button_radius * 2.0f);

        g.setColour(b.active ? juce::Colours::white
                             : juce::Colour(120, 120, 120));
        g.drawEllipse(b.x - button_radius, b.y - button_radius,
                      button_radius * 2.0f, button_radius * 2.0f, 1.5f);

        g.setColour(juce::Colours::white);
        g.setFont(10.0f);
        g.drawText(juce::MidiMessage::getMidiNoteName(note, true, false, 4),
                   (int)(b.x - button_radius), (int)(b.y - 7),
                   (int)(button_radius * 2.0f), 14,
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

    // Center bellows indicator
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

    if (draw_lh) {
        draw_side(g, left_buttons);
    }

    if (draw_rh) {
        draw_side(g, right_buttons);
    }

    g.setColour(juce::Colours::red);
    g.drawRect(lh_area);
    g.setColour(juce::Colours::green);
    g.drawRect(rh_area);
}

void ConcertinaEditor::resized()
{
    auto area = getLocalBounds().toFloat().reduced(20); // margin
    auto bottom = area.removeFromBottom(60); // strip for buttons

    if (draw_lh && draw_rh) {
        lh_area = area.removeFromLeft(area.getWidth() / 2);
        rh_area = area;
    } else if (draw_lh) {
        lh_area = area;
    } else if (draw_rh) {
        rh_area = area;
    }

    toggle_btn.setBounds(bottom.removeFromLeft(120).toNearestInt());
    // ...your other buttons from `bottom` too

    toggle_btn.setBounds(getWidth() / 2 - 60, getHeight() - 50, 120, 36);

    toggle_lh_btn.setBounds(getWidth() / 2 - 200, getHeight() - 50, 120, 36);
    toggle_rh_btn.setBounds(getWidth() / 2 + 200, getHeight() - 50, 120, 36);

    build_layout();
}
