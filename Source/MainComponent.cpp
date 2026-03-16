#include "MainComponent.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <optional>
#include <thread>

namespace
{
constexpr double pi = juce::MathConstants<double>::pi;
double wrapDegrees (double degrees)
{
    while (degrees < 0.0)
        degrees += 360.0;

    while (degrees >= 360.0)
        degrees -= 360.0;

    return degrees;
}

double angularDistance (double a, double b)
{
    const auto delta = std::abs (wrapDegrees (a) - wrapDegrees (b));
    return std::min (delta, 360.0 - delta);
}

juce::String groupDigits (const juce::String& digits)
{
    juce::String grouped;

    for (int i = 0; i < digits.length(); ++i)
    {
        grouped << digits.substring (i, i + 1);

        if ((i + 1) % 5 == 0 && i < digits.length() - 1)
            grouped << " ";
    }

    return grouped;
}

juce::String encodeWithPad (const juce::String& payload, const juce::String& pad)
{
    juce::String result;

    for (int i = 0; i < payload.length(); ++i)
    {
        const auto p = payload[i] - '0';
        const auto k = pad[i % pad.length()] - '0';
        result << juce::String ((p + k) % 10);
    }

    return result;
}

juce::String decodeWithPad (const juce::String& payload, const juce::String& pad)
{
    juce::String result;

    for (int i = 0; i < payload.length(); ++i)
    {
        const auto p = payload[i] - '0';
        const auto k = pad[i % pad.length()] - '0';
        result << juce::String ((10 + p - k) % 10);
    }

    return result;
}

juce::Colour phosphor (float alpha)
{
    return juce::Colour::fromFloatRGBA (0.86f, 0.88f, 0.82f, alpha);
}

juce::Colour amber (float alpha)
{
    return juce::Colour::fromFloatRGBA (0.78f, 0.60f, 0.28f, alpha);
}

juce::Colour bunkerRed (float alpha)
{
    return juce::Colour::fromFloatRGBA (0.58f, 0.25f, 0.18f, alpha);
}

juce::Colour vectrexBg()
{
    return juce::Colour (0xff090b0b);
}

juce::Colour overlayGreen (float alpha)
{
    return juce::Colour::fromFloatRGBA (0.40f, 0.48f, 0.29f, alpha);
}

juce::Colour overlayAmber (float alpha)
{
    return juce::Colour::fromFloatRGBA (0.48f, 0.40f, 0.23f, alpha);
}

juce::Colour overlayBlue (float alpha)
{
    return juce::Colour::fromFloatRGBA (0.26f, 0.34f, 0.38f, alpha);
}

juce::Colour overlayRed (float alpha)
{
    return juce::Colour::fromFloatRGBA (0.42f, 0.24f, 0.20f, alpha);
}

juce::Colour wireAccent()
{
    return juce::Colour (0xff8e8a72);
}

juce::Colour c64Border()
{
    return juce::Colour (0xff161411);
}

juce::Colour c64Panel()
{
    return juce::Colour (0xff12100e);
}

juce::Colour c64PanelDark()
{
    return juce::Colour (0xff151311);
}

void drawVectorPanel (juce::Graphics& g, juce::Rectangle<int> area, float corner = 10.0f)
{
    g.setColour (c64PanelDark());
    g.fillRoundedRectangle (area.toFloat(), corner);
    g.setColour (juce::Colours::white.withAlpha (0.06f));
    g.drawRoundedRectangle (area.toFloat().reduced (1.0f), corner, 1.0f);
    g.setColour (wireAccent().withAlpha (0.42f));
    g.drawRoundedRectangle (area.toFloat().reduced (4.0f), corner - 2.0f, 1.0f);
}

void tintPanel (juce::Graphics& g, juce::Rectangle<int> area, juce::Colour tint, float corner = 10.0f)
{
    g.setColour (tint);
    g.drawRoundedRectangle (area.toFloat().reduced (6.0f), corner - 2.0f, 1.0f);
}

void drawPixelButton (juce::Graphics& g, juce::Rectangle<int> area, const juce::String& text, juce::Colour fill)
{
    g.setColour (fill.withAlpha (0.16f));
    g.fillRoundedRectangle (area.toFloat(), 6.0f);
    g.setColour (fill.withAlpha (0.92f));
    g.drawRoundedRectangle (area.toFloat(), 6.0f, 1.4f);
    g.setColour (phosphor (0.96f));
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.drawFittedText (text, area, juce::Justification::centred, 1);
}

void drawPixelSlider (juce::Graphics& g, juce::Rectangle<int> area, const juce::String& label, double normalised, const juce::String& valueText, juce::Colour accent)
{
    auto labelArea = area.removeFromLeft (80);
    auto valueArea = area.removeFromRight (54);
    auto trackArea = area.reduced (4, 8);
    const auto knobX = trackArea.getX() + (int) std::round (juce::jlimit (0.0, 1.0, normalised) * (double) trackArea.getWidth());

    g.setColour (phosphor (0.92f));
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.drawText (label, labelArea, juce::Justification::centredLeft);

    auto rail = trackArea.withHeight (4).withCentre (trackArea.getCentre());
    g.setColour (juce::Colours::white.withAlpha (0.12f));
    g.fillRoundedRectangle (rail.toFloat(), 2.0f);
    g.setColour (accent.withAlpha (0.9f));
    g.fillRoundedRectangle (juce::Rectangle<float> ((float) rail.getX(), (float) rail.getY(), (float) juce::jmax (0, knobX - rail.getX()), (float) rail.getHeight()), 2.0f);
    g.setColour (accent.withAlpha (1.0f));
    g.fillEllipse ((float) knobX - 6.0f, (float) trackArea.getCentreY() - 6.0f, 12.0f, 12.0f);
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.drawEllipse ((float) knobX - 6.0f, (float) trackArea.getCentreY() - 6.0f, 12.0f, 12.0f, 1.0f);

    drawPixelButton (g, valueArea.reduced (0, 2), valueText, juce::Colours::white);
}

juce::String formatWindow (double startSeconds, double endSeconds)
{
    auto fmt = [] (double seconds)
    {
        const auto mins = (int) std::floor (seconds / 60.0);
        const auto secs = (int) std::floor (std::fmod (seconds, 60.0));
        return juce::String (mins).paddedLeft ('0', 2) + ":" + juce::String (secs).paddedLeft ('0', 2);
    };

    return fmt (startSeconds) + "-" + fmt (endSeconds);
}

double smoothPulse (double phase)
{
    return 0.5 + 0.5 * std::sin (phase * 2.0 * pi);
}

float noiseSample()
{
    return juce::Random::getSystemRandom().nextFloat() * 2.0f - 1.0f;
}

bool isWithinWindows (double scenarioElapsed, const std::array<std::pair<double, double>, 3>& windows, int count)
{
    for (int i = 0; i < count; ++i)
        if (scenarioElapsed >= windows[(size_t) i].first && scenarioElapsed <= windows[(size_t) i].second)
            return true;

    return false;
}
} // namespace

struct MainComponent::RadarContact
{
    juce::String label;
    juce::String kind;
    double bearingDegrees = 0.0;
    double distanceKm = 0.0;
    double radialVelocityKmPerSecond = 0.0;
    double driftDegreesPerSecond = 0.0;
    bool hostile = false;
    bool requiresAttention = false;
    double signature = 1.0;
    double lastScheduledSweep = -1000.0;
    double lastSeen = -1000.0;
};

struct MainComponent::EchoEvent
{
    int contactIndex = -1;
    double dueTime = 0.0;
    double strength = 0.0;
};

struct MainComponent::IntelTemplate
{
    juce::String code;
    juce::String clearText;
    juce::String trafficNote;
    int relatedContact = -1;
    double reliability = 0.7;
    bool falseFlag = false;
};

struct MainComponent::InterceptState
{
    juce::String encodedDigits;
    juce::String partialDigits;
    juce::String decodedDigits;
    juce::String summary;
    double progress = 0.0;
    bool complete = false;
    bool decoded = false;
};

struct MainComponent::NumbersStation
{
    juce::String faction;
    juce::String key;
    juce::String name;
    juce::String style;
    juce::String sonicDescription;
    double baseFrequencyMHz = 0.0;
    double driftMHz = 0.0;
    double driftPhase = 0.0;
    double reliability = 0.6;
    double cadenceDigitsPerSecond = 2.0;
    double basePitchHz = 500.0;
    double formantHz = 1200.0;
    double vibratoDepth = 0.0;
    int templateIndex = 0;
    double nextBroadcastTime = 0.0;
    double broadcastDuration = 18.0;
    double broadcastClock = 0.0;
    bool active = false;
    bool alreadyLogged = false;
    bool morseStyle = false;
    double samplePlaybackRate = 1.0;
    float sampleGain = 1.0f;
    std::array<std::pair<double, double>, 3> scheduleWindows {};
    int scheduleWindowCount = 0;
    int truthfulReports = 0;
    int deceptiveReports = 0;
    int ambiguousReports = 0;
    double memoryTrust = 0.5;
    double tensionAggression = 0.0;
    double deceptionBias = 0.0;
    InterceptState intercept;
};

struct MainComponent::ShiftScenario
{
    juce::String name;
    juce::String objective;
    juce::String successText;
    juce::String failureText;
    juce::String neutralText;
    int preferredAlert = 0;
    int relatedIntelTemplate = 0;
    double scheduleShiftSeconds = 0.0;
    double tensionBias = 0.0;
};

struct MainComponent::StationVoiceBank
{
    juce::String key;
    std::array<juce::AudioBuffer<float>, 10> digits;
    bool loaded = false;
    int sampleRate = 22050;
};

struct MainComponent::StationNotebookEntry
{
    juce::String key;
    juce::String name;
    juce::String faction;
    double pinnedFrequencyMHz = 0.0;
    bool pinned = false;
    bool flagged = false;
    juce::String latestDecoded;
    juce::String previousDecoded;
    int repeatCount = 0;
};

struct MainComponent::TelephoneCall
{
    juce::String voiceKey;
    juce::String caller;
    juce::String summary;
    juce::String transcript;
    double triggerTime = 0.0;
    double duration = 9.0;
    bool answered = false;
    bool resolved = false;
    double urgency = 0.5;
};

struct MainComponent::PhoneVoiceClip
{
    juce::String key;
    juce::AudioBuffer<float> buffer;
    int sampleRate = 22050;
    bool loaded = false;
};

struct MainComponent::InternetRelay
{
    juce::String key;
    juce::String name;
    juce::String callSign;
    RadioBand band = RadioBand::shortwave;
    juce::String style;
    juce::String region;
    juce::String streamUrl;
    juce::String sourcePage;
    juce::String note;
    double spectralFrequencyMHz = 0.0;
    double spectralWidthMHz = 0.35;
    std::array<std::pair<double, double>, 3> scheduleWindows {};
    int scheduleWindowCount = 0;
    double reliability = 0.75;
    float gain = 0.18f;
    juce::AudioBuffer<float> buffer;
    int sampleRate = 44100;
    double playbackPosition = 0.0;
    juce::uint32 lastFetchTickMs = 0;
    juce::String status = "Cache cold";
    bool loaded = false;
    bool active = false;
};

MainComponent::MainComponent()
{
    contacts =
    {
        { "KITE-12", "satellite cluster", 12.0, 830.0, -0.15, 0.8, false, false, 0.60 },
        { "BISON-4", "long-range aircraft", 102.0, 620.0, -0.65, 0.18, false, true, 0.85 },
        { "EMBER-7", "ballistic track", 335.0, 980.0, -1.40, -0.12, true, true, 1.25 },
        { "AURORA", "ionospheric ghost", 248.0, 540.0, 0.10, 0.45, false, false, 0.45 },
        { "POLARIS", "weather front", 188.0, 410.0, 0.02, -0.08, false, false, 0.50 }
    };

    intelTemplates =
    {
        { "27140", "SATELLITE PASS NORTH WINDOW 04", "Orbital clutter expected in sector north-northwest.", 0, 0.88, false },
        { "90413", "TRAINING FLIGHT CORRIDOR OPEN", "Friendly aircraft route briefly overlaps eastern scope edge.", 1, 0.82, false },
        { "55380", "TEST LAUNCH WINDOW ACTIVE", "High-speed track may be a scheduled missile test.", 2, 0.77, false },
        { "11842", "FALSE ECHO SATELLITE CLUSTER", "Likely multi-path returns from clustered objects above the polar cap.", 0, 0.54, true },
        { "66021", "NETWORK MALFUNCTION WEST ARRAY", "Neighbouring radar reports calibration drift and clutter blooms.", 3, 0.63, false },
        { "74219", "POLAR CONVOY DECOY SIGNAL", "A suspect station hints that radar clutter may be deliberate deception.", 1, 0.41, true },
        { "31508", "SATELLITE CLUSTER REPEATING SOUTH", "A second orbital bulletin suggests another delayed pass through the scope.", 0, 0.72, false },
        { "88761", "HIGH COMMAND FLASH PRIORITY", "A terse priority code implies a launch drill or a hostile opening, but provenance is shaky.", 2, 0.58, false },
        { "42693", "SUBORBITAL DEBRIS SHEAR", "Fragment trails may masquerade as descending tracks after the next sweep.", 0, 0.68, false },
        { "59014", "COUNTERMEASURE EXERCISE EAST", "Electronic warfare drills are expected to dirty eastern returns.", 1, 0.61, false },
        { "23347", "COMMAND NET SPOOF CAMPAIGN", "A hostile network is believed to be seeding contradictory launch warnings.", 2, 0.36, true },
        { "70826", "AURORAL ABSORPTION WARNING", "Ionospheric absorption may erase weaker shortwave carriers without warning.", 3, 0.79, false }
    };

    stations =
    {
        { "friendly", "snowglass", "Snowglass", "calm English voice", "Warm vowel tones under auroral flutter", 9.42, 0.08, 0.0, 0.84, 2.0, 460.0, 960.0, 0.005, 0, 12.0, 19.0, 0.0, false, false, false, 1.00, 0.95f, {{{ 6.0, 18.0 }, { 44.0, 58.0 }, { 76.0, 90.0 }}}, 3, 0, 0, 0, 0.5, -0.25, -0.18 },
        { "rival", "buran3", "Buran-3", "mechanical Russian voice", "Buzzing formant edges with harsh combing", 12.16, 0.12, 1.7, 0.66, 2.6, 210.0, 620.0, 0.002, 2, 26.0, 17.0, 0.0, false, false, false, 0.96, 0.90f, {{{ 16.0, 31.0 }, { 60.0, 74.0 }, { 0.0, 0.0 }}}, 2, 0, 0, 0, 0.5, 0.35, 0.22 },
        { "unknown", "little_birch", "Little Birch", "child counting station", "Thin bright chirps with unstable tape warble", 6.84, 0.10, 2.8, 0.51, 1.7, 720.0, 1800.0, 0.014, 3, 41.0, 22.0, 0.0, false, false, false, 1.22, 0.82f, {{{ 24.0, 40.0 }, { 68.0, 84.0 }, { 0.0, 0.0 }}}, 2, 0, 0, 0, 0.5, 0.40, 0.28 },
        { "unknown", "rook", "Rook", "Morse beacon", "Needle-like keyed tones punching through static", 15.07, 0.15, 4.3, 0.43, 3.8, 900.0, 2400.0, 0.0, 4, 55.0, 15.0, 0.0, false, false, true, 1.00, 0.75f, {{{ 12.0, 20.0 }, { 48.0, 56.0 }, { 84.0, 93.0 }}}, 3, 0, 0, 0, 0.5, 0.18, 0.10 },
        { "friendly", "aurora_gate", "Aurora Gate", "slow diplomatic English voice", "Measured syllables floating under long fades", 7.58, 0.09, 5.1, 0.74, 1.6, 390.0, 880.0, 0.004, 6, 20.0, 24.0, 0.0, false, false, false, 0.93, 0.88f, {{{ 8.0, 14.0 }, { 50.0, 66.0 }, { 0.0, 0.0 }}}, 2, 0, 0, 0, 0.5, -0.15, -0.12 },
        { "rival", "volna9", "Volna-9", "urgent Russian whisper", "Compressed consonants with sharp clipped tails", 10.88, 0.11, 3.6, 0.47, 2.9, 260.0, 760.0, 0.001, 5, 34.0, 16.0, 0.0, false, false, false, 1.08, 0.84f, {{{ 30.0, 38.0 }, { 70.0, 79.0 }, { 0.0, 0.0 }}}, 2, 0, 0, 0, 0.5, 0.52, 0.35 },
        { "friendly", "meridian", "Meridian", "steady American male voice", "Dry broadcast diction with little room tone", 13.62, 0.14, 0.9, 0.69, 2.1, 340.0, 920.0, 0.003, 7, 49.0, 18.0, 0.0, false, false, false, 0.98, 0.92f, {{{ 22.0, 28.0 }, { 58.0, 72.0 }, { 0.0, 0.0 }}}, 2, 0, 0, 0, 0.5, -0.12, -0.08 },
        { "friendly", "night_harbor", "Night Harbor", "measured maritime English voice", "Rounded syllables with patient clipped endings", 5.96, 0.07, 2.1, 0.72, 1.9, 310.0, 740.0, 0.004, 8, 10.0, 20.0, 0.0, false, false, false, 0.91, 0.87f, {{{ 4.0, 12.0 }, { 40.0, 54.0 }, { 82.0, 92.0 }}}, 3, 0, 0, 0, 0.5, -0.18, -0.11 },
        { "unknown", "sable_orbit", "Sable Orbit", "bright clipped American voice", "Fast institutional diction with almost no warmth", 8.96, 0.10, 4.8, 0.57, 2.5, 390.0, 1200.0, 0.006, 9, 28.0, 15.0, 0.0, false, false, false, 1.05, 0.86f, {{{ 18.0, 27.0 }, { 62.0, 78.0 }, { 0.0, 0.0 }}}, 2, 0, 0, 0, 0.5, 0.22, 0.18 },
        { "friendly", "cedar_room", "Cedar Room", "slow ceremonial English voice", "Almost liturgical pacing through heavy static", 11.64, 0.06, 5.7, 0.76, 1.5, 280.0, 660.0, 0.002, 10, 14.0, 21.0, 0.0, false, false, false, 0.90, 0.89f, {{{ 14.0, 22.0 }, { 46.0, 63.0 }, { 0.0, 0.0 }}}, 2, 0, 0, 0, 0.5, -0.22, -0.15 },
        { "rival", "scarlet_echo", "Scarlet Echo", "hard-edged Russian command voice", "Sharp transients and tense phrase endings", 14.44, 0.13, 3.0, 0.44, 3.0, 250.0, 700.0, 0.001, 11, 36.0, 17.0, 0.0, false, false, false, 1.02, 0.83f, {{{ 26.0, 35.0 }, { 66.0, 83.0 }, { 0.0, 0.0 }}}, 2, 0, 0, 0, 0.5, 0.58, 0.38 }
    };

    scenarios =
    {
        { "Orbital clutter", "Decide whether northern clutter is a harmless satellite pass or a launch precursor.", "You trusted the combined picture and the network stands down cleanly.", "You triggered the wrong posture and command marks the shift as a dangerous misread.", "You delayed long enough for the track to leave scope unresolved.", 0, 0, -3.0, 0.12 },
        { "Training corridor", "Separate friendly aircraft noise from a possible eastern penetration.", "You kept the response measured while preserving watch readiness.", "The decision conflicted with the air picture and created a costly false scramble.", "The corridor closed before command committed to a response.", 1, 1, 2.5, 0.24 },
        { "Test launch", "Judge whether the fast polar track is a scheduled missile test or a hostile opening move.", "You escalated at the right moment and the bunker earns a commendation.", "Your decision left command on the wrong footing during a launch warning.", "The track decayed before command accepted a clear recommendation.", 2, 2, 6.0, 0.58 },
        { "Ghost cluster", "Work out whether multiple blips are a deceptive cluster or authentic objects.", "You recognized the spoof pattern and kept the network stable.", "You bought the deception and amplified panic across the chain.", "The evidence stayed too fractured to classify before it faded.", 0, 3, -5.0, 0.32 },
        { "West array fault", "Interpret clutter while another radar array reports calibration trouble.", "You leaned into uncertainty without losing the picture.", "You overreacted to bad remote data and the network loses confidence.", "The fault report arrived too late to improve the decision.", 1, 4, 4.0, 0.44 }
    };

    phoneQueue =
    {
        { "norad_relay", "NORAD Relay", "Remote launch watch reports a scheduled test corridor.", "NORAD relay. Western watch confirms a scheduled launch corridor, but telemetry is running four minutes old. Treat fast returns as suspicious, not immediate proof.", 14.0, 10.0, false, false, 0.58 },
        { "weather_desk", "Weather Desk", "Auroral weather may distort both radar and HF reception.", "Weather desk. Auroral absorption is rising over the polar cap. Expect weak echoes, skip zones, and smeared voices on the upper shortwave band.", 32.0, 9.0, false, false, 0.42 },
        { "sector_command", "Sector Command", "Command asks whether the shortwave picture supports escalation.", "Sector command. Give us your read. Rival nets are active and launch rumors are multiplying. If the numbers traffic agrees with the scope, do not sit on it.", 52.0, 11.0, false, false, 0.76 },
        { "listening_post_kilo", "Listening Post Kilo", "A distant post heard a repeat burst that may confirm or contradict your station traffic.", "Listening post Kilo. We copied a repeat burst from the east. It matches some of your traffic, but there was obvious multipath and the final group was buried in noise.", 74.0, 10.0, false, false, 0.63 }
    };

    for (auto& station : stations)
    {
        const auto& intel = intelTemplates[(size_t) station.templateIndex];
        station.intercept.encodedDigits = encodeWithPad (intel.code, dayPad);
        station.intercept.partialDigits = juce::String::repeatedString ("?", station.intercept.encodedDigits.length());
        station.intercept.summary = intel.clearText;
        notebookEntries.push_back ({ station.key, station.name, station.faction, station.baseFrequencyMHz });
    }

    tuningSlider.setRange (3.0, 18.0, 0.01);
    tuningSlider.setValue (tunedFrequency);
    tuningSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    tuningSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 90, 22);
    tuningSlider.addListener (this);
    addAndMakeVisible (tuningSlider);

    gainSlider.setRange (0.0, 1.0, 0.01);
    gainSlider.setValue (receiverGain);
    gainSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    gainSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 90, 22);
    gainSlider.addListener (this);
    addAndMakeVisible (gainSlider);

    for (auto* button : { &holdButton, &cautionButton, &escalateButton, &pinStationButton, &flagStationButton, &answerPhoneButton, &callCommandButton, &callListeningPostButton })
    {
        button->addListener (this);
        addAndMakeVisible (button);
    }

    tuningLabel.setText ("Band Dial // Mc", juce::dontSendNotification);
    gainLabel.setText ("RF Gain", juce::dontSendNotification);
    tuningLabel.setColour (juce::Label::textColourId, phosphor (0.96f));
    gainLabel.setColour (juce::Label::textColourId, phosphor (0.96f));
    addAndMakeVisible (tuningLabel);
    addAndMakeVisible (gainLabel);

    auto styleButton = [] (juce::TextButton& button, juce::Colour colour)
    {
        button.setColour (juce::TextButton::buttonColourId, colour);
        button.setColour (juce::TextButton::buttonOnColourId, colour.brighter (0.15f));
        button.setColour (juce::TextButton::textColourOffId, juce::Colour (0xff1b1546));
        button.setColour (juce::TextButton::textColourOnId, juce::Colour (0xff1b1546));
    };

    styleButton (holdButton, overlayGreen (0.95f));
    styleButton (cautionButton, overlayAmber (0.95f));
    styleButton (escalateButton, bunkerRed (0.95f));
    styleButton (pinStationButton, overlayBlue (0.95f));
    styleButton (flagStationButton, overlayRed (0.95f));
    styleButton (answerPhoneButton, overlayBlue (0.95f));
    styleButton (callCommandButton, overlayAmber (0.95f));
    styleButton (callListeningPostButton, overlayGreen (0.95f));

    tuningSlider.setVisible (false);
    gainSlider.setVisible (false);
    tuningLabel.setVisible (false);
    gainLabel.setVisible (false);

    for (auto* button : { &holdButton, &cautionButton, &escalateButton, &pinStationButton, &flagStationButton,
                          &answerPhoneButton, &callCommandButton, &callListeningPostButton })
        button->setVisible (false);

    addLogLine ("Watch floor active. Polar sector live.");
    addLogLine ("Pad issue " + juce::String (dayIndex) + ": " + groupDigits (dayPad));
    audioFormatManager.registerBasicFormats();
    initialiseInternetRelays();
    loadBundledInternetRelays();
    loadVoiceAssets();
    loadPhoneVoiceAssets();
    beginShiftScenario();
    updateNotebookSummary();
    startInternetRelayThread();

    setOpaque (true);
    setWantsKeyboardFocus (true);
    setSize (1320, 860);
    setAudioChannels (0, 2);
    startTimerHz (30);
}

