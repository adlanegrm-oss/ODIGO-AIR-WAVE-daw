#pragma once
#include <JuceHeader.h>
#include "OdigoUi.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <memory>

namespace odigo
{
    class EditorWindow final : public juce::DocumentWindow
    {
    public:
        EditorWindow(const juce::String& title, juce::AudioProcessorEditor* ed, int g, int i, std::function<void()> closeFn)
            : juce::DocumentWindow(title, cBg(), juce::DocumentWindow::closeButton, true),
              group(g), index(i), onClose(std::move(closeFn))
        {
            setUsingNativeTitleBar(true);
            const bool canResize = ed != nullptr && ed->isResizable();
            setContentOwned(ed, true);
            setResizable(canResize, false);
            centreWithSize(getWidth(), getHeight());
            setVisible(true);
        }

        void closeButtonPressed() override { if (onClose) onClose(); }
        int group, index;

    private:
        std::function<void()> onClose;
    };

    class PluginRack final : public juce::ChangeBroadcaster,
                             private juce::MidiKeyboardState::Listener
    {
    public:
        struct Slot
        {
            std::unique_ptr<juce::AudioPluginInstance> plugin;
            juce::String name;
            bool bypass = false;
        };

        static constexpr int numGroups = 7;
        static int slotCount(int group) { return group == 5 ? 4 : (group == 6 ? 2 : 5); }
        static bool validSlot(int g, int i) { return g >= 0 && g < numGroups && i >= 0 && i < slotCount(g); }

        std::function<void(const juce::String&)> onStatus;
        juce::KnownPluginList known;
        juce::MidiKeyboardState keyboardState;
        juce::StringArray favorites;
        int selectedTrack = 0;
        std::atomic<float> busSend[2];
        std::atomic<float> machineGain { 0.8f };

        PluginRack() : scanThread(*this)
        {
           #if JUCE_PLUGINHOST_VST3
            formatManager.addFormat(new juce::VST3PluginFormat());
            vst3Ready = true;
           #endif
            busSend[0].store(0.25f);
            busSend[1].store(0.20f);
            midiCollector.reset(44100.0);
            keyboardState.addListener(this);
            loadList();
            loadFavorites();
        }

        ~PluginRack() override
        {
            alive->store(false);
            keyboardState.removeListener(this);
            scanThread.stopThread(15000);
            editors.clear();
            saveFavorites();
        }

        static juce::File dataDir()
        {
            auto d = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("OdigoWavesArt");
            d.createDirectory();
            return d;
        }

        static juce::Array<juce::File> extraFolders()
        {
            juce::Array<juce::File> r;
            auto ff = dataDir().getChildFile("library_folders.txt");
            if (ff.existsAsFile())
            {
                juce::StringArray lines;
                lines.addLines(ff.loadFileAsString());
                for (auto& l : lines)
                    if (l.trim().isNotEmpty()) r.add(juce::File(l.trim()));
            }
            return r;
        }

        static juce::Array<juce::File> pluginFolders()
        {
            juce::Array<juce::File> r;
            r.add(juce::File("C:\\Program Files\\Common Files\\VST3"));
            r.add(juce::File::getSpecialLocation(juce::File::userHomeDirectory).getChildFile("AppData/Local/Programs/Common/VST3"));
            for (auto& d : extraFolders()) r.add(d);
            return r;
        }

        bool isVst3Ready() const { return vst3Ready; }
        bool isScanning() const { return scanThread.isThreadRunning(); }

        juce::String getScanText()
        {
            const juce::ScopedLock sl(textLock);
            return scanText;
        }

        void startScan()
        {
            if (! vst3Ready) { status("HEBERGEMENT VST3 NON ACTIF DANS CETTE VERSION"); return; }
            if (scanThread.isThreadRunning()) { status("SCAN DEJA EN COURS"); return; }
            setScanText("Analyse des dossiers VST3...");
            scanThread.startThread();
            status("SCAN VST3 EN COURS...");
        }

        void saveList()
        {
            if (auto xml = known.createXml())
                xml->writeTo(dataDir().getChildFile("plugins.xml"));
        }

        void loadList()
        {
            auto f = dataDir().getChildFile("plugins.xml");
            if (f.existsAsFile())
                if (auto xml = juce::XmlDocument::parse(f))
                    known.recreateFromXml(*xml);
        }

        juce::String makeFavId(const juce::PluginDescription& d) const
        {
            return d.name + "|" + d.manufacturerName + "|" + d.pluginFormatName;
        }

        bool isFavorite(const juce::PluginDescription& d) const
        {
            return favorites.contains(makeFavId(d));
        }

        void toggleFavorite(const juce::PluginDescription& d)
        {
            const auto id = makeFavId(d);
            if (favorites.contains(id))
                favorites.removeString(id);
            else
                favorites.add(id);
            saveFavorites();
            sendChangeMessage();
        }

        void loadFavorites()
        {
            favorites.clear();
            auto f = dataDir().getChildFile("favorites.xml");
            if (f.existsAsFile())
            {
                if (auto xml = juce::XmlDocument::parse(f))
                {
                    for (auto* e : xml->getChildIterator())
                        if (e->hasTagName("fav"))
                            favorites.add(e->getStringAttribute("id"));
                }
            }
        }

        void saveFavorites()
        {
            juce::XmlElement root("favorites");
            for (auto& id : favorites)
            {
                auto* e = root.createNewChildElement("fav");
                e->setAttribute("id", id);
            }
            root.writeTo(dataDir().getChildFile("favorites.xml"));
        }

        void prepare(double sr, int block)
        {
            const juce::ScopedLock sl(lock);
            sampleRate = sr > 0.0 ? sr : 44100.0;
            blockSize = block > 0 ? block : 512;
            blockCap = juce::jmax(blockSize * 2, 4096);
            scratch.setSize(scratchChannels, blockCap);
            busScratch.setSize(2, blockCap);
            midiCollector.reset(sampleRate);
            for (int g = 0; g < numGroups; ++g)
                for (int i = 0; i < slotCount(g); ++i)
                    if (slots[g][i].plugin != nullptr)
                        configure(*slots[g][i].plugin);
        }

        void addMidi(const juce::MidiMessage& m)
        {
            auto copy = m;
            copy.setTimeStamp(juce::Time::getMillisecondCounterHiRes() * 0.001);
            midiCollector.addMessageToQueue(copy);
        }

        // Inserts d'une piste (groupes 0..3), appliques a son propre signal AVANT le mixage
        void processTrackInserts(int group, juce::AudioBuffer<float>& buffer, int start, int num)
        {
            if (group < 0 || group > 3 || num <= 0 || buffer.getNumChannels() < 1) return;
            const juce::ScopedTryLock sl(lock);
            if (! sl.isLocked() || num > blockCap) return;
            juce::ScopedNoDenormals noDenormals;

            juce::AudioBuffer<float> io(buffer.getArrayOfWritePointers(),
                                        juce::jmin(2, buffer.getNumChannels()), start, num);
            for (int i = 0; i < slotCount(group); ++i)
            {
                auto& s = slots[group][i];
                if (s.plugin != nullptr && ! s.bypass)
                    runPlugin(*s.plugin, io, num);
            }
        }

        void process(juce::AudioBuffer<float>& buffer, int start, int num)
        {
            if (num <= 0 || buffer.getNumChannels() < 1) return;
            const juce::ScopedTryLock sl(lock);
            if (! sl.isLocked()) return;
            if (num > blockCap) return;
            juce::ScopedNoDenormals noDenormals;

            const int chs = juce::jmin(2, buffer.getNumChannels());
            juce::AudioBuffer<float> io(buffer.getArrayOfWritePointers(), chs, start, num);

            // 2. Machines (instruments MIDI)
            bool anyMachine = false;
            for (int i = 0; i < 4; ++i)
                if (slots[5][i].plugin != nullptr && ! slots[5][i].bypass) anyMachine = true;

            if (anyMachine)
            {
                juce::MidiBuffer midi;
                midiCollector.removeNextBlockOfMessages(midi, num);
                const float gain = machineGain.load();
                for (int i = 0; i < 4; ++i)
                {
                    auto& s = slots[5][i];
                    if (s.plugin == nullptr || s.bypass) continue;
                    const int need = juce::jmax(2, s.plugin->getTotalNumInputChannels(), s.plugin->getTotalNumOutputChannels());
                    if (need > scratchChannels) continue;
                    juce::AudioBuffer<float> view(scratch.getArrayOfWritePointers(), need, 0, num);
                    view.clear();
                    juce::MidiBuffer m(midi);
                    s.plugin->processBlock(view, m);
                    for (int ch = 0; ch < chs; ++ch)
                        io.addFrom(ch, 0, view, juce::jmin(ch, view.getNumChannels() - 1), 0, num, gain);
                }
            }

            // 3. Bus A / B envoi parallele
            for (int b = 0; b < 2; ++b)
            {
                auto& s = slots[6][b];
                const float send = busSend[b].load();
                if (s.plugin == nullptr || s.bypass || send <= 0.001f) continue;
                juce::AudioBuffer<float> busView(busScratch.getArrayOfWritePointers(), 2, 0, num);
                for (int ch = 0; ch < 2; ++ch)
                    busView.copyFrom(ch, 0, io, juce::jmin(ch, chs - 1), 0, num);
                busView.applyGain(send);
                runPlugin(*s.plugin, busView, num);
                for (int ch = 0; ch < chs; ++ch)
                    io.addFrom(ch, 0, busView, ch, 0, num);
            }

            // 4. Chaine de mastering
            for (int i = 0; i < 5; ++i)
            {
                auto& s = slots[4][i];
                if (s.plugin != nullptr && ! s.bypass)
                    runPlugin(*s.plugin, io, num);
            }
        }

        bool hasPlugin(int g, int i) const { return validSlot(g, i) && slots[g][i].plugin != nullptr; }
        bool isBypassed(int g, int i) const { return validSlot(g, i) && slots[g][i].bypass; }
        juce::String slotName(int g, int i) const { return validSlot(g, i) ? slots[g][i].name : juce::String(); }

        int countLoaded(int g) const
        {
            int n = 0;
            if (g >= 0 && g < numGroups)
                for (int i = 0; i < slotCount(g); ++i)
                    if (slots[g][i].plugin != nullptr) ++n;
            return n;
        }

        bool isEditorOpen(int g, int i) const
        {
            for (auto* w : editors)
                if (auto* ew = dynamic_cast<EditorWindow*>(w))
                    if (ew->group == g && ew->index == i) return true;
            return false;
        }

        void setSelectedTrack(int t)
        {
            if (t == selectedTrack) return;
            selectedTrack = t;
            sendChangeMessage();
        }

        bool loadPlugin(int g, int i, const juce::PluginDescription& d)
        {
            if (! validSlot(g, i)) return false;
            juce::String err;
            auto inst = formatManager.createPluginInstance(d, sampleRate, blockSize, err);
            if (inst == nullptr)
            {
                status("ECHEC DU CHARGEMENT : " + d.name + "  " + err);
                return false;
            }
            configure(*inst);
            closeEditor(g, i);
            {
                const juce::ScopedLock sl(lock);
                slots[g][i].plugin = std::move(inst);
                slots[g][i].name = d.name;
                slots[g][i].bypass = false;
            }
            sendChangeMessage();
            status("PLUGIN CHARGE : " + d.name);
            return true;
        }

        void loadIntoFirstFree(int group, const juce::PluginDescription& d)
        {
            if (group < 0 || group >= numGroups) return;
            int idx = 0;
            for (int i = 0; i < slotCount(group); ++i)
                if (slots[group][i].plugin == nullptr) { idx = i; break; }
            if (loadPlugin(group, idx, d))
                openEditor(group, idx);
        }

        void clearSlot(int g, int i)
        {
            if (! validSlot(g, i)) return;
            closeEditor(g, i);
            {
                const juce::ScopedLock sl(lock);
                slots[g][i].plugin.reset();
                slots[g][i].name = juce::String();
                slots[g][i].bypass = false;
            }
            sendChangeMessage();
            status("SLOT VIDE");
        }

        void toggleBypass(int g, int i)
        {
            if (! hasPlugin(g, i)) return;
            slots[g][i].bypass = ! slots[g][i].bypass;
            sendChangeMessage();
            status(juce::String("BYPASS ") + slots[g][i].name + " : " + (slots[g][i].bypass ? "ON" : "OFF"));
        }

        void openEditor(int g, int i)
        {
            if (! hasPlugin(g, i)) return;
            for (auto* w : editors)
                if (auto* ew = dynamic_cast<EditorWindow*>(w))
                    if (ew->group == g && ew->index == i) { ew->toFront(true); return; }

            auto& s = slots[g][i];
            if (! s.plugin->hasEditor()) { status("CE PLUGIN N'A PAS D'INTERFACE : " + s.name); return; }
            auto* ed = s.plugin->createEditorIfNeeded();
            if (ed == nullptr) return;

            auto flag = alive;
            auto* win = new EditorWindow(s.name, ed, g, i, [this, flag, g, i]
            {
                juce::MessageManager::callAsync([this, flag, g, i]
                {
                    if (flag->load()) { closeEditor(g, i); sendChangeMessage(); }
                });
            });
            editors.add(win);
            sendChangeMessage();
        }

        void closeEditor(int g, int i)
        {
            for (int k = editors.size() - 1; k >= 0; --k)
                if (auto* ew = dynamic_cast<EditorWindow*>(editors[k]))
                    if (ew->group == g && ew->index == i)
                        editors.remove(k);
        }

        void showSlotMenu(int g, int i, juce::Component* target)
        {
            if (! validSlot(g, i)) return;
            juce::PopupMenu m;
            if (hasPlugin(g, i))
            {
                m.addItem(1, "Ouvrir l'editeur");
                m.addItem(2, "Bypass", true, slots[g][i].bypass);
                m.addItem(3, "Retirer le plugin");
                m.addSeparator();
            }

            auto types = known.getTypes();
            juce::PopupMenu inst, fx;
            for (int t = 0; t < types.size(); ++t)
            {
                const auto& d = types.getReference(t);
                const juce::String label = d.name + (d.manufacturerName.isNotEmpty() ? ("   (" + d.manufacturerName + ")") : juce::String());
                (d.isInstrument ? inst : fx).addItem(1000 + t, label);
            }

            if (types.isEmpty())
                m.addItem(900, "Aucun plugin : utilisez Scanner VST3 dans la bibliotheque", false);
            else if (g == 5)
            {
                m.addSubMenu("Charger un instrument", inst, inst.getNumItems() > 0);
                m.addSubMenu("Charger un effet", fx, fx.getNumItems() > 0);
            }
            else
            {
                m.addSubMenu("Charger un effet", fx, fx.getNumItems() > 0);
                m.addSubMenu("Charger un instrument", inst, inst.getNumItems() > 0);
            }

            m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(target),
                            [this, g, i, types](int r)
                            {
                                if (r == 1) openEditor(g, i);
                                else if (r == 2) toggleBypass(g, i);
                                else if (r == 3) clearSlot(g, i);
                                else if (r >= 1000 && (r - 1000) < types.size())
                                {
                                    if (loadPlugin(g, i, types.getReference(r - 1000)))
                                        openEditor(g, i);
                                }
                            });
        }

