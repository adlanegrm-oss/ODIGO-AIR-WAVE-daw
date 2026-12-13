#include "MainComponent.h"

MainComponent::MainComponent()
{
    formatManager.registerBasicFormats();
    addAndMakeVisible(studioView);
    addAndMakeVisible(odigoLiveWave);
    odigoLiveWave.setVisible(false); // ODIGO_UI_OVERLAP_FIX
    studioView.setInterceptsMouseClicks(false, false);
    studioView.addMouseListener(this, true);
    setAudioChannels(2, 2);
    juce::AudioAppComponent::deviceManager.addAudioCallback(this);
    initMidiInputs();
writerThread.startThread();

    auto setupSlider = [this](juce::Slider& s, juce::Label& l, const juce::String& name, double initial)
    {
        s.setSliderStyle(juce::Slider::LinearVertical);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 64, 20);
        s.setRange(0.0, 1.5, 0.01);
        s.setValue(initial);
        s.setColour(juce::Slider::thumbColourId, orange);
        s.setColour(juce::Slider::trackColourId, orange);
        s.setColour(juce::Slider::backgroundColourId, juce::Colour(0xff111416));
        s.addListener(this);
        l.setText(name, juce::dontSendNotification);
        l.setJustificationType(juce::Justification::centred);
        l.setColour(juce::Label::textColourId, juce::Colours::white);
        addAndMakeVisible(s);
        addAndMakeVisible(l);
    };

    for (auto* tb : { &toggleLibraryBtn, &toggleInspectorBtn, &toggleMixerBtn })
    {
        tb->setColour(juce::TextButton::buttonColourId, juce::Colour(0xff18202c));
        tb->setColour(juce::TextButton::textColourOffId, juce::Colour(0xffe56b4e));
        addAndMakeVisible(tb);
    }

    toggleLibraryBtn.onClick = [this] {
        libraryCollapsed = !libraryCollapsed;
        updateCollapseTriangles();
        resized();
    };

    toggleInspectorBtn.onClick = [this] {
        inspectorCollapsed = !inspectorCollapsed;
        updateCollapseTriangles();
        resized();
    };

    toggleMixerBtn.onClick = [this] {
        mixerCollapsed = !mixerCollapsed;
        updateCollapseTriangles();
        resized();
    };

    updateCollapseTriangles();

    for (auto* b : { &loadButton, &playButton, &stopButton, &recordButton, &midiButton })
    {
        styleButton(*b);
        b->addListener(this);
        addAndMakeVisible(b);
    }

    setupSlider(masterSlider, masterLabel, "MASTER", 0.85);
    setupSlider(vocalSlider, vocalLabel, "VOCAL", 1.0);
    setupSlider(instrumentalSlider, instrumentalLabel, "INSTRUMENTAL", 0.8);

    statusLabel.setText("SYSTEM READY  |  AUDIO ENGINE INITIALIZING", juce::dontSendNotification);
    statusLabel.setColour(juce::Label::textColourId, orange);
    fileLabel.setText("AUCUN FICHIER AUDIO CHARGE", juce::dontSendNotification);
    midiLabel.setText("MIDI: waiting for input", juce::dontSendNotification);

    for (auto* l : { &statusLabel, &fileLabel, &midiLabel })
    {
        l->setColour(juce::Label::textColourId, juce::Colours::white.withAlpha(0.78f));
        addAndMakeVisible(l);
    }
    midiCombo.setTextWhenNothingSelected("Select MIDI device");
    midiCombo.setColour(juce::ComboBox::backgroundColourId, panel2);
    midiCombo.setColour(juce::ComboBox::textColourId, juce::Colours::white);
    addAndMakeVisible(midiCombo);
    refreshMidiInputs();

    setSize(1240, 660);
        for (auto* mb : { &menuFileButton, &menuTrackButton, &menuMixerButton, &menuPluginsButton, &menuViewButton })
    {
        mb->setVisible(false);
        mb->setColour(juce::TextButton::buttonColourId, juce::Colour(0xff18202c));
        mb->setColour(juce::TextButton::textColourOffId, juce::Colour(0xffe2e8f0));
        mb->onClick = [this, mb]() {
            if (mb == &menuFileButton) openStudioMenu(0);
            else if (mb == &menuTrackButton) openStudioMenu(1);
            else if (mb == &menuMixerButton) openStudioMenu(2);
            else if (mb == &menuPluginsButton) openStudioMenu(3);
            else openStudioMenu(4);
        };
        addAndMakeVisible(mb);
    }
        auto applyDbFormat = [](juce::Slider& sl) {
        sl.setNumDecimalPlacesToDisplay(1);
        sl.textFromValueFunction = [](double v) {
            if (v <= 0.0001) return juce::String("-inf dB");
            const double db = 20.0 * std::log10(v);
            const double r = std::round(db * 10.0) / 10.0;
            return (r >= 0.0 ? juce::String("+") : juce::String()) + juce::String(r, 1) + " dB";
        };
        sl.valueFromTextFunction = [](const juce::String& txt) {
            const double db = txt.upToFirstOccurrenceOf("dB", false, false).trim().getDoubleValue();
            return std::pow(10.0, db / 20.0);
        };
        sl.updateText();
    };
    applyDbFormat(instrumentalSlider);
    applyDbFormat(vocalSlider);
    applyDbFormat(masterSlider);
        for (auto* zb : { &zoomOutButton, &zoomResetButton, &zoomInButton })
    {
        zb->setColour(juce::TextButton::buttonColourId, juce::Colour(0xff1e293b));
        zb->setColour(juce::TextButton::textColourOffId, juce::Colour(0xfff8fafc));
        addAndMakeVisible(zb);
    }
    zoomOutButton.onClick   = [this]() { setUiZoom(uiZoomScale - 0.05f); };
    zoomResetButton.onClick = [this]() { setUiZoom(1.00f); };
    zoomInButton.onClick    = [this]() { setUiZoom(uiZoomScale + 0.05f); };
        studioMenuButtons.clear();
    for (int idx = 0; idx < studioMenuTitles.size(); ++idx)
    {
        auto* btn = new juce::TextButton(studioMenuTitles[idx]);
        btn->setColour(juce::TextButton::buttonColourId, juce::Colour(0xff151c28));
        btn->setColour(juce::TextButton::textColourOffId, juce::Colour(0xffe2e8f0));
        btn->onClick = [this, idx]() { openStudioMenu(idx); };
        addAndMakeVisible(btn);
        studioMenuButtons.add(btn);
    }
    startTimerHz(30);
}

MainComponent::~MainComponent()
{
    juce::AudioAppComponent::deviceManager.removeMidiInputDeviceCallback({}, this);
    juce::AudioAppComponent::deviceManager.removeAudioCallback(this);
    stopTimer();
    stopRecording();
    transport.stop();
    transport.setSource(nullptr);
    shutdownAudio();
    voiceTransport.setSource(nullptr);
    voiceReaderSource.reset();
    writerThread.stopThread(2000);
}

void MainComponent::styleButton(juce::TextButton& b)
{
    b.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff34393d));
    b.setColour(juce::TextButton::buttonOnColourId, orange);
    b.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    b.setColour(juce::TextButton::textColourOnId, juce::Colour(0xff17191b));
    b.setConnectedEdges(juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight);
}

void MainComponent::prepareToPlay(int samplesPerBlockExpected, double sampleRate)
{
    odigoRecorder.prepare(sampleRate, samplesPerBlockExpected);
    odigoRack.prepare(sampleRate, samplesPerBlockExpected);
    currentSampleRate = sampleRate;
    transport.prepareToPlay(samplesPerBlockExpected, sampleRate);
    voiceTransport.prepareToPlay(samplesPerBlockExpected, sampleRate);
    voiceBuf.setSize(2, juce::jmax(samplesPerBlockExpected, 16384));
}

std::atomic<float> currentOutputPeak { 0.0f };
std::atomic<int> audioCallbackCount { 0 };
std::atomic<int> audioCallbackChannels { 0 };
std::atomic<float> currentInputPeak  { 0.0f };

void MainComponent::audioDeviceIOCallbackWithContext(
    const float* const* inputChannelData,
    int numInputChannels,
    float* const* outputChannelData,
    int numOutputChannels,
    int numSamples,
    const juce::AudioIODeviceCallbackContext& context)
{
    audioCallbackCount.fetch_add(1);
    audioCallbackChannels.store(numInputChannels);

    juce::ignoreUnused(context);
    for (int ch = 0; ch < numOutputChannels; ++ch)
        if (outputChannelData[ch] != nullptr)
            juce::FloatVectorOperations::clear(outputChannelData[ch], numSamples);

    if (inputChannelData == nullptr || numInputChannels <= 0 || numSamples <= 0)
    {
        currentInputPeak.store(0.0f);
        return;
    }

    float peak = 0.0f;

    for (int channel = 0; channel < numInputChannels; ++channel)
    {
        const float* data = inputChannelData[channel];
        if (data == nullptr)
            continue;

        for (int sample = 0; sample < numSamples; ++sample)
            peak = juce::jmax(peak, std::abs(data[sample]));
    }

    currentInputPeak.store(peak);

    if (odigoRecorder.isRecording())
        odigoRecorder.captureInputBlock(inputChannelData, numInputChannels, numSamples);
}

void MainComponent::audioDeviceAboutToStart(juce::AudioIODevice* device)
{
    if (device != nullptr)
    {
        currentSampleRate = device->getCurrentSampleRate();
        odigoRecorder.prepare(currentSampleRate, device->getCurrentBufferSizeSamples());
    }
}

void MainComponent::audioDeviceStopped()
{
    currentInputPeak.store(0.0f);
}
void MainComponent::getNextAudioBlock(const juce::AudioSourceChannelInfo& info)
{
    auto* buffer = info.buffer;
    if (buffer == nullptr || info.numSamples <= 0) return;

    // 1. Mesure du pic d'entrÃƒÂ©e (input device) AVANT tout traitement
    float inPeak = 0.0f;
    const int inCh = buffer->getNumChannels();
    for (int c = 0; c < inCh; ++c)
    {
        const auto* r = buffer->getReadPointer(c, info.startSample);
        if (r != nullptr)
            for (int s = 0; s < info.numSamples; ++s)
                inPeak = juce::jmax(inPeak, std::abs(r[s]));
    }
    currentInputPeak.store(inPeak);

    // 2. Capture du VRAI signal d'entrÃƒÂ©e pour le TrackRecorder (piste armÃƒÂ©e)
    // ODIGO_PHASE1 : capture UNIQUEMENT dans audioDeviceIOCallbackWithContext (sinon chaque bloc etait ecrit 2 fois)
// 3. Post-process rack
    odigo::ScopedPostProcess odigoPost(odigoRack, info);

    // 4. Clear + transport (playback)
    info.clearActiveBufferRegion();
    juce::AudioSourceChannelInfo transportInfo(buffer, info.startSample, info.numSamples);
    transport.getNextAudioBlock(transportInfo);

    // Inserts de la piste audio principale (jamais deux fois la meme instance par bloc)
    const int voiceTrack = studioView.recordedClipTrack;
    const int mainTrack = studioView.audioTrackIndex;
    if (! (voiceLoaded.load() && mainTrack == voiceTrack))
        odigoRack.processTrackInserts(mainTrack, *buffer, info.startSample, info.numSamples);

    // 5. Application des gains (Master reste indÃƒÂ©pendant pour l'ÃƒÂ©coute)
    const int channels = buffer->getNumChannels();
    float peak = 0.0f;
    const float instGain = static_cast<float>(instrumentalSlider.getValue());
    const float masterGain = static_cast<float>(masterSlider.getValue());
    for (int ch = 0; ch < channels; ++ch)
    {
        auto* data = buffer->getWritePointer(ch, info.startSample);
        for (int i = 0; i < info.numSamples; ++i)
        {
            data[i] *= instGain * masterGain;
            peak = juce::jmax(peak, std::abs(data[i]));
        }
    }
    // Piste voix enregistree, mixee par-dessus l'instrumental
    if (voiceLoaded.load() && ! isRecording.load()
        && info.numSamples <= voiceBuf.getNumSamples())
    {
        voiceBuf.clear(0, info.numSamples);
        if (transport.isPlaying())
        {
            int offs = 0;
            const int dl = voiceDelayLeft.load();
            if (dl > 0) { offs = juce::jmin(dl, info.numSamples); voiceDelayLeft.store(dl - offs); }
            const int n = info.numSamples - offs;
            if (n > 0)
            {
                juce::AudioSourceChannelInfo vi(&voiceBuf, offs, n);
                voiceTransport.getNextAudioBlock(vi);
            }
        }

        // Effets de la piste voix uniquement (le silence laisse finir les reverbs)
        odigoRack.processTrackInserts(voiceTrack, voiceBuf, 0, info.numSamples);

        const float vg = static_cast<float>(vocalSlider.getValue()) * masterGain;
        const int nCh = juce::jmin(channels, voiceBuf.getNumChannels());
        for (int ch = 0; ch < nCh; ++ch)
            buffer->addFrom(ch, info.startSample, voiceBuf, ch, 0, info.numSamples, vg);
        for (int ch = 0; ch < channels; ++ch)
            peak = juce::jmax(peak, buffer->getMagnitude(ch, info.startSample, info.numSamples));
    }
    currentOutputPeak.store(peak);
    outputPeak.store(peak);

    // Metronome
    if (metronomeOn.load() && (transport.isPlaying() || isRecording.load()))
    {
        const double sr = currentSampleRate > 0.0 ? currentSampleRate : 44100.0;
        const double spb = sr * 60.0 / juce::jmax(40.0, studioView.tempoBpm);
        for (int i = 0; i < info.numSamples; ++i)
        {
            metroPhase += 1.0;
            if (metroPhase >= spb) { metroPhase -= spb; metroClickLeft = 480; }
            if (metroClickLeft > 0)
            {
                const float env = (float) metroClickLeft / 480.0f;
                const float v = 0.25f * env * std::sin(6.2831853f * 1500.0f * (float) (480 - metroClickLeft) / (float) sr);
                for (int ch = 0; ch < channels; ++ch)
                    buffer->getWritePointer(ch, info.startSample)[i] += v;
                --metroClickLeft;
            }
        }
    }

    // 6. DÃƒÂ©compte audible 4 temps
    if (countdownActive.load())
    {
        const double bpm = juce::jmax(40.0, studioView.tempoBpm);
        samplesPerBeat = (currentSampleRate > 0.0 ? currentSampleRate : 44100.0) * 60.0 / bpm;

        for (int i = 0; i < info.numSamples; ++i)
        {
            countdownSampleCounter += 1.0;
            if (countdownSampleCounter >= samplesPerBeat)
            {
                countdownSampleCounter -= samplesPerBeat;
                int remaining = countdownBeatsRemaining.fetch_sub(1) - 1;
                if (remaining <= 0)
                {
                    countdownActive.store(false);
                    recordStartRequested.store(true); // demande de dÃƒÂ©marrage sur le thread interface
                    break;
                }
                // Clic simple
                const float click = 0.35f;
                for (int ch = 0; ch < channels; ++ch)
                    { auto* d = buffer->getWritePointer(ch, info.startSample); const float sr = (float) juce::jmax(1.0, currentSampleRate); for (int k = i; k < juce::jmin(info.numSamples, i + 480); ++k) d[k] += click * std::sin(6.2831853f * 1000.0f * (float) (k - i) / sr) * (1.0f - (float) (k - i) / 480.0f); }
            }
        }
    }
}

