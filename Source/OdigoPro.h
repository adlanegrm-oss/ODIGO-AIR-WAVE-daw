#pragma once
#include <JuceHeader.h>
#include <array>
#include "OdigoUi.h"

namespace odigo
{
    struct CatalogEntry
    {
        juce::String name, format, desc, url;
    };

    inline const juce::StringArray& catalogTabNames()
    {
        static const juce::StringArray names { "Compatibilite", "Instruments gratuits", "Effets et mastering",
                                               "Banques de sons", "Samples et boucles", "Installes sur ce PC" };
        return names;
    }

    inline const juce::Array<CatalogEntry>& catalogEntries(int tab)
    {
        static const std::array<juce::Array<CatalogEntry>, 5> data = []
        {
            std::array<juce::Array<CatalogEntry>, 5> d;
            auto add = [&d](int t, const char* n, const char* f, const char* desc, const char* url)
            {
                d[(size_t) t].add(CatalogEntry { juce::String(n), juce::String(f), juce::String(desc), juce::String(url) });
            };

            // ---- 0 : compatibilite ----
            add(0, "VST3 (.vst3)", "SUPPORTE",
                "Format principal de ce DAW. Les instruments VST3 vont dans les MACHINES, les effets dans les inserts de piste, les bus A/B et la chaine de mastering. Plugins 64 bits uniquement. Dossier analyse : C:\\Program Files\\Common Files\\VST3, plus les dossiers ajoutes avec + Dossier.", "");
            add(0, "VST2 (.dll)", "NON SUPPORTE",
                "Steinberg n'accorde plus de licence VST2 : ce DAW ne charge pas les anciens plugins .dll. Beaucoup de plugins gratuits proposent aussi une version VST3 : telechargez celle-la.", "");
            add(0, "CLAP", "NON SUPPORTE (pour l'instant)", "Format recent, pas encore branche dans ce DAW.", "");
            add(0, "AU (Audio Units)", "SANS OBJET", "Format reserve a macOS.", "");
            add(0, "AAX", "NON SUPPORTE", "Format Pro Tools (licence Avid).", "");
            add(0, "Plugins 32 bits", "NON SUPPORTES", "Utilisez la version 64 bits du plugin.", "");
            add(0, "Plugins avec licence en ligne", "A VERIFIER",
                "Les plugins proteges (iLok, activation en ligne) peuvent refuser de se charger tant qu'ils ne sont pas actives depuis leur propre installateur.", "");
            add(0, "Audio importable", "WAV AIFF FLAC OGG MP3",
                "Charger audio, et double-clic dans Boucles. Le MP3 depend du codec disponible sous Windows.", "");
            add(0, "Banques SFZ / SF2 / NKI", "VIA UN SAMPLER VST3",
                "Ces fichiers ne se chargent pas directement : ouvrez-les depuis un instrument VST3 (sfizz, Decent Sampler, Kontakt...). Voir l'onglet Banques de sons.", "");
            add(0, "Sortie des plugins", "STEREO",
                "Les plugins sont traites en stereo (sortie 1-2). Les sorties multiples d'un instrument ne sont pas encore routees.", "");
            add(0, "Raccourcis clavier", "ACTIFS",
                "Espace : lecture / pause.  Origine : retour au debut.  Ctrl+O : charger un audio.  F1 : ouvrir ce catalogue.  Clic droit sur une piste : menu complet.", "");

            // ---- 1 : instruments ----
            add(1, "Vital", "VST3 - synthe wavetable", "Synthe wavetable tres complet. Version gratuite avec presets, compte gratuit requis.", "https://vital.audio");
            add(1, "Surge XT", "VST3 - synthe hybride", "Open source, tres grande bibliotheque de sons.", "https://surge-synthesizer.github.io");
            add(1, "Dexed", "VST3 - synthe FM (type DX7)", "Emulation FM, charge les patchs DX7.", "https://asb2m10.github.io/dexed/");
            add(1, "Helm", "VST / VST3 selon la version", "Synthe soustractif simple et efficace.", "https://tytel.org/helm/");
            add(1, "TAL-NoiseMaker", "VST3 - synthe", "Synthe soustractif avec beaucoup de presets.", "https://tal-software.com/products/tal-noisemaker");
            add(1, "OB-Xd", "VST / VST3 selon la version", "Synthe de type Oberheim.", "https://www.discodsp.com/obxd/");
            add(1, "Spitfire LABS", "VST3 - instruments echantillonnes", "Pianos, cordes, textures... gratuit et tout en un, banques incluses.", "https://labs.spitfireaudio.com");
            add(1, "sfizz", "VST3 - lecteur SFZ", "Lecteur de banques SFZ gratuit et open source.", "https://sfz.tools/sfizz/");
            add(1, "Decent Sampler", "VST3 - lecteur .dspreset", "Lecteur de banques Decent Sampler, nombreuses bibliotheques gratuites.", "https://www.decentsamples.com");
            add(1, "MT Power Drum Kit 2", "VST3 - batterie", "Batterie acoustique gratuite.", "https://www.powerdrumkit.com");
            add(1, "DrumGizmo", "VST3 - batterie acoustique", "Batterie open source, kits gratuits a telecharger.", "https://drumgizmo.org");
            add(1, "Sitala", "VST3 - sampler de batterie", "Sampler de pads simple pour kits electroniques.", "https://decomposer.de/sitala/");

            // ---- 2 : effets et mastering ----
            add(2, "Chaine de mastering conseillee", "ORDRE",
                "1 Egaliseur (TDR Nova)  >  2 Compresseur (Kotelnikov)  >  3 Saturation / couleur  >  4 Limiteur (LoudMax)  >  5 Analyse (Youlean, SPAN). Chargez-les dans les 5 slots de la chaine de mastering (inspecteur, clic droit sur le Master).", "");
            add(2, "TDR Nova", "VST3 - egaliseur dynamique", "Egaliseur dynamique gratuit.", "https://www.tokyodawn.net");
            add(2, "TDR Kotelnikov", "VST3 - compresseur de mastering", "Compresseur transparent gratuit.", "https://www.tokyodawn.net");
            add(2, "Valhalla Supermassive", "VST3 - reverb / delay", "Reverb et delay gratuits, ideal pour les bus A et B.", "https://valhalladsp.com/shop/reverb/valhalla-supermassive/");
            add(2, "Dragonfly Reverb", "VST3 - reverb", "Reverb open source.", "https://github.com/michaelwillis/dragonfly-reverb");
            add(2, "MeldaProduction MFreeFXBundle", "VST3 - 37 effets", "Pack d'effets gratuits : EQ, compresseur, delay, etc.", "https://www.meldaproduction.com/MFreeFXBundle");
            add(2, "Voxengo SPAN", "VST3 - analyseur de spectre", "Analyseur de spectre gratuit.", "https://www.voxengo.com/product/span/");
            add(2, "Youlean Loudness Meter", "VST3 - mesure LUFS", "Mesure de loudness (version gratuite).", "https://youlean.co/youlean-loudness-meter/");
            add(2, "LoudMax", "VST3 - limiteur", "Limiteur simple pour la fin de chaine.", "https://loudmax.blogspot.com");
            add(2, "Ozone Imager 2", "VST3 - largeur stereo", "Controle de largeur stereo gratuit.", "https://www.izotope.com/en/products/ozone-imager.html");
            add(2, "Graillon 2 (version gratuite)", "VST3 - effets voix", "Pitch et effets pour la voix.", "https://www.auburnsounds.com/products/Graillon.html");
            add(2, "Airwindows", "VST3 - collection d'effets", "Tres grande collection d'effets gratuits.", "https://www.airwindows.com");

            // ---- 3 : banques de sons ----
            add(3, "SFZ (.sfz)", "FORMAT OUVERT", "Le plus simple a utiliser : ouvrez les fichiers .sfz dans sfizz. Bibliotheques gratuites sur SFZ Instruments.", "https://sfzinstruments.github.io");
            add(3, "SoundFont (.sf2)", "ANCIEN FORMAT GM",
                "Tres repandu. Un lecteur VST3 compatible SoundFont est necessaire, ou convertissez la banque en SFZ avec Polyphone.", "https://www.polyphone-soundfonts.com");
            add(3, "Musical Artifacts", "SF2 / SFZ / presets", "Catalogue communautaire de banques, presets et patchs.", "https://musical-artifacts.com");
            add(3, "Decent Sampler (.dspreset)", "BANQUES GRATUITES ET PAYANTES", "A ouvrir dans le plugin Decent Sampler.", "https://www.decentsamples.com");
            add(3, "Kontakt (.nki)", "NECESSITE KONTAKT",
                "Les bibliotheques .nki demandent le plugin Kontakt de Native Instruments. Beaucoup de bibliotheques gratuites existent (voir Pianobook).", "https://www.native-instruments.com");
            add(3, "Pianobook", "KONTAKT / DECENT SAMPLER", "Instruments echantillonnes gratuits par la communaute : pianos, textures, cordes.", "https://www.pianobook.co.uk");
            add(3, "Salamander Grand Piano", "SFZ", "Piano a queue de qualite, gratuit.", "https://sfzinstruments.github.io/pianos/salamander/");
            add(3, "Versilian Community Sample Library", "SFZ / SF2", "Grande collection d'instruments d'orchestre et du monde.", "https://vis.versilstudios.com/vcsl.html");
            add(3, "Sonatina Symphonic Orchestra", "SFZ", "Orchestre symphonique gratuit.", "https://sso.mattiaswestlund.net");
            add(3, "Karoryfer Samples", "SFZ", "Instruments originaux gratuits et payants.", "https://www.karoryfer.com");
            add(3, "Presets de synthes", ".fxp .fxb .vstpreset", "Se chargent depuis le plugin lui-meme (menu Presets), pas depuis la bibliotheque du DAW.", "");
            add(3, "Wavetables", ".wav wavetable", "Vital et Surge XT acceptent des wavetables .wav a deposer dans leur propre dossier.", "https://vital.audio");

            // ---- 4 : samples ----
            add(4, "Freesound", "WAV - licences Creative Commons", "Banque de sons communautaire. Verifiez la licence de chaque son.", "https://freesound.org");
            add(4, "Looperman", "WAV - boucles", "Boucles et acapellas gratuites de la communaute.", "https://www.looperman.com");
            add(4, "Cymatics - Free Vault", "WAV - one-shots", "Packs gratuits de drums et d'effets.", "https://cymatics.fm/pages/free-download-vault");
            add(4, "99Sounds", "WAV", "Packs gratuits de samples.", "https://99sounds.org");
            add(4, "Bedroom Producers Blog", "WAV / presets", "Liste reguliere de samples et plugins gratuits.", "https://bedroomproducersblog.com");
            add(4, "Sample Focus", "WAV", "Samples libres de droits.", "https://samplefocus.com");
            add(4, "Dossiers du DAW", "BANKS ET LOOPS",
                "Deposez vos fichiers dans Documents\\Odigo Waves Art\\Loops (audio) et \\Banks (banques), puis cliquez Actualiser dans la bibliotheque.", "");
            add(4, "Licences", "ATTENTION", "Verifiez toujours la licence de chaque banque ou plugin : usage commercial, credit, redistribution.", "");
            return d;
        }();
        return data[(size_t) juce::jlimit(0, 4, tab)];
    }

