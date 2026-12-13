#pragma once
#include <JuceHeader.h>

namespace odigo
{
    inline juce::Colour cBg()    { return juce::Colour(0xff0d1015); }
    inline juce::Colour cBar()   { return juce::Colour(0xff171b21); }
    inline juce::Colour cBar2()  { return juce::Colour(0xff222731); }
    inline juce::Colour cLine()  { return juce::Colour(0xff313845); }
    inline juce::Colour cText()  { return juce::Colour(0xffe6eaf0); }
    inline juce::Colour cDim()   { return juce::Colour(0xff8a94a3); }
    inline juce::Colour cAmber() { return juce::Colour(0xffffa726); }
    inline juce::Colour cGreen() { return juce::Colour(0xff4ade80); }
    inline juce::Colour cRed()   { return juce::Colour(0xffef4444); }
    inline juce::Colour cBlue()  { return juce::Colour(0xff3b82f6); }
    inline juce::Colour cCyan()  { return juce::Colour(0xff38bdf8); }

    inline juce::Font fnt(float h, bool bold = false)
    {
        auto o = juce::FontOptions(h);
        if (bold) o = o.withStyle("Bold");
        return juce::Font(o);
    }

    // ------------------------------------------------------------------
    //  Boutons
    // ------------------------------------------------------------------
    class TransportButton final : public juce::Button
    {
    public:
        enum class Kind { rewind, forward, stop, play, record, cycle, click };

        TransportButton(Kind k, const juce::String& tip) : juce::Button(tip), kind(k)
        {
            setTooltip(tip);
            setClickingTogglesState(k == Kind::cycle || k == Kind::click);
        }

        void paintButton(juce::Graphics& g, bool over, bool down) override
        {
            auto b = getLocalBounds().toFloat().reduced(1.0f);
            const bool on = getToggleState();

            juce::Colour top = on ? cAmber().withAlpha(0.30f)
                                  : cBar2().brighter(down ? 0.0f : (over ? 0.18f : 0.08f));
            juce::Colour bot = cBar2().darker(0.35f);
            g.setGradientFill(juce::ColourGradient(top, 0.0f, b.getY(), bot, 0.0f, b.getBottom(), false));
            g.fillRoundedRectangle(b, 6.0f);
            g.setColour(on ? cAmber().withAlpha(0.85f) : cLine());
            g.drawRoundedRectangle(b, 6.0f, 1.0f);

            const auto c = b.getCentre();
            const float s = juce::jmin(b.getWidth(), b.getHeight()) * 0.22f;
            juce::Path p;
            juce::Colour ic = cText();

            switch (kind)
            {
                case Kind::rewind:
                    p.addTriangle(c.x, c.y - s, c.x, c.y + s, c.x - s, c.y);
                    p.addTriangle(c.x + s, c.y - s, c.x + s, c.y + s, c.x, c.y);
                    break;
                case Kind::forward:
                    p.addTriangle(c.x - s, c.y - s, c.x - s, c.y + s, c.x, c.y);
                    p.addTriangle(c.x, c.y - s, c.x, c.y + s, c.x + s, c.y);
                    break;
                case Kind::stop:
                    p.addRectangle(c.x - s * 0.85f, c.y - s * 0.85f, s * 1.7f, s * 1.7f);
                    break;
                case Kind::play:
                    p.addTriangle(c.x - s * 0.75f, c.y - s, c.x - s * 0.75f, c.y + s, c.x + s, c.y);
                    if (on) ic = cGreen();
                    break;
                case Kind::record:
                    p.addEllipse(c.x - s, c.y - s, s * 2.0f, s * 2.0f);
                    ic = on ? juce::Colour(0xffff3b30) : cRed().darker(0.1f);
                    break;
                case Kind::cycle:
                {
                    juce::Path arc;
                    arc.addCentredArc(c.x, c.y, s, s, 0.0f, 0.7f, 5.6f, true);
                    g.setColour(on ? cAmber() : cText());
                    g.strokePath(arc, juce::PathStrokeType(1.8f));
                    const float ex = c.x + s * std::sin(5.6f);
                    const float ey = c.y - s * std::cos(5.6f);
                    juce::Path head;
                    head.addTriangle(ex - 3.5f, ey - 1.0f, ex + 3.5f, ey - 1.0f, ex, ey + 4.0f);
                    g.fillPath(head);
                    return;
                }
                case Kind::click:
                {
                    juce::Path m;
                    m.startNewSubPath(c.x - s * 0.8f, c.y + s);
                    m.lineTo(c.x - s * 0.35f, c.y - s);
                    m.lineTo(c.x + s * 0.35f, c.y - s);
                    m.lineTo(c.x + s * 0.8f, c.y + s);
                    m.closeSubPath();
                    g.setColour(on ? cAmber() : cText());
                    g.strokePath(m, juce::PathStrokeType(1.6f));
                    g.drawLine(c.x, c.y + s * 0.6f, c.x + s * 0.55f, c.y - s * 0.7f, 1.6f);
                    return;
                }
            }
            g.setColour(ic);
            g.fillPath(p);
        }