MainComponent::~MainComponent()
{
    stopInternetRelayThread();
    shutdownAudio();
}

void MainComponent::initialiseInternetRelays()
{
    internetRelays =
    {
        { "scanner", "SF Police Scanner", "SCN-4", RadioBand::shortwave, "dispatch relay", "Pacific coast", "http://ice2.somafm.com/scanner-128-mp3", "https://somafm.com/scanner/", "Public-safety dispatch bleed folded into the HF wash.", 4.18, 0.56, {{{ 8.0, 18.0 }, { 42.0, 58.0 }, { 78.0, 91.0 }}}, 3, 0.82, 0.26f },
        { "missioncontrol", "Mission Control", "MC-12", RadioBand::shortwave, "capsule archive", "Houston relay", "http://ice2.somafm.com/missioncontrol-128-mp3", "https://somafm.com/missioncontrol/", "Historic capsule loops and ambient programme fragments slip through the band.", 12.84, 0.64, {{{ 14.0, 27.0 }, { 54.0, 70.0 }, { 0.0, 0.0 }}}, 2, 0.76, 0.30f },
        { "spacestation", "Space Station Soma", "SS-16", RadioBand::shortwave, "deep-space music", "Orbital feed", "http://ice6.somafm.com/spacestation-128-mp3", "https://somafm.com/spacestation/", "Deep-space programme music surfaces as an off-axis carrier.", 16.12, 0.58, {{{ 6.0, 13.0 }, { 34.0, 49.0 }, { 73.0, 89.0 }}}, 3, 0.71, 0.22f },
        { "groovesalad", "Groove Salad", "KGS-89", RadioBand::fm, "ambient stereo", "Bay relay", "https://ice1.somafm.com/groovesalad-128-mp3", "https://somafm.com/groovesalad/", "Soft ambient programme rides the FM band with broad stereo wash.", 88.7, 0.32, {{{ 0.0, 95.0 }, { 0.0, 0.0 }, { 0.0, 0.0 }}}, 1, 0.91, 0.28f },
        { "groovesalad_campus", "Groove Salad Campus", "KGS-90", RadioBand::fm, "ambient stereo", "Campus translator", "https://ice1.somafm.com/groovesalad-128-mp3", "https://somafm.com/groovesalad/", "A weaker campus relay fills the lower FM shelf with soft stereo haze.", 89.9, 0.28, {{{ 0.0, 95.0 }, { 0.0, 0.0 }, { 0.0, 0.0 }}}, 1, 0.78, 0.22f },
        { "dronezone", "Drone Zone", "DRN-91", RadioBand::fm, "drone music", "Mountain repeater", "https://ice4.somafm.com/dronezone-128-mp3", "https://somafm.com/dronezone/", "Low drifting drones hold a dense wideband carrier.", 90.9, 0.34, {{{ 4.0, 95.0 }, { 0.0, 0.0 }, { 0.0, 0.0 }}}, 1, 0.88, 0.27f },
        { "dronezone_north", "Drone Zone North", "DRN-92", RadioBand::fm, "drone music", "Northern rebroadcast", "https://ice4.somafm.com/dronezone-128-mp3", "https://somafm.com/dronezone/", "A colder rebroadcast hangs nearby with a broader, murkier stereo image.", 92.1, 0.30, {{{ 12.0, 95.0 }, { 0.0, 0.0 }, { 0.0, 0.0 }}}, 1, 0.74, 0.20f },
        { "secretagent", "Secret Agent", "AGT-94", RadioBand::fm, "spy soundtrack", "Night service", "https://ice2.somafm.com/secretagent-128-mp3", "https://somafm.com/secretagent/", "Spy soundtrack fragments punch through with sharp transients.", 94.3, 0.30, {{{ 18.0, 46.0 }, { 66.0, 95.0 }, { 0.0, 0.0 }}}, 2, 0.79, 0.29f },
        { "secretagent_city", "Secret Agent City", "AGT-96", RadioBand::fm, "spy soundtrack", "Urban affiliate", "https://ice2.somafm.com/secretagent-128-mp3", "https://somafm.com/secretagent/", "A city affiliate throws a narrower, punchier movie-score carrier into the middle dial.", 96.1, 0.27, {{{ 22.0, 58.0 }, { 72.0, 95.0 }, { 0.0, 0.0 }}}, 2, 0.76, 0.24f },
        { "beatblender", "Beat Blender", "BBL-99", RadioBand::fm, "club mix", "Metro uplink", "https://ice2.somafm.com/beatblender-128-mp3", "https://somafm.com/beatblender/", "Dense rhythmic programme makes a hot broadcast stripe.", 99.1, 0.33, {{{ 10.0, 34.0 }, { 48.0, 80.0 }, { 0.0, 0.0 }}}, 2, 0.84, 0.31f },
        { "beatblender_downtown", "Beat Blender Downtown", "BBL-100", RadioBand::fm, "club mix", "Downtown fill-in", "https://ice2.somafm.com/beatblender-128-mp3", "https://somafm.com/beatblender/", "A compressed fill-in transmitter makes the centre of the FM band feel busier.", 100.3, 0.29, {{{ 8.0, 86.0 }, { 0.0, 0.0 }, { 0.0, 0.0 }}}, 1, 0.80, 0.22f },
        { "radioparadise", "Radio Paradise", "RP-103", RadioBand::fm, "eclectic stereo", "National syndication", "https://stream.radioparadise.com/mp3-192", "https://radioparadise.com/", "Eclectic full-range music blooms across the upper FM dial.", 103.5, 0.38, {{{ 0.0, 95.0 }, { 0.0, 0.0 }, { 0.0, 0.0 }}}, 1, 0.94, 0.30f },
        { "radioparadise_coast", "Radio Paradise Coast", "RP-105", RadioBand::fm, "eclectic stereo", "Coastal affiliate", "https://stream.radioparadise.com/mp3-192", "https://radioparadise.com/", "A polished affiliate occupies the upper dial with a broad clean stereo shelf.", 105.1, 0.34, {{{ 0.0, 95.0 }, { 0.0, 0.0 }, { 0.0, 0.0 }}}, 1, 0.89, 0.24f },
        { "spacestation_fm", "Space Station FM", "SS-107", RadioBand::fm, "space music", "Late-night college", "http://ice6.somafm.com/spacestation-128-mp3", "https://somafm.com/spacestation/", "Late-night space music rounds out the high end of the FM dial.", 107.3, 0.31, {{{ 28.0, 95.0 }, { 0.0, 0.0 }, { 0.0, 0.0 }}}, 1, 0.71, 0.20f },
        { "scanner_am", "SF Scanner Relay", "AM-680", RadioBand::am, "speech relay", "West coast skip", "http://ice2.somafm.com/scanner-128-mp3", "https://somafm.com/scanner/", "Narrow speech-heavy relay sitting low in the medium-wave band.", 680.0, 46.0, {{{ 12.0, 32.0 }, { 61.0, 90.0 }, { 0.0, 0.0 }}}, 2, 0.67, 0.28f },
        { "scanner_am_night", "Scanner Night Relay", "AM-740", RadioBand::am, "speech relay", "Prairie skip", "http://ice2.somafm.com/scanner-128-mp3", "https://somafm.com/scanner/", "A night-skip police relay drifts in with stronger fading and splatter.", 740.0, 42.0, {{{ 18.0, 95.0 }, { 0.0, 0.0 }, { 0.0, 0.0 }}}, 1, 0.61, 0.20f },
        { "secretagent_am", "Secret Agent Relay", "AM-820", RadioBand::am, "drama/music relay", "Border blaster", "https://ice2.somafm.com/secretagent-128-mp3", "https://somafm.com/secretagent/", "Movie-score drama leaks through a hot border-station style signal.", 820.0, 48.0, {{{ 24.0, 70.0 }, { 84.0, 95.0 }, { 0.0, 0.0 }}}, 2, 0.59, 0.18f },
        { "missioncontrol_am", "Mission Control Relay", "AM-1010", RadioBand::am, "archival talk", "Central states", "http://ice2.somafm.com/missioncontrol-128-mp3", "https://somafm.com/missioncontrol/", "Capsule chatter and ambient beds seep through a talk-radio channel.", 1010.0, 52.0, {{{ 8.0, 24.0 }, { 40.0, 62.0 }, { 76.0, 95.0 }}}, 3, 0.72, 0.30f },
        { "missioncontrol_am_day", "Mission Control Daybook", "AM-1130", RadioBand::am, "talk relay", "Industrial belt", "http://ice2.somafm.com/missioncontrol-128-mp3", "https://somafm.com/missioncontrol/", "Another talk-heavy carrier adds mid-band density during the middle watch.", 1130.0, 46.0, {{{ 6.0, 40.0 }, { 56.0, 95.0 }, { 0.0, 0.0 }}}, 2, 0.66, 0.22f },
        { "beatblender_am", "Beat Blender Carrier", "AM-1280", RadioBand::am, "music relay", "Warehouse district", "https://ice2.somafm.com/beatblender-128-mp3", "https://somafm.com/beatblender/", "Compressed rhythm and splatter make this AM music carrier feel dirty and loud.", 1280.0, 54.0, {{{ 30.0, 95.0 }, { 0.0, 0.0 }, { 0.0, 0.0 }}}, 1, 0.55, 0.18f },
        { "radioparadise_am", "Radio Paradise Relay", "AM-1520", RadioBand::am, "music relay", "Eastern clear-channel", "https://stream.radioparadise.com/mp3-192", "https://radioparadise.com/", "Music on a wide old transmitter with obvious top-end loss.", 1520.0, 58.0, {{{ 0.0, 16.0 }, { 44.0, 70.0 }, { 82.0, 95.0 }}}, 3, 0.64, 0.24f },
        { "radioparadise_am_clear", "Radio Paradise Clear", "AM-1610", RadioBand::am, "music relay", "Clear-channel fringe", "https://stream.radioparadise.com/mp3-192", "https://radioparadise.com/", "A brighter clear-channel affiliate broadens the upper AM band late in the shift.", 1610.0, 50.0, {{{ 0.0, 26.0 }, { 52.0, 95.0 }, { 0.0, 0.0 }}}, 2, 0.57, 0.20f },
        { "spacestation_am", "Space Station Relay", "AM-1690", RadioBand::am, "space music", "Fringe experimental", "http://ice6.somafm.com/spacestation-128-mp3", "https://somafm.com/spacestation/", "An odd fringe AM carrier fills the top of the band with distant celestial music.", 1690.0, 44.0, {{{ 20.0, 95.0 }, { 0.0, 0.0 }, { 0.0, 0.0 }}}, 1, 0.49, 0.17f }
    };
}

void MainComponent::loadBundledInternetRelays()
{
    const auto relayDir = juce::File::getSpecialLocation (juce::File::currentExecutableFile)
                              .getParentDirectory()
                              .getSiblingFile ("Resources")
                              .getChildFile ("Assets")
                              .getChildFile ("relays");

    for (auto& relay : internetRelays)
    {
        auto assetKey = relay.key;

        if (assetKey.endsWith ("_am"))
            assetKey = assetKey.upToLastOccurrenceOf ("_am", false, false);

        if (! relayDir.getChildFile (assetKey + ".mp3").existsAsFile()
            && assetKey.containsChar ('_'))
            assetKey = assetKey.upToFirstOccurrenceOf ("_", false, false);

        const auto mp3 = relayDir.getChildFile (assetKey + ".mp3");

        if (! mp3.existsAsFile())
            continue;

        std::unique_ptr<juce::AudioFormatReader> reader (audioFormatManager.createReaderFor (mp3));

        if (reader == nullptr || reader->sampleRate <= 0.0 || reader->lengthInSamples <= 0)
            continue;

        const auto targetSamples = (int) juce::jmin<juce::int64> ((juce::int64) std::round (reader->sampleRate * 12.0),
                                                                  reader->lengthInSamples);

        relay.buffer.setSize (1, targetSamples);
        reader->read (&relay.buffer, 0, targetSamples, 0, true, false);
        relay.sampleRate = (int) std::round (reader->sampleRate);
        relay.playbackPosition = 0.0;
        relay.loaded = true;
        relay.status = "Bundled relay hot";
    }
}

void MainComponent::startInternetRelayThread()
{
    stopInternetRelayThread();
    internetRelayThreadShouldExit = false;
    internetRelayThread = std::make_unique<std::thread> ([this] { runInternetRelayLoop(); });
}

void MainComponent::stopInternetRelayThread()
{
    internetRelayThreadShouldExit = true;

    if (internetRelayThread != nullptr)
    {
        if (internetRelayThread->joinable())
            internetRelayThread->join();

        internetRelayThread.reset();
    }
}

double MainComponent::getBandMinFrequency() const
{
    switch (currentRadioBand)
    {
        case RadioBand::am: return 530.0;
        case RadioBand::fm: return 88.0;
        case RadioBand::shortwave:
        default: return 3.0;
    }
}

double MainComponent::getBandMaxFrequency() const
{
    switch (currentRadioBand)
    {
        case RadioBand::am: return 1710.0;
        case RadioBand::fm: return 108.0;
        case RadioBand::shortwave:
        default: return 18.0;
    }
}

juce::String MainComponent::getBandLabel() const
{
    switch (currentRadioBand)
    {
        case RadioBand::am: return "AM";
        case RadioBand::fm: return "FM";
        case RadioBand::shortwave:
        default: return "SW";
    }
}

void MainComponent::setRadioBand (int newBandIndex)
{
    const auto newBand = static_cast<RadioBand> (juce::jlimit (0, 2, newBandIndex));

    if (newBand == currentRadioBand)
        return;

    currentRadioBand = newBand;

    switch (currentRadioBand)
    {
        case RadioBand::shortwave: tunedFrequency = 9.40; break;
        case RadioBand::am: tunedFrequency = 1010.0; break;
        case RadioBand::fm: tunedFrequency = 96.5; break;
    }

    tuningSlider.setValue (tunedFrequency, juce::dontSendNotification);
    addLogLine ("Receiver band set to " + getBandLabel() + ".");
    repaint();
}

void MainComponent::runInternetRelayLoop()
{
    while (! internetRelayThreadShouldExit)
    {
        const auto now = juce::Time::getMillisecondCounter();

        for (int i = 0; i < (int) internetRelays.size() && ! internetRelayThreadShouldExit; ++i)
        {
            bool needsRefresh = false;

            {
                const juce::SpinLock::ScopedLockType lock (internetRelayLock);
                const auto& relay = internetRelays[(size_t) i];
                needsRefresh = ! relay.loaded || now - relay.lastFetchTickMs > 90000u;
            }

            if (needsRefresh)
                refreshInternetRelay (i);
        }

        for (int i = 0; i < 20 && ! internetRelayThreadShouldExit; ++i)
            juce::Thread::sleep (250);
    }
}

bool MainComponent::refreshInternetRelay (int relayIndex)
{
    if (! juce::isPositiveAndBelow (relayIndex, (int) internetRelays.size()))
        return false;

    InternetRelay relayCopy;

    {
        const juce::SpinLock::ScopedLockType lock (internetRelayLock);
        relayCopy = internetRelays[(size_t) relayIndex];
        internetRelays[(size_t) relayIndex].status = "Refreshing live cache";
    }

    int statusCode = 0;
    const auto options = juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress)
                             .withConnectionTimeoutMs (5000)
                             .withNumRedirectsToFollow (4)
                             .withStatusCode (&statusCode)
                             .withExtraHeaders ("Icy-MetaData: 0\r\nUser-Agent: PolarSignal/1.0\r\n");

    std::unique_ptr<juce::InputStream> input (juce::URL (relayCopy.streamUrl).createInputStream (options));

    if (input == nullptr || (statusCode >= 400 && statusCode < 600))
    {
        const juce::SpinLock::ScopedLockType lock (internetRelayLock);
        internetRelays[(size_t) relayIndex].status = "Relay fetch failed";
        return false;
    }

    juce::MemoryBlock encodedData;
    juce::MemoryOutputStream encodedStream (encodedData, false);
    std::array<char, 8192> chunk {};
    const auto startTick = juce::Time::getMillisecondCounter();

    while (! internetRelayThreadShouldExit)
    {
        const auto bytesRead = input->read (chunk.data(), (int) chunk.size());

        if (bytesRead <= 0)
            break;

        encodedStream.write (chunk.data(), (size_t) bytesRead);

        const auto elapsedMs = juce::Time::getMillisecondCounter() - startTick;

        if (encodedData.getSize() >= 384 * 1024
            || (encodedData.getSize() >= 96 * 1024 && elapsedMs > 1500u)
            || elapsedMs > 4500u)
            break;
    }

    if (encodedData.getSize() < 32 * 1024)
    {
        const juce::SpinLock::ScopedLockType lock (internetRelayLock);
        internetRelays[(size_t) relayIndex].status = "Relay cache too thin";
        return false;
    }

    juce::AudioFormatManager relayFormatManager;
    relayFormatManager.registerBasicFormats();
    auto memoryStream = std::make_unique<juce::MemoryInputStream> (encodedData.getData(), encodedData.getSize(), false);
    std::unique_ptr<juce::AudioFormatReader> reader (relayFormatManager.createReaderFor (std::move (memoryStream)));

    if (reader == nullptr || reader->sampleRate <= 0.0 || reader->lengthInSamples <= 0)
    {
        const juce::SpinLock::ScopedLockType lock (internetRelayLock);
        internetRelays[(size_t) relayIndex].status = "Relay decode failed";
        return false;
    }

    const auto targetSamples = (int) juce::jmin<juce::int64> ((juce::int64) std::round (reader->sampleRate * 8.0),
                                                              reader->lengthInSamples);

    if (targetSamples < 2048)
    {
        const juce::SpinLock::ScopedLockType lock (internetRelayLock);
        internetRelays[(size_t) relayIndex].status = "Relay slice too short";
        return false;
    }

    juce::AudioBuffer<float> decoded;
    decoded.setSize (1, targetSamples);
    reader->read (&decoded, 0, targetSamples, 0, true, false);

    const juce::SpinLock::ScopedLockType lock (internetRelayLock);
    auto& relay = internetRelays[(size_t) relayIndex];
    relay.buffer = decoded;
    relay.sampleRate = (int) std::round (reader->sampleRate);
    relay.playbackPosition = 0.0;
    relay.lastFetchTickMs = juce::Time::getMillisecondCounter();
    relay.loaded = true;
    relay.status = "Live cache hot";
    return true;
}

void MainComponent::prepareToPlay (int, double sampleRate)
{
    currentSampleRate = sampleRate;
    noiseState = 0.0;
    staticBedState = 0.0;
    crackleState = 0.0;
    heterodynePhaseA = 0.0;
    heterodynePhaseB = 0.0;
    heterodynePhaseC = 0.0;
    staticFlutterPhase = 0.0;
    lineHumPhase = 0.0;
    pinkNoiseA = 0.0;
    pinkNoiseB = 0.0;
    pinkNoiseC = 0.0;
    lowRumbleState = 0.0;
    sputterEnvelope = 0.0;
    burstEnvelope = 0.0;
    wowPhase = 0.0;
    crtPhase = 0.0;
    radarTrackingPhase = 0.0;
    radarHeightPhase = 0.0;
    radarMotorPhase = 0.0;
    radarAlarmPhase = 0.0;
    radarFanState = 0.0;
    radarSnowState = 0.0;
    phoneBellPhaseA = 0.0;
    phoneBellPhaseB = 0.0;
    phoneClapperPhase = 0.0;
    phoneRingEnvelope = 0.0;
    lastRadarSweepTickTime = -1000.0;
    lastRadarDetectionTime = -1000.0;
    lastRadarIffTime = -1000.0;
}

