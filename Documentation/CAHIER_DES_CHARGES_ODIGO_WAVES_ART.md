# ODIGO WAVES ART
## CAHIER DES CHARGES GLOBAL
### Version 1.0 - 2026

---

# 1. OBJECTIF DU PROJET

Créer ODIGO WAVES ART, une station audio numérique professionnelle
(DAW), réunissant les fonctions essentielles de production,
d'enregistrement, de mixage et de mastering inspirées de Logic Pro
et Pro Tools.

Environnement actuel :
- Windows 10/11
- C++20
- JUCE 8.0.6
- CMake
- Visual Studio 2022
- Priorité aux plugins VST3

Identité graphique :
- Interface sombre professionnelle.
- Fond noir et gris anthracite.
- Accents orange ODIGO.
- Panneaux modulaires.
- Commandes clairement identifiées.
- Interface redimensionnable.
- Défilement horizontal et vertical.

IMPORTANT :
Une fonction affichée dans l'interface ne doit pas être considérée
comme opérationnelle tant que son moteur n'est pas développé et testé.

---

# 2. MENUS PRINCIPAUX

Barre supérieure :

FILE | EDIT | TRACK | MIXER | RECORDING | AUDIO | MIDI |
TOOLS | EFFECTS | VIEW | WINDOW | SETTINGS | HELP

## FILE
- New Project
- Open Project
- Save Project
- Save As
- Import Audio
- Import MIDI
- Export Audio
- Export Stems
- Export Mix
- Project Settings
- Recent Projects
- Exit

## EDIT
- Undo
- Redo
- Cut
- Copy
- Paste
- Duplicate
- Delete
- Select All
- Snap
- Quantize
- Preferences

## TRACK
- Add Audio Track
- Add MIDI Track
- Add Instrument Track
- Add Bus Track
- Add Folder Track
- Duplicate Track
- Delete Track
- Rename Track
- Track Color
- Track Groups
- Track Freeze
- Track Bounce
- Track Automation
- Track Input
- Track Output

## MIXER
- Open Mixer
- Channel Strip
- Inserts
- Sends
- Input Routing
- Output Routing
- Groups
- Bus Routing
- VCA
- Master Channel
- Channel Strip Settings

Chaque tranche de mixage prévoit jusqu'à 15 slots d'inserts.

## RECORDING
- Record
- Play
- Stop
- Pause
- Return To Start
- Loop Recording
- Punch In
- Punch Out
- Pre-roll
- Count-in
- Metronome
- Recording Preferences
- Take Management
- Playlist Comping

## AUDIO
- Audio Device Setup
- Input Configuration
- Output Configuration
- Sample Rate
- Buffer Size
- Audio Monitoring
- Latency Settings
- Audio Engine
- Audio Analysis

## MIDI
- MIDI Device Setup
- MIDI Input
- MIDI Output
- MIDI Routing
- Piano Roll
- MIDI Editor
- Quantization
- Velocity
- MIDI Learn

## TOOLS
- Flex Time
- Flex Pitch
- Smart Tempo
- Chord Track
- Beat Detective
- Clip Gain
- Stem Splitter
- Drum Separation
- Automation
- Audio Editing

## EFFECTS
- Plugin Browser
- Insert Effect
- Send Effect
- Instrument Browser
- Effect Categories
- Favorites
- Recent Plugins
- Plugin Presets

## VIEW
- Arrangement
- Mixer
- Browser
- Inspector
- Piano Roll
- Score Editor
- Automation View
- Track List
- Meter Bridge
- Journal

## WINDOW
- Arrangement Window
- Mixer Window
- Piano Roll
- Score Editor
- Unified Browser
- Plugin Manager
- Instrument Window
- Effects Window
- Audio Settings
- MIDI Settings
- Mastering Window

## SETTINGS / PREFERENCES

### Audio
- Audio device
- Input and output
- Buffer size
- Sample rate
- Audio channels
- Monitoring
- Latency

### MIDI
- MIDI devices
- Input routing
- Output routing
- MIDI channels

### General
- Language
- Dark interface
- Interface scaling
- Autosave
- Backup preferences
- Project defaults

### Plug-in Manager
- Plugin scanning
- Plugin search
- Enable / Disable
- Plugin categories
- Manufacturer organization
- Custom folders
- Favorites
- Plugin compatibility status