void MainComponent::releaseResources()
{
    transport.releaseResources();
    voiceTransport.releaseResources();
}

void MainComponent::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff090b0e));
}
void MainComponent::drawPanel(juce::Graphics& g, juce::Rectangle<int> r, const juce::String& title)
{
    g.setColour(panel);
    g.fillRoundedRectangle(r.toFloat(), 9.0f);
    g.setColour(juce::Colour(0xff41484d));
    g.drawRoundedRectangle(r.toFloat(), 9.0f, 1.0f);
    g.setColour(orange);
    g.fillRoundedRectangle((float)r.getX() + 14.0f, (float)r.getY() + 13.0f, 3.0f, 15.0f, 1.0f);
    g.setColour(juce::Colours::white.withAlpha(0.75f));
    g.setFont(11.0f);
    g.drawText(title, r.getX() + 25, r.getY() + 11, r.getWidth() - 40, 18, juce::Justification::left);
}

void MainComponent::resized()
{
    layoutOverlays(true);
    // Anciens boutons JUCE de menu : remplaces par la barre dessinee dans studioView.
    for (auto* mb : { &menuFileButton, &menuTrackButton, &menuMixerButton, &menuPluginsButton, &menuViewButton })
    {
        mb->setAlpha(0.0f);
        mb->setInterceptsMouseClicks(false, false);
    }
    for (auto* sb : studioMenuButtons)
    {
        sb->setAlpha(0.0f);
        sb->setInterceptsMouseClicks(false, false);
    }
    applyZoomedLayout();
}

void MainComponent::applyZoomedLayout()
{
    const float s = juce::jlimit(0.65f, 1.35f, uiZoomScale);
    const int logicalW = juce::jmax(800, (int)std::round((float)getWidth() / s));
    const int logicalH = juce::jmax(500, (int)std::round((float)getHeight() / s));
    studioView.setTransform(juce::AffineTransform::scale(s));
    studioView.setBounds(0, 0, logicalW, logicalH);
    odigoLiveWave.setBounds(studioView.getBounds().reduced(12, 8));
    odigoLiveWave.toFront(false);
    studioView.toBack();
const int menuBarY = 10;
    int menuX = 250;
    const int menuW = 68;
    const int menuGap = 6;
    for (auto* mb : { &menuFileButton, &menuTrackButton, &menuMixerButton, &menuPluginsButton, &menuViewButton })
    {
        mb->setVisible(false);
        mb->setBounds(menuX, menuBarY, menuW, 24);
        menuX += menuW + menuGap;
    }

    auto transportArea = studioView.getTransportBounds().reduced(12, 26);
    loadButton.setBounds(transportArea.removeFromLeft(112));
    transportArea.removeFromLeft(7);
    playButton.setBounds(transportArea.removeFromLeft(66));
    transportArea.removeFromLeft(5);
    stopButton.setBounds(transportArea.removeFromLeft(66));
    transportArea.removeFromLeft(5);
    recordButton.setBounds(transportArea.removeFromLeft(72));

    midiCombo.setBounds(transportArea.removeFromRight(174));
    transportArea.removeFromRight(7);
    midiButton.setBounds(transportArea.removeFromRight(98));

    auto arrangement = studioView.getArrangementBounds();
    // fileLabelX supprime (inutilise)
    fileLabel.setFont(juce::Font(juce::FontOptions(9.5f, juce::Font::bold)));
    fileLabel.setJustificationType(juce::Justification::centredRight);
    fileLabel.setBounds(arrangement.getX() + 240, arrangement.getY() + 6, juce::jmax(80, arrangement.getWidth() - 254), 14); fileLabel.setVisible(false);

    auto mixerScreen = studioView.getMixerBounds().transformedBy(studioView.getTransform());
    auto stripsArea = mixerScreen.reduced((int)std::round(8.0f * s), (int)std::round(6.0f * s));
    stripsArea.removeFromTop((int)std::round(20.0f * s));
    const int stripCount = 5;
    const int stripGap = (int)std::round(5.0f * s);
    const int stripW = juce::jmax(40, (stripsArea.getWidth() - stripGap * (stripCount - 1)) / stripCount);
    const int faderTop = stripsArea.getY() + (int)std::round(115.0f * s);
    const int faderH = juce::jmax(36, stripsArea.getHeight() - (int)std::round(138.0f * s));

    auto placeStrip = [&](int index, juce::Label& label, juce::Slider& slider)
    {
        const int x = stripsArea.getX() + index * (stripW + stripGap);
        label.setVisible(false);
        slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, juce::jmax(64, stripW - 8), 16);
        slider.setBounds(x + (stripW / 2) - (int)std::round(28.0f * s),
                         faderTop,
                         (int)std::round(44.0f * s),
                         faderH);
    };

    placeStrip(0, instrumentalLabel, instrumentalSlider);
    placeStrip(3, vocalLabel, vocalSlider);
    placeStrip(4, masterLabel, masterSlider);

    auto inspectorScreen = studioView.getInspectorBounds().transformedBy(studioView.getTransform());
    midiLabel.setFont(juce::Font(juce::FontOptions(9.0f)));
    midiLabel.setBounds(inspectorScreen.getX() + 10, inspectorScreen.getBottom() - 22,
                        juce::jmax(50, inspectorScreen.getWidth() - 20), 16);

    // 1. Coin haut-droit du cadre BIBLIOTHEQUE (gauche)
    auto browserScreen = studioView.getBrowserBounds().transformedBy(studioView.getTransform());
    toggleLibraryBtn.setBounds(browserScreen.getRight() - 28, browserScreen.getY() + 4, 22, 20);
    toggleLibraryBtn.setVisible(true);

    // 2. Coin haut-droit du cadre INSPECTEUR / CANAL (droite)
    auto inspectorButtonArea = studioView.getInspectorBounds().transformedBy(studioView.getTransform());
    toggleInspectorBtn.setBounds(inspectorButtonArea.getRight() - 28, inspectorButtonArea.getY() + 4, 22, 20);
    toggleInspectorBtn.setVisible(true);

    // 3. Coin haut-droit du cadre MIXER / VST / MACHINES / BUS (bas)
    auto mixerButtonArea = studioView.getMixerBounds().transformedBy(studioView.getTransform());
    toggleMixerBtn.setBounds(mixerButtonArea.getRight() - 28, mixerButtonArea.getY() + 4, 22, 20);
    toggleMixerBtn.setVisible(true);

    auto statusScreen = studioView.getStatusBounds().transformedBy(studioView.getTransform());
    statusLabel.setBounds(statusScreen);
statusLabel.setJustificationType(juce::Justification::centredLeft);
statusLabel.setMinimumHorizontalScale(0.8f);

    // Boutons Zoom (- / 100% / +) toujours accessibles en haut a droite du transport
        // Barre de menus principale sur une seule ligne propre en haut
    const int topMenuY = (int)std::round(8.0f * s);
    const int topMenuH = (int)std::round(20.0f * s);
    const int topMenuGap = (int)std::round(3.0f * s);
    int topMenuX = (int)std::round(230.0f * s);
    const int zoomReserveW = (int)std::round(135.0f * s);
    const int availMenuW = juce::jmax(120, getWidth() - topMenuX - zoomReserveW);
    const int eachMenuW = juce::jmax(42, (availMenuW - topMenuGap * (studioMenuButtons.size() - 1)) / juce::jmax(1, studioMenuButtons.size()));

    for (auto* btn : studioMenuButtons)
    {
        btn->setBounds(topMenuX, topMenuY, eachMenuW, topMenuH);
        btn->setVisible(true);
        btn->toFront(false);
        topMenuX += eachMenuW + topMenuGap;
    }
    const int zoomY = (int)std::round(10.0f * s);
    const int zBtnW = juce::jmax(28, (int)std::round(36.0f * s));
    const int zBtnH = juce::jmax(18, (int)std::round(22.0f * s));
    const int zGap  = juce::jmax(3,  (int)std::round(4.0f * s));
    int zRight = getWidth() - (int)std::round(16.0f * s);
    zoomInButton.setBounds(zRight - zBtnW, zoomY, zBtnW, zBtnH);
    zRight -= (zBtnW + zGap);
    zoomResetButton.setBounds(zRight - (int)std::round(44.0f * s), zoomY, (int)std::round(44.0f * s), zBtnH);
    zRight -= ((int)std::round(44.0f * s) + zGap);
    zoomOutButton.setBounds(zRight - zBtnW, zoomY, zBtnW, zBtnH);
}

void MainComponent::setUiZoom(float newScale)
{
    uiZoomScale = juce::jlimit(0.65f, 1.35f, newScale);
    zoomResetButton.setButtonText(juce::String((int)std::round(uiZoomScale * 100.0f)) + "%");
    applyZoomedLayout();
    // Synchronisation Console Pro (EQ / Faders / VU-meters / LUFS / VST)
    {
        const float lPk = juce::jlimit(0.0f, 1.0f, studioView.playbackLevel * 0.95f + studioView.inputLevel * 0.55f);
        const float rPk = juce::jlimit(0.0f, 1.0f, studioView.playbackLevel * 0.90f + studioView.inputLevel * 0.52f);
        studioView.consoleMeterL[0] = lPk * (float)instrumentalSlider.getValue();
        studioView.consoleMeterR[0] = rPk * (float)instrumentalSlider.getValue();
        studioView.consoleMeterL[1] = juce::jmax(studioView.inputLevel, lPk * 0.8f) * (float)vocalSlider.getValue();
        studioView.consoleMeterR[1] = juce::jmax(studioView.inputLevel, rPk * 0.8f) * (float)vocalSlider.getValue();
        studioView.consoleMeterL[2] = lPk * 0.45f;
        studioView.consoleMeterR[2] = rPk * 0.45f;
        studioView.consoleMeterL[3] = lPk * (float)masterSlider.getValue();
        studioView.consoleMeterR[3] = rPk * (float)masterSlider.getValue();

        studioView.consoleFaderNorm[0] = juce::jlimit(0.0f, 1.0f, (float)(instrumentalSlider.getValue() / 1.5));
        studioView.consoleFaderNorm[1] = juce::jlimit(0.0f, 1.0f, (float)(vocalSlider.getValue() / 1.5));
        studioView.consoleFaderNorm[2] = 0.42f;
        studioView.consoleFaderNorm[3] = juce::jlimit(0.0f, 1.0f, (float)(masterSlider.getValue() / 1.5));

        const float peakRef = juce::jmax(0.0001f, juce::jmax(studioView.consoleMeterL[3], studioView.consoleMeterR[3]));
        const double dbEst = juce::Decibels::gainToDecibels(peakRef);
        studioView.integratedLufs = juce::jlimit(-48.0, -4.0, dbEst - 6.0);

        studioView.proPluginNames.clear();
        studioView.proPluginMeta.clear();
        const auto types = odigoRack.known.getTypes();
        for (int i = 0; i < juce::jmin(7, types.size()); ++i)
        {
            const auto& d = types.getReference(i);
            studioView.proPluginNames.add(d.name);
            studioView.proPluginMeta.add(d.pluginFormatName + (d.isInstrument ? " · Synth" : " · Effet"));
        }
    }
    repaint();
    studioView.repaint();
}
void MainComponent::buttonClicked(juce::Button* b)
{
    if (b == &loadButton) loadAudioFile();
    else if (b == &playButton)
    {
        const double len = transport.getLengthInSeconds();
        if (len > 0.05 && transport.getCurrentPosition() >= len - 0.05)
            transport.setPosition(0.0);
        syncVoice(); transport.start();
        updateStatus("LECTURE EN COURS");
    }
    else if (b == &stopButton) { transport.stop(); transport.setPosition(0.0); updateStatus("ARRETE"); }
    else if (b == &recordButton)
    {
        if (isRecording.load() || countdownActive.load())
        {
            stopRecording();
        }
        else
        {
            startRecording();
        }
    }
    else if (b == &midiButton) showMidiMenu();
}

void MainComponent::sliderValueChanged(juce::Slider* slider)
{
    if (slider == &masterSlider)
    {
        // MASTER : volume gÃ¯Â¿Â½nÃ¯Â¿Â½ral
    }
    else if (slider == &vocalSlider)
    {
        // VOCAL : volume de la voix
    }
    else if (slider == &instrumentalSlider)
    {
        // INSTRUMENTAL : volume musical
    }

    repaint();
}