void MainComponent::getNextAudioBlock (const juce::AudioSourceChannelInfo& bufferToFill)
{
    bufferToFill.clearActiveBufferRegion();

    auto* left = bufferToFill.buffer->getWritePointer (0, bufferToFill.startSample);
    auto* right = bufferToFill.buffer->getNumChannels() > 1
                    ? bufferToFill.buffer->getWritePointer (1, bufferToFill.startSample)
                    : nullptr;

    NumbersStation* leadStation = nullptr;
    int leadDigit = -1;
    double nearestCarrierError = 99.0;
    double nearestRelayError = 99.0;

    for (auto& station : stations)
    {
        if (currentRadioBand != RadioBand::shortwave)
            continue;

        const auto liveFrequency = station.baseFrequencyMHz
                                 + std::sin (simulationTimeSeconds * 0.05 + station.driftPhase) * station.driftMHz;
        const auto tuningError = std::abs (tunedFrequency - liveFrequency);
        nearestCarrierError = std::min (nearestCarrierError, tuningError);
        const auto lock = juce::jlimit (0.0, 1.0, 1.0 - tuningError / 0.28);
        const auto propagation = 0.45 + 0.55 * (0.5 + 0.5 * std::sin (simulationTimeSeconds * 0.22 + station.driftPhase));
        const auto signal = station.active ? propagation * lock * receiverGain * (1.0 - jammerStrength * 0.45) : 0.0;

        if (signal > 0.16)
        {
            if (leadStation == nullptr || signal > currentSignalStrength * 0.95)
                leadStation = &station;
        }
    }

    double carrierPhase = 0.0;
    double formantPhase = 0.0;
    double keyedPhase = 0.0;
    InternetRelay* leadRelay = nullptr;
    double relaySignalStrength = 0.0;

    if (leadStation != nullptr)
    {
        carrierPhase = std::fmod (simulationTimeSeconds * leadStation->basePitchHz, 1.0);
        formantPhase = std::fmod (simulationTimeSeconds * leadStation->formantHz, 1.0);
        keyedPhase = std::fmod (simulationTimeSeconds * (leadStation->basePitchHz * 0.5), 1.0);
        leadDigit = juce::jlimit (0,
                                  leadStation->intercept.encodedDigits.length() - 1,
                                  (int) std::floor (leadStation->broadcastClock * leadStation->cadenceDigitsPerSecond));
    }

    juce::SpinLock::ScopedTryLockType relayLock (internetRelayLock);

    if (relayLock.isLocked())
    {
        const auto scenarioElapsed = std::fmod (simulationTimeSeconds, 95.0);

        for (auto& relay : internetRelays)
        {
            relay.active = isWithinWindows (scenarioElapsed, relay.scheduleWindows, relay.scheduleWindowCount);

            if (relay.band != currentRadioBand || ! relay.loaded || relay.buffer.getNumSamples() <= 0 || ! relay.active)
                continue;

            const auto tuningError = std::abs (tunedFrequency - relay.spectralFrequencyMHz);
            nearestCarrierError = std::min (nearestCarrierError, tuningError);
            nearestRelayError = std::min (nearestRelayError, tuningError);
            const auto proximity = juce::jlimit (0.0, 1.0, 1.0 - tuningError / relay.spectralWidthMHz);
            const auto relayStrength = proximity * receiverGain * (0.22 + currentStaticLevel * 0.34)
                                     * (1.0 - currentSignalStrength * 0.45)
                                     * (0.82 + 0.18 * relay.reliability);

            if (relayStrength > relaySignalStrength)
            {
                relaySignalStrength = relayStrength;
                leadRelay = &relay;
            }
        }
    }

    if (leadStation != nullptr && currentSignalStrength > 0.16 && leadDigit != currentSpokenDigit)
    {
        currentSpokenDigit = leadDigit;
        const auto digit = leadStation->intercept.encodedDigits[leadDigit] - '0';
        triggerStationDigit (leadStation->key, digit, leadStation->samplePlaybackRate, leadStation->sampleGain);
    }
    else if (leadStation == nullptr || currentSignalStrength <= 0.16)
    {
        currentSpokenDigit = -1;
    }

    const auto offTuneCarrier = juce::jlimit (0.0, 1.0, 1.0 - nearestCarrierError / 0.85);
    const auto atmosphericFade = 0.35 + 0.65 * (0.5 + 0.5 * std::sin (simulationTimeSeconds * 0.19 + std::sin (simulationTimeSeconds * 0.047) * 1.7));
    const auto nearRelayLock = juce::jlimit (0.0, 1.0, 1.0 - nearestRelayError / 0.70);
    const auto isAM = currentRadioBand == RadioBand::am;
    const auto isFM = currentRadioBand == RadioBand::fm;
    const auto receiverMonitorGain = (float) juce::jlimit (0.0, 1.0, receiverGain);
    constexpr float selectedViewGain = 1.9952623f; // +6 dB
    constexpr float backgroundViewGain = 0.42f;
    const auto forwardFocused = facingDirection == FacingDirection::forward;
    const auto rightFocused = facingDirection == FacingDirection::right;
    const auto backFocused = facingDirection == FacingDirection::back;
    const auto leftFocused = facingDirection == FacingDirection::left;
    double recentTargetCount = 0.0;
    double recentHostileWeight = 0.0;
    double trackingStrength = 0.0;

    for (const auto& contact : contacts)
    {
        const auto age = simulationTimeSeconds - contact.lastSeen;

        if (age > 10.0)
            continue;

        const auto freshness = juce::jlimit (0.0, 1.0, 1.0 - age / 10.0);
        recentTargetCount += freshness;

        if (contact.hostile)
            recentHostileWeight += freshness * contact.signature;

        trackingStrength = juce::jmax (trackingStrength, freshness * contact.signature);
    }

    for (int i = 0; i < bufferToFill.numSamples; ++i)
    {
        float sample = 0.0f;
        auto mixViewLayer = [&sample] (float layer, bool focused, float& lowpassState)
        {
            if (focused)
            {
                sample += layer * selectedViewGain;
                return;
            }

            lowpassState += 0.075f * (layer - lowpassState);
            sample += lowpassState * backgroundViewGain;
        };

        const auto whiteRadar = noiseSample();
        const auto whiteRadar2 = noiseSample();

        radarFanState = 0.997 * radarFanState + whiteRadar * 0.06;
        radarSnowState = 0.985 * radarSnowState + whiteRadar2 * 0.25;
        radarTrackingPhase += (260.0 + trackingStrength * 180.0) / currentSampleRate;
        radarHeightPhase += 1.25 / currentSampleRate;
        radarMotorPhase += 9.0 / currentSampleRate;
        radarAlarmPhase += (alertLevel >= 2 ? 4.0 : alertLevel >= 1 ? 2.2 : 0.0) / currentSampleRate;

        if (radarTrackingPhase >= 1.0) radarTrackingPhase -= 1.0;
        if (radarHeightPhase >= 1.0) radarHeightPhase -= 1.0;
        if (radarMotorPhase >= 1.0) radarMotorPhase -= 1.0;
        if (radarAlarmPhase >= 1.0) radarAlarmPhase -= 1.0;

        const auto sweepAge = simulationTimeSeconds + (double) i / currentSampleRate - lastRadarSweepTickTime;
        const auto detectAge = simulationTimeSeconds + (double) i / currentSampleRate - lastRadarDetectionTime;
        const auto iffAge = simulationTimeSeconds + (double) i / currentSampleRate - lastRadarIffTime;
        const auto sweepEnv = (float) juce::jlimit (0.0, 1.0, 1.0 - sweepAge / 0.085);
        const auto detectEnv = (float) juce::jlimit (0.0, 1.0, 1.0 - detectAge / 0.065);
        const auto iffEnv = (float) juce::jlimit (0.0, 1.0, 1.0 - iffAge / 0.11);
        const auto fan = (float) radarFanState * 0.032f;
        const auto motor = (float) (std::sin (2.0 * pi * radarMotorPhase) * 0.018
                                  + std::sin (2.0 * pi * radarMotorPhase * 2.0) * 0.008);
        const auto rawSnow = (float) radarSnowState * (0.018f + (float) recentTargetCount * 0.006f);
        const auto returnBurst = std::tanh ((float) radarSnowState * (1.2f + (float) recentTargetCount * 0.3f)) * 0.035f * (0.2f + detectEnv);
        const auto sweepTick = std::sin ((float) (2.0 * pi * 1180.0 * (simulationTimeSeconds + (double) i / currentSampleRate))) * sweepEnv * 0.11f;
        const auto sweepThump = std::sin ((float) (2.0 * pi * 120.0 * (simulationTimeSeconds + (double) i / currentSampleRate))) * sweepEnv * 0.035f;
        const auto targetPip = std::sin ((float) (2.0 * pi * 1620.0 * (simulationTimeSeconds + (double) i / currentSampleRate))) * detectEnv * 0.085f;
        const auto iffA = std::sin ((float) (2.0 * pi * 1380.0 * (simulationTimeSeconds + (double) i / currentSampleRate))) * iffEnv * 0.035f;
        const auto iffB = std::sin ((float) (2.0 * pi * 1760.0 * (simulationTimeSeconds + (double) i / currentSampleRate))) * juce::jlimit (0.0f, 1.0f, iffEnv - 0.28f) * 0.028f;
        const auto trackingTone = std::sin ((float) (2.0 * pi * radarTrackingPhase)) * (float) juce::jlimit (0.0, 1.0, trackingStrength * 0.055);
        const auto heightBuzz = std::sin ((float) (2.0 * pi * (110.0 * radarHeightPhase + std::sin (2.0 * pi * radarHeightPhase) * 0.12))) * 0.018f;
        const auto relayClicks = ((int) std::floor ((simulationTimeSeconds + i / currentSampleRate) * 2.0) % 7 == 0 ? 0.012f : 0.0f);
        auto alarm = 0.0f;

        if (recentHostileWeight > 0.95 || alertLevel >= 2)
        {
            const auto cadence = std::sin (2.0 * pi * radarAlarmPhase) > 0.0 ? 1.0f : 0.0f;
            alarm = std::sin ((float) (2.0 * pi * 880.0 * (simulationTimeSeconds + (double) i / currentSampleRate))) * cadence * 0.06f;
        }

        const auto blastDoorMotion = std::abs (blastDoorTargetAmount - blastDoorOpenAmount);
        blastDoorGrindPhaseA += (36.0 + blastDoorOpenAmount * 8.0) / currentSampleRate;
        blastDoorGrindPhaseB += (92.0 + blastDoorOpenAmount * 20.0) / currentSampleRate;
        fridgeHumPhase += 62.0 / currentSampleRate;
        fridgeLightPhase += (120.0 + fridgeOpenAmount * 40.0) / currentSampleRate;
        fridgeLightFlutterPhase += (2.6 + fridgeOpenAmount * 5.2) / currentSampleRate;

        if (blastDoorGrindPhaseA >= 1.0) blastDoorGrindPhaseA -= 1.0;
        if (blastDoorGrindPhaseB >= 1.0) blastDoorGrindPhaseB -= 1.0;
        if (fridgeHumPhase >= 1.0) fridgeHumPhase -= 1.0;
        if (fridgeLightPhase >= 1.0) fridgeLightPhase -= 1.0;
        if (fridgeLightFlutterPhase >= 1.0) fridgeLightFlutterPhase -= 1.0;

        auto blastDoorGrind = 0.0f;

        if (blastDoorMotion > 0.002)
        {
            blastDoorRattleState = 0.94 * blastDoorRattleState + noiseSample() * 0.08;
            const auto gear = std::sin ((float) (2.0 * pi * blastDoorGrindPhaseA)) * 0.10f;
            const auto motorWhine = std::sin ((float) (2.0 * pi * blastDoorGrindPhaseB)) * 0.05f;
            const auto scrape = std::tanh ((float) blastDoorRattleState * 2.8f) * 0.09f;
            blastDoorGrind = (gear + motorWhine + scrape) * 1.6f;
        }
        else
        {
            blastDoorRattleState *= 0.95;
        }

        fridgeRattleState = 0.992 * fridgeRattleState + noiseSample() * (0.02 + fridgeOpenAmount * 0.04);
        const auto fridgeHum = (std::sin ((float) (2.0 * pi * fridgeHumPhase))
                              + 0.38f * std::sin ((float) (2.0 * pi * fridgeHumPhase * 2.0)))
                             * (0.010f + (float) fridgeOpenAmount * 0.016f);
        const auto fridgeFlutter = 0.55f + 0.45f * std::sin ((float) (2.0 * pi * fridgeLightFlutterPhase));
        const auto fridgeLampBuzz = std::sin ((float) (2.0 * pi * fridgeLightPhase))
                                  * (0.0015f + (float) fridgeOpenAmount * 0.010f)
                                  * (0.35f + 0.65f * fridgeFlutter);
        const auto fridgeLampFlicker = std::tanh ((float) fridgeRattleState * 3.0f)
                                     * (0.0008f + (float) fridgeOpenAmount * 0.008f)
                                     * (0.25f + 0.75f * std::abs (std::sin ((float) (2.0 * pi * fridgeLightFlutterPhase * 1.7))));
        const auto fridgeTone = fridgeHum + fridgeLampBuzz + fridgeLampFlicker;
        toiletFlushPhase += (320.0 + toiletFlushEnvelope * 180.0) / currentSampleRate;
        if (toiletFlushPhase >= 1.0) toiletFlushPhase -= 1.0;
        toiletFlushEnvelope *= 0.9965;
        const auto toiletFlushNoise = noiseSample() * (float) toiletFlushEnvelope * 0.20f;
        const auto toiletFlushGurgle = std::sin ((float) (2.0 * pi * toiletFlushPhase))
                                     * (0.05f + 0.04f * (float) toiletFlushEnvelope);
        const auto toiletFlushTone = (toiletFlushNoise + toiletFlushGurgle) * (float) juce::jlimit (0.0, 1.0, toiletFlushEnvelope * 1.2);
        const auto outdoorBird = std::sin ((float) (2.0 * pi * (0.9 * (simulationTimeSeconds + (double) i / currentSampleRate)))) > 0.92f
                                   ? std::sin ((float) (2.0 * pi * 1680.0 * (simulationTimeSeconds + (double) i / currentSampleRate))) * 0.018f
                                   : 0.0f;
        const auto outdoorWind = noiseSample() * (0.006f + (float) blastDoorOpenAmount * 0.010f);
        const auto outdoorAmbience = (outdoorWind + outdoorBird) * (float) blastDoorOpenAmount;
        const auto boomTrigger = std::sin ((float) (2.0 * pi * (0.043 * (simulationTimeSeconds + (double) i / currentSampleRate)))) > 0.996f ? 1.0f : 0.0f;
        const auto shellTrigger = std::sin ((float) (2.0 * pi * (0.16 * (simulationTimeSeconds + (double) i / currentSampleRate) + 0.21))) > 0.992f ? 1.0f : 0.0f;
        const auto distantBoom = std::sin ((float) (2.0 * pi * 48.0 * (simulationTimeSeconds + (double) i / currentSampleRate)))
                               * (0.020f + 0.020f * boomTrigger)
                               + noiseSample() * (0.010f + 0.016f * boomTrigger);
        const auto shellCrack = std::sin ((float) (2.0 * pi * 1360.0 * (simulationTimeSeconds + (double) i / currentSampleRate)))
                              * (0.0f + 0.020f * shellTrigger);
        const auto shellTail = std::sin ((float) (2.0 * pi * 220.0 * (simulationTimeSeconds + (double) i / currentSampleRate)))
                             * (0.010f + 0.012f * shellTrigger)
                             + noiseSample() * (0.004f + 0.008f * shellTrigger);
        const auto rearWarTone = distantBoom + shellCrack + shellTail;
        const auto consoleRoomTone = fan + motor + rawSnow + returnBurst + sweepTick + sweepThump + targetPip + iffA + iffB + trackingTone + heightBuzz + relayClicks + alarm;

        if (! debugInternetRelaySolo)
        {
            mixViewLayer (consoleRoomTone, forwardFocused, forwardBackgroundLowpassState);
            mixViewLayer (blastDoorGrind + outdoorAmbience, rightFocused, rightBackgroundLowpassState);
            mixViewLayer (rearWarTone, backFocused, backBackgroundLowpassState);
            mixViewLayer (fridgeTone + toiletFlushTone, leftFocused, leftBackgroundLowpassState);
        }

        if (! radioPoweredOn)
        {
            if (! debugInternetRelaySolo && activePhoneBuffer != nullptr)
            {
                const auto sampleIndex = (int) activePhonePosition;

                if (juce::isPositiveAndBelow (sampleIndex, activePhoneBuffer->getNumSamples()))
                {
                    const auto frac = (float) (activePhonePosition - sampleIndex);
                    const auto nextIndex = std::min (sampleIndex + 1, activePhoneBuffer->getNumSamples() - 1);
                    const auto a = activePhoneBuffer->getSample (0, sampleIndex);
                    const auto b = activePhoneBuffer->getSample (0, nextIndex);
                    auto phoneSample = juce::jmap (frac, a, b);
                    phoneLowpassState += 0.18f * (phoneSample - phoneLowpassState);
                    const auto hpInput = phoneLowpassState;
                    phoneHighpassState = 0.94f * (phoneHighpassState + hpInput - phoneHighpassInputState);
                    phoneHighpassInputState = hpInput;
                    mixViewLayer (juce::jlimit (-0.8f, 0.8f, phoneHighpassState * 2.4f) * activePhoneGain,
                                  forwardFocused, forwardBackgroundLowpassState);
                    activePhonePosition += (double) activePhoneSampleRate / currentSampleRate;
                }
                else
                {
                    activePhoneBuffer = nullptr;
                    activePhonePosition = 0.0;
                }
            }

            left[i] = sample;

            if (right != nullptr)
                right[i] = sample;

            continue;
        }

        const auto white = noiseSample();
        const auto white2 = noiseSample();
        const auto white3 = noiseSample();
        const auto white4 = noiseSample();

        noiseState = 0.986 * noiseState + white * 0.8;
        staticBedState = 0.9975 * staticBedState + white2 * 0.22;
        crackleState = 0.82 * crackleState + white3 * 0.65;
        pinkNoiseA = 0.989 * pinkNoiseA + white * 0.17;
        pinkNoiseB = 0.964 * pinkNoiseB + white2 * 0.09;
        pinkNoiseC = 0.867 * pinkNoiseC + white3 * 0.05;
        lowRumbleState = 0.9992 * lowRumbleState + white4 * 0.018;
        wowPhase += 0.17 / currentSampleRate;
        crtPhase += 42.0 / currentSampleRate;
        staticFlutterPhase += (0.35 + jammerStrength * 0.9) / currentSampleRate;
        lineHumPhase += 50.0 / currentSampleRate;

        if (heterodynePhaseA >= 1.0) heterodynePhaseA -= 1.0;
        if (heterodynePhaseB >= 1.0) heterodynePhaseB -= 1.0;
        if (heterodynePhaseC >= 1.0) heterodynePhaseC -= 1.0;
        if (staticFlutterPhase >= 1.0) staticFlutterPhase -= 1.0;
        if (lineHumPhase >= 1.0) lineHumPhase -= 1.0;

        const auto flutter = 0.55 + 0.45 * std::sin (2.0 * pi * staticFlutterPhase);
        const auto selectiveFade = atmosphericFade * (0.72 + 0.28 * std::sin (2.0 * pi * (staticFlutterPhase * 0.31 + wowPhase * 0.12)));
        const auto relayNoiseDuck = isFM ? (1.0 - nearRelayLock * 0.68)
                                         : isAM ? (1.0 - nearRelayLock * 0.30)
                                                : (1.0 - nearRelayLock * 0.42);
        const auto hiss = noiseState * ((isFM ? 0.025 : isAM ? 0.060 : 0.05)
                                      + currentStaticLevel * (isFM ? 0.030 : isAM ? 0.090 : 0.07)
                                      + offTuneCarrier * (isFM ? 0.010 : 0.025)) * relayNoiseDuck;
        const auto pinkBed = (pinkNoiseA * 0.55 + pinkNoiseB * 0.30 + pinkNoiseC * 0.15)
                           * ((isFM ? 0.040 : isAM ? 0.12 : 0.09) + currentStaticLevel * (isFM ? 0.05 : isAM ? 0.16 : 0.13))
                           * selectiveFade * relayNoiseDuck;
        const auto bed = staticBedState * ((isFM ? 0.015 : isAM ? 0.055 : 0.03) + currentStaticLevel * (isFM ? 0.03 : isAM ? 0.11 : 0.08))
                       * flutter * relayNoiseDuck;
        const auto roar = lowRumbleState * ((isAM ? 0.065 : 0.04) + jammerStrength * 0.05 + currentStaticLevel * (isAM ? 0.05 : 0.03));
        const auto impulseChance = 0.0009 + jammerStrength * 0.0025 + currentStaticLevel * 0.002 + offTuneCarrier * 0.0014;
        const auto impulse = juce::Random::getSystemRandom().nextDouble() < impulseChance
                               ? (noiseSample() * 0.28f)
                               : 0.0f;
        sputterEnvelope *= 0.992;
        burstEnvelope *= 0.975;

        if (juce::Random::getSystemRandom().nextDouble() < 0.0005 + jammerStrength * 0.001 + offTuneCarrier * 0.0008)
            sputterEnvelope = 0.5 + juce::Random::getSystemRandom().nextDouble() * 0.9;

        if (juce::Random::getSystemRandom().nextDouble() < 0.00012 + currentStaticLevel * 0.0008)
            burstEnvelope = 0.7 + juce::Random::getSystemRandom().nextDouble() * 0.9;

        const auto frying = std::tanh ((float) crackleState * (1.7f + (float) sputterEnvelope * (isFM ? 0.9f : 1.8f)))
                          * ((isFM ? 0.004f : isAM ? 0.016f : 0.010f)
                          + (float) currentStaticLevel * (isFM ? 0.010f : isAM ? 0.040f : 0.030f)
                          + (float) offTuneCarrier * (isFM ? 0.010f : 0.022f));
        const auto crackle = frying + (float) burstEnvelope * noiseSample() * (isFM ? 0.018f : isAM ? 0.095f : 0.07f) + impulse;

        const auto heterodyneFreqA = 620.0 + 900.0 * jammerStrength + 220.0 * std::sin (2.0 * pi * wowPhase * 0.7);
        const auto heterodyneFreqB = 1180.0 + 1400.0 * currentStaticLevel + 180.0 * std::sin (2.0 * pi * staticFlutterPhase);
        const auto heterodyneFreqC = 180.0 + offTuneCarrier * 2100.0 + 90.0 * std::sin (2.0 * pi * (wowPhase * 1.9 + staticFlutterPhase * 0.4));
        heterodynePhaseA += heterodyneFreqA / currentSampleRate;
        heterodynePhaseB += heterodyneFreqB / currentSampleRate;
        heterodynePhaseC += heterodyneFreqC / currentSampleRate;
        const auto heterodyne = (std::sin (2.0 * pi * heterodynePhaseA) * 0.5
                               + std::sin (2.0 * pi * heterodynePhaseB) * 0.5)
                              * ((isFM ? 0.0015 : isAM ? 0.010 : 0.006) + jammerStrength * 0.05 + currentStaticLevel * (isFM ? 0.005 : 0.015));
        const auto offTuneWhistle = std::sin (2.0 * pi * heterodynePhaseC)
                                  * ((isFM ? 0.010 : isAM ? 0.018 : 0.002)
                                  + offTuneCarrier * (isFM ? 0.020 : 0.040)
                                  + jammerStrength * 0.006);
        const auto motorboat = std::sin (2.0 * pi * (wowPhase * 42.0 + staticFlutterPhase * 0.9))
                             * ((isAM ? 0.004 : 0.001) + jammerStrength * 0.008 + currentStaticLevel * (isAM ? 0.006 : 0.003));

        const auto hum = std::sin (2.0 * pi * lineHumPhase) * (0.003 + jammerStrength * 0.01);

        if (! debugInternetRelaySolo)
        {
            mixViewLayer (static_cast<float> ((hiss + pinkBed + bed + roar + crackle + heterodyne + offTuneWhistle + motorboat + hum)
                                              * receiverMonitorGain),
                          forwardFocused, forwardBackgroundLowpassState);
        }

        if (! debugInternetRelaySolo)
            mixViewLayer (static_cast<float> ((smoothPulse (crtPhase) - 0.5) * 0.012 * receiverMonitorGain),
                          forwardFocused, forwardBackgroundLowpassState);

        if (! debugInternetRelaySolo && phoneRinging)
        {
            sample *= 0.34f;
            const auto ringTime = simulationTimeSeconds + (double) i / currentSampleRate;
            const auto cadencePhase = std::fmod (ringTime, 2.4);
            const auto burstActive = cadencePhase < 0.20 || (cadencePhase > 0.28 && cadencePhase < 0.52);

            if (burstActive)
                phoneRingEnvelope = juce::jmin (1.0, phoneRingEnvelope + 0.12);
            else
                phoneRingEnvelope *= 0.9982;

            phoneBellPhaseA += 1290.0 / currentSampleRate;
            phoneBellPhaseB += 1715.0 / currentSampleRate;
            phoneClapperPhase += 22.0 / currentSampleRate;

            if (phoneBellPhaseA >= 1.0) phoneBellPhaseA -= 1.0;
            if (phoneBellPhaseB >= 1.0) phoneBellPhaseB -= 1.0;
            if (phoneClapperPhase >= 1.0) phoneClapperPhase -= 1.0;

            const auto bellA = std::sin (2.0 * pi * phoneBellPhaseA) * 0.20f;
            const auto bellB = std::sin (2.0 * pi * phoneBellPhaseB) * 0.15f;
            const auto bellC = std::sin (2.0 * pi * (phoneBellPhaseA * 0.51 + phoneBellPhaseB * 0.49)) * 0.11f;
            const auto clang = std::sin (2.0 * pi * phoneClapperPhase) > 0.74 ? 0.18f : 0.0f;
            const auto hammer = std::sin (2.0 * pi * 2200.0 * ringTime) * (burstActive ? 0.06f : 0.0f);
            const auto bellNoise = noiseSample() * 0.015f;
            mixViewLayer ((bellA + bellB + bellC + clang + hammer + bellNoise) * (float) phoneRingEnvelope * 2.6f,
                          forwardFocused, forwardBackgroundLowpassState);
        }
        else
        {
            phoneRingEnvelope *= 0.996;
        }

        if (! debugInternetRelaySolo && leadStation != nullptr && currentSignalStrength > 0.16)
        {
            const auto digitIndex = juce::jlimit (0,
                                                  leadStation->intercept.encodedDigits.length() - 1,
                                                  (int) std::floor (leadStation->broadcastClock * leadStation->cadenceDigitsPerSecond));
            const auto digit = leadStation->intercept.encodedDigits[digitIndex] - '0';
            const auto symbolPhase = std::fmod (leadStation->broadcastClock * leadStation->cadenceDigitsPerSecond, 1.0);
            const auto envelope = juce::jlimit (0.0, 1.0, 1.0 - std::abs (symbolPhase - 0.45) * 2.1);

            const auto vibrato = 1.0 + std::sin (2.0 * pi * wowPhase) * leadStation->vibratoDepth;
            const auto digitPitch = leadStation->basePitchHz * (1.0 + 0.045 * digit) * vibrato;
            const auto digitFormant = leadStation->formantHz * (1.0 + 0.02 * digit);

            carrierPhase += digitPitch / currentSampleRate;
            formantPhase += digitFormant / currentSampleRate;
            keyedPhase += (digitPitch * 0.5) / currentSampleRate;

            if (carrierPhase >= 1.0) carrierPhase -= 1.0;
            if (formantPhase >= 1.0) formantPhase -= 1.0;
            if (keyedPhase >= 1.0) keyedPhase -= 1.0;

            float voice = 0.0f;

            if (leadStation->morseStyle)
            {
                const auto keyed = symbolPhase < (0.28 + digit * 0.04) ? 1.0 : 0.0;
                voice = (float) (std::sin (2.0 * pi * carrierPhase) * keyed * envelope);
            }
            else
            {
                const auto carrier = std::sin (2.0 * pi * carrierPhase);
                const auto formant = std::sin (2.0 * pi * formantPhase);
                const auto grit = std::sin (2.0 * pi * keyedPhase) * (0.2 + 0.03 * digit);
                voice = (float) ((carrier * 0.65 + formant * 0.22 + grit * 0.13) * envelope);
            }

            mixViewLayer (voice * (float) ((0.05 + currentSignalStrength * 0.16) * receiverMonitorGain),
                          forwardFocused, forwardBackgroundLowpassState);
            mixViewLayer ((float) ((currentSignalStrength - previousSignalStrength) * 0.08 * receiverMonitorGain),
                          forwardFocused, forwardBackgroundLowpassState);
        }
        else if (! debugInternetRelaySolo)
        {
            mixViewLayer ((float) (std::sin (2.0 * pi * wowPhase * 6.0) * 0.02 * receiverMonitorGain),
                          forwardFocused, forwardBackgroundLowpassState);
        }

        if (! debugInternetRelaySolo)
        {
            const auto sweepPulse = std::sin (2.0 * pi * std::fmod (simulationTimeSeconds * 0.37 + i / currentSampleRate, 1.0));
            mixViewLayer ((float) (std::max (0.0, sweepPulse - 0.985) * 0.10 * receiverMonitorGain),
                          forwardFocused, forwardBackgroundLowpassState);
        }

        if (! debugInternetRelaySolo && activeVoiceBuffer != nullptr)
        {
            const auto sampleIndex = (int) activeVoicePosition;

            if (juce::isPositiveAndBelow (sampleIndex, activeVoiceBuffer->getNumSamples()))
            {
                const auto frac = (float) (activeVoicePosition - sampleIndex);
                const auto nextIndex = std::min (sampleIndex + 1, activeVoiceBuffer->getNumSamples() - 1);
                const auto a = activeVoiceBuffer->getSample (0, sampleIndex);
                const auto b = activeVoiceBuffer->getSample (0, nextIndex);
                const auto voiceSample = juce::jmap (frac, a, b);
                mixViewLayer (voiceSample * activeVoiceGain * (0.35f + 0.55f * (float) currentSignalStrength) * receiverMonitorGain,
                              forwardFocused, forwardBackgroundLowpassState);
                activeVoicePosition += activeVoicePlaybackRate * ((double) activeVoiceSampleRate / currentSampleRate);
            }
            else
            {
                activeVoiceBuffer = nullptr;
                activeVoicePosition = 0.0;
            }
        }

        if (! debugInternetRelaySolo && activePhoneBuffer != nullptr)
        {
            const auto sampleIndex = (int) activePhonePosition;

            if (juce::isPositiveAndBelow (sampleIndex, activePhoneBuffer->getNumSamples()))
            {
                const auto frac = (float) (activePhonePosition - sampleIndex);
                const auto nextIndex = std::min (sampleIndex + 1, activePhoneBuffer->getNumSamples() - 1);
                const auto a = activePhoneBuffer->getSample (0, sampleIndex);
                const auto b = activePhoneBuffer->getSample (0, nextIndex);
                auto phoneSample = juce::jmap (frac, a, b);

                // Telephone line band-limiting: gentle low-pass followed by a simple high-pass.
                phoneLowpassState += 0.18f * (phoneSample - phoneLowpassState);
                const auto hpInput = phoneLowpassState;
                phoneHighpassState = 0.94f * (phoneHighpassState + hpInput - phoneHighpassInputState);
                phoneHighpassInputState = hpInput;

                auto bandPassed = juce::jlimit (-0.8f, 0.8f, phoneHighpassState * 2.4f);
                bandPassed += noiseSample() * 0.01f;
                mixViewLayer (bandPassed * activePhoneGain, forwardFocused, forwardBackgroundLowpassState);

                activePhonePosition += (double) activePhoneSampleRate / currentSampleRate;
            }
            else
            {
                activePhoneBuffer = nullptr;
                activePhonePosition = 0.0;
            }
        }

        if (debugInternetRelaySolo && relayLock.isLocked())
        {
            for (auto& relay : internetRelays)
            {
                if (! relay.loaded || relay.buffer.getNumSamples() <= 0)
                    continue;

                const auto relayIndex = (int) relay.playbackPosition;

                if (! juce::isPositiveAndBelow (relayIndex, relay.buffer.getNumSamples()))
                    continue;

                const auto nextIndex = (relayIndex + 1) % relay.buffer.getNumSamples();
                const auto frac = (float) (relay.playbackPosition - relayIndex);
                const auto a = relay.buffer.getSample (0, relayIndex);
                const auto b = relay.buffer.getSample (0, nextIndex);
                auto relaySample = juce::jmap (frac, a, b);
                relaySample = std::tanh (relaySample * 1.45f);
                mixViewLayer (relaySample * (relay.gain * 1.05f) * receiverMonitorGain,
                              forwardFocused, forwardBackgroundLowpassState);

                relay.playbackPosition += (double) relay.sampleRate / currentSampleRate;

                if (relay.playbackPosition >= (double) relay.buffer.getNumSamples())
                    relay.playbackPosition = std::fmod (relay.playbackPosition, (double) relay.buffer.getNumSamples());
            }
        }
        else if (leadRelay != nullptr && relaySignalStrength > 0.08 && relayLock.isLocked())
        {
            const auto relayIndex = (int) leadRelay->playbackPosition;

            if (juce::isPositiveAndBelow (relayIndex, leadRelay->buffer.getNumSamples()))
            {
                const auto nextIndex = (relayIndex + 1) % leadRelay->buffer.getNumSamples();
                const auto frac = (float) (leadRelay->playbackPosition - relayIndex);
                const auto a = leadRelay->buffer.getSample (0, relayIndex);
                const auto b = leadRelay->buffer.getSample (0, nextIndex);
                auto relaySample = juce::jmap (frac, a, b);
                const auto relayFlutter = 0.84f + 0.16f * std::sin ((float) (2.0 * pi * (wowPhase * 1.7 + relaySignalStrength)));
                const auto squelch = juce::jlimit (0.0f, 1.0f, (float) relaySignalStrength * 1.55f);
                relaySample = std::tanh (relaySample * (1.6f + (float) jammerStrength * 0.6f));
                relaySample *= (leadRelay->gain * 1.45f) * squelch * relayFlutter;
                relaySample += noiseSample() * 0.0035f * (1.0f - squelch);
                mixViewLayer (relaySample * receiverMonitorGain, forwardFocused, forwardBackgroundLowpassState);

                leadRelay->playbackPosition += (double) leadRelay->sampleRate / currentSampleRate;

                if (leadRelay->playbackPosition >= (double) leadRelay->buffer.getNumSamples())
                    leadRelay->playbackPosition = std::fmod (leadRelay->playbackPosition, (double) leadRelay->buffer.getNumSamples());
            }
        }

        left[i] = juce::jlimit (-0.95f, 0.95f, sample);

        if (right != nullptr)
            right[i] = left[i];
    }
}

