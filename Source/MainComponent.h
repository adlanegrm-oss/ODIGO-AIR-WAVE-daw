#pragma once
#include <JuceHeader.h>
#include "StudioPanels.h"
#include "OdigoUi.h"
#include "OdigoTrackRecorder.h"
#include "OdigoRack.h"
#include "OdigoPro.h"
#include <atomic>

class MainComponent final : public juce::AudioAppComponent,
                            public juce::AudioIODeviceCallback,
                            private juce::Button::Listener,
                            private juce::Slider::Listener,
                            private juce::Timer,
                            private juce::MidiInputCallback
{
public:
    MainComponent();
    ~MainComponent() override;

    void prepareToPlay(int samplesPerBlockExpected, double sampleRate) override;
    void getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill) override;
    void releaseResources() override;

    void audioDeviceIOCallbackWithContext(const float* const* inputChannelData,
                                          int numInputChannels,
                                          float* const* outputChannelData,
                                          int numOutputChannels,
                                          int numSamples,
                                          const juce::AudioIODeviceCallbackContext& context) override;
    void audioDeviceAboutToStart(juce::AudioIODevice* device) override;
    void audioDeviceStopped() override;
void paint(juce::Graphics& g) override;
    void resized() override;

private:
    juce::TextButton zoomOutButton { "-" }, zoomResetButton { "100%" }, zoomInButton { "+" };
    float uiZoomScale = 0.85f;
    int selectedTrackIndex = 0;
    void setUiZoom(float newScale);
    void applyZoomedLayout();
    juce::TextButton menuFileButton { "FILE" }, menuTrackButton { "TRACK" },
                     menuMixerButton { "MIXER" }, menuPluginsButton { "PLUGINS" },
                     menuViewButton { "VIEW" };
    void openStudioMenu(int menuIndex);
    void openTrackOptionsMenu(int trackIdx);
    void reloadLibraryEntries();
    void mouseDown(const juce::MouseEvent& e) override;
    juce::OwnedArray<juce::TextButton> studioMenuButtons;
    bool libraryCollapsed   = false;
    bool inspectorCollapsed = false;
    bool mixerCollapsed     = false;
    juce::TextButton toggleLibraryBtn   { juce::CharPointer_UTF8("\xe2\x96\xbc") };
    juce::TextButton toggleInspectorBtn { juce::CharPointer_UTF8("\xe2\x96\xbc") };
    juce::TextButton toggleMixerBtn     { juce::CharPointer_UTF8("\xe2\x96\xbc") };
    void updateCollapseTriangles();
    const juce::StringArray studioMenuTitles {
        "Fichier", "Edition", "Projet", "Piste", "Region", "Audio", "MIDI",
        "Transport", "Mixage", "Plugins", "Affichage", "Fenetre", "Aide"
    };
    std::unique_ptr<juce::FileChooser> audioFileChooser;
    void buttonClicked(juce::Button* button) override;
    void sliderValueChanged(juce::Slider* slider) override;
    void timerCallback() override;
    void handleIncomingMidiMessage(juce::MidiInput*, const juce::MidiMessage& message) override;

    void loadAudioFile();
    void startRecording();
    void stopRecording();
    void refreshMidiInputs();
    void initMidiInputs();
    void showMidiMenu();
    void openAudioSettings();
    void newProject();
    void openProject();
    void saveProject(bool saveAs);
    bool handleMenuCommand(int res);
    void drawPanel(juce::Graphics&, juce::Rectangle<int>, const juce::String&);
    void styleButton(juce::TextButton&);
    void updateStatus(const juce::String&);

    juce::AudioFormatManager formatManager;
    juce::AudioTransportSource transport;
    std::unique_ptr<juce::AudioFormatReaderSource> readerSource;
    juce::File currentAudioFile;

    juce::TextButton loadButton { "LOAD AUDIO" }, playButton { "PLAY" }, stopButton { "STOP" },
                     recordButton { "REC" }, midiButton { "MIDI INPUT" };
    juce::Slider masterSlider, vocalSlider, instrumentalSlider;
    juce::Label masterLabel, vocalLabel, instrumentalLabel, statusLabel, fileLabel, midiLabel;
    juce::ComboBox midiCombo;