void MainComponent::loadAudioFile()
{
    audioFileChooser = std::make_unique<juce::FileChooser>(
        "Select an audio file",
        juce::File{},
        "*.wav;*.mp3;*.aiff;*.flac;*.ogg"
    );

    audioFileChooser->launchAsync(
        juce::FileBrowserComponent::openMode |
        juce::FileBrowserComponent::canSelectFiles,
        [this](const juce::FileChooser& chooser)
        {
            const auto file = chooser.getResult();

            if (!file.existsAsFile())
                return;

            std::unique_ptr<juce::AudioFormatReader> reader(
                formatManager.createReaderFor(file)
            );

            if (reader == nullptr)
            {
                updateStatus("ERROR: UNSUPPORTED AUDIO FILE");
                return;
            }

            const double fileSampleRate = reader->sampleRate;

            auto newSource = std::make_unique<juce::AudioFormatReaderSource>(
                reader.release(),
                true
            );

            transport.stop();
            transport.setSource(
                newSource.get(),
                0,
                nullptr,
                fileSampleRate
            );

            readerSource = std::move(newSource);
            currentAudioFile = file;
        studioView.audioTrackIndex = juce::jlimit(0, 4, selectedTrackIndex);

            fileLabel.setText(
                file.getFileName(),
                juce::dontSendNotification
            );

            updateStatus("AUDIO FILE LOADED");
        }
    );
}

void MainComponent::startRecording()
{
    if (isRecording.load()) return;

    audioCallbackCount.store(0);
    audioCallbackChannels.store(0);
    currentInputPeak.store(0.0f);

    if (countdownActive.load())
    {
        countdownActive.store(false);
        countdownBeatsRemaining.store(0);
    }

    int armedTrack = -1;
    for (int i = 0; i < 4; ++i)
    {
        if (studioView.trackRecArmed[i]) { armedTrack = i; break; }
    }

    if (armedTrack < 0)
        armedTrack = juce::jlimit(0, 3, selectedTrackIndex);

    recordingTrackIndex = armedTrack;
    if (studioView.loadedClipName.isEmpty()) studioView.audioTrackIndex = recordingTrackIndex;
    odigoRecorder.setSelectedTrack(recordingTrackIndex);
    odigoRecorder.prepare(currentSampleRate > 0.0 ? currentSampleRate : 44100.0, 512);

    juce::String recErr;
    if (! odigoRecorder.startRecording(recordingTrackIndex, &recErr))
    {
        updateStatus("ERREUR REC : " + recErr);
        recordButton.setButtonText("ENR.");
        return;
    }
    isRecording.store(true);

    // L'instrumental demarre avec l'enregistrement ; on memorise la position d'ancrage de la voix
    recAnchorPosSec = transport.getCurrentPosition();
    if (readerSource != nullptr && ! transport.isPlaying())
        { syncVoice(); transport.start(); }

    recordButton.setButtonText("STOP REC");
    updateStatus("RECORDING - PISTE " + juce::String(recordingTrackIndex + 1));
}

void MainComponent::stopRecording()
{
    countdownActive.store(false);
    countdownBeatsRemaining.store(0);

    const auto recordedFile = odigoRecorder.stopRecording();

    if (recordedFile.existsAsFile())
    {
        studioView.recordedClipName = recordedFile.getFileName();
        studioView.recordedClipTrack = recordingTrackIndex;
        studioView.recordedClipSeconds = odigoRecorder.getRecordedSeconds();
        if (readerSource != nullptr)
        {
            transport.stop();
            transport.setPosition(0.0);
            loadVoiceFromFile(recordedFile);
        }
        else
            loadAudioFromFile(recordedFile);
    }

    isRecording.store(false);
    studioView.isRecordingState = false;
    {
        const juce::ScopedLock sl(writerLock);
        activeWriter.store(nullptr);
        threadedWriter.reset();
    }

    if (recordButton.getButtonText() == "STOP REC")
        recordButton.setButtonText("ENR.");

    studioView.repaint();

    if (recordedFile.existsAsFile())
        updateStatus("REC CLIP: " + recordedFile.getFileName());
    else
        updateStatus("RECORDING STOPPED - NO TRACK FILE");

    updateStatus(
        "REC DIAG | CALLBACKS=" + juce::String(audioCallbackCount.load())
        + " | INPUTS=" + juce::String(audioCallbackChannels.load())
        + " | PEAK=" + juce::String(currentInputPeak.load(), 4)
        + (recordedFile.existsAsFile()
            ? " | WAV=" + recordedFile.getFullPathName()
            : " | WAV ABSENT")
    );
}

void MainComponent::refreshMidiInputs()
{
    midiCombo.clear();
    auto devices = juce::MidiInput::getAvailableDevices();
    int id = 1;
    for (const auto& d : devices) midiCombo.addItem(d.name, id++);
    if (devices.isEmpty()) midiLabel.setText("MIDI : aucun peripherique", juce::dontSendNotification);
}

void MainComponent::handleIncomingMidiMessage(juce::MidiInput*, const juce::MidiMessage& message)
{
    odigoRack.addMidi(message);
    if (message.isNoteOn()) midiNote.store(message.getNoteNumber());
    else if (message.isNoteOff()) midiNote.store(-1);
}

namespace { double recElapsedSec = 0.0; }

void MainComponent::timerCallback()
{
    if (voiceLoaded.load())
    {
        const double tp  = transport.getCurrentPosition();
        const bool   pl  = transport.isPlaying();
        const double now = juce::Time::getMillisecondCounterHiRes() * 0.001;
        const double expected = voiceLastPlaying ? voiceLastPos + (now - voiceLastTime) : voiceLastPos;
        if (pl != voiceLastPlaying || std::abs(tp - expected) > 0.3) syncVoice();
        voiceLastPos = tp; voiceLastPlaying = pl; voiceLastTime = now;
    }
    if (recordStartRequested.exchange(false))
        startRecording();

    layoutOverlays(false);

    studioView.loadedClipName = (currentAudioFile.existsAsFile() && ! (isRecording.load() || odigoRecorder.isRecording())) ? currentAudioFile.getFileName() : juce::String();
    const bool recNow = isRecording.load() || odigoRecorder.isRecording();
    studioView.isPlayingState = transport.isPlaying() || recNow;

    const double lenSec = transport.getLengthInSeconds();
    double posSec = transport.getCurrentPosition();

    if (recNow)
    {
        // ODIGO_PHASE1 : horloge = echantillons reellement captes (le timer n'est pas exactement a 30 Hz)
        recElapsedSec = juce::jmax(recElapsedSec, odigoRecorder.getRecordedSeconds());
        posSec = recElapsedSec;
    }
    else
    {
        recElapsedSec = 0.0;
    }

    studioView.playbackSeconds = posSec;
    // ODIGO_PHASE1 : la timeline = 64 mesures en 4/4 ; le playhead suit le temps reel (lecture ET enregistrement)
    const double windowSec = 256.0 * 60.0 / juce::jmax(40.0, studioView.tempoBpm);
    const int timelinePage = juce::jmax(0, (int) std::floor(posSec / windowSec));
    studioView.playbackProgress = (float) juce::jlimit(0.0, 1.0, (posSec - (double) timelinePage * windowSec) / windowSec);
    studioView.loadedClipSeconds = lenSec;
    studioView.isRecordingState = recNow;
    studioView.liveRecTrackIndex = recordingTrackIndex;
    studioView.countdownDisplay = countdownActive.load() ? juce::jmax(0, countdownBeatsRemaining.load()) : 0;
    if (recNow)
    {
        static std::vector<float> livePk;
        odigoRecorder.copyLivePeaks(livePk);
        const int ppp   = juce::jmax(1, (int) std::round(windowSec * odigo::TrackRecorder::peaksPerSecond));
        const int first = juce::jmin((int) livePk.size(), timelinePage * ppp);
        const int count = juce::jmin((int) livePk.size() - first, ppp);
        studioView.liveWaveformPeaks.clearQuick();
        if (count > 0)
            studioView.liveWaveformPeaks.addArray(livePk.data() + first, count);
    }
    else if (studioView.liveWaveformPeaks.size() > 0)
        studioView.liveWaveformPeaks.clearQuick();

    const float outPk = currentOutputPeak.load();
    const float inPk  = currentInputPeak.load();
    studioView.inputLevel    = juce::jlimit(0.0f, 1.0f, inPk * 2.5f);
    studioView.playbackLevel = juce::jlimit(0.0f, 1.0f, ((transport.isPlaying() || recNow) ? juce::jmax(outPk, inPk * 2.0f) : (inPk * 2.0f)) * 1.5f);

    const int note = midiNote.load();
    if (note >= 0)
        midiLabel.setText("MIDI NOTE: " + juce::String(note), juce::dontSendNotification);

    {
        const float lPk = juce::jlimit(0.0f, 1.0f, studioView.playbackLevel * 0.95f + studioView.inputLevel * 0.55f);
        const float rPk = juce::jlimit(0.0f, 1.0f, studioView.playbackLevel * 0.90f + studioView.inputLevel * 0.52f);
        studioView.consoleMeterL[0] = lPk * (float)instrumentalSlider.getValue();
        studioView.consoleMeterR[0] = rPk * (float)instrumentalSlider.getValue();
        studioView.consoleMeterL[1] = juce::jmax(studioView.inputLevel, lPk * 0.8f) * (float)vocalSlider.getValue();
        studioView.consoleMeterR[1] = juce::jmax(studioView.inputLevel, rPk * 0.8f) * (float)vocalSlider.getValue();
        studioView.consoleMeterL[2] = lPk * 0.45f;
        studioView.consoleMeterR[2] = rPk * 0.45f;
        studioView.consoleMeterL[3] = lPk * (float)masterSlider.getValue();
        studioView.consoleMeterR[3] = rPk * (float)masterSlider.getValue();

        studioView.consoleFaderNorm[0] = juce::jlimit(0.0f, 1.0f, (float)(instrumentalSlider.getValue() / 1.5));
        studioView.consoleFaderNorm[1] = juce::jlimit(0.0f, 1.0f, (float)(vocalSlider.getValue() / 1.5));
        studioView.consoleFaderNorm[2] = 0.42f;
        studioView.consoleFaderNorm[3] = juce::jlimit(0.0f, 1.0f, (float)(masterSlider.getValue() / 1.5));

        const float peakRef = juce::jmax(0.0001f, juce::jmax(studioView.consoleMeterL[3], studioView.consoleMeterR[3]));
        const double dbEst = juce::Decibels::gainToDecibels(peakRef);
        studioView.integratedLufs = juce::jlimit(-48.0, -4.0, dbEst - 6.0);

        studioView.proPluginNames.clear();
        studioView.proPluginMeta.clear();
        const auto types = odigoRack.known.getTypes();
        for (int i = 0; i < juce::jmin(7, types.size()); ++i)
        {
            const auto& d = types.getReference(i);
            studioView.proPluginNames.add(d.name);
            studioView.proPluginMeta.add(d.pluginFormatName + (d.isInstrument ? " · Synth" : " · Effet"));
        }
    }

    updateChannelStripControls();
    repaint();
    studioView.repaint();
}

void MainComponent::updateStatus(const juce::String& text)
{
    statusLabel.setText(juce::String::fromUTF8("\xe2\x97\x8f  ") + text, juce::dontSendNotification);
}