void MainComponent::releaseResources()
{
}

void MainComponent::paint (juce::Graphics& g)
{
    const auto haze = 0.5f + 0.5f * std::sin ((float) (simulationTimeSeconds * 0.18));
    const auto surge = 0.5f + 0.5f * std::sin ((float) (simulationTimeSeconds * 0.63));
    juce::ColourGradient bg (juce::Colour::fromFloatRGBA (0.03f, 0.03f, 0.03f, 1.0f), 0.0f, 0.0f,
                             juce::Colour::fromFloatRGBA (0.08f, 0.07f, 0.06f, 1.0f), 0.0f, (float) getHeight(), false);
    bg.addColour (0.20, juce::Colour::fromFloatRGBA (0.14f, 0.09f + 0.02f * surge, 0.08f, 1.0f));
    bg.addColour (0.50, juce::Colour::fromFloatRGBA (0.09f, 0.11f, 0.09f + 0.03f * haze, 1.0f));
    bg.addColour (0.78, juce::Colour::fromFloatRGBA (0.16f, 0.11f, 0.08f + 0.03f * surge, 1.0f));
    g.setGradientFill (bg);
    g.fillAll();

    g.setColour (juce::Colour::fromFloatRGBA (0.26f, 0.14f + 0.03f * haze, 0.10f, 0.24f));
    g.fillEllipse ((float) getWidth() * -0.02f, (float) getHeight() * -0.04f, (float) getWidth() * 0.54f, (float) getHeight() * 0.60f);
    g.setColour (juce::Colour::fromFloatRGBA (0.16f, 0.20f, 0.14f + 0.04f * surge, 0.22f));
    g.fillEllipse ((float) getWidth() * 0.46f, (float) getHeight() * -0.02f, (float) getWidth() * 0.46f, (float) getHeight() * 0.54f);
    g.setColour (juce::Colour::fromFloatRGBA (0.34f, 0.18f, 0.08f, 0.16f));
    g.fillEllipse ((float) getWidth() * 0.26f, (float) getHeight() * 0.50f, (float) getWidth() * 0.56f, (float) getHeight() * 0.36f);
    g.setColour (juce::Colour::fromFloatRGBA (0.12f, 0.15f, 0.18f, 0.14f));
    g.fillEllipse ((float) getWidth() * 0.70f, (float) getHeight() * 0.44f, (float) getWidth() * 0.24f, (float) getHeight() * 0.34f);

    auto bounds = getLocalBounds().reduced (18);

    if (facingDirection == FacingDirection::right)
    {
        paintRightView (g, bounds);
    }
    else if (facingDirection == FacingDirection::back)
    {
        paintBackView (g, bounds);
    }
    else if (facingDirection == FacingDirection::left)
    {
        paintLeftView (g, bounds);
    }
    else
    {
        auto top = bounds.removeFromTop (bounds.proportionOfHeight (0.68f));
        bounds.removeFromTop (10);
        auto bottom = bounds;

        auto shortwaveArea = top.removeFromLeft (top.proportionOfWidth (0.30f)).reduced (0, 2);
        top.removeFromLeft (10);
        auto radarArea = top.removeFromLeft (top.proportionOfWidth (0.58f)).reduced (0, 2);
        top.removeFromLeft (10);
        auto statusArea = top.reduced (0, 2);

        auto phoneArea = bottom.removeFromLeft (bottom.proportionOfWidth (0.30f)).reduced (0, 2);
        bottom.removeFromLeft (10);
        auto intelArea = bottom.reduced (0, 2);

        paintRadar (g, radarArea);
        paintShortwave (g, shortwaveArea);
        paintStatus (g, statusArea);
        paintTelephone (g, phoneArea);
        paintIntel (g, intelArea);
    }

    paintOverlay (g);
}

void MainComponent::resized()
{
    updateCustomControlLayout();
}

void MainComponent::updateCustomControlLayout()
{
    if (facingDirection != FacingDirection::forward)
    {
        tuningSliderBounds = {};
        gainSliderBounds = {};
        holdButtonBounds = {};
        cautionButtonBounds = {};
        escalateButtonBounds = {};
        shortwaveBandButtonBounds = {};
        amBandButtonBounds = {};
        fmBandButtonBounds = {};
        radioPowerButtonBounds = {};
        pinButtonBounds = {};
        flagButtonBounds = {};
        answerButtonBounds = {};
        callCommandButtonBounds = {};
        callListeningButtonBounds = {};
        radarReturnStripBounds = {};
        return;
    }

    auto bounds = getLocalBounds().reduced (18);
    auto top = bounds.removeFromTop (bounds.proportionOfHeight (0.68f));
    bounds.removeFromTop (10);
    auto bottom = bounds;
    auto shortwaveArea = top.removeFromLeft (top.proportionOfWidth (0.30f)).reduced (14, 12);
    shortwaveArea.removeFromTop (40);
    shortwaveArea.removeFromTop (10);
    shortwaveArea.removeFromTop (42);
    shortwaveArea.removeFromTop (10);
    shortwaveArea.removeFromTop (196);
    shortwaveArea.removeFromTop (10);
    auto controls = shortwaveArea.reduced (10, 10);
    auto bandButtons = controls.removeFromTop (22);
    radioPowerButtonBounds = bandButtons.removeFromLeft (44);
    bandButtons.removeFromLeft (6);
    shortwaveBandButtonBounds = bandButtons.removeFromLeft (bandButtons.proportionOfWidth (0.32f));
    bandButtons.removeFromLeft (6);
    amBandButtonBounds = bandButtons.removeFromLeft (bandButtons.proportionOfWidth (0.47f));
    bandButtons.removeFromLeft (6);
    fmBandButtonBounds = bandButtons;
    controls.removeFromTop (6);
    tuningSliderBounds = controls.removeFromTop (32);
    controls.removeFromTop (6);
    gainSliderBounds = controls.removeFromTop (32);

    controls.removeFromTop (8);
    auto topButtons = controls.removeFromTop (22);
    holdButtonBounds = topButtons.removeFromLeft (topButtons.proportionOfWidth (0.32f));
    topButtons.removeFromLeft (6);
    cautionButtonBounds = topButtons.removeFromLeft (topButtons.proportionOfWidth (0.47f));
    topButtons.removeFromLeft (6);
    escalateButtonBounds = topButtons;

    controls.removeFromTop (6);
    auto notebookButtons = controls.removeFromTop (22);
    pinButtonBounds = notebookButtons.removeFromLeft (notebookButtons.proportionOfWidth (0.48f));
    notebookButtons.removeFromLeft (6);
    flagButtonBounds = notebookButtons;

    controls.removeFromTop (6);
    auto lineButtons = controls.removeFromTop (22);
    callCommandButtonBounds = lineButtons.removeFromLeft (lineButtons.proportionOfWidth (0.48f));
    lineButtons.removeFromLeft (6);
    callListeningButtonBounds = lineButtons;

    auto phoneArea = bottom.removeFromLeft (bottom.proportionOfWidth (0.30f)).reduced (0, 2);
    auto phoneInner = phoneArea.reduced (16, 14);
    phoneInner.removeFromTop (24);
    phoneInner.removeFromTop (6);
    auto phoneBody = phoneInner;
    phoneBody.removeFromLeft (phoneBody.proportionOfWidth (0.34f));
    auto phoneRight = phoneBody.reduced (12, 10);
    answerButtonBounds = phoneRight.removeFromBottom (42).reduced (2, 2);
}

void MainComponent::mouseDown (const juce::MouseEvent& event)
{
    grabKeyboardFocus();

    if (facingDirection == FacingDirection::right && blastDoorBounds.contains (event.getPosition()))
    {
        blastDoorTargetAmount = 1.0;
        addLogLine ("Blast door motor engaged.");
        repaint (blastDoorBounds);
        return;
    }

    if (facingDirection == FacingDirection::left && fridgeBounds.contains (event.getPosition()))
    {
        fridgeTargetAmount = fridgeTargetAmount < 0.5 ? 1.0 : 0.0;
        addLogLine (fridgeTargetAmount > 0.5 ? "Utility fridge opened." : "Utility fridge closed.");
        repaint (fridgeBounds.expanded (40, 20));
        return;
    }

    if (facingDirection == FacingDirection::left && toiletBounds.contains (event.getPosition()))
    {
        toiletFlushEnvelope = 1.0;
        ++toiletFlushCount;
        addLogLine ("Utility toilet flushed.");
        repaint (toiletBounds.expanded (120, 90));
        return;
    }

    if (facingDirection != FacingDirection::forward)
        return;

    const auto pos = event.getPosition();

    auto beginDrag = [this, pos] (juce::Rectangle<int> bounds, DragTarget target, double minValue, double maxValue, double& state, juce::Slider& slider)
    {
        if (! bounds.contains (pos))
            return false;

        activeDragTarget = target;
        const auto proportion = juce::jlimit (0.0, 1.0, (double) (pos.x - bounds.getX() - 80) / (double) juce::jmax (1, bounds.getWidth() - 134));
        state = juce::jmap (proportion, minValue, maxValue);
        slider.setValue (state, juce::dontSendNotification);
        repaint();
        return true;
    };

    if (beginDrag (tuningSliderBounds, DragTarget::tuning, getBandMinFrequency(), getBandMaxFrequency(), tunedFrequency, tuningSlider))
        return;

    if (beginDrag (gainSliderBounds, DragTarget::gain, 0.0, 1.0, receiverGain, gainSlider))
        return;

    if (radioPowerButtonBounds.contains (pos))
    {
        radioPoweredOn = ! radioPoweredOn;
        addLogLine (radioPoweredOn ? "Receiver power restored." : "Receiver power cut.");
        repaint();
        return;
    }
    if (shortwaveBandButtonBounds.contains (pos)) { setRadioBand (0); return; }
    if (amBandButtonBounds.contains (pos)) { setRadioBand (1); return; }
    if (fmBandButtonBounds.contains (pos)) { setRadioBand (2); return; }
    if (holdButtonBounds.contains (pos)) { buttonClicked (&holdButton); return; }
    if (cautionButtonBounds.contains (pos)) { buttonClicked (&cautionButton); return; }
    if (escalateButtonBounds.contains (pos)) { buttonClicked (&escalateButton); return; }
    if (pinButtonBounds.contains (pos)) { buttonClicked (&pinStationButton); return; }
    if (flagButtonBounds.contains (pos)) { buttonClicked (&flagStationButton); return; }
    if (answerButtonBounds.contains (pos)) { buttonClicked (&answerPhoneButton); return; }
    if (callCommandButtonBounds.contains (pos)) { buttonClicked (&callCommandButton); return; }
    if (callListeningButtonBounds.contains (pos)) { buttonClicked (&callListeningPostButton); return; }
}

void MainComponent::mouseDrag (const juce::MouseEvent& event)
{
    if (facingDirection != FacingDirection::forward)
        return;

    const auto pos = event.getPosition();

    auto updateDrag = [pos] (juce::Rectangle<int> bounds, double minValue, double maxValue)
    {
        return juce::jmap (juce::jlimit (0.0, 1.0, (double) (pos.x - bounds.getX() - 80) / (double) juce::jmax (1, bounds.getWidth() - 134)),
                           minValue, maxValue);
    };

    if (activeDragTarget == DragTarget::tuning)
    {
        tunedFrequency = updateDrag (tuningSliderBounds, getBandMinFrequency(), getBandMaxFrequency());
        tuningSlider.setValue (tunedFrequency, juce::dontSendNotification);
        repaint();
    }
    else if (activeDragTarget == DragTarget::gain)
    {
        receiverGain = updateDrag (gainSliderBounds, 0.0, 1.0);
        gainSlider.setValue (receiverGain, juce::dontSendNotification);
        repaint();
    }
}

void MainComponent::mouseWheelMove (const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel)
{
    if (facingDirection != FacingDirection::forward)
        return;

    if (! radarReturnStripBounds.contains (event.getPosition()) || radarBlips.empty())
        return;

    const int step = std::abs (wheel.deltaY) > 0.01f ? (wheel.deltaY > 0.0f ? -1 : 1) : 0;

    if (step == 0)
        return;

    const auto visibleRows = juce::jmax (1, (radarReturnStripBounds.reduced (14, 10).getHeight() - 20) / 24);
    const auto maxScroll = juce::jmax (0, (int) radarBlips.size() - visibleRows);
    radarReturnScrollOffset = juce::jlimit (0, maxScroll, radarReturnScrollOffset + step);
    repaint (radarReturnStripBounds);
}

void MainComponent::mouseUp (const juce::MouseEvent&)
{
    activeDragTarget = DragTarget::none;
}

bool MainComponent::keyPressed (const juce::KeyPress& key)
{
    if (key.getTextCharacter() == ',')
    {
        facingDirection = static_cast<FacingDirection> (((int) facingDirection + 3) % 4);
        updateCustomControlLayout();
        repaint();
        return true;
    }

    if (key.getTextCharacter() == '.')
    {
        facingDirection = static_cast<FacingDirection> (((int) facingDirection + 1) % 4);
        updateCustomControlLayout();
        repaint();
        return true;
    }

    if (key.getTextCharacter() == '1')
    {
        setRadioBand (0);
        return true;
    }

    if (key.getTextCharacter() == '2')
    {
        setRadioBand (1);
        return true;
    }

    if (key.getTextCharacter() == '3')
    {
        setRadioBand (2);
        return true;
    }

    if (key.getTextCharacter() == 'b' || key.getTextCharacter() == 'B')
    {
        setRadioBand (((int) currentRadioBand + 1) % 3);
        return true;
    }

    if (key.getTextCharacter() == 'r' || key.getTextCharacter() == 'R')
    {
        radioPoweredOn = ! radioPoweredOn;
        addLogLine (radioPoweredOn ? "Receiver power restored." : "Receiver power cut.");
        repaint();
        return true;
    }

    if (key.getTextCharacter() == 't' || key.getTextCharacter() == 'T')
    {
        debugInternetRelaySolo = ! debugInternetRelaySolo;
        addLogLine (debugInternetRelaySolo ? "Relay solo enabled." : "Relay solo cleared.");
        repaint();
        return true;
    }

    return false;
}

void MainComponent::timerCallback()
{
    const auto dtSeconds = 1.0 / 30.0;
    updateSimulation (dtSeconds);
    repaint();
}

void MainComponent::sliderValueChanged (juce::Slider* slider)
{
    if (slider == &tuningSlider)
        tunedFrequency = tuningSlider.getValue();
    else if (slider == &gainSlider)
        receiverGain = gainSlider.getValue();
}

void MainComponent::buttonClicked (juce::Button* button)
{
    auto findCurrentNotebookEntry = [this]() -> StationNotebookEntry*
    {
        for (auto& station : stations)
        {
            const auto liveFrequency = station.baseFrequencyMHz
                                     + std::sin (simulationTimeSeconds * 0.05 + station.driftPhase) * station.driftMHz;
            const auto tuningError = std::abs (tunedFrequency - liveFrequency);

            if (tuningError > 0.32)
                continue;

            for (auto& entry : notebookEntries)
                if (entry.key == station.key)
                    return &entry;
        }

        return nullptr;
    };

    if (shiftResolved)
        beginShiftScenario();

    if (button == &pinStationButton)
    {
        if (auto* entry = findCurrentNotebookEntry())
        {
            entry->pinned = true;
            entry->pinnedFrequencyMHz = tunedFrequency;
            addLogLine ("Notebook marked " + entry->name + " at " + juce::String (tunedFrequency, 2) + " Mc.");
        }

        updateNotebookSummary();
        return;
    }

    if (button == &flagStationButton)
    {
        if (auto* entry = findCurrentNotebookEntry())
        {
            entry->flagged = ! entry->flagged;
            addLogLine ((entry->flagged ? "Suspect mark added to " : "Suspect mark cleared on ") + entry->name + ".");
        }

        updateNotebookSummary();
        return;
    }

    if (button == &answerPhoneButton)
    {
        if (phoneRinging && juce::isPositiveAndBelow (activeCallIndex, (int) phoneQueue.size()))
        {
            auto& call = phoneQueue[(size_t) activeCallIndex];
            phoneRinging = false;
            phoneAnswered = true;
            activeCallProgress = 0.0;
            call.answered = true;
            phoneCaller = call.caller;
            phoneStatus = "Circuit open";
            phoneTranscript = call.transcript;
            triggerPhoneClip (call.voiceKey);
            addLogLine ("Handset lifted: " + call.caller + ".");
        }

        return;
    }

    if (button == &callCommandButton || button == &callListeningPostButton)
    {
        if (outboundCooldown > 0.0 || outboundCallActive || phoneAnswered || phoneRinging)
        {
            outboundStatus = "Trunk unavailable";
            return;
        }

        outboundCallActive = true;
        outboundResponseTimer = button == &callCommandButton ? 6.0 : 8.5;
        outboundCooldown = 18.0;

        if (button == &callCommandButton)
        {
            phoneCaller = "Sector Command";
            phoneStatus = "Command trunk seized";
            phoneTranscript = "Command exchange acknowledged.";
            outboundStatus = "Command reply pending";
            addLogLine ("Command trunk requested.");
        }
        else
        {
            phoneCaller = "Listening Post Kilo";
            phoneStatus = "Kilo trunk seized";
            phoneTranscript = "Kilo exchange acknowledged.";
            outboundStatus = "Kilo relay pending";
            addLogLine ("Kilo trunk requested.");
        }

        return;
    }

    if (button == &holdButton)
    {
        alertLevel = 0;
        chosenOutcome = 0;
        bunkerStatus = "Amber lamps dark";
        addLogLine ("Board held to standby.");
    }
    else if (button == &cautionButton)
    {
        alertLevel = 1;
        chosenOutcome = 1;
        bunkerStatus = "Amber lamps live";
        addLogLine ("Yellow board posted.");
    }
    else if (button == &escalateButton)
    {
        alertLevel = 2;
        chosenOutcome = 2;
        bunkerStatus = "Red lamps live";
        addLogLine ("Red board posted.");
    }

    updateThreatAssessment();
    evaluateDecisionWindow();
}