    // ------------------------------------------------------------------
    //  Panneau du catalogue
    // ------------------------------------------------------------------
    class CatalogPanel final : public juce::Component
    {
    public:
        std::function<juce::StringArray()> getInstalled;

        CatalogPanel()
        {
            tabModel.owner = this;
            entryModel.owner = this;

            tabs.setModel(&tabModel);
            tabs.setRowHeight(30);
            tabs.setColour(juce::ListBox::backgroundColourId, cBar());
            addAndMakeVisible(tabs);

            entries.setModel(&entryModel);
            entries.setRowHeight(38);
            entries.setColour(juce::ListBox::backgroundColourId, cBg());
            addAndMakeVisible(entries);

            detail.setMultiLine(true, true);
            detail.setReadOnly(true);
            detail.setCaretVisible(false);
            detail.setScrollbarsShown(true);
            detail.setColour(juce::TextEditor::backgroundColourId, cBg());
            detail.setColour(juce::TextEditor::textColourId, cText());
            detail.setColour(juce::TextEditor::outlineColourId, cLine());
            detail.setFont(fnt(13.0f));
            addAndMakeVisible(detail);

            for (auto* b : { &openBtn, &copyBtn, &banksBtn, &loopsBtn, &vstBtn })
            {
                b->setColour(juce::TextButton::buttonColourId, cBar2());
                b->setColour(juce::TextButton::textColourOffId, cText());
                addAndMakeVisible(b);
            }
            openBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff7a4a00));