void MainComponent::openStudioMenu(int menuIndex)
{
    juce::PopupMenu m;
    switch (menuIndex)
    {
        case 0: // Fichier
            m.addItem(101, "Nouveau");
            m.addItem(102, "Ouvrir");
            m.addItem(103, "Projets recents");
            m.addSeparator();
            m.addItem(104, "Enregistrer");
            m.addItem(105, "Enregistrer sous");
            m.addItem(106, "Enregistrer une copie");
            m.addItem(107, "Enregistrer comme modele");
            m.addSeparator();
            m.addItem(108, "Importer (audio, MIDI, video)");
            m.addItem(109, "Exporter (mixage, stems, MIDI)");
            m.addItem(110, "Collecter et enregistrer");
            m.addSeparator();
            m.addItem(111, "Fermer le projet");
            m.addItem(112, "Quitter");
            break;

        case 1: // Edition
            m.addItem(201, "Annuler");
            m.addItem(202, "Retablir");
            m.addItem(203, "Historique des actions");
            m.addSeparator();
            m.addItem(204, "Couper");
            m.addItem(205, "Copier");
            m.addItem(206, "Coller");
            m.addItem(207, "Coller a la position");
            m.addItem(208, "Dupliquer");
            m.addItem(209, "Supprimer");
            m.addSeparator();
            m.addItem(210, "Tout selectionner");
            m.addItem(211, "Deselectionner");
            m.addItem(212, "Selectionner par type");
            m.addSeparator();
            m.addItem(213, "Preferences");
            break;

        case 2: // Projet
            m.addItem(301, "Tempo et signature");
            m.addItem(302, "Carte de tempo");
            m.addItem(303, "Frequence d'echantillonnage");
            m.addItem(304, "Profondeur de bits");
            m.addSeparator();
            m.addItem(305, "Marqueurs");
            m.addItem(306, "Regions");
            m.addItem(307, "Informations du projet");
            m.addItem(308, "Notes du projet");
            m.addItem(309, "Gestionnaire de fichiers (medias utilises, inutilises)");
            break;

        case 3: // Piste
            m.addItem(401, "Nouvelle piste (audio, instrument, MIDI, bus, dossier)");
            m.addItem(402, "Dupliquer");
            m.addItem(403, "Supprimer");
            m.addItem(404, "Renommer");
            m.addItem(405, "Couleur");
            m.addItem(406, "Icone");
            m.addSeparator();
            m.addItem(407, "Armer");
            m.addItem(408, "Mute");
            m.addItem(409, "Solo");
            m.addItem(410, "Figer (freeze)");
            m.addItem(411, "Convertir en audio (bounce)");
            m.addSeparator();
            m.addItem(412, "Grouper");
            m.addItem(413, "Masquer");
            m.addItem(414, "Ordre des pistes");
            m.addItem(415, "Entrees et sorties");
            break;

        case 4: // Region / Clip
            m.addItem(501, "Decouper");
            m.addItem(502, "Fusionner");
            m.addItem(503, "Trimmer");
            m.addItem(504, "Fondu entrant et sortant");
            m.addItem(505, "Fondu enchainer (crossfade)");
            m.addSeparator();
            m.addItem(506, "Normaliser");
            m.addItem(507, "Inverser");
            m.addItem(508, "Inverser la phase");
            m.addItem(509, "Gain du clip");
            m.addSeparator();
            m.addItem(510, "Verrouiller");
            m.addItem(511, "Muet");
            m.addItem(512, "Boucler le clip");
            m.addItem(513, "Enveloppe de volume");
            break;

        case 5: // Audio
            m.addItem(601, "Tempo et etirement (time-stretch)");
            m.addItem(602, "Changement de hauteur (pitch)");
            m.addItem(603, "Detection de transitoires");
            m.addItem(604, "Quantifier l'audio");
            m.addSeparator();
            m.addItem(605, "Editeur d'echantillon");
            m.addItem(606, "Reduction de bruit");
            m.addItem(607, "Traitement hors ligne");
            break;

        case 6: // MIDI
            m.addItem(701, "Editeur piano roll");
            m.addItem(702, "Quantifier");
            m.addItem(703, "Transposer");
            m.addItem(704, "Velocite");
            m.addItem(705, "Humaniser");
            m.addSeparator();
            m.addItem(706, "Filtre MIDI");
            m.addItem(707, "Entree et sortie MIDI");
            m.addItem(708, "Clavier virtuel");
            m.addItem(709, "Appareils MIDI");
            break;

        case 7: // Transport
            m.addItem(801, "Lecture");
            m.addItem(802, "Stop");
            m.addItem(803, "Enregistrer");
            m.addItem(804, "Retour au debut");
            m.addItem(805, "Aller a une position");
            m.addSeparator();
            m.addItem(806, "Boucle");
            m.addItem(807, "Punch in/out");
            m.addItem(808, "Metronome");
            m.addItem(809, "Compte a rebours");
            m.addItem(810, "Pre-roll");
            break;

        case 8: // Mixage
            m.addItem(901, "Console (mixer)");
            m.addItem(902, "Bus et departs");
            m.addItem(903, "Groupes de volume");
            m.addSeparator();
            m.addItem(904, "Automation (Lire, Ecrire, Toucher, Verrouiller)");
            m.addItem(905, "Reinitialiser les faders");
            m.addItem(906, "Linear pan");
            m.addItem(907, "Dither");
            break;

        case 9: // Plugins
            m.addItem(1001, "Gestionnaire");
            m.addItem(1002, "Scanner");
            m.addItem(1003, "Dossiers de plugins");
            m.addItem(1004, "Liste noire");
            m.addSeparator();
            m.addItem(1005, "Favoris");
            m.addItem(1006, "Recents");
            m.addItem(1007, "Presets");
            m.addItem(1008, "Compensation de latence");
            break;

        case 10: // Affichage
            m.addItem(1101, "Zoom avant/arriere");
            m.addItem(1102, "Ajuster a la fenetre");
            m.addItem(1103, "Zoom sur la selection");
            m.addSeparator();
            m.addItem(1104, "Grille");
            m.addItem(1105, "Regle (temps, mesures, timecode)");
            m.addItem(1106, "Afficher/masquer les panneaux");
            m.addItem(1107, "Plein ecran");
            m.addItem(1108, "Theme");
            break;

        case 11: // Fenetre
            m.addItem(1201, "Reinitialiser la disposition");
            m.addItem(1202, "Enregistrer la disposition");
            m.addItem(1203, "Nouvelle fenetre");
            m.addItem(1204, "Navigateur");
            m.addItem(1205, "Inspecteur");
            break;

        default: // Aide
            m.addItem(1301, "Raccourcis clavier");
            m.addItem(1302, "Manuel");
            m.addItem(1303, "Journal de l'application");
            m.addItem(1304, "Rapport de bug");
            m.addItem(1305, "Mises a jour");
            m.addItem(1306, "A propos");
            break;
    }

    juce::PopupMenu::Options opts;
const auto screenArea = studioView.menuScreenArea(menuIndex);
if (! screenArea.isEmpty())
    opts = opts.withTargetScreenArea(screenArea);
m.showMenuAsync(opts, [this, menuIndex](int res) {
        studioView.selectedMenu = -1; studioView.repaint();
        if (res <= 0) return;

        if (res == 108) { loadButton.triggerClick(); return; }
        if (res == 801) { syncVoice(); transport.start(); updateStatus("LECTURE"); return; }
        if (res == 802) { stopButton.triggerClick(); return; }
        if (res == 803) { recordButton.triggerClick(); return; }
        if (res == 804) { transport.setPosition(0.0); updateStatus("RETOUR AU DEBUT"); return; }
        if (res == 905 || res == 1201) {
            instrumentalSlider.setValue(1.0);
            vocalSlider.setValue(1.0);
            masterSlider.setValue(1.0);
            setUiZoom(0.65f);
            updateStatus("FADERS ET DISPOSITION REINITIALISES");
            return;
        }
        if (res == 1101) { setUiZoom(uiZoomScale + 0.05f); updateStatus("ZOOM AVANT"); return; }
        if (res == 1102) { setUiZoom(0.65f); updateStatus("AJUSTE A LA FENETRE"); return; }
        if (res == 112)  { juce::JUCEApplicationBase::quit(); return; }
        if (res == 1107) {
            auto& desk = juce::Desktop::getInstance();
            const bool on = (desk.getKioskModeComponent() == nullptr);
            desk.setKioskModeComponent(on ? getTopLevelComponent() : nullptr);
            updateStatus(on ? "PLEIN ECRAN" : "FENETRE NORMALE");
            return;
        }
        if (res == 1306) {
            juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::InfoIcon,
                "A propos", "ODIGO WAVES ART - Console Studio");
            return;
        }

        if (handleMenuCommand(res)) return;
        const juce::String menuLabel = (menuIndex >= 0 && menuIndex < studioMenuTitles.size())
                                         ? studioMenuTitles[menuIndex]
                                         : juce::String("Menu");
        updateStatus(menuLabel.toUpperCase() + " : COMMANDE #" + juce::String(res) + " NON DISPONIBLE (BIENTOT)");
    });
}





void MainComponent::openTrackOptionsMenu(int trackIdx)
{
    if (trackIdx < 0 || trackIdx > 4) return;
    const juce::StringArray trackNames { "DRUMS", "BASS", "MUSIC", "VOCAL", "MASTER" };
    selectedTrackIndex = trackIdx;
    studioView.selectedTrack = trackIdx;

    juce::PopupMenu m;
    m.addSectionHeader("PISTE : " + trackNames[trackIdx]);
    m.addItem(1,  studioView.trackMuted[trackIdx] ? "Desactiver Mute (M)" : "Activer Mute (M)");
    m.addItem(2,  studioView.trackSolo[trackIdx]  ? "Desactiver Solo (S)" : "Activer Solo (S)");
    m.addItem(3,  studioView.trackRecArmed[trackIdx] ? "Desarmer Record (R)" : "Armer Record (R)");
    m.addItem(4,  (studioView.audioTrackIndex == trackIdx) ? "Entree / Monitoring Actif (I)" : "Assigner Entree / Audio ici (I)");
    m.addSeparator();
    m.addItem(10, "Inserts : + Channel EQ");
    m.addItem(11, "Inserts : + Compressor");
    m.addItem(12, "Inserts : + Space Delay / Reverb");
    m.addSeparator();
    m.addItem(20, "Envoi : Bus A (-12dB)");
    m.addItem(21, "Envoi : Bus B");
    m.addItem(22, "Sortie : Stereo Out");
    m.addItem(23, "Automation : Read / Touch");
    m.addSeparator();
    m.addItem(30, "Charger un fichier audio sur cette piste...");
    m.addItem(31, "Reinitialiser Gain / Pan");

    m.showMenuAsync(juce::PopupMenu::Options(), [this, trackIdx, trackNames](int res) {
        if (res <= 0) return;
        switch (res)
        {
            case 1:
                studioView.trackMuted[trackIdx] = !studioView.trackMuted[trackIdx];
                updateStatus("MUTE " + trackNames[trackIdx] + " : " + (studioView.trackMuted[trackIdx] ? "ON" : "OFF"));
                break;
            case 2:
                studioView.trackSolo[trackIdx] = !studioView.trackSolo[trackIdx];
                updateStatus("SOLO " + trackNames[trackIdx] + " : " + (studioView.trackSolo[trackIdx] ? "ON" : "OFF"));
                break;
            case 3:
                studioView.trackRecArmed[trackIdx] = !studioView.trackRecArmed[trackIdx];
                updateStatus("RECORD ARM " + trackNames[trackIdx] + " : " + (studioView.trackRecArmed[trackIdx] ? "ARME" : "OFF"));
                break;
            case 4:
                studioView.audioTrackIndex = trackIdx;
                updateStatus("ENTREE ASSIGNEE : " + trackNames[trackIdx]);
                break;
            case 10:
            case 11:
            case 12:
                updateStatus("INSERT AJOUTE SUR " + trackNames[trackIdx]);
                break;
            case 20:
            case 21:
            case 22:
            case 23:
                updateStatus("ROUTAGE / AUTOMATION MIS A JOUR : " + trackNames[trackIdx]);
                break;
            case 30:
                studioView.audioTrackIndex = trackIdx;
                {
                    auto fc = std::make_shared<juce::FileChooser>("Charger un fichier audio sur la piste", juce::File(), "*.wav;*.mp3;*.flac;*.ogg;*.aiff");
                    fc->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                        [this, fc, trackIdx](const juce::FileChooser& chooser) {
                            const auto f = chooser.getResult();
                            if (!f.existsAsFile()) return;
                            studioView.audioTrackIndex = trackIdx;
                            currentAudioFile = f;
                            fileLabel.setText(f.getFileName(), juce::dontSendNotification);
                            updateStatus("AUDIO CHARGE : " + f.getFileName());
                            studioView.repaint();
                        });
                }
                break;
            case 31:
                updateStatus("GAIN / PAN REINITIALISE : " + trackNames[trackIdx]);
                break;
            default:
                break;
        }
        studioView.repaint();
    });
}

void MainComponent::mouseDown(const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu() && handleProContextMenu(e))
        return;
    // Position du clic dans le repere logique de studioView (zoom deja pris en compte)
    const auto p = e.getEventRelativeTo(&studioView).getPosition();
    if (studioView.tempoRect.contains(p))
    {
        const double delta = e.mods.isPopupMenu() ? -5.0 : 5.0;
        studioView.tempoBpm = juce::jlimit(40.0, 240.0, studioView.tempoBpm + delta);
        updateStatus("TEMPO : " + juce::String(juce::roundToInt(studioView.tempoBpm)) + " BPM");
        studioView.repaint();
        return;
    }
    // ODIGO_LOOP_4BEATS_MOUSE
    if (studioView.rulerRect.contains(p))
    {
        if (e.mods.isPopupMenu())
        {
            studioView.loopEnabled = !studioView.loopEnabled;
            updateStatus(studioView.loopEnabled ? "BOUCLE 4 TEMPS : ON" : "BOUCLE 4 TEMPS : OFF");
        }
        else
        {
            const float norm = juce::jlimit(0.0f, 1.0f, (float)(p.x - studioView.rulerRect.getX()) / (float)juce::jmax(1, studioView.rulerRect.getWidth()));
            const double totalBeats = 16.0 * 4.0;
            studioView.loopLengthBeats = 4.0;
            studioView.loopStartBeats = std::floor(norm * totalBeats);
            studioView.loopEnabled = true;
            const double bpm = juce::jmax(40.0, studioView.tempoBpm);
            transport.setPosition(studioView.loopStartBeats * (60.0 / bpm));
            updateStatus("LOOP 4 TEMPS -> BEAT " + juce::String((int)studioView.loopStartBeats + 1));
        }
        studioView.repaint();
        return;
    }
    const juce::StringArray trackNames { "DRUMS", "BASS", "MUSIC", "VOCAL", "MASTER" };

    // Clics dans la Console Pro (boutons OUVRIR VST3, tranches, MONO/DIM/LIMIT)
    for (int r = 0; r < 8; ++r)
    {
        if (studioView.proOpenBtnRects[r].contains(p))
        {
            if (r == 7)
            {
                odigoRack.startScan();
                updateStatus("SCAN AUTOMATIQUE DES PLUGINS VST3...");
            }
            else
            {
                const auto types = odigoRack.known.getTypes();
                if (r < types.size())
                {
                    odigoRack.loadIntoFirstFree(studioView.selectedTrack, types.getReference(r));
                    updateStatus("OUVERTURE VST3 : " + types.getReference(r).name);
                }
                else
                {
                    showCatalog(0);
                }
            }
            studioView.repaint();
            return;
        }
    }
    if (studioView.proMonoRect.contains(p))  { studioView.consoleMono  = !studioView.consoleMono;  studioView.repaint(); return; }
    if (studioView.proDimRect.contains(p))   { studioView.consoleDim   = !studioView.consoleDim;   studioView.repaint(); return; }
    if (studioView.proLimitRect.contains(p)) { studioView.consoleLimit = !studioView.consoleLimit; studioView.repaint(); return; }
    for (int c = 0; c < 3; ++c)
    {
        if (studioView.proChRects[c].contains(p))
        {
            studioView.selectedConsoleChannel = c;
            studioView.repaint();
            return;
        }
    }
    // 1. Menus de la barre du haut
    const int menuIdx = studioView.menuAt(p);
    if (menuIdx >= 0)
    {
        studioView.selectedMenu = menuIdx;
        studioView.repaint();
    studioView.repaint();
        openStudioMenu(menuIdx);
        return;
    }

    // 2. Categories du Browser / Library
    const int catIdx = studioView.categoryAt(p);
    if (catIdx >= 0)
    {
        const juce::StringArray cats { "INSTRUMENTS", "EFFETS", "BOUCLES", "PREREGLAGES" };
        studioView.selectedBrowserIndex = catIdx;
        studioView.repaint();
    studioView.repaint();
        updateStatus("BIBLIOTHEQUE : " + cats[catIdx]);
        return;
    }

    // Bouton R : armement de la piste
    const int recIdx = studioView.recordAt(p);
    if (recIdx >= 0)
    {
        if (recIdx >= 4)
        {
            updateStatus("MASTER : ENREGISTREMENT NON DISPONIBLE");
            return;
        }

        studioView.trackRecArmed[recIdx] = !studioView.trackRecArmed[recIdx];
        studioView.selectedTrack = selectedTrackIndex = recIdx;
        studioView.repaint();

        updateStatus(
            "RECORD ARM " + trackNames[recIdx] + " : " +
            (studioView.trackRecArmed[recIdx] ? "ARME" : "OFF")
        );
        return;
    }

    // 3. Boutons M / S des tranches du Mixer
    const int muteIdx = studioView.muteAt(p);
    if (muteIdx >= 0)
    {
        studioView.trackMuted[muteIdx] = ! studioView.trackMuted[muteIdx];
        studioView.selectedTrack = selectedTrackIndex = muteIdx;
        studioView.repaint();
    studioView.repaint();
        const juce::String label = (muteIdx == 4) ? "DIM" : "MUTE";
        updateStatus(label + " " + trackNames[muteIdx] + " : " + (studioView.trackMuted[muteIdx] ? "ON" : "OFF"));
        return;
    }

    const int soloIdx = studioView.soloAt(p);
    if (soloIdx >= 0)
    {
        studioView.trackSolo[soloIdx] = ! studioView.trackSolo[soloIdx];
        studioView.selectedTrack = selectedTrackIndex = soloIdx;
        studioView.repaint();
    studioView.repaint();
        const juce::String label = (soloIdx == 4) ? "MON" : "SOLO";
        updateStatus(label + " " + trackNames[soloIdx] + " : " + (studioView.trackSolo[soloIdx] ? "ON" : "OFF"));
        return;
    }

    // 4. Tranche du Mixer, puis 5. Piste de la Timeline
    int idx = studioView.stripAt(p);
    if (idx < 0)
        idx = studioView.laneAt(p);

    if (idx >= 0)
    {
        if (e.mods.isPopupMenu())
        {
            openTrackOptionsMenu(idx);
            return;
        }
        studioView.selectedTrack = selectedTrackIndex = idx;
        // La region audio reste sur sa piste d'origine lors d'une simple selection
        studioView.repaint();
    studioView.repaint();
        updateStatus("SELECTION : " + trackNames[idx]);
    }
}