    private:
        Kind kind;
    };

    class MenuButton final : public juce::Button
    {
    public:
        explicit MenuButton(const juce::String& t) : juce::Button(t) { setButtonText(t); }
        void paintButton(juce::Graphics& g, bool over, bool down) override
        {
            auto b = getLocalBounds().toFloat().reduced(1.0f);
            if (over || down)
            {
                g.setColour(cBar2());
                g.fillRoundedRectangle(b, 5.0f);
            }
            g.setColour(over || down ? cText() : cDim());
            g.setFont(fnt(juce::jmax(10.0f, b.getHeight() * 0.5f), true));
            g.drawText(getButtonText(), getLocalBounds(), juce::Justification::centred);
        }
    };

    class PillButton final : public juce::Button
    {
    public:
        explicit PillButton(const juce::String& t) : juce::Button(t) { setButtonText(t); }
        void paintButton(juce::Graphics& g, bool over, bool down) override
        {
            auto b = getLocalBounds().toFloat().reduced(1.0f);
            g.setColour(down ? cBar() : (over ? cBar2().brighter(0.12f) : cBar2()));
            g.fillRoundedRectangle(b, b.getHeight() * 0.5f);
            g.setColour(cLine());
            g.drawRoundedRectangle(b, b.getHeight() * 0.5f, 1.0f);
            g.setColour(cText());
            g.setFont(fnt(juce::jmax(9.5f, b.getHeight() * 0.42f), true));
            g.drawText(getButtonText(), getLocalBounds(), juce::Justification::centred);
        }
    };

    class MiniToggle final : public juce::Button
    {
    public:
        MiniToggle(const juce::String& letter, juce::Colour c) : juce::Button(letter), onColour(c)
        {
            setButtonText(letter);
            setClickingTogglesState(true);
        }
        void paintButton(juce::Graphics& g, bool over, bool) override
        {
            auto b = getLocalBounds().toFloat().reduced(0.5f);
            const bool t = getToggleState();
            g.setColour(t ? onColour : (over ? cBar2().brighter(0.15f) : cBar2()));
            g.fillRoundedRectangle(b, 4.0f);
            g.setColour(t ? onColour.brighter(0.3f) : cLine());
            g.drawRoundedRectangle(b, 4.0f, 1.0f);
            g.setColour(t ? juce::Colour(0xff10141a) : cText());
            g.setFont(fnt(juce::jmax(9.0f, b.getHeight() * 0.6f), true));
            g.drawText(getButtonText(), getLocalBounds(), juce::Justification::centred);
        }
    private:
        juce::Colour onColour;
    };

    // ------------------------------------------------------------------
    //  Afficheur LCD (position, tempo, temps)
    // ------------------------------------------------------------------
    class LcdDisplay final : public juce::Component
    {
    public:
        double seconds = 0.0;
        double bpm = 120.0;
        int beatsPerBar = 4;
        bool running = false;
        std::function<void()> onTempoClick;

        void paint(juce::Graphics& g) override
        {
            auto b = getLocalBounds().toFloat();
            g.setGradientFill(juce::ColourGradient(juce::Colour(0xff0a1a22), 0.0f, 0.0f,
                                                   juce::Colour(0xff10303a), 0.0f, b.getBottom(), false));
            g.fillRoundedRectangle(b, 8.0f);
            g.setColour(running ? cGreen().withAlpha(0.7f) : cLine());
            g.drawRoundedRectangle(b.reduced(0.5f), 8.0f, 1.0f);

            const double beats = seconds * bpm / 60.0;
            const int bar  = (int) (beats / beatsPerBar) + 1;
            const int beat = (int) std::fmod(beats, (double) beatsPerBar) + 1;
            const int mins = (int) (seconds / 60.0);
            const double sec = seconds - mins * 60.0;
            const juce::String timeText = juce::String(mins).paddedLeft('0', 2) + ":" + juce::String(sec, 2).paddedLeft('0', 5);

            auto area = getLocalBounds().reduced(10, 4);
            const int w3 = area.getWidth() / 3;
            auto left = area.removeFromLeft(w3);
            auto mid  = area.removeFromLeft(w3);
            auto right = area;

            drawField(g, left,  juce::String(bar).paddedLeft('0', 3) + "  " + juce::String(beat), "BAR   BEAT");
            drawField(g, mid,   juce::String((int) bpm), "TEMPO  (clic)");
            drawField(g, right, timeText, "TEMPS");
        }