void MainComponent::updateSimulation (double dtSeconds)
{
    simulationTimeSeconds += dtSeconds;
    blastDoorOpenAmount += (blastDoorTargetAmount - blastDoorOpenAmount) * juce::jlimit (0.0, 1.0, dtSeconds * 2.8);
    fridgeOpenAmount += (fridgeTargetAmount - fridgeOpenAmount) * juce::jlimit (0.0, 1.0, dtSeconds * 4.6);

    if (std::abs (blastDoorTargetAmount - blastDoorOpenAmount) < 0.001)
        blastDoorOpenAmount = blastDoorTargetAmount;

    if (std::abs (fridgeTargetAmount - fridgeOpenAmount) < 0.001)
        fridgeOpenAmount = fridgeTargetAmount;

    const auto elapsedInShift = std::fmod (simulationTimeSeconds, 95.0);
    shiftClockText = "Shift " + juce::String (shiftIndex + 1).paddedLeft ('0', 2)
                   + "  " + juce::String ((int) std::floor (elapsedInShift / 60.0)).paddedLeft ('0', 2)
                   + ":" + juce::String ((int) std::floor (std::fmod (elapsedInShift, 60.0))).paddedLeft ('0', 2);

    previousSweepBearing = sweepBearingDegrees;
    sweepBearingDegrees = wrapDegrees (sweepBearingDegrees + sweepSpeedDegreesPerSecond * dtSeconds);

    if (previousSweepBearing > sweepBearingDegrees)
        lastRadarSweepTickTime = simulationTimeSeconds;

    radarNoise = 0.12 + 0.18 * (0.5 + 0.5 * std::sin (simulationTimeSeconds * 0.07));
    jammerStrength = 0.05 + 0.16 * (0.5 + 0.5 * std::sin (simulationTimeSeconds * 0.11 + 1.2));

    for (size_t i = 0; i < contacts.size(); ++i)
    {
        auto& contact = contacts[i];
        contact.distanceKm = juce::jlimit (120.0, 1000.0, contact.distanceKm + contact.radialVelocityKmPerSecond * dtSeconds);
        contact.bearingDegrees = wrapDegrees (contact.bearingDegrees + contact.driftDegreesPerSecond * dtSeconds);

        if (angularDistance (contact.bearingDegrees, sweepBearingDegrees) < sweepSpeedDegreesPerSecond * dtSeconds * 1.2)
            scheduleEchoForContact ((int) i, simulationTimeSeconds, sweepBearingDegrees);
    }

    pendingEchoes.erase (std::remove_if (pendingEchoes.begin(), pendingEchoes.end(),
        [this] (const EchoEvent& event)
        {
            if (event.dueTime > simulationTimeSeconds)
                return false;

            auto& contact = contacts[(size_t) event.contactIndex];
            contact.lastSeen = simulationTimeSeconds;

            const auto clarity = juce::jlimit (0.0, 1.0,
                event.strength - radarNoise * 0.4 - jammerStrength * 0.3
                + juce::Random::getSystemRandom().nextDouble() * 0.25);

            if (clarity > 0.22)
            {
                lastRadarDetectionTime = simulationTimeSeconds;

                if (! contact.hostile && (contact.kind.containsIgnoreCase ("aircraft")
                                          || contact.kind.containsIgnoreCase ("satellite")))
                    lastRadarIffTime = simulationTimeSeconds;

                juce::String line;
                line << contact.label
                     << "  "
                     << juce::String ((int) std::round (contact.bearingDegrees)).paddedLeft ('0', 3) << " DEG  "
                     << juce::String ((int) std::round (contact.distanceKm)) << " KM  "
                     << contact.kind;

                radarBlips.push_back (line);

                if (radarBlips.size() > 32)
                    radarBlips.erase (radarBlips.begin());

                radarReturnScrollOffset = 0;
            }

            return true;
        }), pendingEchoes.end());

    updateNumbersStations (dtSeconds);
    updateTelephone (dtSeconds);
    updateSignalState();
    resolveDecodedMessages();
    updateThreatAssessment();
    evaluateDecisionWindow();
}

void MainComponent::scheduleEchoForContact (int index, double currentTime, double)
{
    auto& contact = contacts[(size_t) index];

    if (currentTime - contact.lastScheduledSweep < 1.5)
        return;

    contact.lastScheduledSweep = currentTime;

    const auto delay = 0.45 + contact.distanceKm / 360.0;
    pendingEchoes.push_back ({ index, currentTime + delay, contact.signature });
}

void MainComponent::updateNumbersStations (double dtSeconds)
{
    const auto scenarioElapsed = std::fmod (simulationTimeSeconds, 95.0);
    const auto& scenario = scenarios[(size_t) currentScenarioIndex];
    const auto dayDrift = ((shiftIndex - 1) % 4 - 1.5) * 1.8;
    const auto tensionDrift = scenario.tensionBias * 6.5;

    for (auto& station : stations)
    {
        bool inSchedule = false;
        double currentWindowEnd = 0.0;

        for (int i = 0; i < station.scheduleWindowCount; ++i)
        {
            const auto [baseStartTime, baseEndTime] = station.scheduleWindows[(size_t) i];
            const auto factionLead = station.faction == "friendly" ? -1.4 : station.faction == "rival" ? 1.7 : 0.6;
            const auto stationBias = (station.reliability > 0.7 ? -0.8 : 1.2) + station.driftPhase + factionLead;
            const auto aggressionStretch = scenario.tensionBias * 8.0 * station.tensionAggression;
            auto startTime = baseStartTime + scenario.scheduleShiftSeconds + dayDrift + stationBias + station.deceptionBias * 1.5;
            auto endTime = baseEndTime + scenario.scheduleShiftSeconds + dayDrift + stationBias + tensionDrift + aggressionStretch;

            startTime = juce::jlimit (0.0, 92.0, startTime);
            endTime = juce::jlimit (startTime + 1.5, 94.0, endTime);

            if (scenarioElapsed >= startTime && scenarioElapsed <= endTime)
            {
                inSchedule = true;
                currentWindowEnd = endTime;
                break;
            }
        }

        if (! inSchedule)
        {
            station.active = false;
            station.alreadyLogged = false;
            continue;
        }

        if (! station.active && scenarioElapsed >= station.nextBroadcastTime)
        {
            const auto& intel = intelTemplates[(size_t) station.templateIndex];

            station.intercept.encodedDigits = encodeWithPad (intel.code, dayPad);
            station.intercept.partialDigits = juce::String::repeatedString ("?", station.intercept.encodedDigits.length());
            station.intercept.decodedDigits.clear();
            station.intercept.complete = false;
            station.intercept.decoded = false;
            station.intercept.progress = 0.0;
            station.intercept.summary = intel.clearText;
            station.broadcastClock = 0.0;
            station.active = true;
            station.alreadyLogged = false;
        }

        if (! station.active)
            continue;

        const auto atmosphericShift = std::sin (simulationTimeSeconds * 0.05 + station.driftPhase) * station.driftMHz;
        const auto liveFrequency = station.baseFrequencyMHz + atmosphericShift;

        station.broadcastClock += dtSeconds;

        const auto propagation = 0.45 + 0.55 * (0.5 + 0.5 * std::sin (simulationTimeSeconds * 0.22 + station.driftPhase));
        const auto tuningError = std::abs (tunedFrequency - liveFrequency);
        const auto lock = juce::jlimit (0.0, 1.0, 1.0 - tuningError / 0.28);
        const auto factionInterference = juce::jlimit (0.0, 0.45, scenario.tensionBias * (0.1 + station.deceptionBias));
        const auto signal = propagation * lock * receiverGain * (1.0 - jammerStrength * 0.45 + factionInterference);

        if (signal > 0.18)
        {
            station.intercept.progress += dtSeconds * station.cadenceDigitsPerSecond * signal;

            const auto revealCount = juce::jlimit (0,
                                                   station.intercept.encodedDigits.length(),
                                                   (int) std::floor (station.intercept.progress));

            for (int i = 0; i < revealCount; ++i)
            {
                if (station.intercept.partialDigits[i] == '?')
                {
                    if (juce::Random::getSystemRandom().nextDouble() < signal)
                        station.intercept.partialDigits = station.intercept.partialDigits.replaceSection (i, 1, station.intercept.encodedDigits.substring (i, i + 1));
                }
            }
        }

        if (! station.alreadyLogged && signal > 0.55)
        {
            station.alreadyLogged = true;
            addLogLine ("Receiver lock on " + station.name + " at " + juce::String (liveFrequency, 2) + " MHz.");
        }

        if (station.broadcastClock >= station.broadcastDuration || scenarioElapsed >= currentWindowEnd)
        {
            station.active = false;
            const auto minRestart = scenarioElapsed + 3.0 + juce::Random::getSystemRandom().nextDouble() * 6.0;
            station.nextBroadcastTime = juce::jmin (currentWindowEnd - 1.0, minRestart);
        }
    }
}

void MainComponent::resolveDecodedMessages()
{
    for (auto& station : stations)
    {
        if (station.intercept.complete || station.intercept.partialDigits.containsChar ('?'))
            continue;

        station.intercept.complete = true;
        station.intercept.decodedDigits = decodeWithPad (station.intercept.partialDigits, dayPad);

        for (const auto& intel : intelTemplates)
        {
            if (intel.code == station.intercept.decodedDigits)
            {
                station.intercept.decoded = true;
                const auto effectiveTrust = juce::jlimit (0.05, 0.99, intel.reliability * station.reliability * (0.65 + station.memoryTrust * 0.7));
                decodedSummary = intel.clearText + " [" + station.name + ", trust "
                               + juce::String (effectiveTrust, 2) + "]";
                trafficSummary = intel.trafficNote;
                stationFlavor = station.sonicDescription;

                for (auto& entry : notebookEntries)
                {
                    if (entry.key != station.key)
                        continue;

                    if (entry.latestDecoded == intel.clearText)
                        ++entry.repeatCount;
                    else
                    {
                        entry.previousDecoded = entry.latestDecoded;
                        entry.latestDecoded = intel.clearText;
                        entry.repeatCount = 1;
                    }

                    break;
                }

                if (intel.falseFlag)
                {
                    ++station.deceptiveReports;
                    station.memoryTrust = juce::jlimit (0.08, 0.95, station.memoryTrust - 0.12);
                }
                else
                {
                    ++station.truthfulReports;
                    station.memoryTrust = juce::jlimit (0.08, 0.95, station.memoryTrust + 0.06);
                }

                if (intel.falseFlag)
                    addLogLine ("Decoded " + station.name + ": " + intel.clearText + " (possible deception).");
                else
                    addLogLine ("Decoded " + station.name + ": " + intel.clearText + ".");

                updateNotebookSummary();
                break;
            }
        }
    }
}

void MainComponent::updateSignalState()
{
    if (! radioPoweredOn)
    {
        previousSignalStrength = currentSignalStrength;
        currentSignalStrength = 0.0;
        currentStaticLevel = 0.0;
        tunedStationName = getBandLabel() + " receiver cold";
        tunedTranscript = "Receiver off";
        stationFlavor = "Power removed from tuning rack.";
        relayFeatureSummary = "Receiver offline";
        return;
    }

    previousSignalStrength = currentSignalStrength;
    currentSignalStrength = 0.0;
    currentStaticLevel = juce::jlimit (0.05, 0.9, 0.22 + radarNoise * 0.7 + jammerStrength * 0.5);
    tunedStationName = "Band noise";
    tunedTranscript = currentRadioBand == RadioBand::am ? "No medium-wave lock"
                     : currentRadioBand == RadioBand::fm ? "No FM carrier held"
                                                         : "No station locked";
    stationFlavor = currentRadioBand == RadioBand::am ? "Skywave crackle, fading carriers, and low talk-radio ghosts."
                   : currentRadioBand == RadioBand::fm ? "Wideband hiss, stereo wash, and capture-effect pumping."
                                                       : "Static, auroral hiss, and distant carrier whistles.";
    relayFeatureSummary = "Live relay cache cold";
    stationFeatureSummary = currentRadioBand == RadioBand::shortwave ? "Multi-net shortwave traffic"
                         : currentRadioBand == RadioBand::am ? "Medium-wave skip traffic"
                                                             : "FM broadcast spill";
    scheduleOutlook = currentRadioBand == RadioBand::shortwave ? scheduleOutlook
                      : currentRadioBand == RadioBand::am ? "Night-skip fading"
                                                          : "Local broadcast shelf";
    factionMemorySummary = currentRadioBand == RadioBand::shortwave ? factionMemorySummary
                           : currentRadioBand == RadioBand::am ? "Regional relay watch"
                                                               : "Metro broadcast file";

    NumbersStation* bestStation = nullptr;
    double bestStrength = 0.0;
    double bestLiveFrequency = 0.0;
    const auto scenarioElapsed = std::fmod (simulationTimeSeconds, 95.0);

    for (auto& station : stations)
    {
        if (currentRadioBand != RadioBand::shortwave)
            continue;

        const auto liveFrequency = station.baseFrequencyMHz
                                 + std::sin (simulationTimeSeconds * 0.05 + station.driftPhase) * station.driftMHz;

        const auto propagation = 0.45 + 0.55 * (0.5 + 0.5 * std::sin (simulationTimeSeconds * 0.22 + station.driftPhase));
        const auto tuningError = std::abs (tunedFrequency - liveFrequency);
        const auto lock = juce::jlimit (0.0, 1.0, 1.0 - tuningError / 0.28);
        const auto signal = station.active ? propagation * lock * receiverGain * (1.0 - jammerStrength * 0.45) : 0.0;

        if (signal > bestStrength)
        {
            bestStrength = signal;
            bestStation = &station;
            bestLiveFrequency = liveFrequency;
        }
    }

    currentSignalStrength = bestStrength;

    if (bestStation != nullptr && bestStrength > 0.16)
    {
        tunedStationName = bestStation->name + "  " + bestStation->style + "  " + juce::String (bestLiveFrequency, 2) + " Mc";
        tunedTranscript = groupDigits (bestStation->intercept.partialDigits);
        stationFlavor = bestStation->sonicDescription;
        currentStaticLevel *= juce::jlimit (0.25, 1.0, 1.0 - bestStrength * 0.5);
    }

    const juce::SpinLock::ScopedLockType lock (internetRelayLock);
    InternetRelay* bestRelay = nullptr;
    double bestRelayStrength = 0.0;
    int loadedRelayCount = 0;

    for (auto& relay : internetRelays)
    {
        relay.active = isWithinWindows (scenarioElapsed, relay.scheduleWindows, relay.scheduleWindowCount);

        if (relay.band != currentRadioBand || ! relay.loaded || relay.buffer.getNumSamples() <= 0 || ! relay.active)
            continue;

        ++loadedRelayCount;

        const auto tuningError = std::abs (tunedFrequency - relay.spectralFrequencyMHz);
        const auto lockStrength = juce::jlimit (0.0, 1.0, 1.0 - tuningError / relay.spectralWidthMHz);
        const auto relayStrength = lockStrength * receiverGain * (0.28 + currentStaticLevel * 0.22)
                                 * (0.82 + 0.18 * relay.reliability);

        if (relayStrength > bestRelayStrength)
        {
            bestRelayStrength = relayStrength;
            bestRelay = &relay;
        }
    }

    if (loadedRelayCount > 0)
    {
        relayFeatureSummary = "Live relays " + juce::String (loadedRelayCount) + " hot";

        if (bestRelay != nullptr && bestRelayStrength > 0.12)
        {
            relayFeatureSummary << "  //  " << bestRelay->callSign
                                << "  " << juce::String (bestRelay->spectralFrequencyMHz, currentRadioBand == RadioBand::am ? 0 : 2)
                                << " " << (currentRadioBand == RadioBand::am ? "kHz" : "Mc");
        }
    }
    else if (! internetRelays.empty())
    {
        relayFeatureSummary = currentRadioBand == RadioBand::am ? "Bandline soft"
                            : currentRadioBand == RadioBand::fm ? "Broadcast shelf quiet"
                                                                 : internetRelays.front().status;
    }

    if ((bestStation == nullptr || bestStrength < 0.24) && bestRelay != nullptr && bestRelayStrength > 0.20)
    {
        tunedStationName = bestRelay->callSign + "  " + bestRelay->name + "  "
                         + juce::String (bestRelay->spectralFrequencyMHz, currentRadioBand == RadioBand::am ? 0 : 2)
                         + " " + (currentRadioBand == RadioBand::am ? "kHz" : "Mc");
        tunedTranscript = currentRadioBand == RadioBand::am ? "LIVE SPEECH / MUSIC RELAY"
                        : currentRadioBand == RadioBand::fm ? "LIVE FM PROGRAMME"
                                                            : "LIVE PROGRAMME BLEED";
        stationFlavor = bestRelay->note;
        currentSignalStrength = juce::jmax (currentSignalStrength, bestRelayStrength * 0.90);
        currentStaticLevel *= juce::jlimit (0.40, 1.0, 1.0 - bestRelayStrength * 0.45);
    }
}

void MainComponent::updateThreatAssessment()
{
    double hostileEvidence = 0.0;
    double ambiguousEvidence = 0.0;
    double trustedIntelBias = 0.0;

    for (const auto& contact : contacts)
    {
        const auto recentlySeen = simulationTimeSeconds - contact.lastSeen < 8.0;

        if (! recentlySeen)
            continue;

        if (contact.hostile)
            hostileEvidence += contact.signature;
        else if (contact.requiresAttention)
            ambiguousEvidence += contact.signature * 0.65;
    }

    if (decodedSummary.containsIgnoreCase ("TEST LAUNCH"))
        hostileEvidence -= 0.25;

    if (decodedSummary.containsIgnoreCase ("FALSE ECHO"))
        ambiguousEvidence -= 0.35;

    if (decodedSummary.containsIgnoreCase ("MALFUNCTION"))
        ambiguousEvidence += 0.40;

    for (const auto& station : stations)
    {
        if (! station.intercept.decoded)
            continue;

        trustedIntelBias += (station.memoryTrust - 0.5) * 0.55;
    }

    const auto tension = hostileEvidence + ambiguousEvidence + jammerStrength * 1.2 - trustedIntelBias;

    if (tension > 2.25)
        bunkerStatus = alertLevel >= 2 ? "Red board sustained" : "Board lagging the track picture";
    else if (tension > 1.35)
        bunkerStatus = alertLevel >= 1 ? "Amber board sustained" : "Polar returns unresolved";
    else if (alertLevel == 0)
        bunkerStatus = "Watch floor steady";

    score = juce::roundToInt ((hostileEvidence * 120.0)
                              + (decodedSummary.containsIgnoreCase ("FALSE ECHO") ? 20.0 : 0.0)
                              + successfulShifts * 80.0
                              - failedShifts * 55.0
                              - std::abs (alertLevel * 0.95 - tension) * 45.0);
}

void MainComponent::evaluateDecisionWindow()
{
    if (shiftResolved)
        return;

    const auto scenarioElapsed = std::fmod (simulationTimeSeconds, 95.0);
    const auto& scenario = scenarios[(size_t) currentScenarioIndex];
    const auto intel = intelTemplates[(size_t) scenario.relatedIntelTemplate].clearText;
    const auto intelReady = decodedSummary.containsIgnoreCase (intel.upToFirstOccurrenceOf (" ", false, false));
    const auto recentHostile = std::any_of (contacts.begin(), contacts.end(),
        [this] (const RadarContact& contact)
        {
            return simulationTimeSeconds - contact.lastSeen < 10.0 && contact.hostile;
        });

    if (chosenOutcome >= 0 && (scenarioElapsed > 42.0 || intelReady))
    {
        shiftResolved = true;
        const auto goodCall = chosenOutcome == scenario.preferredAlert;
        const auto salvage = std::abs (chosenOutcome - scenario.preferredAlert) == 1 && ! recentHostile;

        if (goodCall)
        {
            shiftWin = true;
            ++successfulShifts;
            outcomeBanner = scenario.successText;
            addLogLine ("Shift resolved cleanly. " + scenario.successText);
        }
        else if (salvage)
        {
            shiftWin = true;
            ++successfulShifts;
            outcomeBanner = scenario.neutralText;
            addLogLine ("Shift resolved with ambiguity. " + scenario.neutralText);

            for (auto& station : stations)
            {
                if (station.intercept.decoded)
                {
                    ++station.ambiguousReports;
                    station.memoryTrust = juce::jlimit (0.08, 0.95, station.memoryTrust - 0.02);
                }
            }
        }
        else
        {
            shiftWin = false;
            ++failedShifts;
            outcomeBanner = scenario.failureText;
            addLogLine ("Shift failure. " + scenario.failureText);
        }

        scoreboardFlash = true;
    }
    else if (scenarioElapsed > 78.0)
    {
        shiftResolved = true;
        shiftWin = false;
        ++failedShifts;
        outcomeBanner = scenario.neutralText;
        addLogLine ("Window closed without decisive action.");

        for (auto& station : stations)
        {
            if (station.intercept.decoded)
            {
                ++station.ambiguousReports;
                station.memoryTrust = juce::jlimit (0.08, 0.95, station.memoryTrust - 0.03);
            }
        }

        scoreboardFlash = true;
    }
}

void MainComponent::beginShiftScenario()
{
    shiftResolved = false;
    shiftWin = false;
    scoreboardFlash = false;
    chosenOutcome = -1;
    alertLevel = 0;

    currentScenarioIndex = shiftIndex % (int) scenarios.size();
    const auto& scenario = scenarios[(size_t) currentScenarioIndex];
    currentObjective = scenario.objective;
    outcomeBanner = "Board unchanged";
    currentSpokenDigit = -1;
    activeVoiceBuffer = nullptr;
    activeVoicePosition = 0.0;
    activePhoneBuffer = nullptr;
    activePhonePosition = 0.0;
    phoneLowpassState = 0.0f;
    phoneHighpassState = 0.0f;
    phoneHighpassInputState = 0.0f;
    decodedSummary = "No traffic sheet entered";
    trafficSummary = "Correlation incomplete";
    stationFlavor = "Static, auroral hiss, and distant carrier whistles.";
    scheduleOutlook = scenario.tensionBias > 0.5 ? "Late-skip congestion"
                    : scenario.tensionBias > 0.3 ? "Forward drift on major nets"
                    : scenario.scheduleShiftSeconds < 0.0 ? "Early-skip drift"
                                                         : "Nominal ionosphere";
    stationFeatureSummary = scenario.tensionBias > 0.5 ? "Dense multi-net traffic"
                         : scenario.tensionBias > 0.3 ? "Heavy repeat traffic"
                                                       : "Orderly net traffic";
    factionMemorySummary = "Provenance unresolved";
    phoneStatus = "Line idle";
    phoneTranscript = "Circuit open";
    phoneCaller = "No exchange traffic";
    outboundStatus = "Trunk line free";
    phoneRinging = false;
    phoneAnswered = false;
    outboundCallActive = false;
    activeCallIndex = -1;
    activeCallProgress = 0.0;
    outboundCooldown = 0.0;
    outboundResponseTimer = 0.0;
    blastDoorOpenAmount = 0.0;
    blastDoorTargetAmount = 0.0;
    fridgeOpenAmount = 0.0;
    fridgeTargetAmount = 0.0;
    toiletFlushEnvelope = 0.0;
    toiletFlushCount = 0;
    lastRadarSweepTickTime = -1000.0;
    lastRadarDetectionTime = -1000.0;
    lastRadarIffTime = -1000.0;

    if (! stations.empty())
    {
        const auto byTrust = std::minmax_element (stations.begin(), stations.end(),
            [] (const NumbersStation& a, const NumbersStation& b)
            {
                return a.memoryTrust < b.memoryTrust;
            });

        if (byTrust.first != stations.end() && byTrust.second != stations.end()
            && (byTrust.second->truthfulReports + byTrust.second->deceptiveReports
                + byTrust.first->truthfulReports + byTrust.first->deceptiveReports) > 0)
        {
            factionMemorySummary = byTrust.second->name + " cleanest file " + juce::String (byTrust.second->memoryTrust, 2)
                                 + "  //  " + byTrust.first->name + " dirtiest file " + juce::String (byTrust.first->memoryTrust, 2);
        }
    }

    if (scenario.tensionBias > 0.45)
        factionMemorySummary << "  //  Rival surge";
    else if (scenario.tensionBias < 0.2)
        factionMemorySummary << "  //  Friendly lead";

    for (size_t i = 0; i < contacts.size(); ++i)
    {
        contacts[i].lastSeen = -1000.0;
        contacts[i].lastScheduledSweep = -1000.0;
    }

    contacts[0].distanceKm = 820.0;
    contacts[1].distanceKm = 640.0;
    contacts[2].distanceKm = 990.0;
    contacts[3].distanceKm = 530.0;
    contacts[4].distanceKm = 420.0;

    contacts[0].hostile = false;
    contacts[1].requiresAttention = true;
    contacts[2].hostile = true;

    switch (currentScenarioIndex)
    {
        case 0:
            contacts[0].signature = 0.78;
            contacts[2].signature = 0.88;
            break;
        case 1:
            contacts[1].signature = 1.05;
            contacts[2].signature = 0.78;
            break;
        case 2:
            contacts[2].signature = 1.45;
            contacts[2].distanceKm = 940.0;
            break;
        case 3:
            contacts[0].signature = 0.98;
            contacts[3].signature = 0.72;
            break;
        case 4:
            contacts[3].signature = 0.82;
            contacts[1].signature = 0.70;
            break;
        default:
            break;
    }

    addLogLine ("New watch: " + currentObjective);
    updateNotebookSummary();
    ++shiftIndex;
}