void MainComponent::loadAudioFromFile(const juce::File& f)
{
    std::unique_ptr<juce::AudioFormatReader> reader(formatManager.createReaderFor(f));
    if (reader == nullptr)
    {
        updateStatus("FICHIER AUDIO NON SUPPORTE : " + f.getFileName());
        return;
    }
    transport.stop();
    transport.setSource(nullptr);
    readerSource.reset();
    const double sr = reader->sampleRate;
    readerSource = std::make_unique<juce::AudioFormatReaderSource>(reader.release(), true);
    transport.setSource(readerSource.get(), 0, nullptr, sr);
    currentAudioFile = f;
    fileLabel.setText(f.getFileName(), juce::dontSendNotification);
    updateStatus("AUDIO CHARGE : " + f.getFileName());
}

void MainComponent::applyMuteSolo()
{
    bool anySolo = false;
    for (int i = 0; i < 5; ++i) anySolo = anySolo || soloFlags[i];

    juce::Slider* sl[3] = { &instrumentalSlider, &vocalSlider, &masterSlider };
    for (int g = 0; g < 3; ++g)
    {
        const int first = (g == 0) ? 0 : (g == 1 ? 3 : 4);
        const int last  = (g == 0) ? 2 : (g == 1 ? 3 : 4);
        bool muted = false, solo = false;
        for (int r = first; r <= last; ++r)
        {
            muted = muted || muteFlags[r];
            solo  = solo  || soloFlags[r];
        }
        const bool audible = ! muted && (g == 2 || ! anySolo || solo);

        if (! audible && ! gMuted[g])
        {
            keptValue[g] = sl[g]->getValue();
            gMuted[g] = true;
            sl[g]->setValue(0.0);
        }
        else if (audible && gMuted[g])
        {
            gMuted[g] = false;
            sl[g]->setValue(keptValue[g]);
        }
    }
}

void MainComponent::layoutOverlays(bool bringToFront)
{
    if (! overlaysReady)
    {
        overlaysReady = true;
        const juce::StringArray trackNames { "DRUMS", "BASS", "MUSIC", "VOCAL", "MASTER" };

        odigoTopBar.onMenu    = [this](int i) { openStudioMenu(i); };
        odigoTopBar.onLoad    = [this]() { loadButton.triggerClick(); };
        odigoTopBar.onMidi = [this]() { showMidiMenu(); };
        odigoTopBar.onStop    = [this]() { stopButton.triggerClick(); };
        // ODIGO_TOPBAR_REC_FIX
        odigoTopBar.onRecord = [this]()
{
    recordButton.triggerClick();
};
        odigoTopBar.onPlay    = [this]()
        {
            if (transport.isPlaying()) { transport.stop(); updateStatus("PAUSE"); }
            else playButton.triggerClick();
        };
        odigoTopBar.onRewind  = [this]()
        {
            transport.setPosition(juce::jmax(0.0, transport.getCurrentPosition() - 5.0));
            updateStatus("RETOUR RAPIDE : -5 s");
        };
        odigoTopBar.onForward = [this]()
        {
            transport.setPosition(transport.getCurrentPosition() + 5.0);
            updateStatus("AVANCE RAPIDE : +5 s");
        };
        odigoTopBar.onCycle = [this](bool on)
        {
            updateStatus(juce::String("BOUCLE : ") + (on ? "ACTIVEE (affichage, moteur a venir)" : "DESACTIVEE"));
        };
        odigoTopBar.onMetronome = [this](bool on)
        {
            updateStatus(juce::String("METRONOME : ") + (on ? "ACTIVE (affichage, moteur a venir)" : "DESACTIVE"));
        };
        odigoTopBar.onTempo = [this](double bpm) { updateStatus("TEMPO : " + juce::String((int) bpm) + " BPM"); };
        odigoTopBar.getPositionSeconds = [this]() { return transport.getCurrentPosition(); };
        odigoTopBar.queryPlaying       = [this]() { return transport.isPlaying(); };
        odigoTopBar.queryRecording     = [this]() { return isRecording.load(); };

        odigoLibrary.onLoadAudio = [this](const juce::File& f) { loadAudioFromFile(f); };
        odigoLibrary.onStatus    = [this](const juce::String& s) { updateStatus(s); };

        odigoTracks.onSelect = [this, trackNames](int i)
        {
            selectedTrackIndex = i;
            studioView.repaint();
            updateStatus("SELECTION : " + trackNames[i]);
        };
        odigoTracks.onMute = [this, trackNames](int i, bool on)
        {
            muteFlags[i] = on;
            applyMuteSolo();
            updateStatus(juce::String("MUTE ") + trackNames[i] + " : " + (on ? "ON" : "OFF"));
        };
        odigoTracks.onSolo = [this, trackNames](int i, bool on)
        {
            soloFlags[i] = on;
            applyMuteSolo();
            updateStatus(juce::String("SOLO ") + trackNames[i] + " : " + (on ? "ON" : "OFF"));
        };
        odigoTracks.onArm = [this, trackNames](int i, bool on)
        {
            if (i >= 0 && i < 4)
            {
                studioView.trackRecArmed[i] = on;
                studioView.selectedTrack = selectedTrackIndex = i;
                studioView.repaint();
            }

            if (i >= 0 && i < 5)
                updateStatus(juce::String("ARMEMENT ") + trackNames[i] + " : " + (on ? "ON" : "OFF"));
        };
        odigoTracks.onMonitor = [this, trackNames](int i, bool on)
        {
            updateStatus(juce::String("MONITORING ") + trackNames[i] + " : " + (on ? "ON" : "OFF"));
        };
        odigoTracks.onVolume = [this](int i, double v)
        {
            juce::Slider* s = (i == 4) ? &masterSlider : ((i == 3) ? &vocalSlider : &instrumentalSlider);
            s->setValue(v);
        };
        odigoTracks.getVolume = [this](int i)
        {
            return (i == 4) ? masterSlider.getValue() : ((i == 3) ? vocalSlider.getValue() : instrumentalSlider.getValue());
        };

        odigoRack.onStatus = [this](const juce::String& s) { updateStatus(s); };

        odigoPluginLib.onLoadAudio    = [this](const juce::File& f) { loadAudioFromFile(f); };
        odigoPluginLib.getSelectedTrack = [this]() { return selectedTrackIndex; };

        odigoRackPanel.onSelectTrack = [this, trackNames](int i)
        {
            selectedTrackIndex = i;
            odigoTracks.select(i);
            odigoRack.setSelectedTrack(i);
            studioView.repaint();
            updateStatus("SELECTION : " + trackNames[i]);
        };
        odigoRackPanel.onMute = [this, trackNames](int i, bool on)
        {
            muteFlags[i] = on;
            applyMuteSolo();
            updateStatus(juce::String("MUTE ") + trackNames[i] + " : " + (on ? "ON" : "OFF"));
        };
        odigoRackPanel.onSolo = [this, trackNames](int i, bool on)
        {
            soloFlags[i] = on;
            applyMuteSolo();
            updateStatus(juce::String("SOLO ") + trackNames[i] + " : " + (on ? "ON" : "OFF"));
        };
        odigoRackPanel.onVolume = [this](int i, double v)
        {
            juce::Slider& s = (i == 4) ? masterSlider : ((i == 3) ? vocalSlider : instrumentalSlider);
            s.setValue(v);
        };
        odigoRackPanel.getVolume = [this](int i)
        {
            return (i == 4) ? masterSlider.getValue() : ((i == 3) ? vocalSlider.getValue() : instrumentalSlider.getValue());
        };
        odigoRackPanel.getLevel = [this]() { return outputPeak.load(); };

        odigoInspector.getSelectedTrack = [this]() { return selectedTrackIndex; };
        odigoInspector.getVolume = [this](int i)
        {
            return (i == 4) ? masterSlider.getValue() : ((i == 3) ? vocalSlider.getValue() : instrumentalSlider.getValue());
        };
        odigoInspector.getLevel = [this]() { return outputPeak.load(); };
        odigoInspector.onMasterVolume = [this](double v) { masterSlider.setValue(v); };
        odigoInspector.getFileText = [this]() { return "AUDIO : " + fileLabel.getText(); };
        odigoInspector.getMidiText = [this]() { return midiLabel.getText(); };

        addAndMakeVisible(odigoPluginLib);
        addAndMakeVisible(odigoRackPanel);
        addAndMakeVisible(odigoInspector);
        addAndMakeVisible(odigoTracks);
        addAndMakeVisible(odigoTopBar);
        if (! isTimerRunning()) startTimerHz(30);
    }

    const int lw = studioView.getWidth();
    const int lh = studioView.getHeight();
    if (lw < 300 || lh < 300)
        return;

    const auto tf = studioView.getTransform();

    odigoTopBar.setBounds(juce::Rectangle<int>(14, 14, lw - 28, 58 + 10 + 66).transformedBy(tf));
    odigoLibrary.setBounds(studioView.getBrowserBounds().transformedBy(tf));
    odigoPluginLib.setBounds(studioView.getBrowserBounds().transformedBy(tf));
    odigoRackPanel.setBounds(studioView.getMixerBounds().transformedBy(tf));
    odigoInspector.setBounds(studioView.getInspectorBounds().transformedBy(tf));

    // Etats de repli : reappliques a chaque passage du timer.
    odigoPluginLib.setVisible(false); // Remplace par EQ / Channel Strip / VST
    odigoInspector.setVisible(!inspectorCollapsed);
    odigoRackPanel.setVisible(!mixerCollapsed);
    midiLabel.setVisible(!inspectorCollapsed);

    instrumentalSlider.setVisible(!mixerCollapsed);
    vocalSlider.setVisible(!mixerCollapsed);
    masterSlider.setVisible(!mixerCollapsed);
    odigoRack.setSelectedTrack(selectedTrackIndex);
    initPro();
    updateProLayout();
    updateChannelStripControls();
    for (int ti = 0; ti < 5; ++ti)
    {
        odigoTracks.setMuteSolo(ti, muteFlags[ti], soloFlags[ti]);
        odigoRackPanel.setMuteSolo(ti, muteFlags[ti], soloFlags[ti]);
    }

    auto arr = studioView.getArrangementBounds().reduced(8);
    arr.removeFromTop(40);
    odigoTracks.setBounds(juce::Rectangle<int>(arr.getX(), arr.getY(), 236, arr.getHeight()).transformedBy(tf));

    if (bringToFront || frontCountdown > 0)
    {
        if (frontCountdown > 0) --frontCountdown;
        odigoLibrary.toFront(false);
        odigoTracks.toFront(false);
        odigoTopBar.toFront(false);
        odigoPluginLib.toFront(false);
        odigoRackPanel.toFront(false);
        odigoInspector.toFront(false);
        zoomOutButton.toFront(false);
        zoomResetButton.toFront(false);
        zoomInButton.toFront(false);
        toggleLibraryBtn.toFront(false);
        toggleInspectorBtn.toFront(false);
        toggleMixerBtn.toFront(false);
    }
}