        void mouseDown(const juce::MouseEvent& e) override
        {
            if (e.x > getWidth() / 3 && e.x < (getWidth() * 2) / 3 && onTempoClick)
                onTempoClick();
        }

    private:
        static void drawField(juce::Graphics& g, juce::Rectangle<int> r, const juce::String& value, const juce::String& label)
        {
            auto top = r.removeFromTop((int) ((float) r.getHeight() * 0.68f));
            g.setColour(juce::Colour(0xffd9f3ff));
            g.setFont(fnt(juce::jmax(10.0f, (float) top.getHeight() * 0.86f), true));
            g.drawText(value, top, juce::Justification::centred, true);
            g.setColour(juce::Colour(0xff6f8c99));
            g.setFont(fnt(juce::jmax(8.0f, (float) r.getHeight() * 0.7f), true));
            g.drawText(label, r, juce::Justification::centred);
        }
    };

    // ------------------------------------------------------------------
    //  Barre du haut : titre + menus + transport + LCD
    // ------------------------------------------------------------------
    class TopBar final : public juce::Component, private juce::Timer
    {
    public:
        std::function<void(int)> onMenu;
        std::function<void()> onLoad, onMidi, onPlay, onStop, onRecord, onRewind, onForward;
        std::function<void(bool)> onCycle, onMetronome;
        std::function<void(double)> onTempo;
        std::function<double()> getPositionSeconds;
        std::function<bool()> queryPlaying, queryRecording;

        TopBar()
        {
            setOpaque(true);
            const char* titles[13] = { "Fichier", "Edition", "Projet", "Piste", "Region", "Audio", "MIDI",
                                       "Transport", "Mixage", "Plugins", "Affichage", "Fenetre", "Aide" };
            for (int i = 0; i < 13; ++i)
            {
                auto* mb = menuButtons.add(new MenuButton(titles[i]));
                mb->onClick = [this, i] { if (onMenu) onMenu(i); };
                addAndMakeVisible(mb);
            }

            loadBtn.onClick = [this] { if (onLoad) onLoad(); };
            midiBtn.onClick = [this] { if (onMidi) onMidi(); };
            rewindBtn.onClick  = [this] { if (onRewind) onRewind(); };
            forwardBtn.onClick = [this] { if (onForward) onForward(); };
            stopBtn.onClick = [this] { if (onStop) onStop(); };
            playBtn.onClick = [this] { if (onPlay) onPlay(); };
            recBtn.onClick  = [this] { if (onRecord) onRecord(); };
            cycleBtn.onClick = [this] { if (onCycle) onCycle(cycleBtn.getToggleState()); };
            clickBtn.onClick = [this] { if (onMetronome) onMetronome(clickBtn.getToggleState()); };

            for (auto* b : { (juce::Component*) &loadBtn, (juce::Component*) &midiBtn,
                             (juce::Component*) &rewindBtn, (juce::Component*) &forwardBtn,
                             (juce::Component*) &stopBtn, (juce::Component*) &playBtn,
                             (juce::Component*) &recBtn, (juce::Component*) &cycleBtn,
                             (juce::Component*) &clickBtn, (juce::Component*) &lcd })
                addAndMakeVisible(b);

            lcd.onTempoClick = [this]
            {
                juce::PopupMenu m;
                const int tempos[] = { 70, 80, 90, 100, 110, 120, 128, 140, 150, 160, 174 };
                for (int t : tempos)
                    m.addItem(t, juce::String(t) + " BPM", true, (int) lcd.bpm == t);
                m.showMenuAsync(juce::PopupMenu::Options(), [this](int res)
                {
                    if (res > 0)
                    {
                        lcd.bpm = (double) res;
                        lcd.repaint();
                        if (onTempo) onTempo((double) res);
                    }
                });
            };

            startTimerHz(20);
        }