    private:
        class ScanThread final : public juce::Thread
        {
        public:
            explicit ScanThread(PluginRack& r) : juce::Thread("Odigo plugin scan"), rack(r) {}
            void run() override { rack.runScan(*this); }
        private:
            PluginRack& rack;
        };

        void status(const juce::String& s) { if (onStatus) onStatus(s); }

        void setScanText(const juce::String& s)
        {
            const juce::ScopedLock sl(textLock);
            scanText = s;
        }

        void runScan(juce::Thread& t)
        {
           #if JUCE_PLUGINHOST_VST3
            if (auto* fmt = formatManager.getFormat(0))
            {
                juce::FileSearchPath path;
                for (auto& d : pluginFolders()) path.add(d);
                juce::PluginDirectoryScanner scanner(known, *fmt, path, true, dataDir().getChildFile("scan_pedal.txt"));
                juce::String name;
                while (! t.threadShouldExit() && scanner.scanNextFile(true, name))
                    setScanText("Analyse : " + juce::File(name).getFileNameWithoutExtension());
            }
           #else
            juce::ignoreUnused(t);
           #endif
            setScanText("Scan termine");
            const int total = known.getNumTypes();
            auto flag = alive;
            juce::MessageManager::callAsync([this, flag, total]
            {
                if (! flag->load()) return;
                saveList();
                sendChangeMessage();
                status("SCAN VST3 TERMINE : " + juce::String(total) + " plugin(s) dans la bibliotheque");
            });
        }