void MainComponent::updateNotebookSummary()
{
    int pinnedCount = 0;
    int flaggedCount = 0;
    StationNotebookEntry* mostRepeated = nullptr;

    for (auto& entry : notebookEntries)
    {
        if (entry.pinned)
            ++pinnedCount;

        if (entry.flagged)
            ++flaggedCount;

        if (entry.repeatCount > 1 && (mostRepeated == nullptr || entry.repeatCount > mostRepeated->repeatCount))
            mostRepeated = &entry;
    }

    if (pinnedCount == 0 && flaggedCount == 0 && mostRepeated == nullptr)
    {
        notebookSummary = "Notebook clear";
        return;
    }

    notebookSummary = "Marks " + juce::String (pinnedCount) + "  //  Suspects " + juce::String (flaggedCount);

    if (mostRepeated != nullptr)
        notebookSummary << "  //  Repeat " << mostRepeated->name << " x" << juce::String (mostRepeated->repeatCount);
}

void MainComponent::updateTelephone (double dtSeconds)
{
    const auto scenarioElapsed = std::fmod (simulationTimeSeconds, 95.0);

    if (outboundCooldown > 0.0)
        outboundCooldown = std::max (0.0, outboundCooldown - dtSeconds);

    if (outboundCallActive)
    {
        outboundResponseTimer -= dtSeconds;

        if (outboundResponseTimer <= 0.0)
        {
            outboundCallActive = false;

            if (phoneCaller.containsIgnoreCase ("Command"))
            {
                phoneStatus = "Command return";
                phoneTranscript = decodedSummary.containsIgnoreCase ("TEST LAUNCH")
                                    ? "Command return. Matching traffic and a fast polar track justify a faster move to the red board."
                                    : "Command return. Hold amber unless the scope hardens. Radio traffic alone will not move their board.";
                outboundStatus = "Command return logged";
                triggerPhoneClip (decodedSummary.containsIgnoreCase ("TEST LAUNCH") ? "outbound_command_red"
                                                                                    : "outbound_command_hold");
                addLogLine ("Command return logged.");
            }
            else
            {
                phoneStatus = "Kilo return";
                phoneTranscript = tunedTranscript.contains("?")
                                    ? "Kilo return. Their copy broke up as well. Final groups remain soft."
                                    : "Kilo return. Similar burst copied off-axis. Multipath present on the tail group.";
                outboundStatus = "Kilo return logged";
                triggerPhoneClip (tunedTranscript.contains("?") ? "outbound_kilo_soft"
                                                                 : "outbound_kilo_clear");
                addLogLine ("Kilo return logged.");
            }
        }
    }

    if (phoneAnswered && juce::isPositiveAndBelow (activeCallIndex, (int) phoneQueue.size()))
    {
        auto& call = phoneQueue[(size_t) activeCallIndex];
        activeCallProgress += dtSeconds;

        if (activeCallProgress >= call.duration)
        {
            phoneAnswered = false;
            call.resolved = true;
            phoneStatus = "Call logged";
            trafficSummary = call.summary;
            activePhoneBuffer = nullptr;
            activePhonePosition = 0.0;
            addLogLine ("Line traffic logged: " + call.summary);
            activeCallIndex = -1;
        }

        return;
    }

    for (int i = 0; i < (int) phoneQueue.size(); ++i)
    {
        auto& call = phoneQueue[(size_t) i];

        if (call.resolved || call.answered)
            continue;

        if (scenarioElapsed >= call.triggerTime && scenarioElapsed <= call.triggerTime + 8.0)
        {
            activeCallIndex = i;
            phoneRinging = true;
            phoneCaller = call.caller;
            phoneStatus = "Incoming ring from " + call.caller;
            phoneTranscript = call.summary;
            return;
        }

        if (scenarioElapsed > call.triggerTime + 8.0)
            call.resolved = true;
    }

    phoneRinging = false;

    if (! phoneAnswered)
    {
        phoneCaller = "No exchange traffic";
        phoneStatus = "Line idle";
        phoneTranscript = outboundCallActive ? phoneTranscript : "Circuit open";
        activeCallIndex = -1;
    }
}

void MainComponent::loadVoiceAssets()
{
    voiceBanks.clear();

    const auto assetsDir = juce::File::getSpecialLocation (juce::File::currentExecutableFile)
                               .getParentDirectory()
                               .getSiblingFile ("Resources")
                               .getChildFile ("Assets")
                               .getChildFile ("voices");

    for (const auto& station : stations)
    {
        StationVoiceBank bank;
        bank.key = station.key;

        const auto stationDir = assetsDir.getChildFile (station.key);

        for (int digit = 0; digit < 10; ++digit)
        {
            const auto wav = stationDir.getChildFile (juce::String (digit) + ".wav");

            if (! wav.existsAsFile())
                continue;

            std::unique_ptr<juce::AudioFormatReader> reader (audioFormatManager.createReaderFor (wav));

            if (reader == nullptr)
                continue;

            bank.sampleRate = (int) reader->sampleRate;
            bank.digits[(size_t) digit].setSize (1, (int) reader->lengthInSamples);
            reader->read (&bank.digits[(size_t) digit], 0, (int) reader->lengthInSamples, 0, true, false);
            bank.loaded = true;
        }

        voiceBanks.push_back (std::move (bank));
    }
}

void MainComponent::loadPhoneVoiceAssets()
{
    phoneVoiceClips.clear();

    const auto assetsDir = juce::File::getSpecialLocation (juce::File::currentExecutableFile)
                               .getParentDirectory()
                               .getSiblingFile ("Resources")
                               .getChildFile ("Assets")
                               .getChildFile ("phone");

    for (const auto& key : { juce::String ("norad_relay"),
                             juce::String ("weather_desk"),
                             juce::String ("sector_command"),
                             juce::String ("listening_post_kilo"),
                             juce::String ("outbound_command_red"),
                             juce::String ("outbound_command_hold"),
                             juce::String ("outbound_kilo_soft"),
                             juce::String ("outbound_kilo_clear") })
    {
        const auto wav = assetsDir.getChildFile (key + ".wav");

        if (! wav.existsAsFile())
            continue;

        std::unique_ptr<juce::AudioFormatReader> reader (audioFormatManager.createReaderFor (wav));

        if (reader == nullptr)
            continue;

        PhoneVoiceClip clip;
        clip.key = key;
        clip.sampleRate = (int) reader->sampleRate;
        clip.buffer.setSize (1, (int) reader->lengthInSamples);
        reader->read (&clip.buffer, 0, (int) reader->lengthInSamples, 0, true, false);
        clip.loaded = true;
        phoneVoiceClips.push_back (std::move (clip));
    }
}

void MainComponent::triggerStationDigit (const juce::String& stationKey, int digit, double playbackRate, float gain)
{
    for (const auto& bank : voiceBanks)
    {
        if (bank.key != stationKey || ! bank.loaded)
            continue;

        const auto& buffer = bank.digits[(size_t) juce::jlimit (0, 9, digit)];

        if (buffer.getNumSamples() <= 0)
            return;

        activeVoiceBuffer = &buffer;
        activeVoicePosition = 0.0;
        activeVoicePlaybackRate = playbackRate;
        activeVoiceGain = gain;
        activeVoiceSampleRate = bank.sampleRate;
        return;
    }
}

void MainComponent::triggerPhoneClip (const juce::String& clipKey)
{
    for (const auto& clip : phoneVoiceClips)
    {
        if (clip.key != clipKey || ! clip.loaded)
            continue;

        activePhoneBuffer = &clip.buffer;
        activePhoneSampleRate = clip.sampleRate;
        activePhonePosition = 0.0;
        activePhoneGain = 0.65f;
        phoneLowpassState = 0.0f;
        phoneHighpassState = 0.0f;
        phoneHighpassInputState = 0.0f;
        return;
    }
}

void MainComponent::addLogLine (const juce::String& line)
{
    const auto stamp = juce::String ((int) std::floor (simulationTimeSeconds / 60.0)).paddedLeft ('0', 2)
                     + ":" + juce::String ((int) std::floor (std::fmod (simulationTimeSeconds, 60.0))).paddedLeft ('0', 2);

    eventLog.push_back (stamp + "  " + line);

    if (eventLog.size() > 12)
        eventLog.erase (eventLog.begin());
}

void MainComponent::paintRadar (juce::Graphics& g, juce::Rectangle<int> area)
{
    drawVectorPanel (g, area, 14.0f);
    tintPanel (g, area, overlayGreen (0.080f), 14.0f);

    auto inner = area.reduced (18);
    auto dialArea = inner.removeFromTop (inner.getHeight() - 128);
    auto listArea = inner;

    const auto radius = (float) std::min (dialArea.getWidth(), dialArea.getHeight()) * 0.45f;
    const auto centre = dialArea.toFloat().getCentre();
    const auto aura = 0.5f + 0.5f * std::sin ((float) (simulationTimeSeconds * 0.9));
    const auto phaseGlow = 0.5f + 0.5f * std::sin ((float) (simulationTimeSeconds * 1.8));

    juce::ColourGradient crtGlow (juce::Colour (0xff082812), centre.x, centre.y,
                                  juce::Colour (0xff010201), centre.x, dialArea.getBottom(),
                                  true);
    crtGlow.addColour (0.56, juce::Colour (0xff041008));
    g.setGradientFill (crtGlow);
    g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

    juce::ColourGradient halo (juce::Colour::fromFloatRGBA (0.20f + 0.18f * phaseGlow, 1.0f, 0.60f + 0.20f * aura, 0.22f + 0.12f * aura),
                               centre.x, centre.y,
                               juce::Colour::fromFloatRGBA (0.04f, 0.08f, 0.03f, 0.0f),
                               centre.x + radius, centre.y + radius, true);
    halo.addColour (0.25, juce::Colour::fromFloatRGBA (0.14f, 0.42f, 1.0f, 0.14f));
    halo.addColour (0.45, juce::Colour::fromFloatRGBA (0.10f, 0.90f, 0.42f, 0.20f));
    halo.addColour (0.68, juce::Colour::fromFloatRGBA (1.0f, 0.56f, 0.12f, 0.10f));
    g.setGradientFill (halo);
    g.fillEllipse (centre.x - radius * 1.20f, centre.y - radius * 1.20f, radius * 2.40f, radius * 2.40f);

    g.setColour (phosphor (0.08f));
    for (int y = dialArea.getY(); y < dialArea.getBottom(); y += 4)
        g.fillRect (dialArea.getX(), y, dialArea.getWidth(), 1);

    g.setColour (phosphor (0.15f));
    for (int ring = 1; ring <= 5; ++ring)
    {
        const auto rr = radius * ring / 5.0f;
        g.drawEllipse (centre.x - rr, centre.y - rr, rr * 2.0f, rr * 2.0f, 1.0f);
    }

    for (int angle = 0; angle < 360; angle += 30)
    {
        const auto radians = juce::degreesToRadians ((float) angle - 90.0f);
        const juce::Point<float> end { centre.x + std::cos (radians) * radius, centre.y + std::sin (radians) * radius };
        g.drawLine ({ centre, end }, 1.0f);
    }

    const auto sweepRadians = juce::degreesToRadians ((float) sweepBearingDegrees - 90.0f);
    juce::Path sweep;
    sweep.startNewSubPath (centre);
    sweep.lineTo ({ centre.x + std::cos (sweepRadians - 0.055f) * radius, centre.y + std::sin (sweepRadians - 0.055f) * radius });
    sweep.lineTo ({ centre.x + std::cos (sweepRadians + 0.055f) * radius, centre.y + std::sin (sweepRadians + 0.055f) * radius });
    sweep.closeSubPath();
    g.setColour (phosphor (0.17f));
    g.fillPath (sweep);

    g.setColour (juce::Colour::fromFloatRGBA (0.50f, 0.92f, 1.0f, 0.18f));
    g.drawLine ({ centre, { centre.x + std::cos (sweepRadians) * radius, centre.y + std::sin (sweepRadians) * radius } }, 9.0f);
    g.setColour (juce::Colour::fromFloatRGBA (1.0f, 0.88f, 0.62f, 0.18f));
    g.drawLine ({ centre, { centre.x + std::cos (sweepRadians) * radius, centre.y + std::sin (sweepRadians) * radius } }, 6.0f);
    g.setColour (phosphor (0.90f));
    g.drawLine ({ centre, { centre.x + std::cos (sweepRadians) * radius, centre.y + std::sin (sweepRadians) * radius } }, 2.1f);

    for (const auto& contact : contacts)
    {
        const auto age = simulationTimeSeconds - contact.lastSeen;

        if (age > 7.5)
            continue;

        const auto alpha = (float) juce::jlimit (0.0, 1.0, 1.0 - age / 7.5);
        const auto rr = (float) juce::jmap (contact.distanceKm, 0.0, 1000.0, 0.0, (double) radius);
        const auto radians = juce::degreesToRadians ((float) contact.bearingDegrees - 90.0f);
        const auto point = juce::Point<float> { centre.x + std::cos (radians) * rr, centre.y + std::sin (radians) * rr };

        g.setColour (juce::Colour::fromFloatRGBA (contact.hostile ? 1.0f : 0.62f,
                                                  contact.hostile ? 0.25f : 1.0f,
                                                  contact.hostile ? 0.35f : 0.82f,
                                                  alpha * 0.22f));
        g.fillEllipse (juce::Rectangle<float> (28.0f, 28.0f).withCentre (point));
        g.setColour (juce::Colour::fromFloatRGBA (contact.hostile ? 1.0f : 0.30f,
                                                  contact.hostile ? 0.52f : 0.72f,
                                                  contact.hostile ? 0.18f : 1.0f,
                                                  alpha * 0.14f));
        g.fillEllipse (juce::Rectangle<float> (20.0f, 20.0f).withCentre (point));
        g.setColour (contact.hostile ? bunkerRed (alpha) : phosphor (0.35f + 0.5f * alpha));
        g.fillEllipse (juce::Rectangle<float> (8.0f, 8.0f).withCentre (point));
        g.drawFittedText (contact.label, juce::Rectangle<int> ((int) point.x + 9, (int) point.y - 10, 120, 18),
                          juce::Justification::left, 1);
    }

    drawVectorPanel (g, listArea, 10.0f);
    radarReturnStripBounds = listArea;
    auto listInner = listArea.reduced (14, 10);
    g.setColour (phosphor (0.88f));
    g.setFont (juce::FontOptions (18.0f, juce::Font::bold));
    g.drawText ("RETURN STRIP", listInner.removeFromTop (20), juce::Justification::centredLeft);

    g.setFont (juce::FontOptions (14.0f));
    g.setColour (phosphor (0.78f));

    auto bodyArea = listInner;
    const int rowHeight = 24;
    const int visibleRows = juce::jmax (1, bodyArea.getHeight() / rowHeight);
    const int maxScroll = juce::jmax (0, (int) radarBlips.size() - visibleRows);
    radarReturnScrollOffset = juce::jlimit (0, maxScroll, radarReturnScrollOffset);

    auto logArea = bodyArea;
    auto scrollbarArea = logArea.removeFromRight (visibleRows < (int) radarBlips.size() ? 10 : 0);

    if (! scrollbarArea.isEmpty())
    {
        g.setColour (phosphor (0.10f));
        g.fillRoundedRectangle (scrollbarArea.toFloat(), 4.0f);

        const auto thumbHeight = juce::jmax (22,
                                             (int) std::round ((float) scrollbarArea.getHeight()
                                                               * ((float) visibleRows / (float) juce::jmax (1, (int) radarBlips.size()))));
        const auto thumbTravel = juce::jmax (0, scrollbarArea.getHeight() - thumbHeight);
        const auto thumbY = scrollbarArea.getY()
                          + (maxScroll > 0 ? (int) std::round ((float) thumbTravel
                                                               * ((float) radarReturnScrollOffset / (float) maxScroll))
                                           : 0);
        g.setColour (phosphor (0.40f));
        g.fillRoundedRectangle ((juce::Rectangle<int> (scrollbarArea.getX(), thumbY, scrollbarArea.getWidth(), thumbHeight)
                                    .reduced (2, 1)).toFloat(), 3.0f);
    }

    if (radarBlips.empty())
    {
        g.drawText ("No fresh echoes.", logArea, juce::Justification::centredLeft, true);
    }
    else
    {
        const int startIndex = juce::jmax (0, (int) radarBlips.size() - visibleRows - radarReturnScrollOffset);
        const int endIndex = juce::jmin ((int) radarBlips.size(), startIndex + visibleRows);

        for (int i = startIndex; i < endIndex; ++i)
            g.drawText (radarBlips[(size_t) i], logArea.removeFromTop (rowHeight - 2), juce::Justification::centredLeft, true);
    }
}