        void paint(juce::Graphics& g) override
        {
            g.fillAll(cBar());
            const int menuH = juce::jlimit(22, 34, getHeight() / 4);
            g.setColour(cLine());
            g.drawHorizontalLine(menuH, 0.0f, (float) getWidth());
            g.drawRect(getLocalBounds(), 1);
            g.setColour(cAmber());
            g.fillRoundedRectangle(10.0f, 5.0f, 3.0f, (float) menuH - 10.0f, 1.5f);
            g.setColour(cText());
            g.setFont(fnt((float) menuH * 0.5f, true));
            g.drawText("ODIGO WAVES ART", 20, 0, 230, menuH, juce::Justification::centredLeft);
        }

        void resized() override
        {
            auto r = getLocalBounds();
            const int menuH = juce::jlimit(22, 34, r.getHeight() / 4);
            auto menuRow = r.removeFromTop(menuH);
            menuRow.removeFromLeft(260);
            for (auto* mb : menuButtons)
            {
                const int w = 18 + 7 * mb->getButtonText().length();
                mb->setBounds(menuRow.removeFromLeft(w).reduced(1, 3));
            }

            auto row = r.reduced(10, 5);
            const int bh = juce::jmin(row.getHeight(), 32);

            auto left = row.removeFromLeft(220);
            loadBtn.setBounds(left.removeFromLeft(104).withSizeKeepingCentre(104, juce::jmin(26, bh)));
            left.removeFromLeft(6);
            midiBtn.setBounds(left.removeFromLeft(100).withSizeKeepingCentre(100, juce::jmin(26, bh)));
            row.removeFromLeft(10);

            for (auto* t : { &rewindBtn, &forwardBtn, &stopBtn, &playBtn, &recBtn, &cycleBtn, &clickBtn })
                t->setBounds(row.removeFromLeft(42).withSizeKeepingCentre(40, bh));

            row.removeFromLeft(12);
            const int lcdW = juce::jmin(390, row.getWidth());
            lcd.setBounds(row.removeFromLeft(lcdW).withSizeKeepingCentre(lcdW, juce::jmin(row.getHeight(), 52)));
        }

    private:
        void timerCallback() override
        {
            if (getPositionSeconds) lcd.seconds = getPositionSeconds();
            const bool pl = queryPlaying && queryPlaying();
            const bool rc = queryRecording && queryRecording();
            playBtn.setToggleState(pl, juce::dontSendNotification);
            recBtn.setToggleState(rc, juce::dontSendNotification);
            lcd.running = pl;
            lcd.repaint();
        }

        juce::OwnedArray<MenuButton> menuButtons;
        PillButton loadBtn { "Charger audio" }, midiBtn { "Entree MIDI" };
        TransportButton rewindBtn  { TransportButton::Kind::rewind,  "Reculer" };
        TransportButton forwardBtn { TransportButton::Kind::forward, "Avancer" };
        TransportButton stopBtn    { TransportButton::Kind::stop,    "Stop" };
        TransportButton playBtn    { TransportButton::Kind::play,    "Lecture / Pause" };
        TransportButton recBtn     { TransportButton::Kind::record,  "Enregistrer" };
        TransportButton cycleBtn   { TransportButton::Kind::cycle,   "Boucle" };
        TransportButton clickBtn   { TransportButton::Kind::click,   "Metronome" };
        LcdDisplay lcd;
    };

    // ------------------------------------------------------------------
    //  Bibliotheque (Browser) : categories, recherche, liste, scan disque
    // ------------------------------------------------------------------
    class LibraryPanel final : public juce::Component, private juce::ListBoxModel
    {
    public:
        struct Item { juce::String name; juce::File file; juce::String kind; };

        std::function<void(const juce::File&)> onLoadAudio;
        std::function<void(const juce::String&)> onStatus;

        LibraryPanel()
        {
            setOpaque(true);
            const char* names[4] = { "Instruments", "Effets", "Boucles", "Prereglages" };
            for (int i = 0; i < 4; ++i)
            {
                auto* b = catButtons.add(new juce::TextButton(names[i]));
                b->setClickingTogglesState(true);
                b->setRadioGroupId(5101);
                b->setColour(juce::TextButton::buttonColourId, cBar2());
                b->setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff1c3b57));
                b->setColour(juce::TextButton::textColourOffId, cText());
                b->setColour(juce::TextButton::textColourOnId, cCyan());
                b->onClick = [this, i]
                {
                    if (catButtons[i]->getToggleState()) { category = i; refreshList(); }
                };
                addAndMakeVisible(b);
            }
            catButtons[0]->setToggleState(true, juce::dontSendNotification);