        void configure(juce::AudioPluginInstance& p) const
        {
            juce::AudioProcessor::BusesLayout lay;
            for (int b = 0; b < p.getBusCount(true); ++b)
                lay.inputBuses.add(b == 0 ? juce::AudioChannelSet::stereo() : juce::AudioChannelSet::disabled());
            for (int b = 0; b < p.getBusCount(false); ++b)
                lay.outputBuses.add(b == 0 ? juce::AudioChannelSet::stereo() : juce::AudioChannelSet::disabled());
            if (! p.setBusesLayout(lay))
                p.enableAllBuses();
            p.setRateAndBufferSizeDetails(sampleRate, blockSize);
            p.prepareToPlay(sampleRate, blockSize);
        }

        void runPlugin(juce::AudioPluginInstance& p, juce::AudioBuffer<float>& io, int num)
        {
            const int need = juce::jmax(2, p.getTotalNumInputChannels(), p.getTotalNumOutputChannels());
            if (need > scratchChannels) return;
            juce::AudioBuffer<float> view(scratch.getArrayOfWritePointers(), need, 0, num);
            view.clear();
            for (int ch = 0; ch < juce::jmin(need, 2); ++ch)
                view.copyFrom(ch, 0, io, juce::jmin(ch, io.getNumChannels() - 1), 0, num);
            juce::MidiBuffer m;
            p.processBlock(view, m);
            for (int ch = 0; ch < io.getNumChannels(); ++ch)
                io.copyFrom(ch, 0, view, juce::jmin(ch, view.getNumChannels() - 1), 0, num);
        }

        void handleNoteOn(juce::MidiKeyboardState*, int ch, int note, float vel) override
        {
            addMidi(juce::MidiMessage::noteOn(ch, note, vel));
        }
        void handleNoteOff(juce::MidiKeyboardState*, int ch, int note, float vel) override
        {
            addMidi(juce::MidiMessage::noteOff(ch, note, vel));
        }

        static constexpr int scratchChannels = 8;

