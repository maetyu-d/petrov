#include "MainComponent.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>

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
    return juce::Colour::fromFloatRGBA (0.55f, 1.0f, 0.72f, alpha);
}

juce::Colour amber (float alpha)
{
    return juce::Colour::fromFloatRGBA (0.96f, 0.77f, 0.42f, alpha);
}

juce::Colour bunkerRed (float alpha)
{
    return juce::Colour::fromFloatRGBA (0.92f, 0.33f, 0.28f, alpha);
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
    juce::String caller;
    juce::String summary;
    juce::String transcript;
    double triggerTime = 0.0;
    double duration = 9.0;
    bool answered = false;
    bool resolved = false;
    double urgency = 0.5;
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
        { "NORAD Relay", "Remote launch watch reports a scheduled test corridor.", "NORAD relay. Western watch confirms a scheduled launch corridor, but telemetry is running four minutes old. Treat fast returns as suspicious, not immediate proof.", 14.0, 10.0, false, false, 0.58 },
        { "Weather Desk", "Auroral weather may distort both radar and HF reception.", "Weather desk. Auroral absorption is rising over the polar cap. Expect weak echoes, skip zones, and smeared voices on the upper shortwave band.", 32.0, 9.0, false, false, 0.42 },
        { "Sector Command", "Command asks whether the shortwave picture supports escalation.", "Sector command. Give us your read. Rival nets are active and launch rumors are multiplying. If the numbers traffic agrees with the scope, do not sit on it.", 52.0, 11.0, false, false, 0.76 },
        { "Listening Post Kilo", "A distant post heard a repeat burst that may confirm or contradict your station traffic.", "Listening post Kilo. We copied a repeat burst from the east. It matches some of your traffic, but there was obvious multipath and the final group was buried in noise.", 74.0, 10.0, false, false, 0.63 }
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
    tuningLabel.setColour (juce::Label::textColourId, amber (0.95f));
    gainLabel.setColour (juce::Label::textColourId, amber (0.95f));
    addAndMakeVisible (tuningLabel);
    addAndMakeVisible (gainLabel);

    auto styleButton = [] (juce::TextButton& button, juce::Colour colour)
    {
        button.setColour (juce::TextButton::buttonColourId, colour);
        button.setColour (juce::TextButton::buttonOnColourId, colour.brighter (0.15f));
        button.setColour (juce::TextButton::textColourOffId, juce::Colours::black);
        button.setColour (juce::TextButton::textColourOnId, juce::Colours::black);
    };

    styleButton (holdButton, juce::Colour (0xff94c987));
    styleButton (cautionButton, juce::Colour (0xffe5b457));
    styleButton (escalateButton, juce::Colour (0xffd36d57));
    styleButton (pinStationButton, juce::Colour (0xffc9b579));
    styleButton (flagStationButton, juce::Colour (0xffd48773));
    styleButton (answerPhoneButton, juce::Colour (0xff88b0c6));
    styleButton (callCommandButton, juce::Colour (0xff90a6cb));
    styleButton (callListeningPostButton, juce::Colour (0xff93c6ae));

    addLogLine ("Watch floor active. Polar sector live.");
    addLogLine ("Pad issue " + juce::String (dayIndex) + ": " + groupDigits (dayPad));
    audioFormatManager.registerBasicFormats();
    loadVoiceAssets();
    beginShiftScenario();
    updateNotebookSummary();

    setOpaque (true);
    setSize (1320, 860);
    setAudioChannels (0, 2);
    startTimerHz (30);
}

MainComponent::~MainComponent()
{
    shutdownAudio();
}