            search.setTextToShowWhenEmpty("Rechercher...", cDim());
            search.setColour(juce::TextEditor::backgroundColourId, cBg());
            search.setColour(juce::TextEditor::textColourId, cText());
            search.setColour(juce::TextEditor::outlineColourId, cLine());
            search.onTextChange = [this] { refreshList(); };
            addAndMakeVisible(search);

            addFolderBtn.onClick = [this] { chooseFolder(); };
            rescanBtn.onClick = [this] { rescan(); if (onStatus) onStatus("BIBLIOTHEQUE ACTUALISEE"); };
            addAndMakeVisible(addFolderBtn);
            addAndMakeVisible(rescanBtn);

            list.setModel(this);
            list.setRowHeight(22);
            list.setColour(juce::ListBox::backgroundColourId, cBg());
            addAndMakeVisible(list);

            rescan();
        }

        void paint(juce::Graphics& g) override
        {
            g.fillAll(cBar());
            g.setColour(cLine());
            g.drawRect(getLocalBounds(), 1);
            g.setColour(cDim());
            g.setFont(fnt(10.5f, true));
            g.drawText("BIBLIOTHEQUE", 10, 4, getWidth() - 20, 18, juce::Justification::centredLeft);
            g.setColour(cCyan());
            g.drawText(juce::String(shown.size()) + " elements", 10, 4, getWidth() - 20, 18, juce::Justification::centredRight);
        }

        void paintOverChildren(juce::Graphics& g) override
        {
            if (! shown.isEmpty()) return;
            auto lb = list.getBounds().reduced(10);
            g.setColour(cDim());
            g.setFont(fnt(10.0f));
            juce::String msg;
            if (category == 2)
                msg = "Aucun son trouve.\nDeposez des fichiers audio (wav, aif, flac, mp3, ogg) dans :\n" + loopsDir.getFullPathName() + "\nou utilisez + Dossier...";
            else if (category == 3)
                msg = "Aucun preregalge.\nDeposez vos fichiers dans :\n" + presetsDir.getFullPathName();
            else
                msg = "Aucun plugin VST3 trouve.\nInstallez des VST3 dans C:\\Program Files\\Common Files\\VST3 ou ajoutez un dossier avec + Dossier...";
            g.drawFittedText(msg, lb, juce::Justification::centred, 10);
        }

        void resized() override
        {
            auto r = getLocalBounds().reduced(6);
            r.removeFromTop(22);
            search.setBounds(r.removeFromTop(24));
            r.removeFromTop(6);
            for (auto* b : catButtons)
            {
                b->setBounds(r.removeFromTop(24));
                r.removeFromTop(3);
            }
            r.removeFromTop(4);
            auto bottom = r.removeFromBottom(24);
            addFolderBtn.setBounds(bottom.removeFromLeft(bottom.getWidth() / 2 - 2));
            bottom.removeFromLeft(4);
            rescanBtn.setBounds(bottom);
            r.removeFromBottom(4);
            list.setBounds(r);
        }

    private:
        // ---- ListBoxModel ----
        int getNumRows() override { return shown.size(); }

        void paintListBoxItem(int row, juce::Graphics& g, int w, int h, bool sel) override
        {
            if (row < 0 || row >= shown.size()) return;
            if (sel) g.fillAll(juce::Colour(0xff1c3b57));
            else if (row % 2 == 1) g.fillAll(juce::Colour(0xff10141a));

            const auto& it = shown.getReference(row);
            g.setColour(it.kind == "VST3" ? cAmber() : (it.kind == "PRESET" ? cGreen() : cCyan()));
            g.fillEllipse(8.0f, (float) h * 0.5f - 3.0f, 6.0f, 6.0f);
            g.setColour(cText());
            g.setFont(fnt(11.5f));
            g.drawText(it.name, 20, 0, w - 62, h, juce::Justification::centredLeft, true);
            g.setColour(cDim());
            g.setFont(fnt(9.0f, true));
            g.drawText(it.kind, w - 44, 0, 40, h, juce::Justification::centredRight);
        }

        void listBoxItemDoubleClicked(int row, const juce::MouseEvent&) override { activate(row); }

        void selectedRowsChanged(int row) override
        {
            if (row >= 0 && row < shown.size() && onStatus)
                onStatus("BIBLIOTHEQUE : " + shown.getReference(row).name);
        }

        void activate(int row)
        {
            if (row < 0 || row >= shown.size()) return;
            const auto& it = shown.getReference(row);
            if (it.kind == "VST3")
            {
                if (onStatus) onStatus("PLUGIN VST3 DETECTE : " + it.name + "  (hebergement de plugins : etape suivante)");
            }
            else if (it.kind == "PRESET")
            {
                if (onStatus) onStatus("PREREGLAGE : " + it.name);
            }
            else if (onLoadAudio)
                onLoadAudio(it.file);
        }

        // ---- donnees ----
        static juce::File folderListFile()
        {
            return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                       .getChildFile("OdigoWavesArt").getChildFile("library_folders.txt");
        }

        static bool looksLikeInstrument(const juce::String& n)
        {
            static const char* kw[] = { "synth", "piano", "keys", "drum", "bass", "sampler", "organ", "vital", "surge",
                                        "dexed", "helm", "labs", "kontakt", "serum", "massive", "analog", "wavetable",
                                        "string", "brass", "guitar", "sitala", "decent", "noisemaker", "obxd", "ob-x",
                                        "cypher", "pad", "lead", "808", "kick" };
            for (auto* k : kw)
                if (n.containsIgnoreCase(k)) return true;
            return false;
        }

        void addPlugin(const juce::File& f)
        {
            Item it { f.getFileNameWithoutExtension(), f, "VST3" };
            items[looksLikeInstrument(it.name) ? 0 : 1].add(it);
        }

        void scanPlugins(const juce::File& dir)
        {
            if (! dir.isDirectory()) return;
            juce::Array<juce::File> kids;
            dir.findChildFiles(kids, juce::File::findFilesAndDirectories, false);
            for (auto& k : kids)
            {
                if (k.hasFileExtension("vst3"))
                    addPlugin(k);
                else if (k.isDirectory())
                {
                    juce::Array<juce::File> sub;
                    k.findChildFiles(sub, juce::File::findFilesAndDirectories, false, "*.vst3");
                    for (auto& s : sub) addPlugin(s);
                }
            }
        }

        void scanAudio(const juce::File& dir, bool recursive)
        {
            if (! dir.isDirectory()) return;
            for (auto* ext : { "*.wav", "*.aif", "*.aiff", "*.flac", "*.mp3", "*.ogg" })
            {
                juce::Array<juce::File> found;
                dir.findChildFiles(found, juce::File::findFiles, recursive, ext);
                for (auto& f : found)
                {
                    if (items[2].size() >= 800) return;
                    Item it { f.getFileNameWithoutExtension(), f, f.getFileExtension().removeCharacters(".").toUpperCase() };
                    items[2].add(it);
                }
            }
        }

        void scanPresets(const juce::File& dir)
        {
            if (! dir.isDirectory()) return;
            juce::Array<juce::File> found;
            dir.findChildFiles(found, juce::File::findFiles, true, "*.*");
            for (auto& f : found)
            {
                Item it { f.getFileNameWithoutExtension(), f, "PRESET" };
                items[3].add(it);
            }
        }

        void rescan()
        {
            for (int i = 0; i < 4; ++i) items[i].clear();

            auto root = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("Odigo Waves Art");
            loopsDir = root.getChildFile("Loops");
            presetsDir = root.getChildFile("Presets");
            loopsDir.createDirectory();
            presetsDir.createDirectory();

            juce::Array<juce::File> extra;
            auto ff = folderListFile();
            if (ff.existsAsFile())
            {
                juce::StringArray lines;
                lines.addLines(ff.loadFileAsString());
                for (auto& l : lines)
                    if (l.trim().isNotEmpty()) extra.add(juce::File(l.trim()));
            }

            scanPlugins(juce::File("C:\\Program Files\\Common Files\\VST3"));
            scanPlugins(juce::File::getSpecialLocation(juce::File::userHomeDirectory).getChildFile("AppData/Local/Programs/Common/VST3"));
            for (auto& d : extra) scanPlugins(d);

            scanAudio(loopsDir, true);
            scanAudio(juce::File::getSpecialLocation(juce::File::userMusicDirectory), false);
            for (auto& d : extra) scanAudio(d, false);
            scanPresets(presetsDir);

            for (int c = 0; c < 4; ++c)
            {
                std::sort(items[c].begin(), items[c].end(),
                          [](const Item& a, const Item& b) { return a.name.compareIgnoreCase(b.name) < 0; });
                for (int i = items[c].size() - 1; i > 0; --i)
                    if (items[c].getReference(i).name.equalsIgnoreCase(items[c].getReference(i - 1).name)
                        && items[c].getReference(i).kind == items[c].getReference(i - 1).kind)
                        items[c].remove(i);
            }
            refreshList();
        }

        void refreshList()
        {
            shown.clear();
            const auto q = search.getText().trim();
            for (auto& it : items[category])
                if (q.isEmpty() || it.name.containsIgnoreCase(q))
                    shown.add(it);
            list.updateContent();
            list.repaint();
            repaint();
        }

        void chooseFolder()
        {
            chooser = std::make_unique<juce::FileChooser>("Ajouter un dossier a la bibliotheque", juce::File(), "");
            chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                                 [this](const juce::FileChooser& fc)
                                 {
                                     auto d = fc.getResult();
                                     if (d.isDirectory())
                                     {
                                         auto f = folderListFile();
                                         f.getParentDirectory().createDirectory();
                                         f.appendText(d.getFullPathName() + "\n");
                                         rescan();
                                         if (onStatus) onStatus("DOSSIER AJOUTE : " + d.getFileName());
                                     }
                                 });
        }

        juce::OwnedArray<juce::TextButton> catButtons;
        juce::TextEditor search;
        juce::TextButton addFolderBtn { "+ Dossier..." }, rescanBtn { "Actualiser" };
        juce::ListBox list { "bibliotheque", nullptr };
        juce::Array<Item> items[4];
        juce::Array<Item> shown;
        int category = 0;
        juce::File loopsDir, presetsDir;
        std::unique_ptr<juce::FileChooser> chooser;
    };

    // ------------------------------------------------------------------
    //  En-tetes de pistes (style Logic) : nom, M S R I, volume
    // ------------------------------------------------------------------
    class TrackRow final : public juce::Component
    {
    public:
        TrackRow(const juce::String& n, const juce::String& f, juce::Colour c)
            : name(n), format(f), colour(c),
              mute("M", cAmber()), solo("S", cGreen()), arm("R", cRed()), mon("I", cBlue())
        {
            for (auto* b : { &mute, &solo, &arm, &mon }) addAndMakeVisible(b);
            volume.setSliderStyle(juce::Slider::LinearHorizontal);
            volume.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
            volume.setRange(0.0, 1.5, 0.01);
            volume.setColour(juce::Slider::thumbColourId, cAmber());
            volume.setColour(juce::Slider::trackColourId, cAmber());
            volume.setColour(juce::Slider::backgroundColourId, cBg());
            addAndMakeVisible(volume);
        }

        void paint(juce::Graphics& g) override
        {
            auto b = getLocalBounds().toFloat().reduced(0.5f);
            g.setColour(selected ? juce::Colour(0xff1e2634) : cBar());
            g.fillRoundedRectangle(b, 5.0f);
            g.setColour(selected ? cAmber() : cLine());
            g.drawRoundedRectangle(b, 5.0f, selected ? 1.5f : 1.0f);
            g.setColour(colour);
            g.fillRoundedRectangle(b.getX() + 1.0f, b.getY() + 1.0f, 4.0f, b.getHeight() - 2.0f, 2.0f);

            auto r = getLocalBounds().reduced(8, 4);
            r.removeFromLeft(4);
            auto top = r.removeFromTop(r.getHeight() / 2);
            auto icon = top.removeFromLeft(top.getHeight()).reduced(2);
            g.setColour(colour);
            g.fillEllipse(icon.toFloat());
            g.setColour(juce::Colour(0xff0d1015));
            g.setFont(fnt((float) icon.getHeight() * 0.6f, true));
            g.drawText(name.substring(0, 1), icon, juce::Justification::centred);
            top.removeFromLeft(5);
            g.setColour(cText());
            g.setFont(fnt(juce::jmax(10.0f, (float) top.getHeight() * 0.55f), true));
            g.drawText(name, top.removeFromLeft(top.getWidth() * 55 / 100), juce::Justification::centredLeft);
            g.setColour(cDim());
            g.setFont(fnt(9.0f));
            g.drawText(format, top, juce::Justification::centredLeft, true);
        }

        void resized() override
        {
            auto r = getLocalBounds().reduced(8, 4);
            r.removeFromLeft(4);
            r.removeFromTop(r.getHeight() / 2);
            const int bw = juce::jmin(r.getHeight(), 24);
            for (auto* b : { &mute, &solo, &arm, &mon })
                b->setBounds(r.removeFromLeft(bw + 2).withTrimmedRight(2));
            r.removeFromLeft(4);
            volume.setBounds(r);
        }

        void mouseDown(const juce::MouseEvent&) override { if (onSelect) onSelect(); }

        juce::String name, format;
        juce::Colour colour;
        bool selected = false;
        MiniToggle mute, solo, arm, mon;
        juce::Slider volume;
        std::function<void()> onSelect;
    };

    class TrackHeaders final : public juce::Component, private juce::Timer
    {
    public:
        std::function<void(int)> onSelect;
        std::function<void(int, bool)> onMute, onSolo, onArm, onMonitor;
        std::function<void(int, double)> onVolume;
        std::function<double(int)> getVolume;

        TrackHeaders()
        {
            setOpaque(true);
            const char* names[5]   = { "DRUMS", "BASS", "MUSIC", "VOCAL", "MASTER" };
            const char* formats[5] = { "Stereo Bus 1", "Mono Sub", "Stereo Stems", "Mono Lead", "2-Bus Out" };
            const juce::uint32 cols[5] = { 0xff2b86a8, 0xffb7802a, 0xff2f9e6d, 0xffc2416f, 0xff3b82f6 };

            for (int i = 0; i < 5; ++i)
            {
                auto* r = rows.add(new TrackRow(names[i], formats[i], juce::Colour(cols[i])));
                r->onSelect = [this, i] { select(i); if (onSelect) onSelect(i); };
                r->mute.onClick = [this, i] { if (onMute)    onMute(i, rows[i]->mute.getToggleState()); };
                r->solo.onClick = [this, i] { if (onSolo)    onSolo(i, rows[i]->solo.getToggleState()); };
                r->arm.onClick  = [this, i] { if (onArm)     onArm(i, rows[i]->arm.getToggleState()); };
                r->mon.onClick  = [this, i] { if (onMonitor) onMonitor(i, rows[i]->mon.getToggleState()); };
                r->volume.onValueChange = [this, i] { if (onVolume) onVolume(i, rows[i]->volume.getValue()); };
                addAndMakeVisible(r);
            }
            rows[0]->selected = true;
            startTimerHz(10);
        }

        void setMuteSolo(int i, bool m, bool s)
        {
            if (i < 0 || i >= rows.size()) return;
            rows[i]->mute.setToggleState(m, juce::dontSendNotification);
            rows[i]->solo.setToggleState(s, juce::dontSendNotification);
        }

        juce::Button* toggleAt(int i, int which)
    {
        if (i < 0 || i >= rows.size()) return nullptr;
        auto* r = rows[i];
        switch (which)
        {
            case 0:  return &r->mute;
            case 1:  return &r->solo;
            case 2:  return &r->arm;
            default: return &r->mon;
        }
    }
    bool getToggle(int i, int which) { auto* b = toggleAt(i, which); return b != nullptr && b->getToggleState(); }
    void clickToggle(int i, int which) { if (auto* b = toggleAt(i, which)) b->triggerClick(); }
    juce::String getTrackName(int i) { return (i >= 0 && i < rows.size()) ? rows[i]->name : juce::String(); }
    void setTrackName(int i, const juce::String& n) { if (i >= 0 && i < rows.size()) { rows[i]->name = n; rows[i]->repaint(); } }
    void setTrackColour(int i, juce::Colour col) { if (i >= 0 && i < rows.size()) { rows[i]->colour = col; rows[i]->repaint(); } }
        void select(int idx)
        {
            for (int i = 0; i < rows.size(); ++i)
            {
                rows[i]->selected = (i == idx);
                rows[i]->repaint();
            }
        }

        void paint(juce::Graphics& g) override { g.fillAll(cBg()); }

        void resized() override
        {
            auto r = getLocalBounds();
            const int gap = 2;
            const int rh = juce::jmax(20, (r.getHeight() - gap * 4) / 5);
            for (int i = 0; i < rows.size(); ++i)
                rows[i]->setBounds(r.getX(), r.getY() + i * (rh + gap), r.getWidth(), rh);
        }

    private:
        void timerCallback() override
        {
            if (! getVolume) return;
            for (int i = 0; i < rows.size(); ++i)
                if (! rows[i]->volume.isMouseButtonDown())
                    rows[i]->volume.setValue(getVolume(i), juce::dontSendNotification);
        }

        juce::OwnedArray<TrackRow> rows;
    };
}