## HELP
- User Manual
- Keyboard Shortcuts
- Audio Diagnostics
- About Odigo Waves Art

---

# 3. INTERFACE PRINCIPALE

Organisation générale :

1. Barre de menus supérieure.
2. Barre de transport.
3. Browser à gauche.
4. Inspecteur de piste.
5. Arrangement multipiste central.
6. Mixeur inférieur.
7. Journal et monitoring.

## TRANSPORT

- Play
- Stop
- Record
- Pause
- Return To Start
- Loop
- Punch In / Punch Out
- Tempo BPM
- Signature rythmique
- Position temporelle
- Métronome
- Compte avant enregistrement

## BROWSER

Catégories :
- Audio Files
- MIDI Files
- Instruments
- Effects
- Plugins
- Presets
- Samples
- Projects
- Favorites

## ARRANGEMENT MULTIPISTE

- Défilement vertical des pistes.
- Défilement horizontal de la timeline.
- Zoom horizontal et vertical.
- Grille rythmique.
- Marqueurs.
- Clips audio.
- Régions MIDI.
- Waveforms.
- Sélection multiple.
- Déplacement et duplication des régions.
- Snap et quantification.

## COMMANDES DE CHAQUE PISTE

- Record Arm
- Solo
- Mute
- Volume
- Pan
- Input
- Output
- Inserts
- Sends
- Automation
- Track Color
- Rename
- Duplicate
- Freeze
- Bounce
- Delete

## INSPECTEUR

- Paramètres de la piste.
- Volume.
- Panoramique.
- Entrée et sortie.
- Inserts.
- Sends.
- Smart Controls.
- Channel Strip Settings.

---

# 4. MIXEUR PROFESSIONNEL

Créer un mixeur avec :

- Tranches Instrumental.
- Tranches Vocal.
- Tranches MIDI / Instruments.
- Tranches Bus.
- Master Channel.

Chaque tranche doit disposer de :
- Fader.
- Panoramique.
- Vu-mètre.
- Solo.
- Mute.
- Record Arm si applicable.
- Inserts jusqu'à 15 slots.
- Sends.
- Routage entrée / sortie.
- Automation.

Monitoring :
- Peak Meter.
- RMS.
- LUFS.
- True Peak.
- Analyseur de spectre.
- Phase Meter.
- Stereo Correlation.
- Multimeter.

---

# 5. FONCTIONS DE PRODUCTION AVANCÉES

## FLEX TIME
Modification temporelle des régions audio.

## FLEX PITCH
Correction de hauteur des notes vocales.

## SMART TEMPO
Détection et adaptation automatique du tempo.

## CHORD TRACK
Gestion des progressions d'accords.

## SESSION PLAYERS
Accompagnements musicaux générés.

## STEM SPLITTER
Séparation des sources :
- Vocals
- Drums
- Bass
- Other Instruments

## DRUM SEPARATION
Séparation des éléments de batterie :
- Kick
- Snare
- Hi-Hat
- Toms
- Cymbals

## MASTERING ASSISTANT
Assistance au mastering et analyse du mix.

## CHROMAGLOW
Coloration sonore et saturation de type analogique.

## AUTOMATION
Automatisation de :
- Volume
- Pan
- Sends
- Paramètres des effets
- Paramètres des instruments

## BEAT DETECTIVE
Analyse et correction rythmique.

## CLIP GAIN
Réglage individuel du niveau des clips.

## PLAYLIST COMPING
Gestion et assemblage des prises vocales.

---

# 6. CATALOGUE DES INSTRUMENTS

Catégorie Instruments :

- Alchemy
- Sampler
- Quick Sampler
- Drum Kit Designer
- Drum Machine Designer
- Retro Synth
- ES2
- Sculpture
- Studio Piano
- Studio Bass
- Studio Horns
- Studio Strings
- Vintage Instruments

Les instruments propriétaires non disponibles doivent être
développés comme instruments originaux ou remplacés par des
plugins compatibles et autorisés.

---

# 7. CATALOGUE DES EFFETS

## EQ
- Channel EQ
- Linear Phase EQ
- Vintage EQ
- Parametric EQ

## DYNAMICS
- Compressor
- Multipressor
- Adaptive Limiter
- Noise Gate
- Expander
- De-Esser

## REVERB / DELAY
- Space Designer
- ChromaVerb
- Delay Designer
- Tape Delay
- Stereo Delay