void MainComponent::prepareToPlay (int, double sampleRate)
{
    currentSampleRate = sampleRate;
    noiseState = 0.0;
    wowPhase = 0.0;
    crtPhase = 0.0;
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

    for (auto& station : stations)
    {
        const auto liveFrequency = station.baseFrequencyMHz
                                 + std::sin (simulationTimeSeconds * 0.05 + station.driftPhase) * station.driftMHz;
        const auto tuningError = std::abs (tunedFrequency - liveFrequency);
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

    if (leadStation != nullptr)
    {
        carrierPhase = std::fmod (simulationTimeSeconds * leadStation->basePitchHz, 1.0);
        formantPhase = std::fmod (simulationTimeSeconds * leadStation->formantHz, 1.0);
        keyedPhase = std::fmod (simulationTimeSeconds * (leadStation->basePitchHz * 0.5), 1.0);
        leadDigit = juce::jlimit (0,
                                  leadStation->intercept.encodedDigits.length() - 1,
                                  (int) std::floor (leadStation->broadcastClock * leadStation->cadenceDigitsPerSecond));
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

    for (int i = 0; i < bufferToFill.numSamples; ++i)
    {
        noiseState = 0.986 * noiseState + noiseSample() * 0.8;
        wowPhase += 0.17 / currentSampleRate;
        crtPhase += 42.0 / currentSampleRate;

        auto sample = static_cast<float> (noiseState * currentStaticLevel * 0.20);
        sample += static_cast<float> ((smoothPulse (crtPhase) - 0.5) * 0.012);

        if (phoneRinging)
        {
            ringPhase += 1300.0 / currentSampleRate;

            if (ringPhase >= 1.0)
                ringPhase -= 1.0;

            const auto cadence = std::sin (2.0 * pi * std::fmod (simulationTimeSeconds * 1.7, 1.0)) > 0.0 ? 1.0 : 0.0;
            sample += (float) (std::sin (2.0 * pi * ringPhase) * 0.14 * cadence);
        }

        if (leadStation != nullptr && currentSignalStrength > 0.16)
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

            sample += voice * (float) (0.05 + currentSignalStrength * 0.16);
            sample += (float) ((currentSignalStrength - previousSignalStrength) * 0.08);
        }
        else
        {
            sample += (float) (std::sin (2.0 * pi * wowPhase * 6.0) * 0.02);
        }

        const auto sweepPulse = std::sin (2.0 * pi * std::fmod (simulationTimeSeconds * 0.37 + i / currentSampleRate, 1.0));
        sample += (float) (std::max (0.0, sweepPulse - 0.985) * 0.10);

        if (activeVoiceBuffer != nullptr)
        {
            const auto sampleIndex = (int) activeVoicePosition;

            if (juce::isPositiveAndBelow (sampleIndex, activeVoiceBuffer->getNumSamples()))
            {
                const auto frac = (float) (activeVoicePosition - sampleIndex);
                const auto nextIndex = std::min (sampleIndex + 1, activeVoiceBuffer->getNumSamples() - 1);
                const auto a = activeVoiceBuffer->getSample (0, sampleIndex);
                const auto b = activeVoiceBuffer->getSample (0, nextIndex);
                const auto voiceSample = juce::jmap (frac, a, b);
                sample += voiceSample * activeVoiceGain * (0.35f + 0.55f * (float) currentSignalStrength);
                activeVoicePosition += activeVoicePlaybackRate * ((double) activeVoiceSampleRate / currentSampleRate);
            }
            else
            {
                activeVoiceBuffer = nullptr;
                activeVoicePosition = 0.0;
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
    juce::ColourGradient background (juce::Colour (0xff050605), 0.0f, 0.0f,
                                     juce::Colour (0xff130f0b), 0.0f, (float) getHeight(),
                                     false);
    background.addColour (0.45, juce::Colour (0xff0c140f));
    g.setGradientFill (background);
    g.fillAll();

    auto bounds = getLocalBounds().reduced (16);
    auto top = bounds.removeFromTop (bounds.proportionOfHeight (0.66f));
    auto bottom = bounds.reduced (0, 8);

    auto radarArea = top.removeFromLeft (top.proportionOfWidth (0.58f));
    auto shortwaveArea = top.reduced (10, 0);
    auto leftColumn = bottom.removeFromLeft (bottom.proportionOfWidth (0.38f));
    auto phoneArea = leftColumn.removeFromBottom (leftColumn.proportionOfHeight (0.43f)).reduced (0, 6);
    auto statusArea = leftColumn.reduced (0, 0);
    auto intelArea = bottom.reduced (10, 0);

    paintRadar (g, radarArea);
    paintShortwave (g, shortwaveArea);
    paintStatus (g, statusArea);
    paintTelephone (g, phoneArea);
    paintIntel (g, intelArea);
    paintOverlay (g);
}

void MainComponent::resized()
{
    auto bounds = getLocalBounds().reduced (16);
    auto top = bounds.removeFromTop (bounds.proportionOfHeight (0.66f));
    auto shortwaveArea = top.removeFromRight (top.proportionOfWidth (0.42f)).reduced (14);

    auto controls = shortwaveArea.removeFromBottom (124);
    tuningLabel.setBounds (controls.removeFromTop (24));
    tuningSlider.setBounds (controls.removeFromTop (32));
    controls.removeFromTop (6);
    gainLabel.setBounds (controls.removeFromTop (24));
    gainSlider.setBounds (controls.removeFromTop (32));

    auto topButtons = controls.removeFromTop (34);
    holdButton.setBounds (topButtons.removeFromLeft (topButtons.proportionOfWidth (0.32f)));
    topButtons.removeFromLeft (10);
    cautionButton.setBounds (topButtons.removeFromLeft (topButtons.proportionOfWidth (0.47f)));
    topButtons.removeFromLeft (10);
    escalateButton.setBounds (topButtons);

    controls.removeFromTop (8);
    auto notebookButtons = controls.removeFromTop (34);
    pinStationButton.setBounds (notebookButtons.removeFromLeft (notebookButtons.proportionOfWidth (0.48f)));
    notebookButtons.removeFromLeft (10);
    flagStationButton.setBounds (notebookButtons);

    controls.removeFromTop (8);
    answerPhoneButton.setBounds (controls.removeFromTop (34));

    controls.removeFromTop (8);
    auto outboundButtons = controls.removeFromTop (34);
    callCommandButton.setBounds (outboundButtons.removeFromLeft (outboundButtons.proportionOfWidth (0.48f)));
    outboundButtons.removeFromLeft (10);
    callListeningPostButton.setBounds (outboundButtons);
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

    const auto elapsedInShift = std::fmod (simulationTimeSeconds, 95.0);
    shiftClockText = "Shift " + juce::String (shiftIndex + 1).paddedLeft ('0', 2)
                   + "  " + juce::String ((int) std::floor (elapsedInShift / 60.0)).paddedLeft ('0', 2)
                   + ":" + juce::String ((int) std::floor (std::fmod (elapsedInShift, 60.0))).paddedLeft ('0', 2);

    previousSweepBearing = sweepBearingDegrees;
    sweepBearingDegrees = wrapDegrees (sweepBearingDegrees + sweepSpeedDegreesPerSecond * dtSeconds);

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
                juce::String line;
                line << contact.label
                     << "  "
                     << juce::String ((int) std::round (contact.bearingDegrees)).paddedLeft ('0', 3) << " DEG  "
                     << juce::String ((int) std::round (contact.distanceKm)) << " KM  "
                     << contact.kind;

                radarBlips.push_back (line);

                if (radarBlips.size() > 6)
                    radarBlips.erase (radarBlips.begin());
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
    previousSignalStrength = currentSignalStrength;
    currentSignalStrength = 0.0;
    currentStaticLevel = juce::jlimit (0.05, 0.9, 0.22 + radarNoise * 0.7 + jammerStrength * 0.5);
    tunedStationName = "Band noise";
    tunedTranscript = "No station locked";
    stationFlavor = "Static, auroral hiss, and distant carrier whistles.";

    NumbersStation* bestStation = nullptr;
    double bestStrength = 0.0;
    double bestLiveFrequency = 0.0;

    for (auto& station : stations)
    {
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
    decodedSummary = "No traffic sheet entered";
    trafficSummary = "Correlation incomplete";
    stationFlavor = "Static, auroral hiss, and distant carrier whistles.";
    scheduleOutlook = scenario.tensionBias > 0.5 ? "Late-skip congestion"
                    : scenario.tensionBias > 0.3 ? "Forward drift on major nets"
                    : scenario.scheduleShiftSeconds < 0.0 ? "Early-skip dominance"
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
    ringPhase = 0.0;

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
                addLogLine ("Command return logged.");
            }
            else
            {
                phoneStatus = "Kilo return";
                phoneTranscript = tunedTranscript.contains("?")
                                    ? "Kilo return. Their copy broke up as well. Final groups remain soft."
                                    : "Kilo return. Similar burst copied off-axis. Multipath present on the tail group.";
                outboundStatus = "Kilo return logged";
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
    g.setColour (juce::Colour (0xff121511));
    g.fillRoundedRectangle (area.toFloat(), 24.0f);
    g.setColour (juce::Colour (0xff453321));
    g.drawRoundedRectangle (area.toFloat().reduced (1.0f), 24.0f, 2.2f);

    auto inner = area.reduced (18);
    auto header = inner.removeFromTop (42);
    auto dialArea = inner.removeFromTop (inner.getHeight() - 128);
    auto listArea = inner;

    g.setColour (amber (0.94f));
    g.setFont (juce::FontOptions (24.0f, juce::Font::bold));
    g.drawText ("PPI SCOPE // POLAR SECTOR", header, juce::Justification::centredLeft);

    const auto radius = (float) std::min (dialArea.getWidth(), dialArea.getHeight()) * 0.45f;
    const auto centre = dialArea.toFloat().getCentre();

    juce::ColourGradient crtGlow (juce::Colour (0xff123022), centre.x, centre.y,
                                  juce::Colour (0xff010201), centre.x, dialArea.getBottom(),
                                  true);
    crtGlow.addColour (0.56, juce::Colour (0xff0b120d));
    g.setGradientFill (crtGlow);
    g.fillEllipse (centre.x - radius, centre.y - radius, radius * 2.0f, radius * 2.0f);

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

        g.setColour (contact.hostile ? bunkerRed (alpha) : phosphor (0.35f + 0.5f * alpha));
        g.fillEllipse (juce::Rectangle<float> (8.0f, 8.0f).withCentre (point));
        g.drawFittedText (contact.label, juce::Rectangle<int> ((int) point.x + 9, (int) point.y - 10, 120, 18),
                          juce::Justification::left, 1);
    }

    g.setColour (juce::Colour (0xff161712));
    g.fillRoundedRectangle (listArea.toFloat(), 14.0f);
    g.setColour (amber (0.88f));
    g.setFont (juce::FontOptions (18.0f, juce::Font::bold));
    g.drawText ("RETURN STRIP", listArea.removeFromTop (28), juce::Justification::centredLeft);

    g.setFont (juce::FontOptions (14.0f));
    g.setColour (phosphor (0.78f));

    if (radarBlips.empty())
    {
        g.drawText ("No fresh echoes.", listArea.reduced (6), juce::Justification::topLeft, true);
    }
    else
    {
        for (const auto& blip : radarBlips)
            g.drawText (blip, listArea.removeFromTop (18), juce::Justification::topLeft);
    }
}

void MainComponent::paintShortwave (juce::Graphics& g, juce::Rectangle<int> area)
{
    g.setColour (juce::Colour (0xff16110d));
    g.fillRoundedRectangle (area.toFloat(), 24.0f);
    g.setColour (juce::Colour (0xff52402e));
    g.drawRoundedRectangle (area.toFloat().reduced (1.0f), 24.0f, 2.0f);

    auto inner = area.reduced (18);
    auto title = inner.removeFromTop (42);
    auto featureArea = inner.removeFromTop (72);
    inner.removeFromTop (8);
    auto meterArea = inner.removeFromTop (84);
    inner.removeFromTop (8);
    auto transcriptArea = inner.removeFromTop (118);
    inner.removeFromTop (8);
    auto stationArea = inner;

    g.setColour (amber (0.92f));
    g.setFont (juce::FontOptions (24.0f, juce::Font::bold));
    g.drawText ("HF INTERCEPT RACK", title, juce::Justification::centredLeft);

    g.setColour (juce::Colour (0xff241b13));
    g.fillRoundedRectangle (featureArea.toFloat(), 14.0f);
    g.setColour (juce::Colour (0xff241b13));
    g.fillRoundedRectangle (meterArea.toFloat(), 14.0f);
    g.fillRoundedRectangle (transcriptArea.toFloat(), 14.0f);
    g.fillRoundedRectangle (stationArea.toFloat(), 14.0f);

    g.setColour (amber (0.88f));
    g.setFont (juce::FontOptions (16.0f, juce::Font::bold));
    g.drawText ("NET CONDITION", featureArea.removeFromTop (22), juce::Justification::centredLeft);
    g.setColour (juce::Colours::white.withAlpha (0.78f));
    g.setFont (juce::FontOptions (13.0f));
    g.drawFittedText (stationFeatureSummary, featureArea.reduced (2), juce::Justification::topLeft, 3);

    g.setColour (amber (0.85f));
    g.setFont (juce::FontOptions (16.0f, juce::Font::bold));
    g.drawText ("LOCK INDICATOR", meterArea.removeFromTop (22), juce::Justification::centredLeft);

    auto bar = meterArea.reduced (12, 10).withTrimmedTop (10);
    g.setColour (juce::Colour (0xff080605));
    g.fillRoundedRectangle (bar.toFloat(), 6.0f);
    g.setColour (amber (0.98f));
    g.fillRoundedRectangle (bar.withWidth ((int) std::round (bar.getWidth() * currentSignalStrength)).toFloat(), 6.0f);
    g.setColour (juce::Colours::white.withAlpha (0.72f));
    g.setFont (juce::FontOptions (13.0f));
    g.drawText ("Static " + juce::String (currentStaticLevel, 2) + "   Jammer " + juce::String (jammerStrength, 2),
                meterArea.removeFromBottom (22), juce::Justification::centredRight);

    g.setColour (amber (0.88f));
    g.setFont (juce::FontOptions (16.0f, juce::Font::bold));
    g.drawText ("COPY SHEET", transcriptArea.removeFromTop (22), juce::Justification::centredLeft);
    g.setFont (juce::FontOptions (15.0f));
    g.drawText (tunedStationName, transcriptArea.removeFromTop (22), juce::Justification::centredLeft);
    g.drawText (stationFlavor, transcriptArea.removeFromTop (18), juce::Justification::centredLeft);
    g.setColour (juce::Colour (0xfff7c66e));
    g.setFont (juce::FontOptions (24.0f, juce::Font::bold));
    g.drawFittedText (tunedTranscript, transcriptArea.reduced (12), juce::Justification::centred, 2);

    g.setColour (amber (0.88f));
    g.setFont (juce::FontOptions (16.0f, juce::Font::bold));
    g.drawText ("BAND BOARD", stationArea.removeFromTop (22), juce::Justification::centredLeft);
    g.setFont (juce::FontOptions (12.5f));

    const auto scenarioElapsed = std::fmod (simulationTimeSeconds, 95.0);
    const auto& scenario = scenarios[(size_t) currentScenarioIndex];
    const auto dayDrift = ((shiftIndex - 1) % 4 - 1.5) * 1.8;
    const auto tensionDrift = scenario.tensionBias * 6.5;

    g.setColour (juce::Colours::white.withAlpha (0.72f));
    g.drawText (scheduleOutlook, stationArea.removeFromTop (18), juce::Justification::topLeft);
    g.drawText (factionMemorySummary, stationArea.removeFromTop (18), juce::Justification::topLeft);
    g.setColour (amber (0.84f));

    for (const auto& station : stations)
    {
        const auto liveFrequency = station.baseFrequencyMHz
                                 + std::sin (simulationTimeSeconds * 0.05 + station.driftPhase) * station.driftMHz;

        juce::String windows;
        bool onAirNow = false;

        for (int i = 0; i < station.scheduleWindowCount; ++i)
        {
            const auto [baseStartTime, baseEndTime] = station.scheduleWindows[(size_t) i];
            const auto stationBias = (station.reliability > 0.7 ? -0.8 : 1.2) + station.driftPhase;
            auto startTime = baseStartTime + scenario.scheduleShiftSeconds + dayDrift + stationBias;
            auto endTime = baseEndTime + scenario.scheduleShiftSeconds + dayDrift + stationBias + tensionDrift;

            startTime = juce::jlimit (0.0, 92.0, startTime);
            endTime = juce::jlimit (startTime + 1.5, 94.0, endTime);

            if (i > 0)
                windows << "  ";

            windows << formatWindow (startTime, endTime);

            if (scenarioElapsed >= startTime && scenarioElapsed <= endTime)
                onAirNow = true;
        }

        juce::String line;
        line << station.name << "  " << juce::String (liveFrequency, 2)
             << " Mc  src " << juce::String (station.reliability, 2)
             << "  file " << juce::String (station.memoryTrust, 2)
             << "  " << station.faction.toUpperCase()
             << "  " << station.style;
        g.drawText (line, stationArea.removeFromTop (18), juce::Justification::topLeft);

        g.setColour (onAirNow ? phosphor (0.82f) : juce::Colours::white.withAlpha (0.55f));
        g.drawText ("sched " + windows + (onAirNow ? "  hot" : ""), stationArea.removeFromTop (16), juce::Justification::topLeft);
        g.drawText ("file T:" + juce::String (station.truthfulReports)
                    + "  D:" + juce::String (station.deceptiveReports)
                    + "  A:" + juce::String (station.ambiguousReports),
                    stationArea.removeFromTop (16), juce::Justification::topLeft);
        g.setColour (amber (0.84f));

        if (stationArea.getHeight() < 34)
            break;
    }
}

void MainComponent::paintIntel (juce::Graphics& g, juce::Rectangle<int> area)
{
    g.setColour (juce::Colour (0xff120f0d));
    g.fillRoundedRectangle (area.toFloat(), 20.0f);
    g.setColour (juce::Colour (0xff534838));
    g.drawRoundedRectangle (area.toFloat().reduced (1.0f), 20.0f, 1.9f);

    auto inner = area.reduced (16);
    auto top = inner.removeFromTop (108);
    inner.removeFromTop (8);
    auto notebookArea = inner.removeFromTop (122);
    inner.removeFromTop (8);
    auto logs = inner;

    g.setColour (juce::Colour (0xff211a15));
    g.fillRoundedRectangle (top.toFloat(), 14.0f);
    g.fillRoundedRectangle (notebookArea.toFloat(), 14.0f);
    g.fillRoundedRectangle (logs.toFloat(), 14.0f);

    g.setColour (amber (0.94f));
    g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
    g.drawText ("PAD LOCKER", area.removeFromTop (32), juce::Justification::centredTop);

    g.setFont (juce::FontOptions (15.0f, juce::Font::bold));
    g.drawText ("Issue " + juce::String (dayIndex) + "  pad " + groupDigits (dayPad), top.removeFromTop (24), juce::Justification::centredLeft);
    g.setFont (juce::FontOptions (14.0f));
    g.drawText ("Sheet " + decodedSummary, top.removeFromTop (24).reduced (0, 2), juce::Justification::topLeft, true);
    g.drawText ("Read " + trafficSummary, top.removeFromTop (22).reduced (0, 2), juce::Justification::topLeft, true);
    g.drawText ("Board " + outcomeBanner, top.reduced (0, 2), juce::Justification::topLeft, true);

    g.setColour (amber (0.90f));
    g.setFont (juce::FontOptions (17.0f, juce::Font::bold));
    g.drawText ("FREQUENCY BOOK", notebookArea.removeFromTop (24), juce::Justification::centredLeft);
    g.setColour (juce::Colours::white.withAlpha (0.82f));
    g.setFont (juce::FontOptions (13.5f));
    g.drawText (notebookSummary, notebookArea.removeFromTop (20), juce::Justification::topLeft);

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

        g.drawText (line, notebookArea.removeFromTop (18), juce::Justification::topLeft);

        if (entry.latestDecoded.isNotEmpty())
        {
            juce::String detail = "last " + entry.latestDecoded;

            if (entry.repeatCount > 1)
                detail << "  x" << juce::String (entry.repeatCount);

            g.drawText (detail, notebookArea.removeFromTop (16), juce::Justification::topLeft);
        }

        if (notebookArea.getHeight() < 18)
            break;
    }

    g.setColour (amber (0.90f));
    g.setFont (juce::FontOptions (17.0f, juce::Font::bold));
    g.drawText ("WATCH LOG", logs.removeFromTop (24), juce::Justification::centredLeft);
    g.setFont (juce::FontOptions (14.0f));

    for (const auto& line : eventLog)
        g.drawText (line, logs.removeFromTop (18), juce::Justification::topLeft);
}

void MainComponent::paintStatus (juce::Graphics& g, juce::Rectangle<int> area)
{
    g.setColour (juce::Colour (0xff101211));
    g.fillRoundedRectangle (area.toFloat(), 20.0f);
    g.setColour (juce::Colour (0xff304033));
    g.drawRoundedRectangle (area.toFloat().reduced (1.0f), 20.0f, 1.8f);

    auto inner = area.reduced (16);

    g.setColour (phosphor (0.92f));
    g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
    g.drawText ("ALERT PANEL", inner.removeFromTop (30), juce::Justification::centredLeft);

    const juce::String alertText = alertLevel == 0 ? "WHITE"
                                  : alertLevel == 1 ? "AMBER"
                                  : "RED";
    const auto alertColour = alertLevel == 0 ? juce::Colour (0xff86c58f)
                           : alertLevel == 1 ? juce::Colour (0xfff0bc59)
                                             : juce::Colour (0xffea6a55);

    g.setColour (juce::Colour (0xff171e19));
    auto banner = inner.removeFromTop (62);
    g.fillRoundedRectangle (banner.toFloat(), 14.0f);
    g.setColour (alertColour);
    g.setFont (juce::FontOptions (28.0f, juce::Font::bold));
    g.drawText (alertText, banner.removeFromLeft (160), juce::Justification::centred);
    g.setColour (juce::Colours::white.withAlpha (0.88f));
    g.setFont (juce::FontOptions (14.0f));
    g.drawFittedText (shiftClockText + "   index " + juce::String (score), banner.reduced (8), juce::Justification::centredRight, 1);

    g.setColour (juce::Colour (0xff171e19));
    auto objectiveArea = inner.removeFromTop (88);
    g.fillRoundedRectangle (objectiveArea.toFloat(), 14.0f);
    g.setColour (amber (0.90f));
    g.setFont (juce::FontOptions (16.0f, juce::Font::bold));
    g.drawText ("TASKING", objectiveArea.removeFromTop (22), juce::Justification::centredLeft);
    g.setColour (phosphor (0.76f));
    g.setFont (juce::FontOptions (14.0f));
    g.drawFittedText (currentObjective, objectiveArea.removeFromTop (40).reduced (2), juce::Justification::topLeft, 2);
    g.drawFittedText (bunkerStatus, objectiveArea.reduced (2), juce::Justification::topLeft, 2);

    auto scoreArea = inner.removeFromTop (78);
    g.setColour (juce::Colour (0xff171e19));
    g.fillRoundedRectangle (scoreArea.toFloat(), 14.0f);
    g.setColour (shiftResolved ? (shiftWin ? juce::Colour (0xff9ad18b) : juce::Colour (0xffeb7564)) : amber (0.85f));
    g.setFont (juce::FontOptions (16.0f, juce::Font::bold));
    g.drawText ("WATCH FILE", scoreArea.removeFromTop (22), juce::Justification::centredLeft);
    g.setFont (juce::FontOptions (14.0f));
    g.setColour (juce::Colours::white.withAlpha (0.86f));
    g.drawText ("clean watches " + juce::String (successfulShifts), scoreArea.removeFromTop (18), juce::Justification::topLeft);
    g.drawText ("bad watches " + juce::String (failedShifts), scoreArea.removeFromTop (18), juce::Justification::topLeft);
    g.drawText (shiftResolved ? "board settled" : "board live", scoreArea, juce::Justification::topLeft, true);

    g.setColour (juce::Colour (0xff171e19));
    g.fillRoundedRectangle (inner.toFloat(), 14.0f);
    g.setColour (phosphor (0.84f));
    g.setFont (juce::FontOptions (16.0f, juce::Font::bold));
    g.drawText ("TRACK FILE", inner.removeFromTop (22), juce::Justification::centredLeft);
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
        g.drawText (line, inner.removeFromTop (18), juce::Justification::topLeft);
    }
}

void MainComponent::paintTelephone (juce::Graphics& g, juce::Rectangle<int> area)
{
    g.setColour (juce::Colour (0xff141110));
    g.fillRoundedRectangle (area.toFloat(), 20.0f);
    g.setColour (juce::Colour (0xff54463b));
    g.drawRoundedRectangle (area.toFloat().reduced (1.0f), 20.0f, 1.8f);

    auto inner = area.reduced (16);
    auto header = inner.removeFromTop (26);
    auto body = inner;

    g.setColour (amber (0.90f));
    g.setFont (juce::FontOptions (18.0f, juce::Font::bold));
    g.drawText ("LINE 4 // FIELD PHONE", header, juce::Justification::centredLeft);

    auto left = body.removeFromLeft (body.proportionOfWidth (0.34f));
    auto right = body;

    g.setColour (juce::Colour (0xff231c18));
    g.fillRoundedRectangle (left.toFloat(), 14.0f);
    g.fillRoundedRectangle (right.toFloat(), 14.0f);

    auto handset = left.reduced (12);
    g.setColour (phoneRinging ? bunkerRed (0.82f) : juce::Colour (0xff7b6a5b));
    g.fillRoundedRectangle (handset.removeFromTop (20).toFloat(), 8.0f);
    handset.removeFromTop (10);
    g.fillEllipse (handset.removeFromTop (38).reduced (4).toFloat());
    handset.removeFromTop (8);
    g.fillRect (handset.removeFromTop (18).reduced (18, 0));
    handset.removeFromTop (8);
    g.fillEllipse (handset.removeFromTop (38).reduced (4).toFloat());

    g.setColour (phoneRinging ? amber (0.96f) : juce::Colours::white.withAlpha (0.72f));
    g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
    g.drawFittedText (phoneRinging ? "RING" : phoneAnswered ? "LIVE" : "IDLE",
                      left.removeFromBottom (22), juce::Justification::centred, 1);

    g.setColour (amber (0.86f));
    g.setFont (juce::FontOptions (15.0f, juce::Font::bold));
    g.drawText (phoneCaller, right.removeFromTop (20), juce::Justification::topLeft);
    g.setColour (juce::Colours::white.withAlpha (0.82f));
    g.setFont (juce::FontOptions (13.5f));
    g.drawFittedText (phoneStatus, right.removeFromTop (34), juce::Justification::topLeft, 2);
    g.drawText (outboundStatus, right.removeFromTop (18), juce::Justification::topLeft);
    g.drawFittedText (phoneTranscript, right.reduced (0, 2), juce::Justification::topLeft, 4);
}

void MainComponent::paintOverlay (juce::Graphics& g)
{
    g.setColour (juce::Colours::black.withAlpha (0.12f));
    for (int y = 0; y < getHeight(); y += 3)
        g.fillRect (0, y, getWidth(), 1);

    juce::ColourGradient vignette (juce::Colours::transparentBlack, (float) getWidth() * 0.5f, (float) getHeight() * 0.5f,
                                   juce::Colours::black.withAlpha (0.55f), (float) getWidth(), (float) getHeight(),
                                   true);
    vignette.addColour (0.55, juce::Colours::transparentBlack);
    g.setGradientFill (vignette);
    g.fillAll();

    g.setColour (amber (0.05f + (scoreboardFlash ? 0.06f : 0.0f)));
    g.fillEllipse ((float) getWidth() * 0.48f, (float) getHeight() * 0.02f, (float) getWidth() * 0.34f, (float) getHeight() * 0.16f);
}
