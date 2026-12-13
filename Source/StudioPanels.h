#pragma once
#include <JuceHeader.h>

// Visual shell for ODIGO's first Production workspace.
// This component owns presentation only; audio processing remains in MainComponent.
class ProductionStudioView final : public juce::Component
{
public:
    ProductionStudioView();

    void paint(juce::Graphics& g) override;
    void resized() override {}

    juce::Rectangle<int> getTransportBounds() const;
    juce::Rectangle<int> getBrowserBounds() const;
    juce::Rectangle<int> getArrangementBounds() const;
    juce::Rectangle<int> getInspectorBounds() const;
    juce::Rectangle<int> getMixerBounds() const;
    juce::Rectangle<int> getStatusBounds() const;

    // ---- Etat interactif (lu par paint, modifie par MainComponent) ----
    int selectedMenu = -1;
    int selectedBrowserIndex = 0;
    int selectedTrack = 0;
    juce::String loadedClipName;
    juce::String recordedClipName;
    int recordedClipTrack = -1;
    bool isPlayingState = false;
    int audioTrackIndex = 0;
    float playbackProgress = 0.0f;
    float playbackLevel = 0.0f;
    float stripLevels[5] { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
    float stripPeakHold[5] { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
    float trackPanValues[5] { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
    juce::String trackGainLabels[5] { "-1.9 dB", "-1.9 dB", "-1.9 dB", "+0.0 dB", "-1.4 dB" };
    juce::String dynamicSlotNames[5][5];
    bool isRecordingState = false;
    bool liveRecActive = false;
    int liveRecTrackIndex = 3;
    double liveRecStartSec = 0.0;
    double liveRecCurrentSec = 0.0;
    bool liveRecHasRegion = false;
    double liveRegionStartSec = 0.0;
    double liveRegionEndSec = 0.0;
    int liveRegionTrackIndex = 3;
    juce::String liveRegionTitle;
    juce::Array<float> liveWaveformPeaks;
    bool proConsoleActive = true;
    int selectedConsoleChannel = 0;
    float consoleEqHi[3]  { 2.0f,  2.0f,  2.0f };
    float consoleEqMid[3] { 0.0f,  0.0f,  0.0f };
    float consoleEqLo[3]  { -1.5f, -1.5f, -1.5f };
    float consoleFaderNorm[4] { 0.65f, 0.55f, 0.42f, 0.68f };
    float consoleMeterL[4] { 0.58f, 0.48f, 0.35f, 0.62f };
    float consoleMeterR[4] { 0.54f, 0.45f, 0.32f, 0.59f };
    bool consoleMono = false;
    bool consoleDim  = false;
    bool consoleLimit = true;
    float masterOutKnob = 0.72f;
    double integratedLufs = -14.2;
    juce::StringArray proPluginNames;
    juce::StringArray proPluginMeta;
    juce::Rectangle<int> proChRects[3];
    juce::Rectangle<int> proFaderRects[4];
    juce::Rectangle<int> proOpenBtnRects[8];
    juce::Rectangle<int> proMasterFaderRect;
    juce::Rectangle<int> proMonoRect, proDimRect, proLimitRect;
    double tempoBpm = 120.0;
    juce::Rectangle<int> tempoRect;
    juce::Rectangle<int> mRects[5];
    juce::Rectangle<int> sRects[5];
    juce::Rectangle<int> rRects[5];
    juce::Rectangle<int> iRects[5];
    float inputLevel    = 0.0f;
    bool trackRecArmed[5] { false, false, false, false, false };
    // ODIGO_REC_LOOP_TEST : selection de boucle sur 4 temps (beats)
    bool loopEnabled = true;
    double loopStartBeats = 0.0;
    double loopLengthBeats = 4.0;
    juce::Rectangle<int> loopRect;
    juce::Rectangle<int> timelineRect;
    juce::Rectangle<int> rulerRect;
    double playbackSeconds = 0.0;
    // ODIGO_PHASE1
    int    countdownDisplay = 0;       // 4,3,2,1 pendant le decompte
    double recordedClipSeconds = 0.0;  // duree de la derniere prise
    double loadedClipSeconds = 0.0;    // duree du fichier charge
    bool trackMuted[5] { false, false, false, false, false };
    bool trackSolo[5]  { false, false, false, false, false };

    // ---- Zones cliquables (memorisees pendant paint) ----
    int menuAt(juce::Point<int> p) const;
    juce::Rectangle<int> menuScreenArea(int menuIndex) const;
    int categoryAt(juce::Point<int> p) const;
    int laneAt(juce::Point<int> p) const;
    int stripAt(juce::Point<int> p) const;
    int muteAt(juce::Point<int> p) const;
    int soloAt(juce::Point<int> p) const;
    int recordAt(juce::Point<int> p) const;

private:
    juce::Rectangle<int> getContentBounds() const;
    juce::Rectangle<int> getWorkAreaBounds() const;
    juce::Array<juce::Rectangle<int>> menuRects, categoryRects, laneRects, stripRects, muteRects, soloRects;

    const juce::Colour background { 0xff090b0e };
    const juce::Colour surface { 0xff12161b };
    const juce::Colour surfaceRaised { 0xff191f26 };
    const juce::Colour border { 0xff29313a };
    const juce::Colour text { 0xffe8edf2 };
    const juce::Colour muted { 0xff8995a1 };
    const juce::Colour accent { 0xff31a8d0 };
    const juce::Colour record { 0xffe05252 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ProductionStudioView)
};