## MODULATION / DISTORTION
- Chorus
- Flanger
- Phaser
- Distortion
- Saturation
- Amp Designer
- Pedalboard
- Bass Amp Designer

## UTILITIES
- Gain
- Multimeter
- Loudness Meter
- Correlation Meter
- Direction Mixer
- Stereo Tools

## MASTERING
- Mastering Assistant
- Adaptive Limiter
- Multipressor
- Loudness Analysis

---

# 8. PLUGINS TIERS

Organiser les plugins compatibles par fabricant et catégorie.

## FABFILTER
- Pro-Q
- Pro-C
- Pro-L

## WAVES
- CLA
- SSL
- API

## VALHALLA
- VintageVerb
- Room
- Supermassive

## SOUNDTOYS
- EchoBoy
- Decapitator
- MicroShift

## NATIVE INSTRUMENTS
- Kontakt

## AUTRES
- Xfer Serum
- Arturia V Collection
- Omnisphere
- Auto-Tune
- Melodyne
- iZotope RX
- iZotope Ozone
- TDR Nova
- Voxengo SPAN
- Vital
- Youlean Loudness Meter
- Softube Saturation Knob

Ces noms constituent un catalogue de compatibilité et non
une déclaration de disponibilité ou de licence.

---

# 9. COMPATIBILITE PLUGINS

Plateforme actuelle : Windows.

Format prioritaire :
- VST3

Formats non pris en charge par défaut :
- AU : principalement macOS.
- AAX : écosystème Pro Tools.

Développer un véritable système d'hébergement JUCE :
- Recherche des plugins.
- Scan des dossiers VST3.
- Vérification de compatibilité.
- Chargement et déchargement.
- Interface graphique du plugin.
- Traitement audio.
- Sauvegarde des paramètres.
- Gestion des presets.
- Gestion des erreurs et plugins défectueux.

Ne jamais afficher un plugin comme opérationnel si son chargement
et son traitement audio n'ont pas été validés.

---

# 10. ARCHITECTURE TECHNIQUE

Conserver :
- JUCE 8.0.6.
- C++20.
- CMake.
- Visual Studio 2022.
- Moteur audio existant.
- Chargement audio existant.
- Enregistrement WAV existant.
- Entrées MIDI existantes.

Développer progressivement :
- Architecture multipiste.
- Gestion des régions audio.
- Moteur de mixage.
- Routage audio.
- Hébergement VST3.
- Automatisation.
- Instruments virtuels.
- Effets audio.
- Export et mastering.

Ne pas supprimer les fonctions existantes sans remplacement
fonctionnel et vérification.

---

# 11. JOURNAL ET DIAGNOSTICS

Afficher :
- Chargement des fichiers.
- État du moteur audio.
- État des périphériques.
- Entrées MIDI.
- Démarrage et arrêt de l'enregistrement.
- Plugins chargés.
- Erreurs de plugins.
- Erreurs audio.
- Export et rendu.

---

# 12. SECURITE ET SAUVEGARDE

- Sauvegarde automatique des projets.
- Sauvegardes de sécurité avant modifications.
- Gestion des fichiers temporaires.
- Vérification des chemins.
- Protection contre la perte de données.
- Messages d'erreur explicites.
- Aucun faux message de compilation réussie.

---

# 13. PLAN DE DEVELOPPEMENT

PHASE 1 :
Interface sombre, menus, transport, arrangement,
défilement, pistes, inspecteur et journal.

PHASE 2 :
Mixeur multipiste, bus, routage, faders et vu-mètres.

PHASE 3 :
Hébergement et scan VST3.

PHASE 4 :
Instruments, effets et gestion des presets.

PHASE 5 :
Automation, Piano Roll, MIDI et édition avancée.

PHASE 6 :
Flex Time, Flex Pitch, Smart Tempo et Stem Splitter.

PHASE 7 :
Mastering, export professionnel et diagnostics.

Chaque phase doit être compilée et testée avant de passer
à la suivante.

---

# 14. REGLE FONDAMENTALE

ODIGO WAVES ART doit être un véritable logiciel de production audio.

Les éléments graphiques, menus et commandes doivent être reliés
à des fonctions réellement développées.

Toute fonction non implémentée doit être clairement identifiée
comme prototype ou fonctionnalité à venir.

Aucune fonctionnalité ne doit être déclarée opérationnelle
sans test réel.

FIN DU CAHIER DES CHARGES