void MainComponent::updateCollapseTriangles()
{
    const auto downTri  = juce::String::fromUTF8("\xe2\x96\xbc");
    const auto rightTri = juce::String::fromUTF8("\xe2\x96\xb6");
    const auto upTri    = juce::String::fromUTF8("\xe2\x96\xb2");

    toggleLibraryBtn.setButtonText(libraryCollapsed ? rightTri : downTri);
    toggleInspectorBtn.setButtonText(inspectorCollapsed ? rightTri : downTri);
    toggleMixerBtn.setButtonText(mixerCollapsed ? upTri : downTri);
}

namespace
{
    const juce::uint32 kProColours[8] = { 0xff2b86a8, 0xffb7802a, 0xff2f9e6d, 0xffc2416f, 0xff3b82f6, 0xffa855f7, 0xffef4444, 0xff9aa5b1 };
    const char* const kProColourNames[8] = { "Cyan", "Ambre", "Vert", "Rose", "Bleu", "Violet", "Rouge", "Gris" };
}

void MainComponent::initPro()
{
    if (proReady)
        return;
    proReady = true;

    catalogBtn.setColour(juce::TextButton::buttonColourId, odigo::cBar2());
    catalogBtn.setColour(juce::TextButton::textColourOffId, odigo::cAmber());
    catalogBtn.onClick = [this]() { showCatalog(0); };
    addAndMakeVisible(catalogBtn);

    proShortcuts.onPlayPause = [this]()
    {
        if (transport.isPlaying()) { transport.stop(); updateStatus("PAUSE"); }
        else playButton.triggerClick();
    };
    proShortcuts.onHome    = [this]() { transport.setPosition(0.0); updateStatus("RETOUR AU DEBUT"); };
    proShortcuts.onLoad    = [this]() { loadButton.triggerClick(); };
    proShortcuts.onCatalog = [this]() { showCatalog(0); };
    addKeyListener(&proShortcuts);
    setWantsKeyboardFocus(true);

    proMouse.onPopup = [this](const juce::MouseEvent& e) { handleProContextMenu(e); };
    odigoTracks.addMouseListener(&proMouse, true);
    odigoRackPanel.addMouseListener(&proMouse, true);
    odigoInspector.addMouseListener(&proMouse, true);

    updateStatus("CLIC DROIT SUR UNE PISTE : MENU COMPLET   |   F1 : CATALOGUE");
}

void MainComponent::updateProLayout()
{
    if (! proReady)
        return;

    const auto tb = odigoTopBar.getBounds();
    if (tb.getWidth() > 600)
    {
        const int bw = juce::jlimit(120, 190, tb.getWidth() / 10);
        const int bh = juce::jlimit(24, 40, tb.getHeight() / 4);
        const int menuH = juce::jlimit(22, 34, tb.getHeight() / 4);
        catalogBtn.setBounds(tb.getRight() - bw - 16, tb.getY() + (tb.getHeight() + menuH) / 2 - bh / 2, bw, bh);
    }
    if (getChildComponent(getNumChildComponents() - 1) != &catalogBtn)
        catalogBtn.toFront(false);

    // pied de page : le texte de statut passe a droite pour ne plus chevaucher le titre
    const auto sb = studioView.getStatusBounds().transformedBy(studioView.getTransform());
    if (! sb.isEmpty())
    {
        statusLabel.setJustificationType(juce::Justification::centredRight);
        statusLabel.setFont(juce::Font(juce::FontOptions(12.0f)));
        statusLabel.setBounds(sb.withTrimmedLeft(sb.getWidth() * 42 / 100));
    }
}

void MainComponent::showCatalog(int tab)
{
    if (catalogWindow == nullptr)
    {
        catalogWindow = std::make_unique<odigo::CatalogWindow>();
        catalogWindow->setInstalledProvider([this]()
        {
            juce::StringArray out;
            const auto types = odigoRack.known.getTypes();
            for (int i = 0; i < types.size(); ++i)
            {
                const auto& d = types.getReference(i);
                out.add(d.name + "|" + d.pluginFormatName + (d.isInstrument ? " - instrument" : " - effet") + "|"
                        + (d.manufacturerName.isNotEmpty() ? d.manufacturerName : juce::String("Fabricant inconnu"))
                        + "   " + d.fileOrIdentifier);
            }
            return out;
        });
    }
    catalogWindow->showTab(tab);
}

bool MainComponent::handleProContextMenu(const juce::MouseEvent& e)
{
    if (! e.mods.isPopupMenu())
        return false;
    if (dynamic_cast<odigo::SlotButton*>(e.originalComponent) != nullptr)
        return false;
    if (dynamic_cast<juce::MidiKeyboardComponent*>(e.originalComponent) != nullptr)
        return false;

    const auto sp = e.getScreenPosition().toInt();
    auto within = [&sp](juce::Component& c) { return c.isShowing() && c.getScreenBounds().contains(sp); };

    if (within(odigoTracks))
    {
        const auto b = odigoTracks.getScreenBounds();
        showProTrackMenu(juce::jlimit(0, 4, (sp.y - b.getY()) * 5 / juce::jmax(1, b.getHeight())));
        return true;
    }

    if (within(odigoRackPanel))
    {
        const auto b = odigoRackPanel.getScreenBounds().reduced(4);
        const float frac = (float) (sp.x - b.getX()) / (float) juce::jmax(1, b.getWidth()) * 8.25f;
        const float edges[5] = { 1.0f, 2.0f, 3.0f, 4.0f, 5.25f };
        for (int i = 0; i < 5; ++i)
            if (frac < edges[i]) { showProTrackMenu(i); return true; }
        showProMachineMenu();
        return true;
    }

    if (within(odigoInspector))
    {
        showProTrackMenu(selectedTrackIndex);
        return true;
    }

    const auto p = e.getEventRelativeTo(&studioView).getPosition();
    int idx = studioView.laneAt(p);
    if (idx < 0)
        idx = studioView.stripAt(p);
    if (idx >= 0)
    {
        showProTrackMenu(idx);
        return true;
    }
    return false;
}

void MainComponent::showProTrackMenu(int idx)
{
    idx = juce::jlimit(0, 4, idx);
    odigoTracks.select(idx);
    if (odigoTracks.onSelect)
        odigoTracks.onSelect(idx);

    juce::String nm = odigoTracks.getTrackName(idx);
    if (nm.isEmpty())
        nm = "PISTE " + juce::String(idx + 1);

    juce::PopupMenu m;
    m.addSectionHeader("PISTE : " + nm);
    m.addItem(1, "Mute  (M)", true, odigoTracks.getToggle(idx, 0));
    m.addItem(2, "Solo  (S)", true, odigoTracks.getToggle(idx, 1));
    m.addItem(3, "Armer l'enregistrement  (R)", true, odigoTracks.getToggle(idx, 2));
    m.addItem(4, "Monitoring d'entree  (I)", true, odigoTracks.getToggle(idx, 3));
    m.addSeparator();

    juce::PopupMenu vol;
    vol.addItem(10, "0 dB  (unite)");
    vol.addItem(11, "-3 dB");
    vol.addItem(12, "-6 dB");
    vol.addItem(13, "-12 dB");
    vol.addItem(14, "-24 dB");
    vol.addItem(15, "Silence");
    m.addSubMenu(idx <= 2 ? "Volume  (groupe instrumental)" : "Volume", vol);

    juce::PopupMenu sends;
    sends.addSectionHeader("Bus A  (reverb)");
    sends.addItem(20, "0 %");
    sends.addItem(21, "25 %");
    sends.addItem(22, "50 %");
    sends.addItem(23, "100 %");
    sends.addSectionHeader("Bus B  (delay)");
    sends.addItem(24, "0 %");
    sends.addItem(25, "25 %");
    sends.addItem(26, "50 %");
    sends.addItem(27, "100 %");
    m.addSubMenu("Envois  (globaux)", sends);

    const auto types = odigoRack.known.getTypes();
    juce::PopupMenu fx, inst;
    for (int t = 0; t < types.size(); ++t)
    {
        const auto& d = types.getReference(t);
        if (d.isInstrument) inst.addItem(2000 + t, d.name);
        else                fx.addItem(1000 + t, d.name);
    }

    juce::PopupMenu ins;
    bool anyInsert = false;
    for (int i = 0; i < 5; ++i)
        if (odigoRack.hasPlugin(idx, i))
        {
            anyInsert = true;
            ins.addItem(100 + i, "Ouvrir : " + odigoRack.slotName(idx, i));
        }
    if (anyInsert)
    {
        ins.addSeparator();
        for (int i = 0; i < 5; ++i)
            if (odigoRack.hasPlugin(idx, i))
                ins.addItem(110 + i, "Retirer : " + odigoRack.slotName(idx, i));
        ins.addItem(120, "Retirer tous les inserts");
        ins.addSeparator();
    }
    if (fx.getNumItems() > 0) ins.addSubMenu("Charger un effet...", fx);
    else                      ins.addItem(130, "Aucun effet : scannez les VST3", false);
    m.addSubMenu(idx == 4 ? "Chaine de mastering" : "Inserts (effets)", ins);

    if (inst.getNumItems() > 0)
        m.addSubMenu("Charger un instrument (machine)...", inst);

    m.addSeparator();
    juce::PopupMenu colours;
    for (int i = 0; i < 8; ++i)
        colours.addColouredItem(40 + i, kProColourNames[i], juce::Colour(kProColours[i]));
    m.addSubMenu("Couleur de la piste", colours);
    m.addItem(50, "Renommer la piste...");
    m.addItem(60, "Charger un fichier audio...");
    m.addItem(70, "Catalogue : plugins et banques de sons...");
    m.addSeparator();
    m.addItem(90, "Dupliquer la piste  (bientot)", false);
    const bool hasRec  = studioView.recordedClipTrack == idx && studioView.recordedClipName.isNotEmpty();
    const bool hasMain = studioView.audioTrackIndex == idx && currentAudioFile.existsAsFile();
    m.addItem(91, "Supprimer l'audio de la piste", (hasRec || hasMain) && ! isRecording.load());
    m.addItem(92, "Figer / convertir en audio  (bientot)", false);

    const auto pos = juce::Desktop::getMousePosition();
    m.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea(juce::Rectangle<int>(pos.x, pos.y, 1, 1)),
                    [this, idx, types](int r)
    {
        if (r <= 0)
            return;

        auto setVol = [this, idx](double gain)
        {
            juce::Slider& s = (idx == 4) ? masterSlider : ((idx == 3) ? vocalSlider : instrumentalSlider);
            s.setValue(gain);
        };

        if (r >= 1 && r <= 4)   { odigoTracks.clickToggle(idx, r - 1); return; }
        if (r == 10)            { setVol(1.0);                                        updateStatus("VOLUME : 0 dB");   return; }
        if (r == 11)            { setVol(juce::Decibels::decibelsToGain(-3.0));       updateStatus("VOLUME : -3 dB");  return; }
        if (r == 12)            { setVol(juce::Decibels::decibelsToGain(-6.0));       updateStatus("VOLUME : -6 dB");  return; }
        if (r == 13)            { setVol(juce::Decibels::decibelsToGain(-12.0));      updateStatus("VOLUME : -12 dB"); return; }
        if (r == 14)            { setVol(juce::Decibels::decibelsToGain(-24.0));      updateStatus("VOLUME : -24 dB"); return; }
        if (r == 15)            { setVol(0.0);                                        updateStatus("VOLUME : SILENCE"); return; }

        if (r >= 20 && r <= 27)
        {
            const float levels[4] = { 0.0f, 0.25f, 0.5f, 1.0f };
            const int bus = (r >= 24) ? 1 : 0;
            odigoRack.busSend[bus].store(levels[(r - 20) % 4]);
            updateStatus(juce::String("ENVOI BUS ") + (bus == 0 ? "A" : "B") + " : " + juce::String((int) (levels[(r - 20) % 4] * 100.0f)) + " %");
            return;
        }

        if (r >= 40 && r <= 47) { odigoTracks.setTrackColour(idx, juce::Colour(kProColours[r - 40])); updateStatus("COULEUR : " + juce::String(kProColourNames[r - 40])); return; }
        if (r == 50)            { showRenameBox(idx); return; }
        if (r == 60)            { loadButton.triggerClick(); return; }
        if (r == 70)            { showCatalog(0); return; }
        if (r == 91)
        {
            if (isRecording.load()) { updateStatus("ARRETEZ L'ENREGISTREMENT D'ABORD"); return; }

            const bool rec = studioView.recordedClipTrack == idx && studioView.recordedClipName.isNotEmpty();
            const bool recIsMain = rec && currentAudioFile.getFileName() == studioView.recordedClipName;
            const bool removeMain = recIsMain || (! rec && studioView.audioTrackIndex == idx);

            transport.stop();
            transport.setPosition(0.0);

            if (rec)
            {
                studioView.recordedClipName = juce::String();
                studioView.recordedClipTrack = -1;
                if (! recIsMain) clearVoice();
            }

            if (removeMain)
            {
                transport.setSource(nullptr);
                readerSource.reset();
                currentAudioFile = juce::File();
                studioView.loadedClipName = juce::String();
                fileLabel.setText("", juce::dontSendNotification);

                // La voix restante devient l'audio principal pour rester lisible
                if (voiceLoaded.load())
                {
                    const auto voice = voiceFile;
                    clearVoice();
                    studioView.audioTrackIndex = studioView.recordedClipTrack;
                    loadAudioFromFile(voice);
                }
            }

            studioView.repaint();
            updateStatus("AUDIO RETIRE DE LA PISTE " + juce::String(idx + 1) + " (fichier conserve)");
            return;
        }

        if (r >= 100 && r <= 104) { odigoRack.openEditor(idx, r - 100); return; }
        if (r >= 110 && r <= 114) { odigoRack.clearSlot(idx, r - 110); return; }
        if (r == 120)
        {
            for (int i = 0; i < 5; ++i)
                if (odigoRack.hasPlugin(idx, i)) odigoRack.clearSlot(idx, i);
            return;
        }

        if (r >= 2000 && (r - 2000) < types.size()) { odigoRack.loadIntoFirstFree(5, types.getReference(r - 2000)); return; }
        if (r >= 1000 && (r - 1000) < types.size()) { odigoRack.loadIntoFirstFree(idx, types.getReference(r - 1000)); return; }
    });
}