        juce::AudioPluginFormatManager formatManager;
        Slot slots[numGroups][5];
        juce::CriticalSection lock, textLock;
        juce::String scanText;
        juce::MidiMessageCollector midiCollector;
        juce::AudioBuffer<float> scratch { scratchChannels, 4096 };
        juce::AudioBuffer<float> busScratch { 2, 4096 };
        double sampleRate = 44100.0;
        int blockSize = 512;
        int blockCap = 4096;
        bool vst3Ready = false;
        std::shared_ptr<std::atomic<bool>> alive = std::make_shared<std::atomic<bool>>(true);
        juce::OwnedArray<juce::DocumentWindow> editors;
        ScanThread scanThread;
    };

    struct ScopedPostProcess
    {
        ScopedPostProcess(PluginRack& r, const juce::AudioSourceChannelInfo& i) : rack(r), info(i) {}
        ~ScopedPostProcess()
        {
            if (info.buffer != nullptr)
                rack.process(*info.buffer, info.startSample, info.numSamples);
        }
        PluginRack& rack;
        const juce::AudioSourceChannelInfo& info;
    };

    class SlotButton final : public juce::Component
    {
    public:
        SlotButton(PluginRack& r, int g, int i, const juce::String& empty)
            : rack(r), group(g), index(i), emptyLabel(empty) {}

        void paint(juce::Graphics& g) override
        {
            auto b = getLocalBounds().toFloat().reduced(0.5f);
            const bool has = rack.hasPlugin(group, index);
            const bool byp = rack.isBypassed(group, index);
            g.setColour(has ? (byp ? juce::Colour(0xff2a2f38) : juce::Colour(0xff17324d)) : juce::Colour(0xff0e1218));
            g.fillRoundedRectangle(b, 3.0f);
            g.setColour(has ? (byp ? cLine() : cBlue().withAlpha(0.85f)) : cLine());
            g.drawRoundedRectangle(b, 3.0f, 1.0f);
            if (rack.isEditorOpen(group, index))
            {
                g.setColour(cAmber());
                g.fillRect(b.getX() + 1.0f, b.getY() + 2.0f, 2.0f, b.getHeight() - 4.0f);
            }
            g.setColour(has ? (byp ? cDim() : cText()) : juce::Colour(0xff5a6577));
            g.setFont(fnt(juce::jlimit(8.5f, 11.0f, b.getHeight() * 0.6f), has));
            g.drawText(has ? rack.slotName(group, index) : emptyLabel, getLocalBounds().reduced(6, 0),
                       juce::Justification::centredLeft, true);
        }

        void mouseDown(const juce::MouseEvent&) override { rack.showSlotMenu(group, index, this); }

    private:
        PluginRack& rack;
        int group, index;
        juce::String emptyLabel;
    };

    inline juce::String slotEmptyLabel(int g, int i)
    {
        static const char* master[5] = { "1 - Egaliseur", "2 - Compresseur", "3 - Saturation / couleur", "4 - Limiteur", "5 - Analyse / loudness" };
        if (g == 4) return master[juce::jlimit(0, 4, i)];
        if (g == 5) return "Machine " + juce::String(i + 1) + " (instrument)";
        if (g == 6) return i == 0 ? "Bus A : reverb" : "Bus B : delay";
        return "Insert " + juce::String(i + 1);
    }

    class RackPanel final : public juce::Component, private juce::ChangeListener, private juce::Timer
    {
    public:
        std::function<void(int)> onSelectTrack;
        std::function<void(int, bool)> onMute, onSolo;
        std::function<void(int, double)> onVolume;
        std::function<double(int)> getVolume;
        std::function<float()> getLevel;

        explicit RackPanel(PluginRack& r)
            : rack(r), keyboard(r.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
        {
            setOpaque(true);
            for (int g = 0; g < PluginRack::numGroups; ++g)
                for (int i = 0; i < PluginRack::slotCount(g); ++i)
                    addAndMakeVisible(slotButtons[g].add(new SlotButton(rack, g, i, slotEmptyLabel(g, i))));

            for (int i = 0; i < 5; ++i)
            {
                auto* f = faders.add(new juce::Slider());
                f->setSliderStyle(juce::Slider::LinearVertical);
                f->setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
                f->setRange(0.0, 1.5, 0.01);
                f->setColour(juce::Slider::thumbColourId, cAmber());
                f->setColour(juce::Slider::trackColourId, cAmber());
                f->setColour(juce::Slider::backgroundColourId, cBg());
                f->onValueChange = [this, i] { if (onVolume) onVolume(i, faders[i]->getValue()); };
                addAndMakeVisible(f);

                auto* mb = muteBtns.add(new MiniToggle("M", cAmber()));
                mb->onClick = [this, i] { if (onMute) onMute(i, muteBtns[i]->getToggleState()); };
                addAndMakeVisible(mb);

                auto* sb = soloBtns.add(new MiniToggle("S", cGreen()));
                sb->onClick = [this, i] { if (onSolo) onSolo(i, soloBtns[i]->getToggleState()); };
                addAndMakeVisible(sb);
            }

            machineLevel.setSliderStyle(juce::Slider::LinearHorizontal);
            machineLevel.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
            machineLevel.setRange(0.0, 1.5, 0.01);
            machineLevel.setValue((double) rack.machineGain.load(), juce::dontSendNotification);
            machineLevel.setColour(juce::Slider::thumbColourId, cAmber());
            machineLevel.setColour(juce::Slider::trackColourId, cAmber());
            machineLevel.setColour(juce::Slider::backgroundColourId, cBg());
            machineLevel.onValueChange = [this] { rack.machineGain.store((float) machineLevel.getValue()); };
            addAndMakeVisible(machineLevel);

            for (int b = 0; b < 2; ++b)
            {
                auto& s = sendSlider[b];
                s.setSliderStyle(juce::Slider::LinearHorizontal);
                s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
                s.setRange(0.0, 1.0, 0.01);
                s.setValue((double) rack.busSend[b].load(), juce::dontSendNotification);
                s.setColour(juce::Slider::thumbColourId, cCyan());
                s.setColour(juce::Slider::trackColourId, cCyan());
                s.setColour(juce::Slider::backgroundColourId, cBg());
                s.onValueChange = [this, b] { rack.busSend[b].store((float) sendSlider[b].getValue()); };
                addAndMakeVisible(s);
            }

            keyboard.setScrollButtonsVisible(false);
            keyboard.setAvailableRange(48, 84);
            keyboard.setColour(juce::MidiKeyboardComponent::whiteNoteColourId, juce::Colour(0xffd9dee6));
            keyboard.setColour(juce::MidiKeyboardComponent::blackNoteColourId, juce::Colour(0xff10141a));
            keyboard.setColour(juce::MidiKeyboardComponent::keyDownOverlayColourId, cAmber().withAlpha(0.7f));
            addAndMakeVisible(keyboard);

            rack.addChangeListener(this);
            startTimerHz(20);
        }

        ~RackPanel() override { rack.removeChangeListener(this); }

        void setMuteSolo(int i, bool m, bool s)
        {
            if (i < 0 || i >= 5) return;
            muteBtns[i]->setToggleState(m, juce::dontSendNotification);
            soloBtns[i]->setToggleState(s, juce::dontSendNotification);
        }

        void paint(juce::Graphics& g) override
        {
            g.fillAll(cBg());
            g.setColour(cLine());
            g.drawRect(getLocalBounds(), 1);
            g.setColour(cDim());
            g.setFont(fnt(10.5f, true));
            g.drawText("MIXER  /  VST  /  MACHINES  /  BUS", 10, 2, getWidth() - 20, 14, juce::Justification::centredLeft);

            static const char* names[7] = { "DRUMS", "BASS", "MUSIC", "VOCAL", "MASTER", "MACHINES (instruments)", "BUS & ENVOIS" };
            static const juce::uint32 cc[7] = { 0xff2b86a8, 0xffb7802a, 0xff2f9e6d, 0xffc2416f, 0xff3b82f6, 0xffa855f7, 0xff38bdf8 };

            for (int c = 0; c < 7; ++c)
            {
                auto rc = cols[c].toFloat();
                if (rc.isEmpty()) continue;
                const bool sel = (c < 5 && c == rack.selectedTrack);
                g.setColour(cBar());
                g.fillRoundedRectangle(rc, 5.0f);
                g.setColour(sel ? cAmber() : cLine());
                g.drawRoundedRectangle(rc, 5.0f, sel ? 1.5f : 1.0f);

                auto hdr = cols[c].removeFromTop(20).reduced(4, 3);
                g.setColour(juce::Colour(cc[c]).withAlpha(0.35f));
                g.fillRoundedRectangle(hdr.toFloat(), 3.0f);
                g.setColour(cText());
                g.setFont(fnt(9.5f, true));
                g.drawText(names[c], hdr, juce::Justification::centred);
            }
        }

        void resized() override
        {
            auto area = getLocalBounds().reduced(6, 4);
            area.removeFromTop(14);
            const int n = 7;
            const int gap = 4;
            const int colW = juce::jmax(60, (area.getWidth() - gap * (n - 1)) / n);

            for (int c = 0; c < n; ++c)
            {
                cols[c] = juce::Rectangle<int>(area.getX() + c * (colW + gap), area.getY(), colW, area.getHeight());
                auto col = cols[c].reduced(4);
                col.removeFromTop(22);

                if (c < 5)
                {
                    for (int s = 0; s < 5; ++s)
                    {
                        slotButtons[c][s]->setBounds(col.removeFromTop(18));
                        col.removeFromTop(2);
                    }
                    auto btnRow = col.removeFromTop(20);
                    muteBtns[c]->setBounds(btnRow.removeFromLeft(btnRow.getWidth() / 2 - 2));
                    btnRow.removeFromLeft(4);
                    soloBtns[c]->setBounds(btnRow);
                    col.removeFromTop(4);
                    faders[c]->setBounds(col.reduced(col.getWidth() / 4, 0));
                }
                else if (c == 5)
                {
                    for (int s = 0; s < 4; ++s)
                    {
                        slotButtons[5][s]->setBounds(col.removeFromTop(18));
                        col.removeFromTop(2);
                    }
                    col.removeFromTop(2);
                    machineLevel.setBounds(col.removeFromTop(18));
                    col.removeFromTop(4);
                    if (! col.isEmpty())
                        keyboard.setBounds(col);
                }
                else if (c == 6)
                {
                    for (int b = 0; b < 2; ++b)
                    {
                        slotButtons[6][b]->setBounds(col.removeFromTop(18));
                        col.removeFromTop(2);
                        sendSlider[b].setBounds(col.removeFromTop(18));
                        col.removeFromTop(6);
                    }
                }
            }
        }

        void mouseDown(const juce::MouseEvent& e) override
        {
            for (int c = 0; c < 5; ++c)
            {
                if (cols[c].contains(e.getPosition()))
                {
                    rack.setSelectedTrack(c);
                    if (onSelectTrack) onSelectTrack(c);
                    break;
                }
            }
        }

    private:
        void changeListenerCallback(juce::ChangeBroadcaster*) override { repaint(); }

        void timerCallback() override
        {
            if (getVolume)
            {
                for (int i = 0; i < 5; ++i)
                    if (! faders[i]->isMouseButtonDown())
                        faders[i]->setValue(getVolume(i), juce::dontSendNotification);
            }
        }

        PluginRack& rack;
        juce::Rectangle<int> cols[7];
        juce::OwnedArray<SlotButton> slotButtons[PluginRack::numGroups];
        juce::OwnedArray<juce::Slider> faders;
        juce::OwnedArray<MiniToggle> muteBtns, soloBtns;
        juce::Slider machineLevel, sendSlider[2];
        juce::MidiKeyboardComponent keyboard;
    };

    class PluginLibrary final : public juce::Component, private juce::ListBoxModel,
                                private juce::ChangeListener, private juce::Timer
    {
    public:
        struct Item
        {
            juce::String name, sub, tag;
            juce::File file;
            juce::PluginDescription desc;
            bool isFav = false;
            bool isRecommended = false;
            bool isInstalled = true;
        };

        std::function<void(const juce::File&)> onLoadAudio;
        std::function<int()> getSelectedTrack;

        explicit PluginLibrary(PluginRack& r) : rack(r)
        {
            setOpaque(true);

            // Onglets principaux
            const char* names[6] = { "Instruments", "Effets", "Batteries", "Banques", "Boucles", "Favoris" };
            for (int i = 0; i < 6; ++i)
            {
                auto* b = catButtons.add(new juce::TextButton(names[i]));
                b->setClickingTogglesState(true);
                b->setRadioGroupId(6202);
                b->setColour(juce::TextButton::buttonColourId, cBar2());
                b->setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff1c3b57));
                b->setColour(juce::TextButton::textColourOffId, cText());
                b->setColour(juce::TextButton::textColourOnId, cCyan());
                b->onClick = [this, i] { if (catButtons[i]->getToggleState()) { category = i; subFilter = 0; rebuild(); } };
                addAndMakeVisible(b);
            }
            catButtons[0]->setToggleState(true, juce::dontSendNotification);

            // Sous-categories (combo)
            subBox.addItem("Tous", 1);
            subBox.onChange = [this] { subFilter = subBox.getSelectedItemIndex(); rebuild(); };
            addAndMakeVisible(subBox);

            search.setTextToShowWhenEmpty("Rechercher...", cDim());
            search.setColour(juce::TextEditor::backgroundColourId, cBg());
            search.setColour(juce::TextEditor::textColourId, cText());
            search.setColour(juce::TextEditor::outlineColourId, cLine());
            search.onTextChange = [this] { rebuild(); };
            addAndMakeVisible(search);

            for (auto* b : { &scanBtn, &folderBtn, &loadBtn, &favBtn })
            {
                b->setColour(juce::TextButton::buttonColourId, cBar2());
                b->setColour(juce::TextButton::textColourOffId, cText());
                addAndMakeVisible(b);
            }
            loadBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff7a4a00));
            favBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff3b2a00));
            scanBtn.onClick = [this] { rack.startScan(); };
            folderBtn.onClick = [this] { chooseFolder(); };
            loadBtn.onClick = [this] { activate(list.getSelectedRow()); };
            favBtn.onClick = [this] { toggleFavSelected(); };

            list.setModel(this);
            list.setRowHeight(26);
            list.setColour(juce::ListBox::backgroundColourId, cBg());
            addAndMakeVisible(list);

            // Packs recommandés (noms connus)
            recommendedNames.addArray({
                "Vital", "Surge", "Surge XT", "Dexed", "Helm", "OB-Xd", "TAL-NoiseMaker", "Synth1",
                "ValhallaSupermassive", "Valhalla Room", "TDR Nova", "TDR Kotelnikov", "Molot",
                "LoudMax", "DC1A", "MJUC", "RoughRider", "Pro-Q", "ReaEQ", "ReaComp",
                "Dragonfly", "CloudReverb", "TAL-Reverb", "ChowTape", "Soft Clipper"
            });

            rack.addChangeListener(this);
            rack.known.addChangeListener(this);
            rescanFiles();
            rebuild();
            startTimerHz(4);
        }

        ~PluginLibrary() override
        {
            rack.known.removeChangeListener(this);
            rack.removeChangeListener(this);
        }

        void paint(juce::Graphics& g) override
        {
            g.fillAll(cBar());
            g.setColour(cLine());
            g.drawRect(getLocalBounds(), 1);
            g.setColour(cDim());
            g.setFont(fnt(10.5f, true));
            const int countW = 86;
            const int titleW = juce::jmax(40, getWidth() - 24 - countW);
            g.drawText("BIBLIOTHEQUE (style Logic)", 10, 4, titleW, 16, juce::Justification::centredLeft, true);
            g.setColour(cCyan());
            g.drawText(juce::String(shown.size()) + " elements", getWidth() - 10 - countW, 4, countW, 16, juce::Justification::centredRight, true);
            g.setColour(rack.isScanning() ? cAmber() : cDim());
            g.setFont(fnt(9.0f));
            g.drawText(statusText, statusRect, juce::Justification::centredLeft, true);
        }

        void paintOverChildren(juce::Graphics& g) override
        {
            if (! shown.isEmpty()) return;
            auto lb = list.getBounds().reduced(10);
            g.setColour(cDim());
            g.setFont(fnt(10.0f));
            juce::String msg;
            if (category <= 2)
                msg = rack.isVst3Ready()
                        ? "Aucun plugin dans cette categorie.\nCliquez sur Scanner VST3.\nDossiers : C:\\Program Files\\Common Files\\VST3\n+ ceux ajoutes avec + Dossier..."
                        : "L'hebergement VST3 n'est pas actif dans cette version.";
            else if (category == 3)
                msg = "Aucune banque trouvee (sf2, sfz, dspreset, nki...).\nDeposez-les dans :\n" + banksDir.getFullPathName();
            else if (category == 4)
                msg = "Aucune boucle trouvee.\nDeposez des wav / aif / flac / mp3 / ogg dans :\n" + loopsDir.getFullPathName();
            else
                msg = "Aucun favori.\nCliquez sur l'etoile d'un plugin pour l'ajouter.";
            g.drawFittedText(msg, lb, juce::Justification::centred, 10);
        }

        void resized() override
        {
            auto r = getLocalBounds().reduced(6);
            r.removeFromTop(20);
            search.setBounds(r.removeFromTop(24));
            r.removeFromTop(4);

            // 3 + 3 boutons de categories
            auto row1 = r.removeFromTop(22);
            const int bw = (row1.getWidth() - 8) / 3;
            for (int i = 0; i < 3; ++i)
            {
                catButtons[i]->setBounds(row1.removeFromLeft(bw));
                if (i < 2) row1.removeFromLeft(4);
            }
            r.removeFromTop(3);
            auto row2 = r.removeFromTop(22);
            for (int i = 3; i < 6; ++i)
            {
                catButtons[i]->setBounds(row2.removeFromLeft(bw));
                if (i < 5) row2.removeFromLeft(4);
            }
            r.removeFromTop(4);

            subBox.setBounds(r.removeFromTop(22));
            r.removeFromTop(4);

            loadBtn.setBounds(r.removeFromBottom(26));
            r.removeFromBottom(3);
            auto b2 = r.removeFromBottom(24);
            scanBtn.setBounds(b2.removeFromLeft(b2.getWidth() / 3 - 2));
            b2.removeFromLeft(3);
            folderBtn.setBounds(b2.removeFromLeft(b2.getWidth() / 2 - 1));
            b2.removeFromLeft(3);
            favBtn.setBounds(b2);
            r.removeFromBottom(3);
            statusRect = r.removeFromBottom(14);
            r.removeFromBottom(2);
            list.setBounds(r);
        }

    private:
        int getNumRows() override { return shown.size(); }

        void paintListBoxItem(int row, juce::Graphics& g, int w, int h, bool sel) override
        {
            if (row < 0 || row >= shown.size()) return;
            if (sel) g.fillAll(juce::Colour(0xff1c3b57));
            else if (row % 2 == 1) g.fillAll(juce::Colour(0xff10141a));

            const auto& it = shown.getReference(row);

            // pastille de couleur selon categorie
            juce::Colour dot = cCyan();
            if (category == 0) dot = juce::Colour(0xffa855f7);
            else if (category == 1) dot = cAmber();
            else if (category == 2) dot = juce::Colour(0xfff97316);
            else if (category == 3) dot = cGreen();
            else if (category == 5) dot = juce::Colour(0xffeab308);

            g.setColour(dot);
            g.fillEllipse(8.0f, (float) h * 0.5f - 3.5f, 7.0f, 7.0f);

            // étoile favori
            if (it.isFav)
            {
                g.setColour(juce::Colour(0xffeab308));
                g.setFont(fnt(11.0f, true));
                g.drawText(juce::CharPointer_UTF8("\xe2\x98\x85"), w - 22, 2, 18, h - 4, juce::Justification::centred);
            }

            // badge recommandé
            if (it.isRecommended)
            {
                g.setColour(juce::Colour(0xff22c55e).withAlpha(0.9f));
                g.setFont(fnt(8.0f, true));
                g.drawText("REC", w - (it.isFav ? 48 : 28), 3, 26, 12, juce::Justification::centred);
            }

            g.setColour(cText());
            g.setFont(fnt(11.5f));
            g.drawText(it.name, 22, 1, w - 55, h / 2 + 1, juce::Justification::centredLeft, true);
            g.setColour(cDim());
            g.setFont(fnt(8.5f));
            g.drawText(it.sub, 22, h / 2, w - 55, h / 2 - 1, juce::Justification::centredLeft, true);
        }

        void listBoxItemDoubleClicked(int row, const juce::MouseEvent&) override { activate(row); }

        void listBoxItemClicked(int row, const juce::MouseEvent& e) override
        {
            if (e.mods.isPopupMenu() && row >= 0 && row < shown.size())
            {
                const auto& it = shown.getReference(row);
                if (it.desc.name.isNotEmpty())
                {
                    juce::PopupMenu m;
                    m.addItem(1, it.isFav ? "Retirer des favoris" : "Ajouter aux favoris");
                    m.addItem(2, "Charger");
                    m.showMenuAsync(juce::PopupMenu::Options(), [this, row](int r)
                    {
                        if (r == 1) toggleFav(row);
                        else if (r == 2) activate(row);
                    });
                }
            }
        }

        void activate(int row)
        {
            if (row < 0 || row >= shown.size()) return;
            const auto& it = shown.getReference(row);

            if (category == 0 || category == 2 || (category == 5 && it.desc.isInstrument))
                rack.loadIntoFirstFree(5, it.desc);
            else if (category == 1 || (category == 5 && ! it.desc.isInstrument))
                rack.loadIntoFirstFree(juce::jlimit(0, 4, getSelectedTrack ? getSelectedTrack() : 0), it.desc);
            else if (category == 3)
            {
                juce::SystemClipboard::copyTextToClipboard(it.file.getFullPathName());
                if (rack.onStatus)
                    rack.onStatus("BANQUE : chemin copie. Ouvrir dans votre sampler puis Ctrl+V");
            }
            else if (category == 4 && onLoadAudio)
                onLoadAudio(it.file);
        }

        void toggleFavSelected()
        {
            toggleFav(list.getSelectedRow());
        }

        void toggleFav(int row)
        {
            if (row < 0 || row >= shown.size()) return;
            auto& it = shown.getReference(row);
            if (it.desc.name.isEmpty()) return;
            rack.toggleFavorite(it.desc);
            it.isFav = rack.isFavorite(it.desc);
            list.repaintRow(row);
            if (category == 5) rebuild();
        }

        void changeListenerCallback(juce::ChangeBroadcaster*) override { rebuild(); }

        void timerCallback() override
        {
            const auto t = rack.getScanText();
            if (t != statusText) { statusText = t; repaint(statusRect); }
        }

        // Heuristique de classification
        static juce::String classifyInstrument(const juce::PluginDescription& d)
        {
            auto n = (d.name + " " + d.manufacturerName).toLowerCase();
            if (n.contains("drum") || n.contains("kit") || n.contains("beat") || n.contains("808") || n.contains("909") || n.contains("percussion"))
                return "drums";
            if (n.contains("piano") || n.contains("epiano") || n.contains("rhodes") || n.contains("wurlitzer") || n.contains("organ") || n.contains("b3") || n.contains("clav") || n.contains("mellotron") || n.contains("keys"))
                return "keys";
            if (n.contains("bass") || n.contains("sub"))
                return "bass";
            if (n.contains("sample") || n.contains("sampler") || n.contains("sfz") || n.contains("exs") || n.contains("kontakt") || n.contains("decent"))
                return "sampler";
            if (n.contains("synth") || n.contains("analog") || n.contains("fm") || n.contains("wavetable") || n.contains("granular") || n.contains("va ") || n.contains("additive"))
                return "synth";
            return "other";
        }

        static juce::String classifyEffect(const juce::PluginDescription& d)
        {
            auto n = (d.name + " " + d.manufacturerName).toLowerCase();
            if (n.contains("comp") || n.contains("limit") || n.contains("gate") || n.contains("expander") || n.contains("deess") || n.contains("dynamics") || n.contains("kotelnikov") || n.contains("molot") || n.contains("loudmax"))
                return "dynamics";
            if (n.contains("eq") || n.contains("equaliz") || n.contains("nova") || n.contains("filter"))
                return "eq";
            if (n.contains("reverb") || n.contains("verb") || n.contains("room") || n.contains("hall") || n.contains("plate") || n.contains("space") || n.contains("supermassive") || n.contains("dragonfly") || n.contains("cloud"))
                return "reverb";
            if (n.contains("delay") || n.contains("echo") || n.contains("tape delay"))
                return "delay";
            if (n.contains("chorus") || n.contains("flanger") || n.contains("phaser") || n.contains("tremolo") || n.contains("rotary") || n.contains("ensemble") || n.contains("modulation"))
                return "modulation";
            if (n.contains("distort") || n.contains("overdrive") || n.contains("saturat") || n.contains("clip") || n.contains("bitcrush") || n.contains("tape") || n.contains("tube") || n.contains("amp") || n.contains("cabinet"))
                return "saturation";
            if (n.contains("utility") || n.contains("gain") || n.contains("meter") || n.contains("analyzer") || n.contains("tuner") || n.contains("width") || n.contains("imager"))
                return "utility";
            return "other";
        }

        void updateSubBox()
        {
            subBox.clear(juce::dontSendNotification);
            if (category == 0) // Instruments
            {
                subBox.addItem("Tous", 1);
                subBox.addItem("Synths", 2);
                subBox.addItem("Samplers", 3);
                subBox.addItem("Keys & Pianos", 4);
                subBox.addItem("Bass", 5);
                subBox.addItem("Autres", 6);
            }
            else if (category == 1) // Effets
            {
                subBox.addItem("Tous", 1);
                subBox.addItem("Dynamique", 2);
                subBox.addItem("EQ", 3);
                subBox.addItem("Reverb", 4);
                subBox.addItem("Delay", 5);
                subBox.addItem("Modulation", 6);
                subBox.addItem("Saturation", 7);
                subBox.addItem("Utility", 8);
                subBox.addItem("Autres", 9);
            }
            else if (category == 2) // Batteries
            {
                subBox.addItem("Tous", 1);
                subBox.addItem("Drum Machines", 2);
                subBox.addItem("Acoustic Kits", 3);
                subBox.addItem("Electronic", 4);
            }
            else
            {
                subBox.addItem("Tous", 1);
            }
            subBox.setSelectedItemIndex(0, juce::dontSendNotification);
            subFilter = 0;
        }

        static void collect(juce::Array<juce::File>& out, const juce::File& dir, const juce::StringArray& patterns, bool recursive, int cap)
        {
            if (! dir.isDirectory()) return;
            for (auto& p : patterns)
            {
                juce::Array<juce::File> found;
                dir.findChildFiles(found, juce::File::findFiles, recursive, p);
                for (auto& f : found)
                {
                    if (out.size() >= cap) return;
                    out.addIfNotAlreadyThere(f);
                }
            }
        }

        void rescanFiles()
        {
            auto root = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("Odigo Waves Art");
            banksDir = root.getChildFile("Banks");
            loopsDir = root.getChildFile("Loops");
            banksDir.createDirectory();
            loopsDir.createDirectory();

            const juce::StringArray bankPat { "*.sf2", "*.sfz", "*.dspreset", "*.exs", "*.nki", "*.nkm", "*.gig", "*.vstpreset", "*.fxp", "*.fxb", "*.aupreset" };
            const juce::StringArray audioPat { "*.wav", "*.aif", "*.aiff", "*.flac", "*.mp3", "*.ogg" };
            bankFiles.clear();
            loopFiles.clear();

            collect(bankFiles, banksDir, bankPat, true, 800);
            collect(loopFiles, loopsDir, audioPat, true, 800);
            collect(loopFiles, juce::File::getSpecialLocation(juce::File::userMusicDirectory), audioPat, false, 800);
            for (auto& d : PluginRack::extraFolders())
            {
                collect(bankFiles, d, bankPat, true, 800);
                collect(loopFiles, d, audioPat, false, 800);
            }
        }

        void rebuild()
        {
            updateSubBox();
            shown.clear();
            const auto q = search.getText().trim();
            auto matches = [&q](const juce::String& n) { return q.isEmpty() || n.containsIgnoreCase(q); };

            if (category == 5) // Favoris
            {
                auto types = rack.known.getTypes();
                for (auto& d : types)
                {
                    if (! rack.isFavorite(d)) continue;
                    if (! matches(d.name)) continue;
                    Item it;
                    it.name = d.name;
                    it.sub = d.pluginFormatName + "  -  " + d.manufacturerName;
                    it.desc = d;
                    it.isFav = true;
                    it.isRecommended = recommendedNames.contains(d.name, true);
                    shown.add(it);
                }
            }
            else if (category <= 2) // Instruments / Effets / Batteries
            {
                auto types = rack.known.getTypes();
                for (auto& d : types)
                {
                    if (! matches(d.name)) continue;

                    const bool isInst = d.isInstrument;
                    juce::String cls = isInst ? classifyInstrument(d) : classifyEffect(d);

                    // Filtrage par onglet
                    if (category == 0 && (! isInst || cls == "drums")) continue;
                    if (category == 1 && isInst) continue;
                    if (category == 2 && cls != "drums") continue;

                    // Filtrage sous-categorie
                    if (category == 0 && subFilter > 0)
                    {
                        const char* want[] = { "", "synth", "sampler", "keys", "bass", "other" };
                        if (cls != want[subFilter]) continue;
                    }
                    else if (category == 1 && subFilter > 0)
                    {
                        const char* want[] = { "", "dynamics", "eq", "reverb", "delay", "modulation", "saturation", "utility", "other" };
                        if (cls != want[subFilter]) continue;
                    }
                    else if (category == 2 && subFilter > 0)
                    {
                        // simple pour batteries
                        auto n = d.name.toLowerCase();
                        if (subFilter == 2 && ! (n.contains("machine") || n.contains("808") || n.contains("909") || n.contains("beat"))) continue;
                        if (subFilter == 3 && ! (n.contains("kit") || n.contains("acoustic") || n.contains("drumgizmo"))) continue;
                        if (subFilter == 4 && ! (n.contains("electronic") || n.contains("synth drum"))) continue;
                    }

                    Item it;
                    it.name = d.name;
                    it.sub = (isInst ? classifyInstrument(d) : classifyEffect(d)).toUpperCase() + "  |  " + d.manufacturerName;
                    it.desc = d;
                    it.isFav = rack.isFavorite(d);
                    it.isRecommended = recommendedNames.contains(d.name, true);
                    it.tag = cls;
                    shown.add(it);
                }
            }
            else // Banques / Boucles
            {
                const auto& files = (category == 3) ? bankFiles : loopFiles;
                for (auto& f : files)
                {
                    if (! matches(f.getFileNameWithoutExtension())) continue;
                    Item it;
                    it.name = f.getFileNameWithoutExtension();
                    it.sub = f.getFileExtension().removeCharacters(".").toUpperCase() + "  -  " + f.getParentDirectory().getFileName();
                    it.file = f;
                    shown.add(it);
                }
            }

            // Tri : recommandés d'abord, puis favoris, puis alpha
            std::sort(shown.begin(), shown.end(), [](const Item& a, const Item& b)
            {
                if (a.isRecommended != b.isRecommended) return a.isRecommended;
                if (a.isFav != b.isFav) return a.isFav;
                return a.name.compareIgnoreCase(b.name) < 0;
            });

            list.updateContent();
            list.repaint();
            repaint();
        }

        void chooseFolder()
        {
            chooser = std::make_unique<juce::FileChooser>("Ajouter un dossier (plugins VST3, banques, boucles)", juce::File(), "");
            chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                                 [this](const juce::FileChooser& fc)
                                 {
                                     auto d = fc.getResult();
                                     if (! d.isDirectory()) return;
                                     PluginRack::dataDir().getChildFile("library_folders.txt").appendText(d.getFullPathName() + "\n");
                                     rescanFiles();
                                     rebuild();
                                     if (rack.onStatus)
                                         rack.onStatus("DOSSIER AJOUTE : " + d.getFileName() + "  (Scanner VST3 pour les plugins)");
                                 });
        }

        PluginRack& rack;
        juce::OwnedArray<juce::TextButton> catButtons;
        juce::ComboBox subBox;
        juce::TextEditor search;
        juce::TextButton scanBtn { "Scanner VST3" }, folderBtn { "+ Dossier" }, loadBtn { "Charger" }, favBtn { "Favori" };
        juce::ListBox list { "bibliotheque2", nullptr };
        juce::Array<Item> shown;
        juce::Array<juce::File> bankFiles, loopFiles;
        juce::File banksDir, loopsDir;
        juce::Rectangle<int> statusRect;
        juce::String statusText;
        juce::StringArray recommendedNames;
        int category = 0;
        int subFilter = 0;
        std::unique_ptr<juce::FileChooser> chooser;
    };

    // ------------------------------------------------------------------
    //  Inspecteur (legerement ameliore)
    // ------------------------------------------------------------------
    class InspectorPanel final : public juce::Component, private juce::ChangeListener, private juce::Timer
    {
    public:
        std::function<int()> getSelectedTrack;
        std::function<double(int)> getVolume;
        std::function<float()> getLevel;
        std::function<void(double)> onMasterVolume;
        std::function<juce::String()> getFileText, getMidiText;

        explicit InspectorPanel(PluginRack& r) : rack(r)
        {
            setOpaque(true);
            for (int i = 0; i < 5; ++i)
                addAndMakeVisible(chain.add(new SlotButton(rack, 4, i, slotEmptyLabel(4, i))));
            for (int b = 0; b < 2; ++b)
            {
                addAndMakeVisible(busSlots.add(new SlotButton(rack, 6, b, slotEmptyLabel(6, b))));
                auto& s = sendSlider[b];
                s.setSliderStyle(juce::Slider::LinearHorizontal);
                s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
                s.setRange(0.0, 1.0, 0.01);
                s.setColour(juce::Slider::thumbColourId, cCyan());
                s.setColour(juce::Slider::trackColourId, cCyan());
                s.setColour(juce::Slider::backgroundColourId, cBg());
                s.onValueChange = [this, b] { rack.busSend[b].store((float) sendSlider[b].getValue()); };
                addAndMakeVisible(s);
            }
            master.setSliderStyle(juce::Slider::LinearHorizontal);
            master.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
            master.setRange(0.0, 1.5, 0.01);
            master.setColour(juce::Slider::thumbColourId, cAmber());
            master.setColour(juce::Slider::trackColourId, cAmber());
            master.setColour(juce::Slider::backgroundColourId, cBg());
            master.onValueChange = [this] { if (onMasterVolume) onMasterVolume(master.getValue()); };
            addAndMakeVisible(master);

            rack.addChangeListener(this);
            startTimerHz(15);
        }

        ~InspectorPanel() override { rack.removeChangeListener(this); }

        void paint(juce::Graphics& g) override
        {
            g.fillAll(cBar());
            g.setColour(cLine());
            g.drawRect(getLocalBounds(), 1);

            static const char* names[5]   = { "DRUMS", "BASS", "MUSIC", "VOCAL", "MASTER" };
            static const char* formats[5] = { "Stereo Bus 1", "Mono Sub", "Stereo Stems", "Mono Lead", "2-Bus Out" };
            static const char* ins[5]     = { "In 1-2", "In 3 (DI)", "In 5-6", "Mic In 1", "Mix Bus" };
            static const char* outs[5]    = { "Stereo Out", "Drum/Bass", "Stereo Out", "Vox Bus", "Main Out" };
            const int sel = juce::jlimit(0, 4, getSelectedTrack ? getSelectedTrack() : 0);

            g.setColour(cDim());
            g.setFont(fnt(10.0f, true));
            g.drawText("INSPECTEUR  /  CANAL", titleR, juce::Justification::centredLeft);

            g.setColour(juce::Colour(0xff1e293b));
            g.fillRoundedRectangle(bannerR.toFloat(), 3.5f);
            g.setColour(cAmber());
            g.fillRect(bannerR.getX(), bannerR.getY(), 3, bannerR.getHeight());
            g.setColour(cText());
            g.setFont(fnt(10.5f, true));
            g.drawText(juce::String("SELECTION : ") + names[sel], bannerR.reduced(8, 0), juce::Justification::centredLeft);

            const double v = getVolume ? getVolume(sel) : 1.0;
            const juce::String db = v < 0.003 ? juce::String("-inf") : juce::String(20.0 * std::log10(v), 1);
            g.setColour(juce::Colour(0xffcbd5e1));
            g.setFont(fnt(9.0f));
            g.drawText(juce::String(formats[sel]) + "   |   " + ins[sel] + " > " + outs[sel], info1R, juce::Justification::centredLeft, true);
            g.drawText("Gain " + db + " dB   |   Plugins : " + juce::String(rack.countLoaded(sel)), info2R, juce::Justification::centredLeft, true);

            auto section = [&g](juce::Rectangle<int> r, const juce::String& t)
            {
                g.setColour(juce::Colour(0xff151c28));
                g.fillRect(r);
                g.setColour(juce::Colour(0xff93c5fd));
                g.setFont(fnt(9.0f, true));
                g.drawText(t, r.reduced(5, 0), juce::Justification::centredLeft);
            };
            section(secMasterR, "SORTIE MASTER  -  Main Out 1-2");
            section(secBusR, "BUS & ENVOIS (Send A / Send B)");
            section(secChainR, "CHAINE DE MASTERING");

            g.setColour(juce::Colour(0xff0a0d12));
            g.fillRect(meterR);
            const float lv = juce::jlimit(0.0f, 1.0f, std::sqrt(level));
            g.setColour(lv > 0.9f ? cRed() : (lv > 0.7f ? cAmber() : cGreen()));
            g.fillRect(meterR.getX(), meterR.getY(), (int) ((float) meterR.getWidth() * lv), meterR.getHeight());

            g.setColour(cDim());
            g.setFont(fnt(8.5f));
            if (getFileText) g.drawText(getFileText(), footerR.removeFromTop(footerR.getHeight() / 2), juce::Justification::centredLeft, true);
            if (getMidiText) g.drawText(getMidiText(), footerR, juce::Justification::centredLeft, true);
        }

        void resized() override
        {
            const float k = juce::jlimit(0.78f, 1.25f, (float) getHeight() / 345.0f);
            auto H = [k](int v) { return juce::jmax(10, (int) std::lround((float) v * k)); };

            auto r = getLocalBounds().reduced(7, 5);
            titleR = r.removeFromTop(H(16));
            r.removeFromTop(2);
            bannerR = r.removeFromTop(H(20));
            r.removeFromTop(3);
            info1R = r.removeFromTop(H(13));
            info2R = r.removeFromTop(H(13));
            r.removeFromTop(H(4));
            secMasterR = r.removeFromTop(H(14));
            meterR = r.removeFromTop(H(11));
            r.removeFromTop(2);
            master.setBounds(r.removeFromTop(H(18)));
            r.removeFromTop(H(4));
            secBusR = r.removeFromTop(H(14));
            for (int b = 0; b < 2; ++b)
            {
                auto row = r.removeFromTop(H(20));
                busSlots[b]->setBounds(row.removeFromLeft(row.getWidth() * 60 / 100));
                row.removeFromLeft(4);
                sendSlider[b].setBounds(row);
                r.removeFromTop(2);
            }
            r.removeFromTop(H(3));
            secChainR = r.removeFromTop(H(14));
            footerR = r.removeFromBottom(H(26));
            const int sh = juce::jmax(14, (r.getHeight() - 8) / 5);
            for (int i = 0; i < 5; ++i)
            {
                chain[i]->setBounds(r.removeFromTop(sh));
                r.removeFromTop(2);
            }
        }

    private:
        void changeListenerCallback(juce::ChangeBroadcaster*) override { repaint(); }

        void timerCallback() override
        {
            if (! master.isMouseButtonDown() && getVolume)
                master.setValue(getVolume(4), juce::dontSendNotification);
            for (int b = 0; b < 2; ++b)
                if (! sendSlider[b].isMouseButtonDown())
                    sendSlider[b].setValue(rack.busSend[b].load(), juce::dontSendNotification);
            const float raw = getLevel ? getLevel() : 0.0f;
            level = juce::jmax(level * 0.88f, raw);
            repaint();
        }

        PluginRack& rack;
        juce::OwnedArray<SlotButton> chain, busSlots;
        juce::Slider master, sendSlider[2];
        juce::Rectangle<int> titleR, bannerR, info1R, info2R, secMasterR, meterR, secBusR, secChainR, footerR;
        float level = 0.0f;
    };

}
