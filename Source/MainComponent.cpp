#include "MainComponent.h"

#include "juce_graphics/juce_graphics.h"

#include <format>
#include <string_view>

namespace {

// Chemnitzer Concertina note layout
// Source: 52-Button Chemnitzer keyboard diagram (Theodore Kloba, 2000)
// Each entry is { push_note, pull_note } in MIDI numbers (middle C = 60).
//
// Layout:
//   Right hand: 3 rows, 9 / 10 / 9 buttons
//   Left  hand: 4 rows, 5 / 6 / 7 / 6 buttons

// ---- Right hand -------------------------------------------------------

//  [row][button] = { push_note, pull_note }
// Note encoding (MIDI, middle C = C4 = 60):
//   RH Capital = octave 4  (e.g. G = G4 = 67)
//   RH lowercase = octave 5  (e.g. g = G5 = 79)
//   RH backtick  = octave 6  (e.g. g` = G6 = 91)
//   LH is one octave lower throughout (Cap=3, lower=4, tick=5)
//
// Button labels are the physical markings on the instrument.
// Each entry = { push_note, pull_note }.
constexpr int RH[3][10][2] = {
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
constexpr int LH[4][7][2] = {
    {
        // Row 0 — top (5 buttons):  1/2  2/3  3/4  4/0  +
        {50, 45}, // 1/2:  d  / A   = D3 / A2
        {46, 55}, // 2/3:  A# / g   = A#2/ G3
        {60, 51}, // 3/4:  c` / d#  = C4 / D#3
        {49, 65}, // 4/0:  c# / f`  = C#3/ F4
        {54, 58}, // +  :  f# / a#  = F#3/ A#3
        {0, 0},
        {0, 0},
    },
    {
        // Row 1 — upper middle (6 buttons):  1  2  3  4  0  2/0
        {43, 50}, // 1  :  G  / d   = G2 / D3
        {55, 57}, // 2  :  g  / a   = G3 / A3
        {59, 60}, // 3  :  b  / c`  = B3 / C4
        {62, 64}, // 4  :  d` / e`  = D4 / E4
        {65, 48}, // 0  :  f` / c   = F4 / C3
        {41, 43}, // 2/0:  F  / G   = F2 / G2
        {0, 0},
    },
    {
        // Row 2 — lower middle (7 buttons):  5  6  7  8  9  1/0  0/0
        {45, 52}, // 5  :  A  / e   = A2 / E3
        {52, 56}, // 6  :  e  / g#  = E3 / G#3
        {57, 59}, // 7  :  a  / b   = A3 / B3
        {61, 62}, // 8  :  c#`/ d`  = C#4/ D4
        {64, 66}, // 9  :  e` / f#` = E4 / F#4
        {58, 54}, // 1/0:  a# / f#  = A#3/ F#3
        {56, 53}, // 0/0:  g# / f   = G#3/ F3
    },
    {
        // Row 3 — bottom / outer (6 buttons):  10  11  12  13  14  3/0
        {40, 47}, // 10 :  E  / B   = E2 / B2
        {64, 66}, // 11 :  e` / f#` = E4 / F#4
        {68, 69}, // 12 :  g#`/ a`  = G#4/ A4
        {59, 63}, // 13 :  b  / d#` = B3 / D#4
        {53, 61}, // 14 :  f  / c#` = F3 / C#4
        {48, 49}, // 3/0:  c  / c#  = C3 / C#3
        {0, 0},
    },
};

constexpr int RH_ROW_COUNT[3] = {9, 10, 9};
constexpr int LH_ROW_COUNT[4] = {5, 6, 7, 6};

constexpr std::string_view midi_note_to_name(int note, NoteSpelling spelling = NoteSpelling::Sharps)
{
    constexpr std::array<std::string_view, 12> sharps = {"C",  "C#", "D",  "D#", "E",  "F",
                                                         "F#", "G",  "G#", "A",  "A#", "B"};

    constexpr std::array<std::string_view, 12> flats = {"C",  "Db", "D",  "Eb", "E",  "F",
                                                        "Gb", "G",  "Ab", "A",  "Bb", "B"};

    if (note < 0 || note > 127) {
        return {};
    }

    const auto index = static_cast<size_t>(note) % 12;

    switch (spelling) {
    case NoteSpelling::Sharps:
        return sharps[index];

    case NoteSpelling::Flats:
        return flats[index];
    }

    return {};
}

std::string tuning_offset_to_name(int offset)
{
    switch (offset) {
    case 0:
        return "C (5-press A)";
    case -2:
        return "Bb (5-press G)";
    case 3:
        return "Eb (5-press C)";
    case -4:
        return "Ab (5-press F)";
    case 1:
        return "Db (5-press Bb)";
    case 5:
        return "F (5-press D)";
    }

    const auto name = midi_note_to_name(60 + offset, NoteSpelling::Flats);

    return std::format("{} ({:+d})", name, offset);
}

template <size_t rows, size_t cols>
void build_side(
    const int (&notes)[rows][cols][2],
    const int (&row_counts)[rows],
    juce::Rectangle<float> area,
    std::vector<ConcertinaButton>& out)
{
    out.clear();

    if (area.isEmpty()) {
        return; // side is hidden
    }

    constexpr float BTN_DX = 60.0f;
    constexpr float ROW_DY = 54.0f;
    constexpr float BTN_R = 20.0f;

    for (size_t row = 0; row < rows; ++row) {
        const int count = row_counts[row];
        const float y = 0.0f + row * ROW_DY;

        float x_start = 0.0f;

        if ((count % 2) == 1) {
            // Odd row: center button sits on x = 0
            const int middle_index = count / 2;
            x_start = 0.0f - middle_index * BTN_DX;
        } else {
            // Even row: center GAP sits on x = 0
            x_start = 0.0f - ((count / 2) - 0.5f) * BTN_DX;
        }

        for (int i = 0; i < count; ++i) {
            ConcertinaButton b;
            b.push_note = notes[row][i][0];
            b.pull_note = notes[row][i][1];

            float center_index = (count - 1) * 0.5f;
            float dist_from_center = (float)i - center_index;
            float curve_y = (dist_from_center * dist_from_center - center_index * center_index);

            b.x = x_start + i * BTN_DX;
            b.y = y + curve_y;

            out.push_back(b);
        }
    }

    float min_x = out[0].x;
    float max_x = out[0].x;
    float min_y = out[0].y;
    float max_y = out[0].y;

    for (const auto& b : out) {
        min_x = std::min(min_x, b.x);
        max_x = std::max(max_x, b.x);
        min_y = std::min(min_y, b.y);
        max_y = std::max(max_y, b.y);
    }

    min_x -= BTN_R;
    max_x += BTN_R;
    min_y -= BTN_R;
    max_y += BTN_R;

    const float box_cx = (min_x + max_x) * 0.5f;
    const float box_cy = (min_y + max_y) * 0.5f;

    const float scale = std::min(
        area.getWidth() / (max_x - min_x), area.getHeight() / (max_y - min_y));

    for (auto& b : out) {
        b.x = area.getCentreX() + (b.x - box_cx) * scale;
        b.y = area.getCentreY() + (b.y - box_cy) * scale;
        b.r = BTN_R * scale;
    }
}

} // namespace

ConcertinaEditor::ConcertinaEditor(ConcertinaProcessor& p)
    : AudioProcessorEditor(p),
      proc(p),
      draw_lh(p.get_draw_lh()),
      draw_rh(p.get_draw_rh())

{
    setSize(1280, 720);
    setResizable(true, true);
    setResizeLimits(520, 360, 4096, 2160);

    addAndMakeVisible(toggle_btn);
    toggle_btn.onClick = [this] {
        proc.is_pushing = !proc.is_pushing.load();
    };

    addAndMakeVisible(toggle_lh_btn);
    toggle_lh_btn.onClick = [this]() {
        proc.set_draw_lh(!draw_lh);
    };

    addAndMakeVisible(toggle_rh_btn);
    toggle_rh_btn.onClick = [this]() {
        proc.set_draw_rh(!draw_rh);
    };

    tuning_selector.addSectionHeading("Standard Tunings");

    for (const int offset : {0, -2, 3, -4}) {
        tuning_selector.addItem(juce::String(tuning_offset_to_name(offset)), offset + 13);
    }

    tuning_selector.addSeparator();
    tuning_selector.addSectionHeading("Less Common Tunings");

    for (const int offset : {1, 5}) {
        tuning_selector.addItem(juce::String(tuning_offset_to_name(offset)), offset + 13);
    }

    tuning_selector.addSeparator();
    tuning_selector.addSectionHeading("Other Tunings");

    for (const int offset : {-11, -10, -9}) {
        tuning_selector.addItem(juce::String(tuning_offset_to_name(offset)), offset + 13);
    }

    tuning_selector.setSelectedId(proc.get_tuning_offset() + 13, juce::dontSendNotification);

    tuning_selector.onChange = [this]() {
        const int id = tuning_selector.getSelectedId();

        if (id == 0) {
            return;
        }

        proc.set_tuning_offset(id - 13);

        update_active_buttons();
        repaint();
    };

    addAndMakeVisible(tuning_selector);

    flats_toggle.setToggleState(
        proc.get_note_spelling() == NoteSpelling::Flats, juce::dontSendNotification);

    flats_toggle.onClick = [this]() {
        proc.set_note_spelling(
            flats_toggle.getToggleState() ? NoteSpelling::Flats : NoteSpelling::Sharps);

        repaint();
    };

    addAndMakeVisible(flats_toggle);

    update_hand_toggles();
    timerCallback();
    startTimerHz(30);
}

ConcertinaEditor::~ConcertinaEditor()
{
    stopTimer();
}

void ConcertinaEditor::build_layout()
{
    build_side(RH, RH_ROW_COUNT, rh_area, right_buttons);
    build_side(LH, LH_ROW_COUNT, lh_area, left_buttons);
}

void ConcertinaEditor::update_hand_toggles()
{
    toggle_lh_btn.setButtonText(draw_lh ? "Hide Left" : "Show Left");
    toggle_rh_btn.setButtonText(draw_rh ? "Hide Right" : "Show Right");

    // Can't hide one hand while the other is already hidden
    toggle_lh_btn.setEnabled(draw_rh);
    toggle_rh_btn.setEnabled(draw_lh);

    resized();
    repaint();
}

void ConcertinaEditor::update_active_buttons()
{
    auto held = proc.get_held_notes();
    const auto offset = proc.get_tuning_offset();

    for (auto& b : right_buttons) {
        const auto note = pushing ? b.push_note : b.pull_note;
        b.active = note != 0 && held.contains(note + offset);
    }

    for (auto& b : left_buttons) {
        const auto note = pushing ? b.push_note : b.pull_note;
        b.active = note != 0 && held.contains(note + offset);
    }
}

void ConcertinaEditor::timerCallback()
{
    pushing = proc.is_pushing.load();
    toggle_btn.setButtonText(pushing ? "PUSH" : "PULL");

    const int tuning_id = proc.get_tuning_offset() + 13;

    if (tuning_selector.getSelectedId() != tuning_id) {
        tuning_selector.setSelectedId(tuning_id, juce::dontSendNotification);
    }

    flats_toggle.setToggleState(
        proc.get_note_spelling() == NoteSpelling::Flats, juce::dontSendNotification);

    const bool lh = proc.get_draw_lh();
    const bool rh = proc.get_draw_rh();

    if (draw_lh != lh || draw_rh != rh) {
        draw_lh = lh;
        draw_rh = rh;

        update_hand_toggles();
    }

    update_active_buttons();
    repaint();
}

void ConcertinaEditor::draw_side(juce::Graphics& g, const std::vector<ConcertinaButton>& buttons)
{
    const auto offset = proc.get_tuning_offset();
    const auto spelling = proc.get_note_spelling();

    for (const auto& b : buttons) {
        const int base_note = pushing ? b.push_note : b.pull_note;

        if (base_note == 0) {
            continue;
        }

        const int note = base_note + offset;
        const auto note_name = midi_note_to_name(note, spelling);

        const auto circle = juce::Rectangle<float>(b.r * 2, b.r * 2).withCentre({b.x, b.y});

        g.setColour(b.active ? juce::Colour(220, 80, 40) : juce::Colour(60, 60, 60));
        g.fillEllipse(circle);

        g.setColour(b.active ? juce::Colours::white : juce::Colour(120, 120, 120));
        g.drawEllipse(circle, 1.5f);

        g.setColour(juce::Colours::white);
        g.setFont(b.r * 0.5f);

        g.drawText(note_name.data(), circle, juce::Justification::centred);
    }
}

void ConcertinaEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(25, 25, 25));

    g.setColour(juce::Colour(110, 110, 110));
    g.setFont(14.0f);

    g.drawText(
        CONCERTINA_VERSION, getLocalBounds().reduced(20).removeFromBottom(16),
        juce::Justification::bottomRight);

    // Hand labels
    g.setColour(juce::Colour(160, 160, 160));
    g.setFont(16.0f);

    if (!lh_label_area.isEmpty()) {
        g.drawText("LEFT HAND (Bass)", lh_label_area, juce::Justification::centred);
    }
    if (!rh_label_area.isEmpty()) {
        g.drawText("RIGHT HAND (Treble)", rh_label_area, juce::Justification::centred);
    }

    if (!bellows_area.isEmpty()) {
        g.setColour(juce::Colour(45, 45, 45));
        g.fillRect(bellows_area);

        g.setColour(pushing ? juce::Colour(80, 140, 220) : juce::Colour(220, 160, 60));
        g.setFont(juce::Font(13.0f, juce::Font::bold));
        const juce::String arrow = pushing ? "><" : "<>";

        for (float y = bellows_area.getY() + 20; y < bellows_area.getBottom() - 20; y += 28) {
            g.drawText(arrow, bellows_area.withY(y).withHeight(20), juce::Justification::centred);
        }
    }

    if (draw_lh) {
        draw_side(g, left_buttons);
    }

    if (draw_rh) {
        draw_side(g, right_buttons);
    }