void MainComponent::showProMachineMenu()
{
    juce::PopupMenu m;
    m.addSectionHeader("MACHINES (INSTRUMENTS)");

    const auto types = odigoRack.known.getTypes();
    juce::PopupMenu inst;
    for (int t = 0; t < types.size(); ++t)
        if (types.getReference(t).isInstrument)
            inst.addItem(2000 + t, types.getReference(t).name);

    if (inst.getNumItems() > 0) m.addSubMenu("Charger un instrument...", inst);
    else                        m.addItem(1, "Aucun instrument : scannez les VST3", false);

    for (int i = 0; i < 4; ++i)
        if (odigoRack.hasPlugin(5, i))
            m.addItem(100 + i, "Ouvrir : " + odigoRack.slotName(5, i));

    m.addSeparator();
    m.addItem(10, "Couper toutes les notes  (panic)");
    m.addItem(70, "Catalogue : instruments et banques de sons...");

    const auto pos = juce::Desktop::getMousePosition();
    m.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea(juce::Rectangle<int>(pos.x, pos.y, 1, 1)),
                    [this, types](int r)
    {
        if (r <= 0) return;
        if (r == 10)
        {
            for (int ch = 1; ch <= 16; ++ch)
                odigoRack.addMidi(juce::MidiMessage::allNotesOff(ch));
            updateStatus("TOUTES LES NOTES COUPEES");
            return;
        }
        if (r == 70) { showCatalog(0); return; }
        if (r >= 100 && r <= 103) { odigoRack.openEditor(5, r - 100); return; }
        if (r >= 2000 && (r - 2000) < types.size()) odigoRack.loadIntoFirstFree(5, types.getReference(r - 2000));
    });
}

void MainComponent::showRenameBox(int idx)
{
    auto ed = std::make_unique<juce::TextEditor>();
    ed->setSize(240, 28);
    ed->setText(odigoTracks.getTrackName(idx), false);
    ed->selectAll();
    auto* raw = ed.get();

    ed->onReturnKey = [this, idx, raw]
    {
        const auto t = raw->getText().trim().toUpperCase();
        if (t.isNotEmpty())
        {
            odigoTracks.setTrackName(idx, t);
            updateStatus("PISTE RENOMMEE : " + t);
        }
        if (auto* cob = raw->findParentComponentOfClass<juce::CallOutBox>())
            cob->dismiss();
    };
    ed->onEscapeKey = [raw]
    {
        if (auto* cob = raw->findParentComponentOfClass<juce::CallOutBox>())
            cob->dismiss();
    };

    juce::Component::SafePointer<juce::TextEditor> safe(raw);
    const auto lp = getLocalPoint(nullptr, juce::Desktop::getMousePosition());
    juce::CallOutBox::launchAsynchronously(std::move(ed), juce::Rectangle<int>(lp.x, lp.y, 1, 1), this);
    juce::Timer::callAfterDelay(80, [safe]
    {
        if (safe != nullptr)
        {
            safe->grabKeyboardFocus();
            safe->selectAll();
        }
    });
}




void MainComponent::updateEqCoefficients()
{
    const double sr = currentSampleRate > 0.0 ? currentSampleRate : 44100.0;
    const float lowGain  = juce::Decibels::decibelsToGain((float)eqLowSlider.getValue());
    const float midGain  = juce::Decibels::decibelsToGain((float)eqMidSlider.getValue());
    const float highGain = juce::Decibels::decibelsToGain((float)eqHighSlider.getValue());

    auto lowCoeffs  = juce::dsp::IIR::Coefficients<float>::makeLowShelf(sr, 120.0f, 0.707f, lowGain);
    auto midCoeffs  = juce::dsp::IIR::Coefficients<float>::makePeakFilter(sr, 1200.0f, 0.90f, midGain);
    auto highCoeffs = juce::dsp::IIR::Coefficients<float>::makeHighShelf(sr, 6500.0f, 0.707f, highGain);

    for (int ch = 0; ch < 2; ++ch)
    {
        trackLowFilter[ch].coefficients  = lowCoeffs;
        trackMidFilter[ch].coefficients  = midCoeffs;
        trackHighFilter[ch].coefficients = highCoeffs;
    }
}

void MainComponent::updateChannelStripControls()
{
    static bool eqInitDone = false;
    if (!eqInitDone)
    {
        eqInitDone = true;
        auto initRotary = [this](juce::Slider& s, juce::Label& l, double minV, double maxV, double defV, const juce::String& suffix)
        {
            s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
            s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 48, 14);
            s.setRange(minV, maxV, 0.1);
            s.setValue(defV, juce::dontSendNotification);
            s.setTextValueSuffix(suffix);
            s.setColour(juce::Slider::rotarySliderFillColourId, orange);
            s.setColour(juce::Slider::thumbColourId, orange);
            s.onValueChange = [this]() { updateEqCoefficients(); };
            l.setJustificationType(juce::Justification::centred);
            l.setFont(juce::Font(juce::FontOptions(9.0f, juce::Font::bold)));
            l.setColour(juce::Label::textColourId, juce::Colours::white);
            addAndMakeVisible(s);
            addAndMakeVisible(l);
        };

        initRotary(eqLowSlider,  eqLowLabel,  -12.0, 12.0, 0.0, " dB");
        initRotary(eqMidSlider,  eqMidLabel,  -12.0, 12.0, 0.0, " dB");
        initRotary(eqHighSlider, eqHighLabel, -12.0, 12.0, 0.0, " dB");
        initRotary(stripTrimSlider, stripTrimLabel, -12.0, 12.0, 0.0, " dB");
        initRotary(stripPanSlider,  stripPanLabel,  -1.0,  1.0,  0.0, "");

        for (auto* b : { &vstScanBtn, &vstSlot1Btn, &vstSlot2Btn, &vstCatBtn })
        {
            styleButton(*b);
            addAndMakeVisible(b);
        }

        vstScanBtn.onClick = [this]() {
            odigoRack.startScan();
            updateStatus("SCAN DES PLUGINS VST3 EN COURS...");
        };
        vstSlot1Btn.onClick = [this]() { showProTrackMenu(selectedTrackIndex); };
        vstSlot2Btn.onClick = [this]() {
            if (odigoRack.hasPlugin(selectedTrackIndex, 0)) odigoRack.openEditor(selectedTrackIndex, 0);
            else showProTrackMenu(selectedTrackIndex);
        };
        vstCatBtn.onClick = [this]() { showCatalog(0); };
        updateEqCoefficients();
    }

    auto box = studioView.getBrowserBounds().transformedBy(studioView.getTransform()).reduced(8);
    box.removeFromTop(24);
    const bool vis = !libraryCollapsed;

    for (auto* c : std::initializer_list<juce::Component*>{
        &eqLowSlider, &eqMidSlider, &eqHighSlider, &stripTrimSlider, &stripPanSlider,
        &eqLowLabel, &eqMidLabel, &eqHighLabel, &stripTrimLabel, &stripPanLabel,
        &vstScanBtn, &vstSlot1Btn, &vstSlot2Btn, &vstCatBtn })
    {
        c->setVisible(vis);
        if (vis) c->toFront(false);
    }

    if (!vis) return;

    auto eqRow = box.removeFromTop(68);
    const int colW = eqRow.getWidth() / 3;
    auto c1 = eqRow.removeFromLeft(colW);
    auto c2 = eqRow.removeFromLeft(colW);
    auto c3 = eqRow;

    eqLowLabel.setBounds(c1.removeFromTop(13));  eqLowSlider.setBounds(c1);
    eqMidLabel.setBounds(c2.removeFromTop(13));  eqMidSlider.setBounds(c2);
    eqHighLabel.setBounds(c3.removeFromTop(13)); eqHighSlider.setBounds(c3);

    box.removeFromTop(6);
    auto stripRow = box.removeFromTop(68);
    auto s1 = stripRow.removeFromLeft(stripRow.getWidth() / 2);
    auto s2 = stripRow;
    stripTrimLabel.setBounds(s1.removeFromTop(13)); stripTrimSlider.setBounds(s1);
    stripPanLabel.setBounds(s2.removeFromTop(13));  stripPanSlider.setBounds(s2);

    box.removeFromTop(8);
    const int btnH = 22;
    vstSlot1Btn.setButtonText(odigoRack.hasPlugin(selectedTrackIndex, 0) ? ("1: " + odigoRack.slotName(selectedTrackIndex, 0)) : "Insert 1: + VST3");
    vstSlot2Btn.setButtonText(odigoRack.hasPlugin(selectedTrackIndex, 1) ? ("2: " + odigoRack.slotName(selectedTrackIndex, 1)) : "Insert 2: + VST3");

    vstSlot1Btn.setBounds(box.removeFromTop(btnH)); box.removeFromTop(4);
    vstSlot2Btn.setBounds(box.removeFromTop(btnH)); box.removeFromTop(6);
    vstScanBtn.setBounds(box.removeFromTop(btnH));  box.removeFromTop(4);
    vstCatBtn.setBounds(box.removeFromTop(btnH));
}

// ======================================================================
// ODIGO - MIDI reel, reglages audio/MIDI, projets, commandes de menu
// ======================================================================
namespace
{
    juce::File odigoProjectFile;
    const char* const odigoTrackNames[5] = { "DRUMS", "BASS", "MUSIC", "VOCAL", "MASTER" };
}

void MainComponent::initMidiInputs()
{
    auto& dm = juce::AudioAppComponent::deviceManager;
    dm.removeMidiInputDeviceCallback({}, this);
    dm.addMidiInputDeviceCallback({}, this);   // identifiant vide = tous les peripheriques actifs

    juce::StringArray names;
    for (const auto& d : juce::MidiInput::getAvailableDevices())
    {
        dm.setMidiInputDeviceEnabled(d.identifier, true);
        names.add(d.name);
    }

    midiLabel.setText(names.isEmpty() ? juce::String("MIDI : aucun peripherique")
                                      : juce::String("MIDI : ") + names.joinIntoString(", "),
                      juce::dontSendNotification);
}

void MainComponent::showMidiMenu()
{
    auto& dm = juce::AudioAppComponent::deviceManager;
    const auto devices = juce::MidiInput::getAvailableDevices();

    juce::PopupMenu m;
    m.addSectionHeader("ENTREES MIDI");
    if (devices.isEmpty())
        m.addItem(1000, "Aucun peripherique MIDI detecte", false, false);
    for (int i = 0; i < devices.size(); ++i)
        m.addItem(100 + i, devices[i].name, true, dm.isMidiInputDeviceEnabled(devices[i].identifier));
    m.addSeparator();
    m.addItem(1, "Actualiser la liste");
    m.addItem(2, "Reglages audio / MIDI...");

    juce::Component::SafePointer<MainComponent> safe(this);
    m.showMenuAsync(juce::PopupMenu::Options(), [safe, devices](int r)
    {
        if (safe == nullptr || r <= 0) return;
        auto& dm2 = safe->juce::AudioAppComponent::deviceManager;

        if (r == 1) { safe->initMidiInputs(); safe->updateStatus("LISTE MIDI ACTUALISEE"); return; }
        if (r == 2) { safe->openAudioSettings(); return; }

        const int i = r - 100;
        if (i >= 0 && i < devices.size())
        {
            const auto id = devices[i].identifier;
            const bool on = ! dm2.isMidiInputDeviceEnabled(id);
            dm2.setMidiInputDeviceEnabled(id, on);
            safe->updateStatus(juce::String("MIDI ") + devices[i].name + (on ? " : ACTIF" : " : COUPE"));
        }
    });
}

void MainComponent::openAudioSettings()
{
    auto* sel = new juce::AudioDeviceSelectorComponent(juce::AudioAppComponent::deviceManager,
                                                       0, 2, 0, 2, true, false, true, false);
    sel->setSize(540, 460);

    juce::DialogWindow::LaunchOptions o;
    o.content.setOwned(sel);
    o.dialogTitle = "Reglages audio / MIDI";
    o.componentToCentreAround = this;
    o.dialogBackgroundColour = juce::Colour(0xff12161b);
    o.escapeKeyTriggersCloseButton = true;
    o.useNativeTitleBar = true;
    o.resizable = false;
    o.launchAsync();
}

void MainComponent::newProject()
{
    if (isRecording.load()) stopRecording();
    transport.stop();
    transport.setPosition(0.0);
    transport.setSource(nullptr);
    readerSource.reset();
    currentAudioFile = juce::File();
    fileLabel.setText("", juce::dontSendNotification);

    studioView.tempoBpm = 120.0;
    studioView.recordedClipName = juce::String();
    studioView.recordedClipTrack = -1;
    clearVoice();
    studioView.loadedClipName = juce::String();
    for (int g = 0; g < 3; ++g) gMuted[g] = false;
    instrumentalSlider.setValue(1.0);
    vocalSlider.setValue(1.0);
    masterSlider.setValue(1.0);
    for (int i = 0; i < 5; ++i)
    {
        muteFlags[i] = false;
        soloFlags[i] = false;
        studioView.trackMuted[i] = false;
        studioView.trackSolo[i] = false;
        studioView.trackRecArmed[i] = false;
    }
    applyMuteSolo();
    odigoProjectFile = juce::File();
    studioView.repaint();
    updateStatus("NOUVEAU PROJET");
}

