#pragma once

#include <JuceHeader.h>
#include <atomic>
#include <thread>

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
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    bool keyPressed (const juce::KeyPress& key) override;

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
    void loadPhoneVoiceAssets();
    void initialiseInternetRelays();
    void loadBundledInternetRelays();
    void startInternetRelayThread();
    void stopInternetRelayThread();
    void runInternetRelayLoop();
    bool refreshInternetRelay (int relayIndex);
    double getBandMinFrequency() const;
    double getBandMaxFrequency() const;
    juce::String getBandLabel() const;
    void setRadioBand (int newBandIndex);
    void triggerStationDigit (const juce::String& stationKey, int digit, double playbackRate, float gain);
    void triggerPhoneClip (const juce::String& clipKey);
    void updateNotebookSummary();
    void updateTelephone (double dtSeconds);
    void addLogLine (const juce::String& line);

    void paintRadar (juce::Graphics&, juce::Rectangle<int> area);
    void paintShortwave (juce::Graphics&, juce::Rectangle<int> area);
    void paintIntel (juce::Graphics&, juce::Rectangle<int> area);
    void paintStatus (juce::Graphics&, juce::Rectangle<int> area);
    void paintTelephone (juce::Graphics&, juce::Rectangle<int> area);
    void paintOverlay (juce::Graphics&);
    void updateCustomControlLayout();

    struct RadarContact;
    struct EchoEvent;
    struct IntelTemplate;
    struct InterceptState;
    struct NumbersStation;
    struct ShiftScenario;
    struct StationVoiceBank;
    struct StationNotebookEntry;
    struct TelephoneCall;
    struct PhoneVoiceClip;
    struct InternetRelay;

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
    std::vector<PhoneVoiceClip> phoneVoiceClips;
    std::vector<InternetRelay> internetRelays;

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
    double staticBedState = 0.0;
    double crackleState = 0.0;
    double heterodynePhaseA = 0.0;
    double heterodynePhaseB = 0.0;
    double heterodynePhaseC = 0.0;
    double staticFlutterPhase = 0.0;
    double lineHumPhase = 0.0;
    double pinkNoiseA = 0.0;
    double pinkNoiseB = 0.0;
    double pinkNoiseC = 0.0;
    double lowRumbleState = 0.0;
    double sputterEnvelope = 0.0;
    double burstEnvelope = 0.0;
    double wowPhase = 0.0;
    double crtPhase = 0.0;
    double radarTrackingPhase = 0.0;
    double radarHeightPhase = 0.0;
    double radarMotorPhase = 0.0;
    double radarAlarmPhase = 0.0;
    double radarFanState = 0.0;
    double radarSnowState = 0.0;
    double phoneBellPhaseA = 0.0;
    double phoneBellPhaseB = 0.0;
    double phoneClapperPhase = 0.0;
    double phoneRingEnvelope = 0.0;
    double lastRadarSweepTickTime = -1000.0;
    double lastRadarDetectionTime = -1000.0;
    double lastRadarIffTime = -1000.0;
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
    juce::String relayFeatureSummary = "Live relay cache cold";
    juce::String notebookSummary = "Notebook clear";
    juce::String phoneStatus = "Line idle";
    juce::String phoneTranscript = "Circuit open";
    juce::String phoneCaller = "No exchange traffic";
    juce::String outboundStatus = "Trunk line free";
    bool shiftResolved = false;
    bool shiftWin = false;
    bool scoreboardFlash = false;
    bool debugInternetRelaySolo = false;
    bool phoneRinging = false;
    bool phoneAnswered = false;
    bool outboundCallActive = false;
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
    const juce::AudioBuffer<float>* activePhoneBuffer = nullptr;
    int activePhoneSampleRate = 22050;
    double activePhonePosition = 0.0;
    float activePhoneGain = 0.0f;
    float phoneLowpassState = 0.0f;
    float phoneHighpassState = 0.0f;
    float phoneHighpassInputState = 0.0f;
    juce::SpinLock internetRelayLock;
    std::unique_ptr<std::thread> internetRelayThread;
    std::atomic<bool> internetRelayThreadShouldExit { false };
    juce::AudioFormatManager audioFormatManager;
    juce::Rectangle<int> tuningSliderBounds;
    juce::Rectangle<int> gainSliderBounds;
    juce::Rectangle<int> holdButtonBounds;
    juce::Rectangle<int> cautionButtonBounds;
    juce::Rectangle<int> escalateButtonBounds;
    juce::Rectangle<int> shortwaveBandButtonBounds;
    juce::Rectangle<int> amBandButtonBounds;
    juce::Rectangle<int> fmBandButtonBounds;
    juce::Rectangle<int> radioPowerButtonBounds;
    juce::Rectangle<int> pinButtonBounds;
    juce::Rectangle<int> flagButtonBounds;
    juce::Rectangle<int> answerButtonBounds;
    juce::Rectangle<int> callCommandButtonBounds;
    juce::Rectangle<int> callListeningButtonBounds;
    juce::Rectangle<int> radarReturnStripBounds;
    int radarReturnScrollOffset = 0;
    enum class DragTarget { none, tuning, gain };
    DragTarget activeDragTarget = DragTarget::none;
    enum class RadioBand { shortwave = 0, am = 1, fm = 2 };
    RadioBand currentRadioBand = RadioBand::shortwave;
    bool radioPoweredOn = true;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)
};