            openBtn.onClick = [this]
            {
                const int r = entries.getSelectedRow();
                if (r >= 0 && r < items.size() && items.getReference(r).url.isNotEmpty())
                    juce::URL(items.getReference(r).url).launchInDefaultBrowser();
            };
            copyBtn.onClick = [this]
            {
                const int r = entries.getSelectedRow();
                if (r >= 0 && r < items.size() && items.getReference(r).url.isNotEmpty())
                    juce::SystemClipboard::copyTextToClipboard(items.getReference(r).url);
            };
            banksBtn.onClick = [] { openFolder(docsDir().getChildFile("Banks"), true); };
            loopsBtn.onClick = [] { openFolder(docsDir().getChildFile("Loops"), true); };
            vstBtn.onClick   = [] { openFolder(juce::File("C:\\Program Files\\Common Files\\VST3"), false); };

            setTab(0);
        }

        void selectTab(int t)
        {
            tabs.selectRow(juce::jlimit(0, catalogTabNames().size() - 1, t));
            setTab(t);
        }

        void paint(juce::Graphics& g) override { g.fillAll(cBg()); }

        void resized() override
        {
            auto r = getLocalBounds().reduced(8);
            auto bottom = r.removeFromBottom(34);
            r.removeFromBottom(6);
            tabs.setBounds(r.removeFromLeft(190));
            r.removeFromLeft(6);
            entries.setBounds(r.removeFromLeft(juce::jmax(260, r.getWidth() * 45 / 100)));
            r.removeFromLeft(6);
            detail.setBounds(r);

            openBtn.setBounds(bottom.removeFromLeft(130));
            bottom.removeFromLeft(6);
            copyBtn.setBounds(bottom.removeFromLeft(130));
            auto right = bottom.removeFromRight(juce::jmin(bottom.getWidth(), 366));
            vstBtn.setBounds(right.removeFromRight(118));
            right.removeFromRight(6);
            loopsBtn.setBounds(right.removeFromRight(118));
            right.removeFromRight(6);
            banksBtn.setBounds(right.removeFromRight(118));
        }

    private:
        static juce::File docsDir()
        {
            return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("Odigo Waves Art");
        }

        static void openFolder(const juce::File& d, bool create)
        {
            if (create) d.createDirectory();
            if (d.isDirectory()) d.startAsProcess();
        }

        void setTab(int t)
        {
            tab = juce::jlimit(0, catalogTabNames().size() - 1, t);
            items.clear();
            if (tab < 5)
                items = catalogEntries(tab);
            else
            {
                const auto lines = getInstalled ? getInstalled() : juce::StringArray();
                for (auto& l : lines)
                {
                    juce::StringArray p;
                    p.addTokens(l, "|", "");
                    items.add(CatalogEntry { p[0], p[1], p[2], juce::String() });
                }
            }
            entries.updateContent();
            entries.deselectAllRows();
            if (items.size() > 0) entries.selectRow(0);
            updateDetail();
            repaint();
        }

        void updateDetail()
        {
            const int r = entries.getSelectedRow();
            if (r < 0 || r >= items.size())
            {
                detail.setText(tab == 5 ? juce::String("Aucun plugin detecte. Utilisez Scanner VST3 dans la bibliotheque.") : juce::String(), false);
                openBtn.setEnabled(false);
                copyBtn.setEnabled(false);
                return;
            }
            const auto& e = items.getReference(r);
            juce::String t = e.name + "\n" + e.format + "\n\n" + e.desc;
            if (e.url.isNotEmpty()) t << "\n\nLien : " << e.url;
            detail.setText(t, false);
            openBtn.setEnabled(e.url.isNotEmpty());
            copyBtn.setEnabled(e.url.isNotEmpty());
        }

        struct TabModel final : juce::ListBoxModel
        {
            CatalogPanel* owner = nullptr;
            int getNumRows() override { return catalogTabNames().size(); }
            void paintListBoxItem(int row, juce::Graphics& g, int w, int h, bool sel) override
            {
                if (row < 0 || row >= catalogTabNames().size()) return;
                if (sel) g.fillAll(juce::Colour(0xff1c3b57));
                else if (row % 2 == 1) g.fillAll(juce::Colour(0xff10141a));
                g.setColour(sel ? cCyan() : cText());
                g.setFont(fnt(12.5f, sel));
                g.drawText(catalogTabNames()[row], 10, 0, w - 14, h, juce::Justification::centredLeft, true);
            }
            void selectedRowsChanged(int row) override { if (owner != nullptr && row >= 0) owner->setTab(row); }
        };

        struct EntryModel final : juce::ListBoxModel
        {
            CatalogPanel* owner = nullptr;
            int getNumRows() override { return owner != nullptr ? owner->items.size() : 0; }
            void paintListBoxItem(int row, juce::Graphics& g, int w, int h, bool sel) override
            {
                if (owner == nullptr || row < 0 || row >= owner->items.size()) return;
                const auto& e = owner->items.getReference(row);
                if (sel) g.fillAll(juce::Colour(0xff1c3b57));
                else if (row % 2 == 1) g.fillAll(juce::Colour(0xff10141a));
                g.setColour(cText());
                g.setFont(fnt(12.5f, true));
                g.drawText(e.name, 10, 2, w - 14, h / 2, juce::Justification::centredLeft, true);
                g.setColour(cDim());
                g.setFont(fnt(10.0f));
                g.drawText(e.format, 10, h / 2, w - 14, h / 2 - 2, juce::Justification::centredLeft, true);
            }
            void selectedRowsChanged(int) override { if (owner != nullptr) owner->updateDetail(); }
        };

        TabModel tabModel;
        EntryModel entryModel;
        juce::ListBox tabs { "catalogTabs", nullptr };
        juce::ListBox entries { "catalogEntries", nullptr };
        juce::TextEditor detail;
        juce::TextButton openBtn { "Ouvrir la page" }, copyBtn { "Copier le lien" },
                         banksBtn { "Dossier Banks" }, loopsBtn { "Dossier Loops" }, vstBtn { "Dossier VST3" };
        juce::Array<CatalogEntry> items;
        int tab = 0;
    };

    class CatalogWindow final : public juce::DocumentWindow
    {
    public:
        CatalogWindow()
            : juce::DocumentWindow("Catalogue : compatibilite, plugins et banques de sons", cBg(),
                                   juce::DocumentWindow::closeButton | juce::DocumentWindow::minimiseButton)
        {
            setUsingNativeTitleBar(true);
            panel = new CatalogPanel();
            panel->setSize(1040, 600);
            setContentOwned(panel, true);
            setResizable(true, false);
            setResizeLimits(720, 420, 2400, 1600);
            centreWithSize(getWidth(), getHeight());
        }

        void closeButtonPressed() override { setVisible(false); }
        void setInstalledProvider(std::function<juce::StringArray()> f) { panel->getInstalled = std::move(f); }
        void showTab(int t) { panel->selectTab(t); setVisible(true); toFront(true); }

    private:
        CatalogPanel* panel = nullptr;
    };

    // ------------------------------------------------------------------
    //  Raccourcis clavier
    // ------------------------------------------------------------------
    class ShortcutHandler final : public juce::KeyListener
    {
    public:
        std::function<void()> onPlayPause, onHome, onLoad, onCatalog;

        bool keyPressed(const juce::KeyPress& k, juce::Component*) override
        {
            if (k == juce::KeyPress(juce::KeyPress::spaceKey))  { if (onPlayPause) onPlayPause(); return true; }
            if (k == juce::KeyPress(juce::KeyPress::homeKey))   { if (onHome)      onHome();      return true; }
            if (k == juce::KeyPress(juce::KeyPress::F1Key))     { if (onCatalog)   onCatalog();   return true; }
            if (k == juce::KeyPress('o', juce::ModifierKeys::commandModifier, 0)) { if (onLoad) onLoad(); return true; }
            return false;
        }
    };

    // ------------------------------------------------------------------
    //  Ecoute du clic droit sur les panneaux (sans toucher au clic gauche)
    // ------------------------------------------------------------------
    class ProMouseListener final : public juce::MouseListener
    {
    public:
        std::function<void(const juce::MouseEvent&)> onPopup;
        void mouseDown(const juce::MouseEvent& e) override
        {
            if (e.mods.isPopupMenu() && onPopup)
                onPopup(e);
        }
    };
}