void MainComponent::saveProject(bool saveAs)
{
    auto doSave = [this](const juce::File& f)
    {
        auto* root = new juce::DynamicObject();
        juce::var v(root);
        root->setProperty("format", "OdigoWavesArt");
        root->setProperty("version", 1);
        root->setProperty("tempo", studioView.tempoBpm);
        root->setProperty("audioFile", currentAudioFile.getFullPathName());
        root->setProperty("instrumental", gMuted[0] ? keptValue[0] : instrumentalSlider.getValue());
        root->setProperty("vocal",        gMuted[1] ? keptValue[1] : vocalSlider.getValue());
        root->setProperty("master",       gMuted[2] ? keptValue[2] : masterSlider.getValue());

        juce::Array<juce::var> mu, so, ar;
        for (int i = 0; i < 5; ++i)
        {
            mu.add(juce::var(muteFlags[i]));
            so.add(juce::var(soloFlags[i]));
            ar.add(juce::var(studioView.trackRecArmed[i]));
        }
        root->setProperty("mute", mu);
        root->setProperty("solo", so);
        root->setProperty("armed", ar);

        if (f.replaceWithText(juce::JSON::toString(v)))
        {
            odigoProjectFile = f;
            updateStatus("PROJET ENREGISTRE : " + f.getFileName());
        }
        else
            updateStatus("ERREUR : ENREGISTREMENT DU PROJET IMPOSSIBLE");
    };

    if (! saveAs && odigoProjectFile != juce::File() && odigoProjectFile.getParentDirectory().exists())
    {
        doSave(odigoProjectFile);
        return;
    }

    auto fc = std::make_shared<juce::FileChooser>("Enregistrer le projet",
                  juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("Projet.odigo"),
                  "*.odigo");
    juce::Component::SafePointer<MainComponent> safe(this);
    fc->launchAsync(juce::FileBrowserComponent::saveMode
                    | juce::FileBrowserComponent::canSelectFiles
                    | juce::FileBrowserComponent::warnAboutOverwriting,
                    [safe, fc, doSave](const juce::FileChooser& c)
                    {
                        auto f = c.getResult();
                        if (safe == nullptr || f == juce::File()) return;
                        doSave(f.withFileExtension("odigo"));
                    });
}

void MainComponent::openProject()
{
    auto fc = std::make_shared<juce::FileChooser>("Ouvrir un projet",
                  juce::File::getSpecialLocation(juce::File::userDocumentsDirectory), "*.odigo");
    juce::Component::SafePointer<MainComponent> safe(this);
    fc->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                    [safe, fc](const juce::FileChooser& c)
                    {
                        auto f = c.getResult();
                        if (safe == nullptr || ! f.existsAsFile()) return;
                        auto* s = safe.getComponent();

                        const juce::var v = juce::JSON::parse(f);
                        if (! v.isObject()) { s->updateStatus("PROJET INVALIDE"); return; }

                        if (s->isRecording.load()) s->stopRecording();
                        s->transport.stop();
                        s->studioView.tempoBpm = juce::jlimit(40.0, 300.0, (double) v.getProperty("tempo", 120.0));

                        for (int g = 0; g < 3; ++g) s->gMuted[g] = false;
                        s->instrumentalSlider.setValue((double) v.getProperty("instrumental", 1.0));
                        s->vocalSlider.setValue((double) v.getProperty("vocal", 1.0));
                        s->masterSlider.setValue((double) v.getProperty("master", 1.0));

                        const juce::var mu = v.getProperty("mute", juce::var());
                        const juce::var so = v.getProperty("solo", juce::var());
                        const juce::var ar = v.getProperty("armed", juce::var());
                        for (int i = 0; i < 5; ++i)
                        {
                            s->muteFlags[i] = mu.isArray() && i < mu.size() && (bool) mu[i];
                            s->soloFlags[i] = so.isArray() && i < so.size() && (bool) so[i];
                            s->studioView.trackMuted[i] = s->muteFlags[i];
                            s->studioView.trackSolo[i] = s->soloFlags[i];
                            s->studioView.trackRecArmed[i] = ar.isArray() && i < ar.size() && (bool) ar[i];
                        }
                        s->applyMuteSolo();

                        const juce::File af(v.getProperty("audioFile", "").toString());
                        if (af.existsAsFile()) s->loadAudioFromFile(af);

                        odigoProjectFile = f;
                        s->studioView.repaint();
                        s->updateStatus("PROJET OUVERT : " + f.getFileName());
                    });
}

void MainComponent::syncVoice()
{
    if (! voiceLoaded.load()) return;
    const double pos = transport.getCurrentPosition();
    const double sr  = currentSampleRate > 0.0 ? currentSampleRate : 44100.0;
    if (pos >= voiceOffsetSec)
    {
        voiceTransport.setPosition(pos - voiceOffsetSec);
        voiceDelayLeft.store(0);
    }
    else
    {
        voiceTransport.setPosition(0.0);
        voiceDelayLeft.store((int) ((voiceOffsetSec - pos) * sr));
    }
}

void MainComponent::clearVoice()
{
    voiceLoaded.store(false);
    voiceTransport.stop();
    voiceTransport.setSource(nullptr);
    voiceReaderSource.reset();
    voiceFile = juce::File();
}

void MainComponent::loadVoiceFromFile(const juce::File& f)
{
    std::unique_ptr<juce::AudioFormatReader> reader(formatManager.createReaderFor(f));
    if (reader == nullptr) { updateStatus("FICHIER VOIX NON SUPPORTE : " + f.getFileName()); return; }

    clearVoice();
    const double sr = reader->sampleRate;
    voiceReaderSource = std::make_unique<juce::AudioFormatReaderSource>(reader.release(), true);
    voiceTransport.setSource(voiceReaderSource.get(), 0, nullptr, sr);
    voiceTransport.start();
    voiceFile = f;
    voiceOffsetSec = recAnchorPosSec;
    voiceLoaded.store(true);
    syncVoice();
    updateStatus("VOIX ENREGISTREE : " + f.getFileName() + " (instrumental conserve)");
}

bool MainComponent::handleMenuCommand(int res)
{
    switch (res)
    {
        // ---- Fichier ----
        case 101: newProject(); return true;
        case 102: openProject(); return true;
        case 104: saveProject(false); return true;
        case 105:
        case 106: saveProject(true); return true;

        // ---- Preferences / audio / MIDI ----
        case 213:
        case 303:
        case 415: openAudioSettings(); return true;
        case 707:
        case 709: showMidiMenu(); return true;

        // ---- Projet ----
        case 301:
        {
            auto* w = new juce::AlertWindow("Tempo du projet", "BPM (40 a 300)", juce::MessageBoxIconType::NoIcon);
            w->addTextEditor("bpm", juce::String(studioView.tempoBpm, 1));
            w->addButton("OK", 1, juce::KeyPress(juce::KeyPress::returnKey));
            w->addButton("Annuler", 0, juce::KeyPress(juce::KeyPress::escapeKey));
            juce::Component::SafePointer<MainComponent> safe(this);
            juce::Component::SafePointer<juce::AlertWindow> safeW(w);
            w->enterModalState(true, juce::ModalCallbackFunction::create([safe, safeW](int r)
            {
                if (r != 1 || safe == nullptr || safeW == nullptr) return;
                const double bpm = juce::jlimit(40.0, 300.0, safeW->getTextEditorContents("bpm").getDoubleValue());
                safe->studioView.tempoBpm = bpm;
                safe->studioView.repaint();
                safe->updateStatus("TEMPO : " + juce::String(bpm, 1) + " BPM");
            }), true);
            return true;
        }
        case 304:
            juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::InfoIcon, "Profondeur de bits",
                "Les enregistrements sont ecrits en WAV 24 bits.");
            return true;
        case 307:
        {
            juce::String s;
            s << "Fichier audio : " << (currentAudioFile.existsAsFile() ? currentAudioFile.getFileName() : juce::String("aucun")) << "\n"
              << "Duree : " << juce::String(transport.getLengthInSeconds(), 1) << " s\n"
              << "Tempo : " << juce::String(studioView.tempoBpm, 1) << " BPM\n"
              << "Frequence : " << juce::String(currentSampleRate, 0) << " Hz\n"
              << "Projet : " << (odigoProjectFile != juce::File() ? odigoProjectFile.getFullPathName() : juce::String("non enregistre"));
            juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::InfoIcon, "Informations du projet", s);
            return true;
        }

        // ---- Piste selectionnee : armer / mute / solo ----
        case 407:
        case 408:
        case 409:
        {
            const int t = juce::jlimit(0, 4, selectedTrackIndex);
            if (res == 407)
            {
                if (t > 3) { updateStatus("ARMEMENT IMPOSSIBLE SUR MASTER"); return true; }
                studioView.trackRecArmed[t] = ! studioView.trackRecArmed[t];
                updateStatus(juce::String("ARMEMENT ") + odigoTrackNames[t] + " : " + (studioView.trackRecArmed[t] ? "ON" : "OFF"));
            }
            else if (res == 408)
            {
                muteFlags[t] = ! muteFlags[t];
                studioView.trackMuted[t] = muteFlags[t];
                applyMuteSolo();
                updateStatus(juce::String("MUTE ") + odigoTrackNames[t] + " : " + (muteFlags[t] ? "ON" : "OFF"));
            }
            else
            {
                soloFlags[t] = ! soloFlags[t];
                studioView.trackSolo[t] = soloFlags[t];
                applyMuteSolo();
                updateStatus(juce::String("SOLO ") + odigoTrackNames[t] + " : " + (soloFlags[t] ? "ON" : "OFF"));
            }
            studioView.repaint();
            return true;
        }

        // ---- Transport : boucle ----
        case 806:
            if (readerSource != nullptr)
            {
                const bool on = ! readerSource->isLooping();
                readerSource->setLooping(on);
                updateStatus(on ? "BOUCLE ACTIVEE" : "BOUCLE DESACTIVEE");
            }
            else
                updateStatus("CHARGEZ UN AUDIO D ABORD");
            return true;

        // ---- Affichage / fenetre : panneaux ----
        case 901: mixerCollapsed = ! mixerCollapsed; updateCollapseTriangles(); resized(); return true;
        case 1204: libraryCollapsed = ! libraryCollapsed; updateCollapseTriangles(); resized(); return true;
        case 1205: inspectorCollapsed = ! inspectorCollapsed; updateCollapseTriangles(); resized(); return true;
        case 1106:
        {
            const bool allHidden = libraryCollapsed && inspectorCollapsed && mixerCollapsed;
            libraryCollapsed = inspectorCollapsed = mixerCollapsed = ! allHidden;
            updateCollapseTriangles();
            resized();
            updateStatus(allHidden ? "PANNEAUX AFFICHES" : "PANNEAUX MASQUES");
            return true;
        }

        case 111: newProject(); return true;
        case 1302:
        case 1304:
        case 1305:
            juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::InfoIcon, "Odigo Waves Art",
                "Version 0.2.0 - documentation et mises a jour : a venir.");
            return true;

        // ---- Patch 2 : pistes / clip / transport ----
        case 404: showRenameBox(juce::jlimit(0, 4, selectedTrackIndex)); return true;

        case 209:
        {
            if (isRecording.load()) { updateStatus("ARRETEZ L'ENREGISTREMENT D'ABORD"); return true; }
            transport.stop();
            transport.setSource(nullptr);
            readerSource.reset();
            currentAudioFile = juce::File();
            fileLabel.setText("", juce::dontSendNotification);
            studioView.loadedClipName = juce::String();
            studioView.recordedClipName = juce::String();
            studioView.recordedClipTrack = -1;
    clearVoice();
            studioView.repaint();
            updateStatus("CLIP SUPPRIME");
            return true;
        }

        case 805:
        {
            auto* w = new juce::AlertWindow("Aller a une position", "Position en secondes", juce::MessageBoxIconType::NoIcon);
            w->addTextEditor("pos", juce::String(transport.getCurrentPosition(), 2));
            w->addButton("OK", 1, juce::KeyPress(juce::KeyPress::returnKey));
            w->addButton("Annuler", 0, juce::KeyPress(juce::KeyPress::escapeKey));
            juce::Component::SafePointer<MainComponent> safe(this);
            juce::Component::SafePointer<juce::AlertWindow> safeW(w);
            w->enterModalState(true, juce::ModalCallbackFunction::create([safe, safeW](int r)
            {
                if (r != 1 || safe == nullptr || safeW == nullptr) return;
                const double len = safe->transport.getLengthInSeconds();
                const double p = juce::jlimit(0.0, juce::jmax(0.0, len), safeW->getTextEditorContents("pos").getDoubleValue());
                safe->transport.setPosition(p);
                safe->updateStatus("POSITION : " + juce::String(p, 2) + " S");
            }), true);
            return true;
        }

        case 109:
        {
            if (! currentAudioFile.existsAsFile()) { updateStatus("RIEN A EXPORTER : CHARGEZ OU ENREGISTREZ UN AUDIO"); return true; }
            auto fc = std::make_shared<juce::FileChooser>("Exporter l'audio",
                juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile(currentAudioFile.getFileName()),
                "*" + currentAudioFile.getFileExtension());
            juce::Component::SafePointer<MainComponent> safe(this);
            const auto src = currentAudioFile;
            fc->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                                | juce::FileBrowserComponent::warnAboutOverwriting,
                [safe, fc, src](const juce::FileChooser& c)
                {
                    const auto dest = c.getResult();
                    if (dest == juce::File() || safe == nullptr) return;
                    const bool ok = src.copyFileTo(dest);
                    safe->updateStatus(ok ? juce::String("EXPORT : ") + dest.getFileName() : juce::String("EXPORT ECHOUE"));
                });
            return true;
        }

        case 1001: showCatalog(0); return true;

        case 808:
        {
            const bool on = ! metronomeOn.load();
            metronomeOn.store(on);
            metroPhase = 0.0;
            updateStatus(on ? "METRONOME ACTIF" : "METRONOME COUPE");
            return true;
        }

        // ---- Aide ----
        case 1301:
            juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::InfoIcon, "Raccourcis",
                "Clic droit sur une piste : menu complet\nF1 : catalogue");
            return true;

        default:
            return false;
    }
}