std::unique_ptr<juce::AudioFormatWriter::ThreadedWriter> threadedWriter;
    juce::TimeSliceThread writerThread { "Odigo WAV Writer" };
    juce::CriticalSection writerLock;
    std::atomic<juce::AudioFormatWriter::ThreadedWriter*> activeWriter { nullptr };
    std::atomic<bool> isRecording { false };
    std::atomic<int>  countdownBeatsRemaining { 0 };
    std::atomic<bool> countdownActive { false };
    std::atomic<bool> recordStartRequested { false };
    std::atomic<bool> metronomeOn { false };
    juce::AudioTransportSource voiceTransport;
    std::unique_ptr<juce::AudioFormatReaderSource> voiceReaderSource;
    juce::AudioBuffer<float> voiceBuf;
    juce::File voiceFile;
    std::atomic<bool> voiceLoaded { false };
    std::atomic<int>  voiceDelayLeft { 0 };
    double voiceOffsetSec = 0.0;
    double voiceLastPos = 0.0, voiceLastTime = 0.0;
    bool   voiceLastPlaying = false;
    double            metroPhase = 0.0;
    int               metroClickLeft = 0;
    double            countdownSampleCounter = 0.0;
    double            samplesPerBeat = 0.0;
    std::atomic<float> inputPeak { 0.0f }, outputPeak { 0.0f };
    std::atomic<int> midiNote { -1 };
    double currentSampleRate = 44100.0;
    juce::Colour orange { 0xffff9b32 };
    juce::Colour panel { 0xff202326 };
    juce::Colour panel2 { 0xff292d30 };
    ProductionStudioView studioView;
    int recordingTrackIndex = 0;


        // ---- Interface style Logic (OdigoUi.h) ----
    odigo::TopBar odigoTopBar;
    odigo::LibraryPanel odigoLibrary;
    odigo::TrackHeaders odigoTracks;
    bool overlaysReady = false;
    int frontCountdown = 8;
    bool muteFlags[5] { false, false, false, false, false };
    bool soloFlags[5] { false, false, false, false, false };
    bool gMuted[3] { false, false, false };
    double keptValue[3] { 1.0, 1.0, 1.0 };
    void layoutOverlays(bool bringToFront);
    void loadAudioFromFile(const juce::File& file);
    void applyMuteSolo();
    void loadVoiceFromFile(const juce::File& file);
    void syncVoice();
    void clearVoice();
        // ---- Mixer / VST / machines / bibliotheque / inspecteur (OdigoRack.h) ----
    odigo::PluginRack odigoRack;
    odigo::PluginLibrary odigoPluginLib { odigoRack };
    odigo::RackPanel odigoRackPanel { odigoRack };
    odigo::InspectorPanel odigoInspector { odigoRack };
    odigo::TrackRecorder odigoRecorder;
    odigo::LiveWaveformOverlay odigoLiveWave { odigoRecorder };
        // ---- Menus contextuels, catalogue, raccourcis (OdigoPro.h) ----
    juce::TextButton catalogBtn { "Catalogue VST / Banques" };
    std::unique_ptr<odigo::CatalogWindow> catalogWindow;
    odigo::ProMouseListener proMouse;
    odigo::ShortcutHandler proShortcuts;
    bool proReady = false;
    void initPro();
    void updateProLayout();
    bool handleProContextMenu(const juce::MouseEvent& e);
    void showProTrackMenu(int idx);
    void showProMachineMenu();
    void showRenameBox(int idx);
    void showCatalog(int tab);
    // ---- Remplacement Bibliotheque : EQ 3 bandes + Channel Strip + Gestion VST ----
    juce::Label eqPanelHeader { {}, "EQ / CHANNEL STRIP / VST" };
    juce::Slider eqLowSlider, eqMidSlider, eqHighSlider, stripTrimSlider, stripPanSlider;
    juce::Label eqLowLabel { {}, "LOW" }, eqMidLabel { {}, "MID" }, eqHighLabel { {}, "HIGH" },
                stripTrimLabel { {}, "TRIM" }, stripPanLabel { {}, "PAN" };
    juce::TextButton vstScanBtn { "Scan VST3" }, vstSlot1Btn { "Slot 1: Vide" }, vstSlot2Btn { "Slot 2: Vide" }, vstCatBtn { "Catalogue VST" };
    juce::dsp::IIR::Filter<float> trackLowFilter[2], trackMidFilter[2], trackHighFilter[2];
    void updateChannelStripControls();
    void updateEqCoefficients();
    double recAnchorPosSec = 0.0;
    int recTargetTrack = 3;
    float recWaveformAccumulator = 0.0f;
    int recWaveformSampleCounter = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
    juce::TextButton importLibraryBtn;
};