void MainComponent::paintShortwave (juce::Graphics& g, juce::Rectangle<int> area)
{
    drawVectorPanel (g, area, 14.0f);
    tintPanel (g, area, overlayAmber (0.095f), 14.0f);
    const auto bandMin = (float) getBandMinFrequency();
    const auto bandMax = (float) getBandMaxFrequency();
    const auto bandLabel = getBandLabel();

    auto inner = area.reduced (18, 14);
    auto featureArea = inner.removeFromTop (40);
    inner.removeFromTop (10);
    auto meterArea = inner.removeFromTop (42);
    inner.removeFromTop (10);
    auto spectrumArea = inner.removeFromTop (196);
    inner.removeFromTop (10);
    auto controlsArea = inner;

    drawVectorPanel (g, featureArea, 10.0f);
    drawVectorPanel (g, meterArea, 10.0f);
    drawVectorPanel (g, spectrumArea, 10.0f);

    auto featureInner = featureArea.reduced (14, 8);
    featureInner.removeFromTop (2);
    g.setColour (juce::Colours::white.withAlpha (0.82f));
    g.setFont (juce::FontOptions (13.0f));
    auto featureLine = stationFeatureSummary + "  //  " + relayFeatureSummary;

    if (debugInternetRelaySolo)
        featureLine << "  //  RELAY SOLO";

    g.drawFittedText (featureLine, featureInner.removeFromTop (16), juce::Justification::centredLeft, 1);

    auto meterInner = meterArea.reduced (14, 8);
    const int barHeight = 14;
    const int stackHeight = barHeight;
    auto stackArea = juce::Rectangle<int> (meterInner.getX(),
                                           meterInner.getY() + (meterInner.getHeight() - stackHeight) / 2,
                                           meterInner.getWidth(),
                                           stackHeight);
    auto bar = stackArea.removeFromTop (barHeight).reduced (2, 0);
    g.setColour (juce::Colour (0xff020302));
    g.fillRoundedRectangle (bar.toFloat(), 6.0f);
    g.setColour (phosphor (0.98f));
    g.fillRoundedRectangle (bar.withWidth ((int) std::round (bar.getWidth() * currentSignalStrength)).toFloat(), 6.0f);

    auto plotArea = spectrumArea.reduced (10, 6);
    auto footerArea = plotArea.removeFromBottom (18);
    const auto reducedPlotHeight = (int) std::round ((double) plotArea.getHeight() * 0.95);
    plotArea = juce::Rectangle<int> (plotArea.getX(), plotArea.getY(), plotArea.getWidth(), reducedPlotHeight);
    const auto spectrumPulse = 0.5f + 0.5f * std::sin ((float) (simulationTimeSeconds * 1.4));
    const auto chroma = 0.5f + 0.5f * std::sin ((float) (simulationTimeSeconds * 2.1));

    g.setColour (juce::Colours::white.withAlpha (0.05f));
    g.fillRoundedRectangle (plotArea.toFloat(), 6.0f);
    juce::ColourGradient spectrumWash (juce::Colour::fromFloatRGBA (0.10f, 0.28f, 0.30f + 0.12f * spectrumPulse, 0.20f),
                                       (float) plotArea.getX(), (float) plotArea.getY(),
                                       juce::Colour::fromFloatRGBA (0.36f, 0.10f + 0.10f * chroma, 0.18f, 0.18f),
                                       (float) plotArea.getRight(), (float) plotArea.getBottom(), false);
    spectrumWash.addColour (0.25, juce::Colour::fromFloatRGBA (0.22f, 0.12f, 0.82f, 0.12f));
    spectrumWash.addColour (0.5, juce::Colour::fromFloatRGBA (0.42f, 0.26f, 0.06f, 0.16f));
    spectrumWash.addColour (0.76, juce::Colour::fromFloatRGBA (0.08f, 0.62f, 0.44f, 0.12f));
    g.setGradientFill (spectrumWash);
    g.fillRoundedRectangle (plotArea.toFloat(), 6.0f);
    g.setColour (phosphor (0.08f));

    for (int y = 0; y < 4; ++y)
    {
        const auto yy = juce::jmap (y / 3.0f, (float) plotArea.getBottom(), (float) plotArea.getY());
        g.drawHorizontalLine ((int) yy, (float) plotArea.getX(), (float) plotArea.getRight());
    }

    if (currentRadioBand == RadioBand::shortwave)
    {
        for (int mhz = 3; mhz <= 18; mhz += 3)
        {
            const auto x = juce::jmap ((float) mhz, bandMin, bandMax, (float) plotArea.getX(), (float) plotArea.getRight());
            g.drawVerticalLine ((int) x, (float) plotArea.getY(), (float) plotArea.getBottom());
        }
    }
    else if (currentRadioBand == RadioBand::am)
    {
        for (int khz = 600; khz <= 1600; khz += 200)
        {
            const auto x = juce::jmap ((float) khz, bandMin, bandMax, (float) plotArea.getX(), (float) plotArea.getRight());
            g.drawVerticalLine ((int) x, (float) plotArea.getY(), (float) plotArea.getBottom());
        }
    }
    else
    {
        for (int mhz = 88; mhz <= 108; mhz += 4)
        {
            const auto x = juce::jmap ((float) mhz, bandMin, bandMax, (float) plotArea.getX(), (float) plotArea.getRight());
            g.drawVerticalLine ((int) x, (float) plotArea.getY(), (float) plotArea.getBottom());
        }
    }

    juce::Path noiseFloor;
    const auto width = juce::jmax (1, plotArea.getWidth());

    for (int px = 0; px < width; ++px)
    {
        const auto norm = width > 1 ? (float) px / (float) (width - 1) : 0.0f;
        const auto freq = juce::jmap (norm, bandMin, bandMax);
        auto amp = 0.08f
                 + 0.05f * std::sin ((float) (simulationTimeSeconds * 0.7 + freq * 1.6))
                 + 0.04f * std::sin ((float) (simulationTimeSeconds * 1.9 + freq * 0.55))
                 + (float) currentStaticLevel * 0.28f;

        for (const auto& station : stations)
        {
            if (currentRadioBand != RadioBand::shortwave)
                continue;

            const auto liveFrequency = (float) (station.baseFrequencyMHz
                                     + std::sin (simulationTimeSeconds * 0.05 + station.driftPhase) * station.driftMHz);
            const auto distance = std::abs (freq - liveFrequency);
            const auto widthScale = station.morseStyle ? 0.10f : 0.18f;
            const auto gaussian = std::exp (-distance * distance / (2.0f * widthScale * widthScale));
            const auto activity = station.active ? 1.0f : 0.35f;
            amp += gaussian * activity * (0.12f + (float) station.memoryTrust * 0.18f);
        }

        {
            const juce::SpinLock::ScopedLockType lock (internetRelayLock);

            for (const auto& relay : internetRelays)
            {
                if (relay.band != currentRadioBand || ! relay.loaded)
                    continue;

                const auto distance = std::abs (freq - (float) relay.spectralFrequencyMHz);
                const auto widthScale = (float) relay.spectralWidthMHz;
                const auto shoulder = std::exp (-distance * distance / (2.0f * widthScale * widthScale));
                amp += shoulder * (0.18f + relay.gain * 0.65f);
            }
        }

        if (std::abs (freq - (float) tunedFrequency) < 0.05f)
            amp += 0.10f;

        amp = juce::jlimit (0.05f, 0.96f, amp);
        const auto x = (float) plotArea.getX() + (float) px;
        const auto y = juce::jmap (amp, 0.0f, 1.0f, (float) plotArea.getBottom() - 2.0f, (float) plotArea.getY() + 6.0f);

        if (px == 0)
            noiseFloor.startNewSubPath (x, y);
        else
            noiseFloor.lineTo (x, y);
    }

    g.setColour (juce::Colour::fromFloatRGBA (1.0f, 0.36f + 0.18f * chroma, 0.90f, 0.18f));
    g.strokePath (noiseFloor, juce::PathStrokeType (10.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (juce::Colour::fromFloatRGBA (1.0f, 0.78f, 0.22f, 0.28f));
    g.strokePath (noiseFloor, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (juce::Colour::fromFloatRGBA (1.0f, 0.54f + 0.18f * spectrumPulse, 0.12f, 0.98f));
    g.strokePath (noiseFloor, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    for (const auto& station : stations)
    {
        if (currentRadioBand != RadioBand::shortwave)
            continue;

        const auto liveFrequency = (float) (station.baseFrequencyMHz
                                 + std::sin (simulationTimeSeconds * 0.05 + station.driftPhase) * station.driftMHz);
        const auto x = juce::jmap (liveFrequency, bandMin, bandMax, (float) plotArea.getX(), (float) plotArea.getRight());
        const auto peakHeight = station.active ? 0.72f : 0.38f;
        g.setColour (juce::Colour::fromFloatRGBA (1.0f, 1.0f, 1.0f, station.active ? 0.22f : 0.08f));
        g.drawVerticalLine ((int) x,
                            juce::jmap (peakHeight, 0.0f, 1.0f, (float) plotArea.getBottom(), (float) plotArea.getY() + 8.0f),
                            (float) plotArea.getBottom());
        g.setColour (station.faction == "friendly" ? overlayGreen (0.85f)
                     : station.faction == "rival" ? bunkerRed (0.80f)
                                                  : phosphor (0.80f));
        g.drawVerticalLine ((int) x,
                            juce::jmap (peakHeight, 0.0f, 1.0f, (float) plotArea.getBottom(), (float) plotArea.getY() + 8.0f),
                            (float) plotArea.getBottom());
    }

    {
        const juce::SpinLock::ScopedLockType lock (internetRelayLock);

        for (const auto& relay : internetRelays)
        {
            if (relay.band != currentRadioBand)
                continue;

            const auto centreX = juce::jmap ((float) relay.spectralFrequencyMHz, bandMin, bandMax, (float) plotArea.getX(), (float) plotArea.getRight());
            const auto halfWidth = juce::jmax (6.0f, (float) plotArea.getWidth() * ((float) relay.spectralWidthMHz / (bandMax - bandMin)));
            auto relayBand = juce::Rectangle<float> (centreX - halfWidth,
                                                     (float) plotArea.getY() + 18.0f,
                                                     halfWidth * 2.0f,
                                                     (float) plotArea.getHeight() - 34.0f);
            g.setColour (juce::Colour::fromFloatRGBA (0.70f, 0.26f + 0.18f * spectrumPulse, 1.0f, relay.active ? 0.16f : 0.06f));
            g.fillRoundedRectangle (relayBand.expanded (10.0f, 6.0f), 8.0f);
            g.setColour (juce::Colour::fromFloatRGBA (0.16f, 1.0f, 0.82f, relay.active ? 0.10f : 0.03f));
            g.fillRoundedRectangle (relayBand.expanded (4.0f, 2.0f), 6.0f);
            g.setColour (relay.active ? (relay.loaded ? overlayBlue (0.18f) : overlayBlue (0.08f))
                                      : overlayBlue (0.04f));
            g.fillRoundedRectangle (relayBand, 4.0f);
            g.setColour (overlayBlue (relay.active ? (relay.loaded ? 0.78f : 0.38f)
                                                   : 0.18f));
            g.drawRoundedRectangle (relayBand, 4.0f, 1.0f);
            g.drawFittedText (relay.callSign,
                              relayBand.getSmallestIntegerContainer().removeFromTop (14),
                              juce::Justification::centred, 1);
        }
    }

    const auto tunedX = juce::jmap ((float) tunedFrequency, bandMin, bandMax, (float) plotArea.getX(), (float) plotArea.getRight());
    g.setColour (phosphor (0.96f));
    g.drawVerticalLine ((int) tunedX, (float) plotArea.getY(), (float) plotArea.getBottom());
    g.drawText (juce::String ((int) std::round (bandMin)), footerArea.removeFromLeft (42), juce::Justification::centredLeft);
    g.drawText (juce::String ((int) std::round (bandMax)) + " " + (currentRadioBand == RadioBand::am ? "kHz" : "Mc"),
                footerArea.removeFromRight (72), juce::Justification::centredRight);
    g.drawFittedText ("tuned " + juce::String (tunedFrequency, currentRadioBand == RadioBand::am ? 0 : 2)
                    + " " + (currentRadioBand == RadioBand::am ? "kHz" : "Mc"),
                      footerArea, juce::Justification::centred, 1);

    drawVectorPanel (g, controlsArea, 10.0f);
    auto controlInner = controlsArea.reduced (10, 10);
    auto bandRow = controlInner.removeFromTop (22);
    drawPixelButton (g, bandRow.removeFromLeft (44), radioPoweredOn ? "ON" : "OFF", radioPoweredOn ? overlayGreen (0.95f) : bunkerRed (0.90f));
    bandRow.removeFromLeft (6);
    drawPixelButton (g, bandRow.removeFromLeft (bandRow.proportionOfWidth (0.32f)), "SW", currentRadioBand == RadioBand::shortwave ? overlayAmber (0.95f) : phosphor (0.40f));
    bandRow.removeFromLeft (6);
    drawPixelButton (g, bandRow.removeFromLeft (bandRow.proportionOfWidth (0.47f)), "AM", currentRadioBand == RadioBand::am ? overlayAmber (0.95f) : phosphor (0.40f));
    bandRow.removeFromLeft (6);
    drawPixelButton (g, bandRow, "FM", currentRadioBand == RadioBand::fm ? overlayAmber (0.95f) : phosphor (0.40f));
    controlInner.removeFromTop (6);
    drawPixelSlider (g, controlInner.removeFromTop (28), "BAND",
                     (tunedFrequency - getBandMinFrequency()) / (getBandMaxFrequency() - getBandMinFrequency()),
                     juce::String (tunedFrequency, currentRadioBand == RadioBand::am ? 0 : 2), overlayBlue (0.95f));
    controlInner.removeFromTop (6);
    drawPixelSlider (g, controlInner.removeFromTop (28), "GAIN", receiverGain,
                     juce::String (receiverGain, 2), overlayGreen (0.95f));
    controlInner.removeFromTop (8);

    auto rowOne = controlInner.removeFromTop (22);
    drawPixelButton (g, rowOne.removeFromLeft (rowOne.proportionOfWidth (0.32f)), "STBY", overlayGreen (0.95f));
    rowOne.removeFromLeft (6);
    drawPixelButton (g, rowOne.removeFromLeft (rowOne.proportionOfWidth (0.47f)), "AMBR", overlayAmber (0.95f));
    rowOne.removeFromLeft (6);
    drawPixelButton (g, rowOne, "RED", bunkerRed (0.95f));

    controlInner.removeFromTop (6);
    auto rowTwo = controlInner.removeFromTop (22);
    drawPixelButton (g, rowTwo.removeFromLeft (rowTwo.proportionOfWidth (0.48f)), "MARK", overlayBlue (0.95f));
    rowTwo.removeFromLeft (6);
    drawPixelButton (g, rowTwo, "FLAG", overlayRed (0.95f));

    controlInner.removeFromTop (6);
    auto rowThree = controlInner.removeFromTop (22);
    drawPixelButton (g, rowThree.removeFromLeft (rowThree.proportionOfWidth (0.32f)), "ANS", overlayBlue (0.95f));
    rowThree.removeFromLeft (6);
    drawPixelButton (g, rowThree.removeFromLeft (rowThree.proportionOfWidth (0.47f)), "CMD", overlayAmber (0.95f));
    rowThree.removeFromLeft (6);
    drawPixelButton (g, rowThree, "KILO", overlayGreen (0.95f));
}

void MainComponent::paintIntel (juce::Graphics& g, juce::Rectangle<int> area)
{
    drawVectorPanel (g, area, 12.0f);
    tintPanel (g, area, overlayAmber (0.075f), 12.0f);

    auto inner = area.reduced (16, 14);
    auto topRow = inner.removeFromTop (108);
    inner.removeFromTop (10);
    auto notebookArea = inner.removeFromTop (140);
    inner.removeFromTop (10);
    auto logs = inner;

    auto padArea = topRow.removeFromLeft (topRow.proportionOfWidth (0.46f));
    topRow.removeFromLeft (8);
    auto copyArea = topRow;

    drawVectorPanel (g, padArea, 10.0f);
    drawVectorPanel (g, copyArea, 10.0f);
    drawVectorPanel (g, notebookArea, 10.0f);
    drawVectorPanel (g, logs, 10.0f);

    auto padInner = padArea.reduced (14, 10);
    g.setFont (juce::FontOptions (15.0f, juce::Font::bold));
    g.drawText ("Issue " + juce::String (dayIndex) + "  pad " + groupDigits (dayPad), padInner.removeFromTop (20), juce::Justification::centredLeft);
    g.setFont (juce::FontOptions (14.0f));
    g.drawText ("Sheet " + decodedSummary, padInner.removeFromTop (22), juce::Justification::topLeft, true);
    g.drawText ("Read " + trafficSummary, padInner.removeFromTop (22), juce::Justification::topLeft, true);
    g.drawText ("Board " + outcomeBanner, padInner, juce::Justification::topLeft, true);

    auto copyInner = copyArea.reduced (14, 10);
    g.setColour (phosphor (0.84f));
    g.setFont (juce::FontOptions (17.0f, juce::Font::bold));
    g.drawText ("COPY SHEET", copyInner.removeFromTop (20), juce::Justification::centredLeft);
    g.setColour (juce::Colours::white.withAlpha (0.84f));
    g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
    g.drawFittedText (tunedStationName, copyInner.removeFromTop (18), juce::Justification::centredLeft, 1);
    g.setFont (juce::FontOptions (13.5f));
    g.drawFittedText (stationFlavor, copyInner.removeFromTop (30), juce::Justification::topLeft, 2);
    g.setColour (phosphor (0.98f));
    g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
    g.drawFittedText (tunedTranscript, copyInner.reduced (2, 2), juce::Justification::centred, 3);

    auto notebookInner = notebookArea.reduced (14, 10);
    g.setColour (phosphor (0.82f));
    g.setFont (juce::FontOptions (17.0f, juce::Font::bold));
    g.drawText ("FREQUENCY BOOK", notebookInner.removeFromTop (20), juce::Justification::centredLeft);
    g.setColour (juce::Colours::white.withAlpha (0.82f));
    g.setFont (juce::FontOptions (13.5f));
    g.drawText (notebookSummary, notebookInner.removeFromTop (18), juce::Justification::topLeft);
    notebookInner.removeFromTop (6);

    for (const auto& entry : notebookEntries)
    {
        if (! entry.pinned && ! entry.flagged && entry.repeatCount < 2)
            continue;

        juce::String line;
        line << (entry.pinned ? "[MARK] " : "")
             << (entry.flagged ? "[SUSPECT] " : "")
             << entry.name
             << "  "
             << juce::String (entry.pinnedFrequencyMHz, 2)
             << " Mc  "
             << entry.faction.toUpperCase();

        g.drawFittedText (line, notebookInner.removeFromTop (18), juce::Justification::centredLeft, 1);

        if (entry.latestDecoded.isNotEmpty())
        {
            juce::String detail = "last " + entry.latestDecoded;

            if (entry.repeatCount > 1)
                detail << "  x" << juce::String (entry.repeatCount);

            g.drawFittedText (detail, notebookInner.removeFromTop (16), juce::Justification::centredLeft, 1);
        }

        notebookInner.removeFromTop (4);

        if (notebookInner.getHeight() < 18)
            break;
    }

    auto logsInner = logs.reduced (14, 10);
    g.setColour (phosphor (0.82f));
    g.setFont (juce::FontOptions (17.0f, juce::Font::bold));
    g.drawText ("WATCH LOG", logsInner.removeFromTop (20), juce::Justification::centredLeft);
    g.setFont (juce::FontOptions (14.0f));

    for (const auto& line : eventLog)
        g.drawText (line, logsInner.removeFromTop (18), juce::Justification::topLeft);
}

void MainComponent::paintStatus (juce::Graphics& g, juce::Rectangle<int> area)
{
    drawVectorPanel (g, area, 12.0f);
    tintPanel (g, area, overlayRed (0.070f), 12.0f);

    auto inner = area.reduced (16, 14);

    const juce::String alertText = alertLevel == 0 ? "WHITE"
                                  : alertLevel == 1 ? "AMBER"
                                  : "RED";
    const auto alertColour = phosphor (alertLevel == 0 ? 0.58f : alertLevel == 1 ? 0.80f : 1.0f);

    g.setColour (vectrexBg());
    auto banner = inner.removeFromTop (58);
    g.fillRoundedRectangle (banner.toFloat(), 10.0f);
    g.setColour (phosphor (0.18f));
    g.drawRoundedRectangle (banner.toFloat(), 10.0f, 1.1f);
    auto bannerInner = banner.reduced (16, 10);
    g.setColour (alertColour);
    g.setFont (juce::FontOptions (28.0f, juce::Font::bold));
    g.drawText (alertText, bannerInner.removeFromLeft (140), juce::Justification::centredLeft);
    g.setColour (phosphor (0.78f));
    g.setFont (juce::FontOptions (14.0f));
    g.drawFittedText (shiftClockText + "   index " + juce::String (score), bannerInner, juce::Justification::centredRight, 1);

    inner.removeFromTop (10);
    g.setColour (vectrexBg());
    auto objectiveArea = inner.removeFromTop (88);
    g.fillRoundedRectangle (objectiveArea.toFloat(), 10.0f);
    g.setColour (phosphor (0.18f));
    g.drawRoundedRectangle (objectiveArea.toFloat(), 10.0f, 1.1f);
    auto objectiveInner = objectiveArea.reduced (14, 10);
    g.setColour (phosphor (0.82f));
    g.setFont (juce::FontOptions (16.0f, juce::Font::bold));
    g.drawText ("TASKING", objectiveInner.removeFromTop (18), juce::Justification::centredLeft);
    g.setColour (phosphor (0.76f));
    g.setFont (juce::FontOptions (14.0f));
    g.drawFittedText (currentObjective, objectiveInner.removeFromTop (42), juce::Justification::topLeft, 2);
    g.drawFittedText (bunkerStatus, objectiveInner, juce::Justification::topLeft, 2);

    inner.removeFromTop (10);
    auto scoreArea = inner.removeFromTop (78);
    g.setColour (vectrexBg());
    g.fillRoundedRectangle (scoreArea.toFloat(), 10.0f);
    g.setColour (phosphor (0.18f));
    g.drawRoundedRectangle (scoreArea.toFloat(), 10.0f, 1.1f);
    auto scoreInner = scoreArea.reduced (14, 10);
    g.setColour (shiftResolved ? phosphor (shiftWin ? 0.88f : 0.62f) : phosphor (0.82f));
    g.setFont (juce::FontOptions (16.0f, juce::Font::bold));
    g.drawText ("WATCH FILE", scoreInner.removeFromTop (18), juce::Justification::centredLeft);
    g.setFont (juce::FontOptions (14.0f));
    g.setColour (phosphor (0.76f));
    g.drawText ("clean watches " + juce::String (successfulShifts), scoreInner.removeFromTop (16), juce::Justification::topLeft);
    g.drawText ("bad watches " + juce::String (failedShifts), scoreInner.removeFromTop (16), juce::Justification::topLeft);
    g.drawText (shiftResolved ? "board settled" : "board live", scoreInner, juce::Justification::topLeft, true);

    inner.removeFromTop (10);
    g.setColour (vectrexBg());
    g.fillRoundedRectangle (inner.toFloat(), 10.0f);
    g.setColour (phosphor (0.18f));
    g.drawRoundedRectangle (inner.toFloat(), 10.0f, 1.1f);
    auto trackInner = inner.reduced (14, 10);
    g.setColour (phosphor (0.82f));
    g.setFont (juce::FontOptions (16.0f, juce::Font::bold));
    g.drawText ("TRACK FILE", trackInner.removeFromTop (18), juce::Justification::centredLeft);
    g.setFont (juce::FontOptions (14.0f));

    for (const auto& contact : contacts)
    {
        juce::String line;
        line << contact.label << "  "
             << juce::String ((int) std::round (contact.bearingDegrees)).paddedLeft ('0', 3)
             << " DEG  "
             << juce::String ((int) std::round (contact.distanceKm))
             << " KM  "
             << contact.kind;
        g.drawText (line, trackInner.removeFromTop (18), juce::Justification::topLeft);
    }
}

void MainComponent::paintTelephone (juce::Graphics& g, juce::Rectangle<int> area)
{
    drawVectorPanel (g, area, 12.0f);
    tintPanel (g, area, overlayBlue (0.075f), 12.0f);

    auto inner = area.reduced (16, 14);
    auto header = inner.removeFromTop (24);
    inner.removeFromTop (6);
    auto body = inner;

    g.setColour (phosphor (0.94f));
    g.setFont (juce::FontOptions (18.0f, juce::Font::bold));
    g.drawText ("FIELD PHONE", header, juce::Justification::centredLeft);

    auto left = body.removeFromLeft (body.proportionOfWidth (0.34f));
    auto right = body;

    drawVectorPanel (g, left, 10.0f);
    drawVectorPanel (g, right, 10.0f);

    auto handset = left.reduced (12, 14);
    g.setColour (phoneRinging ? phosphor (0.92f) : phosphor (0.35f));
    g.fillRoundedRectangle (handset.removeFromTop (20).toFloat(), 8.0f);
    handset.removeFromTop (10);
    g.fillEllipse (handset.removeFromTop (38).reduced (4).toFloat());
    handset.removeFromTop (8);
    g.fillRect (handset.removeFromTop (18).reduced (18, 0));
    handset.removeFromTop (8);
    g.fillEllipse (handset.removeFromTop (38).reduced (4).toFloat());

    g.setColour (phoneRinging ? amber (0.96f) : phosphor (0.72f));
    g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
    g.drawFittedText (phoneRinging ? "RINGING" : phoneAnswered ? "CONNECTED" : "IDLE",
                      left.removeFromBottom (22), juce::Justification::centred, 1);

    auto rightInner = right.reduced (12, 10);
    g.setColour (phosphor (0.82f));
    g.setFont (juce::FontOptions (15.0f, juce::Font::bold));
    g.drawFittedText (phoneCaller, rightInner.removeFromTop (18), juce::Justification::centredLeft, 1);
    g.setColour (phosphor (0.78f));
    g.setFont (juce::FontOptions (12.5f));
    g.drawFittedText (phoneStatus, rightInner.removeFromTop (17), juce::Justification::centredLeft, 1);
    g.drawFittedText (outboundStatus, rightInner.removeFromTop (17), juce::Justification::centredLeft, 1);
    rightInner.removeFromTop (6);
    auto answerArea = rightInner.removeFromBottom (42).reduced (2, 2);
    auto transcriptArea = rightInner;
    g.setFont (juce::FontOptions (11.5f));
    g.drawFittedText (phoneTranscript, transcriptArea, juce::Justification::topLeft, 8, 0.82f);

    const auto answerColour = phoneRinging ? amber (0.95f) : wireAccent().withAlpha (0.78f);
    drawPixelButton (g, answerArea, phoneRinging ? "ANSWER PHONE" : "LIFT HANDSET", answerColour);
    g.setColour (phoneRinging ? amber (0.82f) : phosphor (0.42f));
    g.drawRoundedRectangle (answerArea.toFloat().expanded (4.0f), 8.0f, phoneRinging ? 2.0f : 1.0f);
}

void MainComponent::paintRightView (juce::Graphics& g, juce::Rectangle<int> area)
{
    auto room = area.reduced (10);
    auto wall = room.removeFromTop ((int) std::round (area.getHeight() * 0.76));
    auto floor = room;

    g.setColour (juce::Colour (0xff0a1117));
    g.fillRoundedRectangle (wall.toFloat(), 16.0f);
    g.setColour (juce::Colours::black.withAlpha (0.28f));
    g.fillRoundedRectangle (floor.toFloat(), 12.0f);

    const auto wallMid = wall.getCentreX();
    g.setColour (overlayBlue (0.05f));
    g.fillRect (wall.removeFromLeft (wallMid - wall.getX() - 8));
    g.setColour (overlayAmber (0.03f));
    g.fillRect (wall);

    auto mainWall = area.reduced (34);
    auto upper = mainWall.removeFromTop ((int) std::round (mainWall.getHeight() * 0.72f));
    auto lower = mainWall;

    auto doorBay = upper.removeFromRight (upper.proportionOfWidth (0.42f));
    upper.removeFromRight (20);
    auto leftWall = upper;

    drawVectorPanel (g, leftWall, 16.0f);
    tintPanel (g, leftWall, overlayBlue (0.045f), 16.0f);
    auto leftInner = leftWall.reduced (24, 24);
    g.setColour (phosphor (0.10f));
    for (int y = leftInner.getY(); y < leftInner.getBottom(); y += 34)
        g.drawHorizontalLine (y, (float) leftInner.getX(), (float) leftInner.getRight());
    g.setColour (juce::Colours::white.withAlpha (0.35f));
    g.setFont (juce::FontOptions (18.0f, juce::Font::bold));
    g.drawText ("watch position", leftInner.removeFromTop (22), juce::Justification::centredLeft);
    leftInner.removeFromTop (14);
    g.setFont (juce::FontOptions (15.0f));
    g.drawFittedText ("Turn right for blast door access. Press , to return to the console.", leftInner.removeFromTop (42), juce::Justification::topLeft, 2);

    drawVectorPanel (g, doorBay, 18.0f);
    tintPanel (g, doorBay, overlayAmber (0.06f), 18.0f);
    auto doorFrame = doorBay.reduced (26, 22);
    auto lintel = doorFrame.removeFromTop (40);
    g.setColour (amber (0.88f));
    g.setFont (juce::FontOptions (24.0f, juce::Font::bold));
    g.drawText ("BULKHEAD", lintel, juce::Justification::centred);

    auto door = doorFrame.withTrimmedTop (8).reduced (16, 0);
    blastDoorBounds = door;
    auto opening = door.reduced (10, 10);
    juce::ColourGradient daylight (juce::Colour::fromFloatRGBA (0.66f, 0.86f, 1.0f, 1.0f), (float) opening.getCentreX(), (float) opening.getY(),
                                   juce::Colour::fromFloatRGBA (1.0f, 0.95f, 0.68f, 1.0f), (float) opening.getCentreX(), (float) opening.getBottom(), false);
    daylight.addColour (0.38, juce::Colour::fromFloatRGBA (0.78f, 0.90f, 1.0f, 1.0f));
    daylight.addColour (0.72, juce::Colour::fromFloatRGBA (0.92f, 0.86f, 0.58f, 1.0f));
    g.setGradientFill (daylight);
    g.fillRoundedRectangle (opening.toFloat(), 12.0f);
    g.setColour (juce::Colour::fromFloatRGBA (1.0f, 0.98f, 0.88f, 0.24f + 0.42f * (float) blastDoorOpenAmount));
    g.fillRoundedRectangle (opening.expanded (6, 6).toFloat(), 14.0f);
    g.setColour (juce::Colour::fromFloatRGBA (1.0f, 0.94f, 0.58f, 0.95f));
    g.fillEllipse ((float) opening.getRight() - 118.0f, (float) opening.getY() + 14.0f, 74.0f, 74.0f);
    g.setColour (juce::Colour::fromFloatRGBA (1.0f, 0.96f, 0.74f, 0.26f + 0.18f * (float) blastDoorOpenAmount));
    g.fillEllipse ((float) opening.getRight() - 162.0f, (float) opening.getY() - 8.0f, 160.0f, 160.0f);
    g.setColour (juce::Colour::fromFloatRGBA (0.95f, 0.98f, 1.0f, 0.60f));
    g.fillEllipse ((float) opening.getX() + 18.0f, (float) opening.getY() + 24.0f, 118.0f, 34.0f);
    g.fillEllipse ((float) opening.getX() + 84.0f, (float) opening.getY() + 20.0f, 92.0f, 28.0f);
    g.fillEllipse ((float) opening.getRight() - 178.0f, (float) opening.getY() + 38.0f, 126.0f, 38.0f);
    g.setColour (juce::Colour::fromFloatRGBA (0.52f, 0.76f, 0.40f, 0.98f));
    g.fillRect (opening.getX(), opening.getBottom() - 78, opening.getWidth(), 78);
    juce::Path farHill;
    farHill.startNewSubPath ((float) opening.getX(), (float) opening.getBottom() - 64.0f);
    farHill.quadraticTo ((float) opening.getX() + opening.getWidth() * 0.28f, (float) opening.getBottom() - 112.0f,
                         (float) opening.getX() + opening.getWidth() * 0.52f, (float) opening.getBottom() - 72.0f);
    farHill.quadraticTo ((float) opening.getX() + opening.getWidth() * 0.78f, (float) opening.getBottom() - 120.0f,
                         (float) opening.getRight(), (float) opening.getBottom() - 62.0f);
    farHill.lineTo ((float) opening.getRight(), (float) opening.getBottom());
    farHill.lineTo ((float) opening.getX(), (float) opening.getBottom());
    farHill.closeSubPath();
    g.setColour (juce::Colour::fromFloatRGBA (0.42f, 0.66f, 0.30f, 0.95f));
    g.fillPath (farHill);
    juce::Path nearField;
    nearField.startNewSubPath ((float) opening.getX(), (float) opening.getBottom() - 30.0f);
    nearField.quadraticTo ((float) opening.getX() + opening.getWidth() * 0.35f, (float) opening.getBottom() - 54.0f,
                           (float) opening.getX() + opening.getWidth() * 0.60f, (float) opening.getBottom() - 22.0f);
    nearField.quadraticTo ((float) opening.getX() + opening.getWidth() * 0.82f, (float) opening.getBottom() - 46.0f,
                           (float) opening.getRight(), (float) opening.getBottom() - 18.0f);
    nearField.lineTo ((float) opening.getRight(), (float) opening.getBottom());
    nearField.lineTo ((float) opening.getX(), (float) opening.getBottom());
    nearField.closeSubPath();
    g.setColour (juce::Colour::fromFloatRGBA (0.66f, 0.82f, 0.40f, 0.98f));
    g.fillPath (nearField);
    g.setColour (juce::Colour::fromFloatRGBA (0.34f, 0.24f, 0.12f, 0.92f));
    g.fillRect (opening.getX() + 54, opening.getBottom() - 88, 8, 44);
    g.fillRect (opening.getX() + 184, opening.getBottom() - 98, 9, 52);
    g.setColour (juce::Colour::fromFloatRGBA (0.30f, 0.58f, 0.24f, 0.94f));
    g.fillEllipse ((float) opening.getX() + 34.0f, (float) opening.getBottom() - 112.0f, 48.0f, 34.0f);
    g.fillEllipse ((float) opening.getX() + 164.0f, (float) opening.getBottom() - 126.0f, 56.0f, 40.0f);
    g.fillEllipse ((float) opening.getX() + 176.0f, (float) opening.getBottom() - 112.0f, 44.0f, 28.0f);
    juce::Path road;
    road.startNewSubPath ((float) opening.getX() + opening.getWidth() * 0.46f, (float) opening.getBottom() - 18.0f);
    road.quadraticTo ((float) opening.getX() + opening.getWidth() * 0.56f, (float) opening.getBottom() - 62.0f,
                      (float) opening.getX() + opening.getWidth() * 0.70f, (float) opening.getBottom() - 84.0f);
    g.setColour (juce::Colour::fromFloatRGBA (0.78f, 0.70f, 0.46f, 0.88f));
    g.strokePath (road, juce::PathStrokeType (12.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    auto slidingDoor = door;
    slidingDoor.setX (door.getX() + (int) std::round ((double) door.getWidth() * blastDoorOpenAmount));
    slidingDoor.setWidth (juce::jmax (28, door.getRight() - slidingDoor.getX()));
    g.setColour (juce::Colour (0xff11181d));
    g.fillRoundedRectangle (slidingDoor.toFloat(), 18.0f);
    g.setColour (phosphor (0.18f));
    g.drawRoundedRectangle (slidingDoor.toFloat(), 18.0f, 2.0f);
    g.setColour (phosphor (0.07f));
    for (int x = slidingDoor.getX() + 28; x < slidingDoor.getRight() - 28; x += 36)
        g.drawVerticalLine (x, (float) slidingDoor.getY() + 20.0f, (float) slidingDoor.getBottom() - 20.0f);

    auto hatch = slidingDoor.reduced (34, 34);
    g.setColour (juce::Colour::fromFloatRGBA (0.10f, 0.48f, 0.60f, 0.14f));
    g.fillEllipse (hatch.getCentreX() - 70.0f, hatch.getCentreY() - 70.0f, 140.0f, 140.0f);
    g.setColour (juce::Colours::white.withAlpha (0.55f));
    g.drawEllipse (hatch.getCentreX() - 70.0f, hatch.getCentreY() - 70.0f, 140.0f, 140.0f, 2.0f);
    g.drawLine ((float) hatch.getCentreX() - 70.0f, (float) hatch.getCentreY(),
                (float) hatch.getCentreX() + 70.0f, (float) hatch.getCentreY(), 2.0f);
    g.drawLine ((float) hatch.getCentreX(), (float) hatch.getCentreY() - 70.0f,
                (float) hatch.getCentreX(), (float) hatch.getCentreY() + 70.0f, 2.0f);
    g.drawLine ((float) hatch.getCentreX(), (float) hatch.getCentreY(),
                (float) hatch.getCentreX() + 82.0f, (float) hatch.getCentreY() - 24.0f, 4.0f);

    auto lowerPanel = lower.reduced (10, 8);
    drawVectorPanel (g, lowerPanel, 14.0f);
    tintPanel (g, lowerPanel, overlayRed (0.035f), 14.0f);
    auto lowerInner = lowerPanel.reduced (20, 18);
    g.setColour (juce::Colours::white.withAlpha (0.40f));
    g.setFont (juce::FontOptions (15.0f, juce::Font::bold));
    g.drawText ("service corridor", lowerInner.removeFromTop (20), juce::Justification::centredLeft);
    lowerInner.removeFromTop (8);
    g.setFont (juce::FontOptions (14.0f));
    g.drawFittedText (blastDoorOpenAmount > 0.98
                        ? "The door stands open. A bright, almost shocking strip of daylight pours into the bunker."
                        : "Click the blast door to run the motor. The watch floor hum carries through the steel.",
                      lowerInner.removeFromTop (38), juce::Justification::topLeft, 2);
}

void MainComponent::paintLeftView (juce::Graphics& g, juce::Rectangle<int> area)
{
    auto room = area.reduced (10);
    auto wall = room.removeFromTop ((int) std::round (area.getHeight() * 0.76));
    auto floor = room;

    g.setColour (juce::Colour (0xff0b1014));
    g.fillRoundedRectangle (wall.toFloat(), 16.0f);
    g.setColour (juce::Colours::black.withAlpha (0.28f));
    g.fillRoundedRectangle (floor.toFloat(), 12.0f);

    auto mainWall = area.reduced (34);
    auto upper = mainWall.removeFromTop ((int) std::round (mainWall.getHeight() * 0.72f));
    auto lower = mainWall;

    auto utilityBay = upper.removeFromLeft (upper.proportionOfWidth (0.56f));
    upper.removeFromLeft (20);
    auto rightWall = upper;

    drawVectorPanel (g, utilityBay, 18.0f);
    tintPanel (g, utilityBay, overlayGreen (0.045f), 18.0f);
    auto utilityInner = utilityBay.reduced (24, 24);

    auto fridge = utilityInner.removeFromLeft (utilityInner.proportionOfWidth (0.46f));
    auto toiletZone = utilityInner.reduced (0, 24);
    fridgeBounds = fridge;
    auto fridgeBody = fridge;
    g.setColour (juce::Colour (0xff12191f));
    g.fillRoundedRectangle (fridgeBody.toFloat(), 12.0f);
    g.setColour (phosphor (0.18f));
    g.drawRoundedRectangle (fridgeBody.toFloat(), 12.0f, 2.0f);
    g.drawHorizontalLine (fridgeBody.getY() + fridgeBody.getHeight() / 2, (float) fridgeBody.getX() + 12.0f, (float) fridgeBody.getRight() - 12.0f);

    auto fridgeInterior = fridgeBody.reduced (12, 12);
    g.setColour (juce::Colour::fromFloatRGBA (0.82f, 0.95f, 1.0f, 0.10f + 0.22f * (float) fridgeOpenAmount));
    g.fillRoundedRectangle (fridgeInterior.toFloat(), 8.0f);
    g.setColour (juce::Colours::white.withAlpha (0.18f + 0.30f * (float) fridgeOpenAmount));
    g.drawHorizontalLine (fridgeInterior.getY() + fridgeInterior.getHeight() / 2, (float) fridgeInterior.getX() + 8.0f, (float) fridgeInterior.getRight() - 8.0f);
    g.drawHorizontalLine (fridgeInterior.getY() + fridgeInterior.getHeight() / 4, (float) fridgeInterior.getX() + 10.0f, (float) fridgeInterior.getRight() - 10.0f);
    g.setColour (overlayBlue (0.18f + 0.22f * (float) fridgeOpenAmount));
    g.fillRoundedRectangle (juce::Rectangle<float> ((float) fridgeInterior.getX() + 10.0f, (float) fridgeInterior.getY() + 14.0f, 54.0f, 14.0f), 3.0f);
    g.fillRoundedRectangle (juce::Rectangle<float> ((float) fridgeInterior.getX() + 18.0f, (float) fridgeInterior.getCentreY() + 8.0f, 44.0f, 12.0f), 3.0f);

    auto fridgeDoor = fridgeBody;
    const auto hingeX = (float) fridgeDoor.getX() + 6.0f;
    const auto doorWidth = (float) fridgeDoor.getWidth() - 12.0f;
    const auto swing = (float) fridgeOpenAmount * 26.0f;
    auto doorFace = juce::Rectangle<float> (hingeX + swing, (float) fridgeDoor.getY() + 6.0f, doorWidth - swing, (float) fridgeDoor.getHeight() - 12.0f);
    g.setColour (juce::Colour (0xff182027).withAlpha (0.96f));
    g.fillRoundedRectangle (doorFace, 10.0f);
    g.setColour (phosphor (0.20f));
    g.drawRoundedRectangle (doorFace, 10.0f, 2.0f);
    g.drawLine (doorFace.getRight() - 16.0f, doorFace.getY() + 40.0f,
                doorFace.getRight() - 16.0f, doorFace.getY() + 76.0f, 3.0f);
    g.drawLine (doorFace.getRight() - 16.0f, doorFace.getCentreY() + 20.0f,
                doorFace.getRight() - 16.0f, doorFace.getCentreY() + 56.0f, 3.0f);

    auto cistern = juce::Rectangle<float> ((float) toiletZone.getX() + 74.0f, (float) toiletZone.getY() + 12.0f, 84.0f, 48.0f);
    auto tankPipe = juce::Rectangle<float> ((float) toiletZone.getX() + 112.0f, (float) toiletZone.getY() + 58.0f, 10.0f, 44.0f);
    auto bowl = juce::Rectangle<float> ((float) toiletZone.getX() + 58.0f, (float) toiletZone.getY() + 104.0f, 122.0f, 88.0f);
    auto seatOuter = juce::Rectangle<float> ((float) toiletZone.getX() + 76.0f, (float) toiletZone.getY() + 112.0f, 86.0f, 54.0f);
    auto seatInner = juce::Rectangle<float> ((float) toiletZone.getX() + 96.0f, (float) toiletZone.getY() + 124.0f, 46.0f, 28.0f);
    auto pedestal = juce::Rectangle<float> ((float) toiletZone.getX() + 104.0f, (float) toiletZone.getY() + 176.0f, 30.0f, 46.0f);
    auto base = juce::Rectangle<float> ((float) toiletZone.getX() + 82.0f, (float) toiletZone.getY() + 212.0f, 74.0f, 18.0f);
    auto lid = juce::Rectangle<float> ((float) toiletZone.getX() + 78.0f, (float) toiletZone.getY() + 88.0f, 82.0f, 18.0f);
    toiletBounds = juce::Rectangle<int> ((int) cistern.getX() - 12,
                                         (int) cistern.getY() - 8,
                                         (int) (bowl.getRight() - cistern.getX()) + 24,
                                         (int) (base.getBottom() - cistern.getY()) + 18);
    const auto puddleSpread = juce::jlimit (0.0f, 1.0f, (float) toiletFlushCount / 8.0f);
    auto puddle = juce::Rectangle<float> ((float) toiletZone.getX() + 54.0f - puddleSpread * 30.0f,
                                          (float) toiletZone.getY() + 222.0f,
                                          130.0f + puddleSpread * 110.0f,
                                          18.0f + puddleSpread * 42.0f);
    g.setColour (juce::Colour::fromFloatRGBA (0.16f, 0.42f, 0.58f, 0.16f + puddleSpread * 0.30f));
    g.fillEllipse (puddle);
    g.setColour (juce::Colour::fromFloatRGBA (0.68f, 0.88f, 1.0f, 0.10f + puddleSpread * 0.12f));
    g.fillEllipse (puddle.reduced (18.0f, 6.0f).translated (-10.0f, -4.0f));
    g.setColour (juce::Colour (0xffd8dfe4).withAlpha (0.96f));
    g.fillRoundedRectangle (cistern, 8.0f);
    g.fillRect (tankPipe);
    g.fillEllipse (bowl);
    g.fillEllipse (seatOuter);
    g.fillRect (pedestal);
    g.fillRoundedRectangle (base, 8.0f);
    g.fillRoundedRectangle (lid, 8.0f);
    g.setColour (juce::Colour (0xff11171b).withAlpha (0.95f));
    g.fillEllipse (seatInner);
    g.setColour (juce::Colours::white.withAlpha (0.58f));
    g.drawRoundedRectangle (cistern, 8.0f, 2.0f);
    g.drawEllipse (bowl, 2.0f);
    g.drawEllipse (seatOuter, 2.0f);
    g.drawRoundedRectangle (lid, 8.0f, 2.0f);
    g.drawLine ((float) toiletZone.getX() + 150.0f, (float) toiletZone.getY() + 30.0f,
                (float) toiletZone.getX() + 150.0f, (float) toiletZone.getY() + 42.0f, 2.0f);
    g.setColour (overlayBlue (0.60f));
    g.fillRoundedRectangle (juce::Rectangle<float> ((float) toiletZone.getX() + 136.0f, (float) toiletZone.getY() + 24.0f, 18.0f, 10.0f), 3.0f);

    drawVectorPanel (g, rightWall, 16.0f);
    tintPanel (g, rightWall, overlayAmber (0.035f), 16.0f);
    auto rightInner = rightWall.reduced (24, 24);
    g.setColour (juce::Colours::white.withAlpha (0.38f));
    g.setFont (juce::FontOptions (18.0f, juce::Font::bold));
    g.drawText ("utility corner", rightInner.removeFromTop (22), juce::Justification::centredLeft);
    rightInner.removeFromTop (14);
    g.setFont (juce::FontOptions (15.0f));
    g.drawFittedText (fridgeOpenAmount > 0.98
                        ? "The ration fridge hangs open, humming cold air into the utility corner. Press . to return to the console."
                        : "A ration fridge and a bare toilet sit just off the watch floor. Click the fridge to open it, or press . to return to the console.",
                      rightInner.removeFromTop (54), juce::Justification::topLeft, 3);

    auto lowerPanel = lower.reduced (10, 8);
    drawVectorPanel (g, lowerPanel, 14.0f);
    tintPanel (g, lowerPanel, overlayBlue (0.03f), 14.0f);
    auto lowerInner = lowerPanel.reduced (20, 18);
    g.setColour (juce::Colours::white.withAlpha (0.36f));
    g.setFont (juce::FontOptions (15.0f, juce::Font::bold));
    g.drawText ("off-shift essentials", lowerInner.removeFromTop (20), juce::Justification::centredLeft);
    lowerInner.removeFromTop (8);
    g.setFont (juce::FontOptions (14.0f));
    g.drawFittedText ("Cold light, enamel, and compressor hum. The radar room feels less heroic from this angle.", lowerInner.removeFromTop (38), juce::Justification::topLeft, 2);
}

void MainComponent::paintBackView (juce::Graphics& g, juce::Rectangle<int> area)
{
    auto room = area.reduced (10);
    auto wall = room.removeFromTop ((int) std::round (area.getHeight() * 0.76));
    auto floor = room;

    g.setColour (juce::Colour (0xff0b1014));
    g.fillRoundedRectangle (wall.toFloat(), 16.0f);
    g.setColour (juce::Colours::black.withAlpha (0.28f));
    g.fillRoundedRectangle (floor.toFloat(), 12.0f);

    auto mainWall = area.reduced (34);
    auto upper = mainWall.removeFromTop ((int) std::round (mainWall.getHeight() * 0.72f));
    auto lower = mainWall;

    drawVectorPanel (g, upper, 18.0f);
    tintPanel (g, upper, overlayAmber (0.03f), 18.0f);
    auto upperInner = upper.reduced (24, 24);

    g.setColour (phosphor (0.08f));
    for (int y = upperInner.getY(); y < upperInner.getBottom(); y += 42)
        g.drawHorizontalLine (y, (float) upperInner.getX(), (float) upperInner.getRight());

    auto tableArea = upperInner.withTrimmedTop (upperInner.getHeight() / 2 - 24);
    auto tableTop = juce::Rectangle<float> ((float) tableArea.getX() + 70.0f,
                                            (float) tableArea.getY() + 24.0f,
                                            (float) tableArea.getWidth() - 140.0f,
                                            28.0f);
    auto legLeft = juce::Rectangle<float> (tableTop.getX() + 18.0f, tableTop.getBottom(), 16.0f, 118.0f);
    auto legRight = juce::Rectangle<float> (tableTop.getRight() - 34.0f, tableTop.getBottom(), 16.0f, 118.0f);
    g.setColour (juce::Colour (0xff5f3e26));
    g.fillRoundedRectangle (tableTop, 6.0f);
    g.fillRect (legLeft);
    g.fillRect (legRight);
    g.setColour (juce::Colour (0xff7e5333));
    g.drawRoundedRectangle (tableTop, 6.0f, 2.0f);

    auto frame = juce::Rectangle<float> (tableTop.getCentreX() - 70.0f, tableTop.getY() - 106.0f, 140.0f, 92.0f);
    g.setColour (juce::Colour (0xff8a623e));
    g.fillRoundedRectangle (frame, 6.0f);
    g.setColour (juce::Colour (0xffd6c3a2));
    g.fillRoundedRectangle (frame.reduced (8.0f, 8.0f), 4.0f);
    auto photo = frame.reduced (16.0f, 16.0f);
    juce::ColourGradient photoWash (juce::Colour::fromFloatRGBA (0.74f, 0.84f, 0.95f, 1.0f), photo.getCentreX(), photo.getY(),
                                    juce::Colour::fromFloatRGBA (0.60f, 0.74f, 0.48f, 1.0f), photo.getCentreX(), photo.getBottom(), false);
    photoWash.addColour (0.42, juce::Colour::fromFloatRGBA (0.88f, 0.90f, 0.88f, 1.0f));
    photoWash.addColour (0.72, juce::Colour::fromFloatRGBA (0.70f, 0.76f, 0.50f, 1.0f));
    g.setGradientFill (photoWash);
    g.fillRoundedRectangle (photo, 3.0f);

    juce::Path photoHills;
    photoHills.startNewSubPath (photo.getX(), photo.getBottom() - 18.0f);
    photoHills.quadraticTo (photo.getX() + photo.getWidth() * 0.22f, photo.getBottom() - 34.0f,
                            photo.getX() + photo.getWidth() * 0.46f, photo.getBottom() - 22.0f);
    photoHills.quadraticTo (photo.getX() + photo.getWidth() * 0.72f, photo.getBottom() - 38.0f,
                            photo.getRight(), photo.getBottom() - 18.0f);
    photoHills.lineTo (photo.getRight(), photo.getBottom());
    photoHills.lineTo (photo.getX(), photo.getBottom());
    photoHills.closeSubPath();
    g.setColour (juce::Colour (0xffa9b57f));
    g.fillPath (photoHills);

    auto figureAHead = juce::Rectangle<float> (photo.getX() + 20.0f, photo.getY() + 22.0f, 16.0f, 18.0f);
    auto figureBHead = juce::Rectangle<float> (photo.getX() + 46.0f, photo.getY() + 18.0f, 18.0f, 20.0f);
    auto figureCHead = juce::Rectangle<float> (photo.getX() + 74.0f, photo.getY() + 24.0f, 14.0f, 16.0f);
    auto figureABody = juce::Rectangle<float> (photo.getX() + 16.0f, photo.getY() + 38.0f, 24.0f, 24.0f);
    auto figureBBody = juce::Rectangle<float> (photo.getX() + 40.0f, photo.getY() + 38.0f, 30.0f, 28.0f);
    auto figureCBody = juce::Rectangle<float> (photo.getX() + 70.0f, photo.getY() + 38.0f, 22.0f, 20.0f);

    g.setColour (juce::Colour (0xffd5b092));
    g.fillEllipse (figureAHead);
    g.fillEllipse (figureBHead);
    g.fillEllipse (figureCHead);

    g.setColour (juce::Colour (0xff5b402e));
    g.fillEllipse (figureAHead.withTrimmedBottom (7.0f).translated (0.0f, -2.0f));
    g.setColour (juce::Colour (0xff3d2b21));
    g.fillEllipse (figureBHead.withTrimmedBottom (8.0f).translated (0.0f, -3.0f));
    g.setColour (juce::Colour (0xff6a5138));
    g.fillEllipse (figureCHead.withTrimmedBottom (6.0f).translated (0.0f, -1.0f));

    g.setColour (juce::Colour (0xff6c7da0));
    g.fillRoundedRectangle (figureABody, 4.0f);
    g.setColour (juce::Colour (0xff8c6f56));
    g.fillRoundedRectangle (figureBBody, 5.0f);
    g.setColour (juce::Colour (0xffc7b36f));
    g.fillRoundedRectangle (figureCBody, 4.0f);

    g.setColour (juce::Colours::white.withAlpha (0.28f));
    g.fillRoundedRectangle (juce::Rectangle<float> (photo.getX() + 10.0f, photo.getY() + 8.0f, photo.getWidth() * 0.42f, 8.0f), 3.0f);
    g.setColour (juce::Colour::fromFloatRGBA (0.32f, 0.26f, 0.18f, 0.24f));
    g.fillEllipse (photo.getX() + 12.0f, photo.getBottom() - 26.0f, photo.getWidth() - 24.0f, 12.0f);

    auto lowerPanel = lower.reduced (10, 8);
    drawVectorPanel (g, lowerPanel, 14.0f);
    tintPanel (g, lowerPanel, overlayBlue (0.025f), 14.0f);
    auto lowerInner = lowerPanel.reduced (20, 18);
    g.setColour (juce::Colours::white.withAlpha (0.34f));
    g.setFont (juce::FontOptions (15.0f, juce::Font::bold));
    g.drawText ("rear wall", lowerInner.removeFromTop (20), juce::Justification::centredLeft);
    lowerInner.removeFromTop (8);
    g.setFont (juce::FontOptions (14.0f));
    g.drawFittedText ("Behind the watch station sits a plain wooden table and a family photo, almost lost in the bunker dark.", lowerInner.removeFromTop (38), juce::Justification::topLeft, 2);
}

void MainComponent::paintOverlay (juce::Graphics& g)
{
    const auto bounds = g.getClipBounds();
    const auto shimmer = 0.5f + 0.5f * std::sin ((float) (simulationTimeSeconds * 0.6));

    g.setColour (juce::Colour::fromFloatRGBA (0.36f, 0.10f + 0.06f * shimmer, 0.80f, 0.10f));
    g.fillEllipse ((float) bounds.getX() + bounds.getWidth() * 0.04f,
                   (float) bounds.getY() + bounds.getHeight() * 0.10f,
                   bounds.getWidth() * 0.30f,
                   bounds.getHeight() * 0.60f);
    g.setColour (juce::Colour::fromFloatRGBA (0.08f, 0.46f, 0.32f + 0.12f * shimmer, 0.09f));
    g.fillEllipse ((float) bounds.getRight() - bounds.getWidth() * 0.34f,
                   (float) bounds.getY() + bounds.getHeight() * 0.14f,
                   bounds.getWidth() * 0.28f,
                   bounds.getHeight() * 0.52f);
    g.setColour (juce::Colour::fromFloatRGBA (1.0f, 0.46f, 0.10f, 0.06f));
    g.fillEllipse ((float) bounds.getX() + bounds.getWidth() * 0.28f,
                   (float) bounds.getBottom() - bounds.getHeight() * 0.28f,
                   bounds.getWidth() * 0.34f,
                   bounds.getHeight() * 0.20f);

    g.setColour (juce::Colours::white.withAlpha (0.025f));
    for (int y = bounds.getY() + 14; y < bounds.getBottom() - 14; y += 4)
        g.fillRect (bounds.getX() + 14, y, bounds.getWidth() - 28, 1);

    g.setColour (juce::Colours::black.withAlpha (0.12f));
    for (int x = bounds.getX() + 14; x < bounds.getRight() - 14; x += 4)
        g.fillRect (x, bounds.getY() + 14, 1, bounds.getHeight() - 28);

    if (scoreboardFlash)
    {
        g.setColour (juce::Colours::white.withAlpha (0.06f));
        g.fillRect (bounds.getX() + 18, bounds.getY() + 18, bounds.getWidth() - 36, bounds.getHeight() - 36);
    }
}