#if JUCE_DEBUG
    g.setColour(juce::Colours::red);
    g.drawRect(lh_area);
    g.setColour(juce::Colours::green);
    g.drawRect(rh_area);
#endif
}

void ConcertinaEditor::resized()
{
    auto area = getLocalBounds().toFloat().reduced(20);
    auto bottom = area.removeFromBottom(60);
    auto toolbar = area.removeFromTop(26);

    // Space between the toolbar and keyboards
    area.removeFromTop(10);

    constexpr float BELLOWS_W = 44.0f;

    lh_area = {};
    rh_area = {};
    bellows_area = {};

    if (draw_lh && draw_rh) {
        const float hand_w = (area.getWidth() - BELLOWS_W) / 2;
        lh_area = area.removeFromLeft(hand_w);
        bellows_area = area.removeFromLeft(BELLOWS_W);
        rh_area = area;
    } else if (draw_lh) {
        bellows_area = area.removeFromRight(BELLOWS_W);
        lh_area = area;
    } else if (draw_rh) {
        bellows_area = area.removeFromLeft(BELLOWS_W);
        rh_area = area;
    }

    constexpr int BTN_W = 120, BTN_H = 36, GAP = 20;
    auto row = bottom.withSizeKeepingCentre(3 * BTN_W + 2 * GAP, BTN_H);

    toggle_lh_btn.setBounds(row.removeFromLeft(BTN_W).toNearestInt());
    row.removeFromLeft(GAP);
    toggle_btn.setBounds(row.removeFromLeft(BTN_W).toNearestInt());
    row.removeFromLeft(GAP);
    toggle_rh_btn.setBounds(row.toNearestInt());

    lh_label_area = lh_area.removeFromTop(30);
    rh_label_area = rh_area.removeFromTop(30);

    tuning_selector.setBounds(toolbar.removeFromLeft(145).toNearestInt());

    toolbar.removeFromLeft(10);

    flats_toggle.setBounds(toolbar.removeFromLeft(140).toNearestInt());

    build_layout();
}
