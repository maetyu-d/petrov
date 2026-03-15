#pragma once

#include <JuceHeader.h>

class MainComponent final : public juce::AudioAppComponent,
                            private juce::Timer,
                            private juce::Slider::Listener,
                            private juce::Button::Listener
{
public:
    MainComponent();
    ~MainComponent() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    void prepareToPlay (int samplesPerBlockExpected, double sampleRate) override;
    void getNextAudioBlock (const juce::AudioSourceChannelInfo& bufferToFill) override;
    void releaseResources() override;

private:
    void timerCallback() override;
    void sliderValueChanged (juce::Slider* slider) override;
    void buttonClicked (juce::Button* button) override;

    void updateSimulation (double dtSeconds);
    void scheduleEchoForContact (int index, double currentTime, double sweepBearing);
    void updateNumbersStations (double dtSeconds);
    void resolveDecodedMessages();
    void updateSignalState();
    void updateThreatAssessment();
    void evaluateDecisionWindow();
    void beginShiftScenario();
    void loadVoiceAssets();
    void triggerStationDigit (const juce::String& stationKey, int digit, double playbackRate, float gain);
    void updateNotebookSummary();
    void updateTelephone (double dtSeconds);
    void addLogLine (const juce::String& line);

    void paintRadar (juce::Graphics&, juce::Rectangle<int> area);
    void paintShortwave (juce::Graphics&, juce::Rectangle<int> area);
    void paintIntel (juce::Graphics&, juce::Rectangle<int> area);
    void paintStatus (juce::Graphics&, juce::Rectangle<int> area);
    void paintTelephone (juce::Graphics&, juce::Rectangle<int> area);
    void paintOverlay (juce::Graphics&);

    struct RadarContact;
    struct EchoEvent;
    struct IntelTemplate;
    struct InterceptState;
    struct NumbersStation;
    struct ShiftScenario;
    struct StationVoiceBank;
    struct StationNotebookEntry;
    struct TelephoneCall;

    std::vector<RadarContact> contacts;
    std::vector<EchoEvent> pendingEchoes;
    std::vector<juce::String> radarBlips;
    std::vector<IntelTemplate> intelTemplates;
    std::vector<NumbersStation> stations;
    std::vector<juce::String> eventLog;
    std::vector<ShiftScenario> scenarios;
    std::vector<StationVoiceBank> voiceBanks;
    std::vector<StationNotebookEntry> notebookEntries;
    std::vector<TelephoneCall> phoneQueue;

    juce::Slider tuningSlider;
    juce::Slider gainSlider;
    juce::TextButton holdButton { "Stand By" };
    juce::TextButton cautionButton { "Yellow Board" };
    juce::TextButton escalateButton { "Red Board" };
    juce::TextButton pinStationButton { "Mark Channel" };
    juce::TextButton flagStationButton { "Mark Suspect" };
    juce::TextButton answerPhoneButton { "Lift Handset" };
    juce::TextButton callCommandButton { "Ring Command" };
    juce::TextButton callListeningPostButton { "Ring Kilo" };
    juce::Label tuningLabel;
    juce::Label gainLabel;

    double simulationTimeSeconds = 0.0;
    double sweepBearingDegrees = 0.0;
    double sweepSpeedDegreesPerSecond = 10.0;
    double previousSweepBearing = 0.0;
    double radarNoise = 0.18;
    double jammerStrength = 0.08;
    double previousSignalStrength = 0.0;
    double tunedFrequency = 9.40;
    double receiverGain = 0.72;
    double currentSignalStrength = 0.0;
    double currentStaticLevel = 0.0;
    double currentSampleRate = 44100.0;
    double noiseState = 0.0;
    double wowPhase = 0.0;
    double crtPhase = 0.0;
    int alertLevel = 0;
    int score = 0;
    int dayIndex = 17;
    int shiftIndex = 0;
    int chosenOutcome = -1;
    int currentScenarioIndex = 0;
    int successfulShifts = 0;
    int failedShifts = 0;
    juce::String dayPad = "48271";
    juce::String tunedStationName = "Band noise";
    juce::String tunedTranscript = "Receiver clear";
    juce::String decodedSummary = "No traffic sheet entered";
    juce::String bunkerStatus = "Polar watch steady";
    juce::String trafficSummary = "Orbital clutter nominal";
    juce::String stationFlavor = "Static, auroral hiss, and distant carrier whistles.";
    juce::String currentObjective = "Establish baseline picture before traffic intensifies.";
    juce::String shiftClockText = "Shift 01  00:00";
    juce::String outcomeBanner = "Board unchanged";
    juce::String scheduleOutlook = "Propagation stable";
    juce::String factionMemorySummary = "Traffic provenance unresolved";
    juce::String stationFeatureSummary = "Multi-net shortwave traffic";
    juce::String notebookSummary = "Notebook clear";
    juce::String phoneStatus = "Line idle";
    juce::String phoneTranscript = "Circuit open";
    juce::String phoneCaller = "No exchange traffic";
    juce::String outboundStatus = "Trunk line free";
    bool shiftResolved = false;
    bool shiftWin = false;
    bool scoreboardFlash = false;
    bool phoneRinging = false;
    bool phoneAnswered = false;
    bool outboundCallActive = false;
    double ringPhase = 0.0;
    double activeCallProgress = 0.0;
    double outboundCooldown = 0.0;
    double outboundResponseTimer = 0.0;
    int activeCallIndex = -1;
    int activeVoiceSampleRate = 22050;
    int currentSpokenDigit = -1;
    double activeVoicePosition = 0.0;
    double activeVoicePlaybackRate = 1.0;
    float activeVoiceGain = 0.0f;
    const juce::AudioBuffer<float>* activeVoiceBuffer = nullptr;
    juce::AudioFormatManager audioFormatManager;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)
};
