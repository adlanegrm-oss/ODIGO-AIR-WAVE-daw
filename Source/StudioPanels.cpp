#include "StudioPanels.h"

namespace
{
    constexpr int margin = 14;
    constexpr int headerHeight = 58;
    constexpr int transportHeight = 66;
    constexpr int footerHeight = 26;
    constexpr int gap = 10;

    void drawPanel(juce::Graphics& g, juce::Rectangle<int> area,
                   const juce::String& title, juce::Colour fill,
                   juce::Colour borderColour, juce::Colour titleColour)
    {
        g.setColour(fill);
        g.fillRoundedRectangle(area.toFloat(), 7.0f);
        g.setColour(borderColour);
        g.drawRoundedRectangle(area.toFloat(), 7.0f, 1.0f);
        g.setColour(titleColour);
        g.setFont(juce::Font(juce::FontOptions(10.5f, juce::Font::bold)));
        g.drawText(title, area.getX() + 12, area.getY() + 8,
                   area.getWidth() - 24, 18, juce::Justification::centredLeft);
    }
}

ProductionStudioView::ProductionStudioView()
{
    setOpaque(true);
}

juce::Rectangle<int> ProductionStudioView::getContentBounds() const
{
    return getLocalBounds().reduced(margin);
}

juce::Rectangle<int> ProductionStudioView::getTransportBounds() const
{
    auto r = getContentBounds();
    r.removeFromTop(headerHeight + gap);
    return r.removeFromTop(transportHeight);
}

juce::Rectangle<int> ProductionStudioView::getWorkAreaBounds() const
{
    auto r = getContentBounds();
    r.removeFromTop(headerHeight + gap + transportHeight + gap);
    r.removeFromBottom(footerHeight + gap);

    const int mixerHeight = juce::jlimit(205, 275,
        juce::roundToInt((float)getHeight() * 0.285f));
    r.removeFromBottom(mixerHeight + gap);
    return r;
}

juce::Rectangle<int> ProductionStudioView::getBrowserBounds() const
{
    auto r = getWorkAreaBounds();
    const int width = juce::jlimit(190, 238, juce::roundToInt((float)getWidth() * 0.155f));
    return r.removeFromLeft(width);
}

juce::Rectangle<int> ProductionStudioView::getInspectorBounds() const
{
    auto r = getWorkAreaBounds();
    const int width = juce::jlimit(190, 238, juce::roundToInt((float)getWidth() * 0.16f));
    return r.removeFromRight(width);
}

juce::Rectangle<int> ProductionStudioView::getArrangementBounds() const
{
    auto r = getWorkAreaBounds();
    const int left = juce::jlimit(190, 238, juce::roundToInt((float)getWidth() * 0.155f));
    const int right = juce::jlimit(190, 238, juce::roundToInt((float)getWidth() * 0.16f));
    r.removeFromLeft(left + gap);
    r.removeFromRight(right + gap);
    return r;
}

juce::Rectangle<int> ProductionStudioView::getMixerBounds() const
{
    auto r = getContentBounds();
    r.removeFromTop(headerHeight + gap + transportHeight + gap);
    r.removeFromBottom(footerHeight + gap);
    const int h = juce::jlimit(205, 275, juce::roundToInt((float)getHeight() * 0.285f));
    r.removeFromTop(juce::jmax(150, r.getHeight() - h));
    return r;
}

juce::Rectangle<int> ProductionStudioView::getStatusBounds() const
{
    auto r = getLocalBounds().reduced(margin);
    return r.removeFromBottom(footerHeight);
}

void ProductionStudioView::paint(juce::Graphics& g)
{
    g.fillAll(background);
    menuRects.clearQuick(); categoryRects.clearQuick(); laneRects.clearQuick();
    stripRects.clearQuick(); muteRects.clearQuick(); soloRects.clearQuick();
    auto content = getContentBounds();

    // Application header
    auto header = content.removeFromTop(headerHeight);
    g.setColour(surface);
    g.fillRoundedRectangle(header.toFloat(), 7.0f);
    g.setColour(border);
    g.drawRoundedRectangle(header.toFloat(), 7.0f, 1.0f);

    g.setColour(accent);
    g.fillRoundedRectangle((float)header.getX() + 14.0f,
                           (float)header.getY() + 13.0f, 3.0f, 31.0f, 1.5f);

    g.setColour(text);
    g.setFont(juce::Font(juce::FontOptions(19.0f, juce::Font::bold)));
    g.drawText("ODIGO WAVES ART", header.getX() + 27, header.getY() + 7,
               245, 25, juce::Justification::centredLeft);
    g.setColour(muted);
    g.setFont(juce::Font(juce::FontOptions(9.5f, juce::Font::bold)));
    g.drawText("PRO AUDIO WORKSTATION  /  PRODUCTION", header.getX() + 28,
               header.getY() + 33, 300, 15, juce::Justification::centredLeft);

// Menus peints desactives pour eviter le doublon avec la barre superieure
#if 0
    const juce::StringArray menus {
        "FICHIER", "EDITION", "PROJET", "PISTE", "REGION", "AUDIO", "MIDI",
        "TRANSPORT", "MIXAGE", "PLUGINS", "AFFICHAGE", "FENETRE", "AIDE"
    };
#endif

    // Menus desactives : la barre superieure gere deja les menus.
    menuRects.clearQuick();

    auto transport = getTransportBounds();
    drawPanel(g, transport, "TRANSPORT  /  SESSION CONTROL",
              surface, border, muted);
    g.setColour(muted);
    g.setFont(juce::Font(juce::FontOptions(9.0f)));
    g.drawText("POS : " + juce::String(playbackSeconds, 1) + "s" + (isRecordingState ? " [REC]" : ""), transport.getRight() - 340, transport.getY() + 12,
               65, 14, juce::Justification::centredLeft);
    g.drawText("TEMPO : " + juce::String(juce::roundToInt(tempoBpm)) + " BPM", transport.getRight() - 245, transport.getY() + 12,
               55, 14, juce::Justification::centredLeft);
    g.drawText("MOTEUR : WASAPI 48kHz", transport.getRight() - 145, transport.getY() + 12,
               120, 14, juce::Justification::centredLeft);

    auto browser = getBrowserBounds();
    drawPanel(g, browser, "EQ / CHANNEL STRIP / VST", surface, border, muted);
    // Browser : liste unique (categories) dessinee plus bas

    // Ligne de separation discrete au-dessus du Mixer
    auto mixerBoundsForSep = getMixerBounds();
    g.setColour(juce::Colour(0xff263042));
    g.drawHorizontalLine(mixerBoundsForSep.getY() - 3, 10.0f, (float)getWidth() - 10.0f);

    const juce::StringArray trackNames { "DRUMS", "BASS", "MUSIC", "VOCAL", "MASTER" };
    const juce::StringArray trackFormats { "Stereo Bus 1", "Mono Sub", "Stereo Stems", "Mono Lead", "2-Bus Out" };
    const juce::StringArray trackInputs { "In 1-2", "In 3 (DI)", "In 5-6", "Mic In 1", "Mix Bus" };
    const juce::StringArray trackOutputs { "Stereo Out", "Drum/Bass", "Stereo Out", "Vox Bus", "Main Out" };
    const juce::StringArray trackDbVals { "-1.9 dB", "-2.4 dB", "-1.8 dB", "+0.0 dB", "-1.4 dB" };
    const float trackPanNorm[] { 0.0f, -0.35f, 0.45f, 0.0f, 0.0f };
    const juce::StringArray trackPanText { "C", "35% L", "45% R", "C", "L-C-R" };
    const juce::Colour laneColours[] {
        juce::Colour(0xff1e4352), juce::Colour(0xff4a381d),
        juce::Colour(0xff234537), juce::Colour(0xff4e2938),
        juce::Colour(0xff3B82F6)
    };

    const int selIdx = juce::jlimit(0, 4, selectedTrack);

    // LIBRARY : recherche + categories + liste
    auto browserBounds = getBrowserBounds();
    const int libX = browserBounds.getX() + 8;
    const int libW = juce::jmax(40, browserBounds.getWidth() - 16);
    int ly = browserBounds.getY() + 28;

    auto searchBox = juce::Rectangle<int>(libX, ly, libW, 20);
    g.setColour(juce::Colour(0xff0B0D12));
    g.fillRoundedRectangle(searchBox.toFloat(), 4.0f);
    g.setColour(juce::Colour(0xff334155));
    g.drawRoundedRectangle(searchBox.toFloat(), 4.0f, 1.0f);
    g.setColour(juce::Colour(0xff94A3B8));
    g.setFont(juce::Font(juce::FontOptions(8.5f)));
    g.drawFittedText("Rechercher...", searchBox.reduced(7, 0), juce::Justification::centredLeft, 1);
    ly += 26;

    g.setColour(juce::Colour(0xffcbd5e1));
    g.setFont(juce::Font(juce::FontOptions(8.5f, juce::Font::bold)));
    g.drawFittedText("CATEGORIES", libX, ly, libW, 14, juce::Justification::centredLeft, 1);
    ly += 17;

    const juce::StringArray libCats { "Instruments", "Effets", "Boucles", "Prereglages" };
    for (int cIdx = 0; cIdx < libCats.size(); ++cIdx)
    {
        if (ly + 20 > browserBounds.getBottom() - 60) break;
        auto catRow = juce::Rectangle<int>(libX, ly, libW, 19);
        categoryRects.add(catRow);
        g.setColour(cIdx == selectedBrowserIndex ? juce::Colour(0xff1b2434) : juce::Colour(0xff11151C));
        g.fillRoundedRectangle(catRow.toFloat(), 3.5f);
        g.setColour(cIdx == selectedBrowserIndex ? juce::Colour(0xff3B82F6) : juce::Colour(0xff263042));
        g.drawRoundedRectangle(catRow.toFloat(), 3.5f, 1.0f);
        g.setColour(juce::Colour(0xfff1f5f9));
        g.setFont(juce::Font(juce::FontOptions(8.5f, juce::Font::bold)));
        g.drawFittedText(libCats[cIdx], catRow.reduced(7, 0), juce::Justification::centredLeft, 1);
        ly += 22;
    }

    if (ly + 14 < browserBounds.getBottom() - 8)
    {
        auto itemsBox = juce::Rectangle<int>(libX, ly + 4, libW, juce::jmax(24, browserBounds.getBottom() - ly - 12));
        g.setColour(juce::Colour(0xff0B0D12));
        g.fillRoundedRectangle(itemsBox.toFloat(), 4.0f);
        g.setColour(border);
        g.drawRoundedRectangle(itemsBox.toFloat(), 4.0f, 1.0f);
        g.setColour(juce::Colour(0xff94A3B8));
        g.setFont(juce::Font(juce::FontOptions(8.0f)));
        g.drawFittedText(libCats[juce::jlimit(0, libCats.size() - 1, selectedBrowserIndex)] + " : aucun element charge", itemsBox.reduced(6, 4), juce::Justification::centred, 2);
    }

    // INSPECTOR : sections Track, Channel Strip, Sends, Automation
    auto inspector = getInspectorBounds();
    drawPanel(g, inspector, "INSPECTOR  /  CHANNEL", surface, border, muted);
    const int insX = inspector.getX() + 8;
    const int insW = juce::jmax(50, inspector.getWidth() - 16);

    auto selBanner = juce::Rectangle<int>(insX, inspector.getY() + 26, insW, 18);
    g.setColour(juce::Colour(0xff1e293b));
    g.fillRoundedRectangle(selBanner.toFloat(), 3.5f);
    g.setColour(juce::Colour(0xffF59E0B));
    g.fillRect(selBanner.getX(), selBanner.getY(), 3, selBanner.getHeight());
    g.setColour(text);
    g.setFont(juce::Font(juce::FontOptions(8.5f, juce::Font::bold)));
    g.drawFittedText("SELECTION : " + trackNames[selIdx], selBanner.getX() + 7, selBanner.getY(),
                     selBanner.getWidth() - 10, selBanner.getHeight(), juce::Justification::centredLeft, 1);

    int iy = inspector.getY() + 48;
    auto drawSectionHeader = [&](const juce::String& secTitle) {
        if (iy + 15 >= inspector.getBottom() - 22) return false;
        g.setColour(juce::Colour(0xff151c28));
        g.fillRect(insX, iy, insW, 14);
        g.setColour(juce::Colour(0xff93c5fd));
        g.setFont(juce::Font(juce::FontOptions(8.0f, juce::Font::bold)));
        g.drawFittedText(secTitle, insX + 5, iy, insW - 8, 14, juce::Justification::centredLeft, 1);
        iy += 16;
        return true;
    };

    auto drawKvRow = [&](const juce::String& k, const juce::String& v, juce::Colour valCol) {
        if (iy + 14 >= inspector.getBottom() - 22) return false;
        const int kw = juce::jmin(52, insW / 2);
        g.setColour(juce::Colour(0xffcbd5e1));
        g.setFont(juce::Font(juce::FontOptions(8.0f)));
        g.drawFittedText(k, insX + 2, iy, kw, 13, juce::Justification::centredLeft, 1);
        g.setColour(valCol);
        g.setFont(juce::Font(juce::FontOptions(8.0f, juce::Font::bold)));
        g.drawFittedText(v, insX + kw + 2, iy, juce::jmax(20, insW - kw - 4), 13, juce::Justification::centredRight, 1);
        g.setColour(border.withAlpha(0.55f));
        g.drawHorizontalLine(iy + 14, (float)insX, (float)(insX + insW));
        iy += 16;
        return true;
    };

    if (drawSectionHeader("TRACK")) {
        drawKvRow("Name", trackNames[selIdx], text);
        drawKvRow("Format", trackFormats[selIdx], juce::Colour(0xffe2e8f0));
        drawKvRow("I/O", trackInputs[selIdx] + " > " + trackOutputs[selIdx], juce::Colour(0xffe2e8f0));
    }
    if (drawSectionHeader("CHANNEL STRIP")) {
        drawKvRow("Gain", trackGainLabels[selIdx], juce::Colour(0xffF59E0B));
        drawKvRow("Pan", trackPanText[selIdx], juce::Colour(0xffe2e8f0));
        drawKvRow("Inserts", dynamicSlotNames[selIdx][0].isNotEmpty() ? dynamicSlotNames[selIdx][0] : "Aucun VST", juce::Colour(0xff38bdf8));
    }
    if (drawSectionHeader("DEPARTS & AUTOMATION")) {
        drawKvRow("Sends", "Bus A -12dB", juce::Colour(0xffe2e8f0));
        drawKvRow("Autom.", "Read / Touch", juce::Colour(0xff4ade80));
    }

    // ARRANGEMENT / TIMELINE avec regle, playhead et message discret
    auto arrangement = getArrangementBounds();
    drawPanel(g, arrangement, "ARRANGEMENT  /  TIMELINE", surface, border, muted);
    // ODIGO_PHASE1 : 64 mesures par page ; la page suit le temps reel
    const double windowSecT = 256.0 * 60.0 / juce::jmax(40.0, tempoBpm);
    const int timelinePage = juce::jmax(0, (int) std::floor(playbackSeconds / windowSecT));
    // ODIGO_LOOP_4BEATS_DRAW + ODIGO_RULER_ALIGN_TRACKS
    auto ruler = arrangement.reduced(8); ruler.setLeft(arrangement.getX() + 248); /* mesure 1 = bord droit du panneau des pistes */ ruler.setRight(arrangement.getRight() - 24);
    ruler.removeFromTop(24);
    ruler = ruler.removeFromTop(20);
    const int rulerOffsetX = 0;
    if (ruler.getWidth() > rulerOffsetX + 40)
        ruler.removeFromLeft(rulerOffsetX);
    rulerRect = ruler;
    timelineRect = arrangement;
    g.setColour(juce::Colour(0xff0B0D12));
    g.fillRect(ruler);
    g.setColour(juce::Colour(0xffcbd5e1));
    g.setFont(juce::Font(juce::FontOptions(8.5f, juce::Font::bold)));
    for (int i = 0; i < 64; ++i)
    {
        const int x = ruler.getX() + i * ruler.getWidth() / 64;
        g.drawVerticalLine(x, (float)ruler.getY(), (float)ruler.getBottom());
        if (ruler.getWidth() >= 64 * 13 || i % 2 == 0) g.drawText(juce::String(timelinePage * 64 + i + 1), x + 2, ruler.getY() + 1, 24, 15, juce::Justification::centredLeft);
    }
    if (loopEnabled)
    {
        const double totalBeats = 64.0 * 4.0; // 16 mesures en 4/4 = 64 temps
        const double startNorm = juce::jlimit(0.0, 1.0, loopStartBeats / totalBeats);
        const double lenNorm   = juce::jlimit(0.01, 1.0 - startNorm, loopLengthBeats / totalBeats);
        const int lx = ruler.getX() + (int)std::round(ruler.getWidth() * startNorm);
        const int lw = juce::jmax(8, (int)std::round(ruler.getWidth() * lenNorm));
        loopRect = juce::Rectangle<int>(lx, ruler.getY(), lw, ruler.getHeight());
        g.setColour(accent.withAlpha(0.28f));
        g.fillRect(loopRect);
        g.setColour(accent);
        g.drawRect(loopRect, 1);
    }

    auto tracks = arrangement.reduced(8);
    tracks.removeFromTop(46);
    const int laneCount = 5;
    const int laneGap = 2;
    const int laneHeight = juce::jmax(34, (tracks.getHeight() - laneGap * (laneCount - 1)) / laneCount);

    for (int i = 0; i < laneCount; ++i)
    {
        const bool isSelected = (i == selIdx);
        auto lane = juce::Rectangle<int>(tracks.getX(), tracks.getY() + i * (laneHeight + laneGap),
                                         tracks.getWidth(), laneHeight);
        laneRects.add(lane);
        g.setColour(isSelected ? juce::Colour(0xff1e2738)
                               : (i % 2 == 0 ? juce::Colour(0xff0B0D12) : juce::Colour(0xff10141c)));
        g.fillRoundedRectangle(lane.toFloat(), 3.0f);

        if (isSelected)
        {
            g.setColour(juce::Colour(0xffF59E0B));
            g.fillRect(lane.getX(), lane.getY(), 4, lane.getHeight());
        }

        auto trackHeader = juce::Rectangle<int>(lane.getX() + 6, lane.getY() + 3, 108, lane.getHeight() - 6);
        g.setColour(isSelected ? juce::Colour(0xff263248) : juce::Colour(0xff161c24));
        g.fillRoundedRectangle(trackHeader.toFloat(), 3.5f);
        g.setColour(isSelected ? juce::Colour(0xffF59E0B) : border);
        g.drawRoundedRectangle(trackHeader.toFloat(), 3.5f, isSelected ? 1.5f : 1.0f);

        auto badge = juce::Rectangle<int>(trackHeader.getX() + 4, trackHeader.getY() + 3, trackHeader.getWidth() - 8, 14);
        g.setColour(laneColours[i]);
        g.fillRoundedRectangle(badge.toFloat(), 2.5f);
        g.setColour(text);
        g.setFont(juce::Font(juce::FontOptions(8.5f, juce::Font::bold)));
        g.drawFittedText(trackNames[i], badge, juce::Justification::centred, 1);

        g.setColour(juce::Colour(0xffcbd5e1));
        g.setFont(juce::Font(juce::FontOptions(7.0f)));
        g.drawFittedText(trackFormats[i], trackHeader.getX() + 4, badge.getBottom() + 1,
                         trackHeader.getWidth() - 8, 11, juce::Justification::centred, 1);
        // laneHeaderControls : M / S / R / I + niveau (lecture + micro) + pan dans l'en-tete de piste
        {
            const int ctrlY = lane.getY() + lane.getHeight() - 24;
            const int ctrlX = lane.getX() + 6;
            const int bw = 18, bh = 16, gapB = 3;
            const char* tags[4] { "M", "S", "R", "I" };
            const bool isTargetTrack = (i == juce::jlimit(0, 4, audioTrackIndex));
            const bool activeFlags[4] {
                trackMuted[i],
                trackSolo[i],
                trackRecArmed[i],
                isTargetTrack
            };
            for (int b = 0; b < 4; ++b)
            {
                auto brInt = juce::Rectangle<int>(ctrlX + b * (bw + gapB), ctrlY, bw, bh);
                if (b == 0) mRects[i] = brInt;
                else if (b == 1) sRects[i] = brInt;
                else if (b == 2) rRects[i] = brInt;
                else iRects[i] = brInt;
                auto br = brInt.toFloat();
                g.setColour(activeFlags[b] ? (b == 2 ? juce::Colour(0xffc0392b) : accent) : background);
                g.fillRoundedRectangle(br, 2.5f);
                g.setColour(activeFlags[b] ? accent : border);
                g.drawRoundedRectangle(br, 2.5f, 1.0f);
                g.setColour(activeFlags[b] ? text : muted);
                g.setFont(juce::Font(juce::FontOptions(8.5f, juce::Font::bold)));
                g.drawText(tags[b], br, juce::Justification::centred);
            }

            const int barX = ctrlX + 4 * (bw + gapB) + 8;
            const int barW = juce::jmax(24, lane.getRight() - barX - 24);
            auto barBg = juce::Rectangle<int>(barX, ctrlY + 3, barW, 10).toFloat();
            g.setColour(background);
            g.fillRoundedRectangle(barBg, 3.0f);
            g.setColour(border);
            g.drawRoundedRectangle(barBg, 3.0f, 1.0f);

            const bool engineActive = (isPlayingState || isRecordingState); const float activeSignal = (engineActive && isTargetTrack) ? juce::jmax(isPlayingState ? playbackLevel : 0.0f, isRecordingState ? inputLevel : 0.0f) : 0.0f;
            const float tLvl = (!trackMuted[i] && activeSignal > 0.01f) ? juce::jlimit(0.05f, 1.0f, activeSignal) : 0.0f;
            if (tLvl > 0.01f)
            {
                auto fillR = barBg.reduced(1.5f);
                fillR.setWidth(fillR.getWidth() * tLvl);
                g.setColour(inputLevel > 0.05f && isTargetTrack ? accent : juce::Colour(0xff2ecc71));
                g.fillRoundedRectangle(fillR, 2.0f);
            }

            auto knobR = juce::Rectangle<int>(lane.getRight() - 18, ctrlY + 1, 14, 14).toFloat();
            g.setColour(surfaceRaised);
            g.fillEllipse(knobR);
            g.setColour(muted);
            g.drawEllipse(knobR, 1.0f);
            g.setColour(accent);
            g.drawLine(knobR.getCentreX(), knobR.getCentreY(), knobR.getCentreX(), knobR.getY() + 2.0f, 1.5f);
        }

        auto regionArea = juce::Rectangle<int>(ruler.getX(), lane.getY() + 4, juce::jmax(20, ruler.getWidth()), lane.getHeight() - 8);
        g.setColour(juce::Colour(0xff1b2230).withAlpha(0.55f));
        g.drawHorizontalLine(regionArea.getCentreY(), (float)regionArea.getX(), (float)regionArea.getRight());
        g.setColour(juce::Colour(0xff94A3B8).withAlpha(0.65f));
        g.setFont(juce::Font(juce::FontOptions(7.5f)));
        const bool hasRecordedClip =
            (i == recordedClipTrack && recordedClipName.isNotEmpty());
        const bool hasLoadedClip =
            (i == juce::jlimit(0, 4, audioTrackIndex) && loadedClipName.isNotEmpty());

        const bool isLiveRecLane = (isRecordingState && i == liveRecTrackIndex);
        if (hasRecordedClip || hasLoadedClip || isLiveRecLane)
        {
            const bool isArmedRecLane = isLiveRecLane;
            const auto clipLabel = hasRecordedClip ? recordedClipName : (isArmedRecLane ? ("REC VOCAL - " + trackNames[i]) : loadedClipName);
            auto clipBox = regionArea.reduced(3, 3);
            const int clipFullW = clipBox.getWidth();
            if (isLiveRecLane && !hasRecordedClip)
                clipBox.setWidth(juce::jmax(4, (int)std::round(clipFullW * juce::jlimit(0.0f, 1.0f, playbackProgress))));   // la region grandit en direct
            else
            {
                const double clipSec = hasRecordedClip ? recordedClipSeconds : loadedClipSeconds;   // largeur = duree reelle
                if (clipSec > 0.05)
                    clipBox.setWidth(juce::jmax(24, (int)std::round(clipFullW * juce::jmin(1.0, clipSec / windowSecT))));
            }
            g.setColour(laneColours[i].brighter(0.25f).withAlpha(0.75f));
            g.fillRoundedRectangle(clipBox.toFloat(), 3.5f);
            g.setColour(laneColours[i].brighter(0.65f));
            g.drawRoundedRectangle(clipBox.toFloat(), 3.5f, 1.2f);
            g.setColour(text);
            g.setFont(juce::Font(juce::FontOptions(8.0f, juce::Font::bold)));
            g.drawFittedText(clipLabel, clipBox.reduced(8, 0),
                             juce::Justification::centredLeft, 1);

            // ODIGO_PHASE1 : onde en direct (60 pics/s) pendant l'enregistrement
            if (isLiveRecLane && !hasRecordedClip && liveWaveformPeaks.size() > 0)
            {
                const int total = liveWaveformPeaks.size();
                const int ppp = juce::jmax(1, (int)std::round(windowSecT * 60.0));
                const float midY = (float)clipBox.getCentreY();
                const float halfH = (float)clipBox.getHeight() * 0.42f;
                g.setColour(juce::Colours::white.withAlpha(0.85f));
                for (int px = 0; px < clipBox.getWidth(); ++px)
                {
                    const int p0 = (int)((double)px * ppp / (double)juce::jmax(1, clipFullW));
                    const int p1 = juce::jmax(p0 + 1, (int)((double)(px + 1) * ppp / (double)juce::jmax(1, clipFullW)));
                    float amp = 0.0f;
                    for (int k = p0; k < juce::jmin(p1, total); ++k)
                        amp = juce::jmax(amp, liveWaveformPeaks[k]);
                    const float h = juce::jmax(1.0f, amp * halfH);
                    g.fillRect((float)(clipBox.getX() + px), midY - h, 1.0f, h * 2.0f);
                }
            }
        }
        else
        {
            g.drawFittedText("Deposez des regions audio ou MIDI ici",
                             regionArea, juce::Justification::centred, 1);
        }
    }

    // Playhead visible sur la Timeline
    const int trackStartX = ruler.getX();
    const int trackSpanW = juce::jmax(20, ruler.getWidth());
const float clampedProg = juce::jlimit(0.0f, 1.0f, playbackProgress);
const int playheadX = trackStartX + (int)std::round(trackSpanW * clampedProg);
    g.setColour(juce::Colour(0xffef4444));
    g.drawVerticalLine(playheadX, (float)ruler.getY(), (float)tracks.getBottom());
    g.fillRect(playheadX - 4, ruler.getY(), 9, 6);

    // ODIGO_PHASE1 : decompte visuel + chrono d'enregistrement
    if (countdownDisplay > 0)
    {
        auto box = tracks.withSizeKeepingCentre(150, 130);
        g.setColour(juce::Colour(0xdd000000));
        g.fillRoundedRectangle(box.toFloat(), 14.0f);
        g.setColour(juce::Colour(0xffef4444));
        g.setFont(juce::Font(juce::FontOptions(78.0f, juce::Font::bold)));
        g.drawText(juce::String(countdownDisplay), box, juce::Justification::centred);
    }
    if (isRecordingState)
    {
        const int mm = (int)(playbackSeconds / 60.0);
        const double ss = playbackSeconds - 60.0 * mm;
        auto tag = juce::Rectangle<int>(tracks.getRight() - 170, tracks.getY() + 4, 164, 22);
        g.setColour(juce::Colour(0xcc000000));
        g.fillRoundedRectangle(tag.toFloat(), 6.0f);
        g.setColour(juce::Colour(0xffef4444));
        g.fillEllipse((float)tag.getX() + 8.0f, (float)tag.getCentreY() - 5.0f, 10.0f, 10.0f);
        g.setColour(juce::Colours::white);
        g.setFont(juce::Font(juce::FontOptions(13.0f, juce::Font::bold)));
        g.drawText("REC  " + juce::String::formatted("%02d:%04.1f", mm, ss),
                   tag.withTrimmedLeft(24), juce::Justification::centredLeft);
    }

        // CONSOLE PRO : 3 tranches EQ/Fader/Meter + colonne VST (OUVRIR) + bloc MASTER (VU/LUFS/Fader/Spectrum)
    auto mixer = getMixerBounds();
    drawPanel(g, mixer, "CONSOLE  /  EQ & MIXER  /  VST RACK  /  MASTER", surface, border, muted);

    auto area = mixer.reduced(8, 6);
    area.removeFromTop(20);

    if (area.getWidth() > 260 && area.getHeight() > 110)
    {
        const int colGap = 6;
        const int masterW = juce::jlimit(215, 310, (int)std::round(area.getWidth() * 0.27f));
        const int vstW    = juce::jlimit(190, 290, (int)std::round(area.getWidth() * 0.25f));
        const int chAreaW = juce::jmax(180, area.getWidth() - masterW - vstW - colGap * 2);
        const int chW     = juce::jmax(54, (chAreaW - colGap * 2) / 3);

        const juce::StringArray chTitles { "INSTRUMENTAL", "VOCAL", "FX BUS" };

        for (int c = 0; c < 3; ++c)
        {
            auto chBox = juce::Rectangle<int>(area.getX() + c * (chW + colGap), area.getY(), chW, area.getHeight());
            proChRects[c] = chBox;
            const bool isSel = (selectedConsoleChannel == c);

            g.setColour(isSel ? juce::Colour(0xff1d232c) : juce::Colour(0xff14181f));
            g.fillRoundedRectangle(chBox.toFloat(), 5.0f);
            g.setColour(isSel ? juce::Colour(0xfff59e0b) : border);
            g.drawRoundedRectangle(chBox.toFloat(), 5.0f, isSel ? 1.5f : 1.0f);

            g.setColour(juce::Colour(0xfff8fafc));
            g.setFont(juce::Font(juce::FontOptions(8.0f).withStyle("Bold")));
            g.drawFittedText(chTitles[c], chBox.getX() + 4, chBox.getY() + 3, chBox.getWidth() - 8, 12, juce::Justification::centred, 1);

            // Potards HI / MID / LO
            const int knobY = chBox.getY() + 18;
            const int kSize = juce::jmin(18, (chBox.getWidth() - 16) / 3);
            const float eqVals[3] { consoleEqHi[c], consoleEqMid[c], consoleEqLo[c] };
            const char* eqNames[3] { "HI", "MID", "LO" };

            for (int k = 0; k < 3; ++k)
            {
                const int kx = chBox.getX() + 6 + k * ((chBox.getWidth() - 12) / 3) + (((chBox.getWidth() - 12) / 3) - kSize) / 2;
                auto kr = juce::Rectangle<float>((float)kx, (float)knobY, (float)kSize, (float)kSize);
                g.setColour(juce::Colour(0xff252c37));
                g.fillEllipse(kr);
                g.setColour(juce::Colour(0xff94a3b8));
                g.drawEllipse(kr, 1.0f);

                const float angle = juce::jmap(juce::jlimit(-12.0f, 12.0f, eqVals[k]), -12.0f, 12.0f, -2.2f, 2.2f);
                const float rad = angle - juce::MathConstants<float>::halfPi;
                g.setColour(juce::Colour(0xfff59e0b));
                g.drawLine(kr.getCentreX(), kr.getCentreY(),
                           kr.getCentreX() + std::cos(rad) * (kSize * 0.42f),
                           kr.getCentreY() + std::sin(rad) * (kSize * 0.42f), 1.6f);

                g.setColour(muted);
                g.setFont(juce::Font(juce::FontOptions(6.5f).withStyle("Bold")));
                g.drawText(eqNames[k], kx - 4, knobY + kSize, kSize + 8, 8, juce::Justification::centred);
                g.setColour(juce::Colour(0xfffbbf24));
                g.drawText(juce::String(eqVals[k], 1), kx - 5, knobY + kSize + 7, kSize + 10, 8, juce::Justification::centred);
            }

            // Boutons REC / S / M / FX
            const int bRowY = knobY + kSize + 17;
            const int bW = juce::jmax(10, (chBox.getWidth() - 14) / 4);
            const char* bLbl[4] { "R", "S", "M", "FX" };
            const bool bAct[4] {
                trackRecArmed[c == 1 ? 3 : c],
                trackSolo[c == 1 ? 3 : c],
                trackMuted[c == 1 ? 3 : c],
                isSel
            };
            for (int b = 0; b < 4; ++b)
            {
                auto br = juce::Rectangle<float>((float)(chBox.getX() + 4 + b * (bW + 2)), (float)bRowY, (float)bW, 13.0f);
                g.setColour(bAct[b] ? (b == 0 ? juce::Colour(0xffea580c) : (b == 3 ? juce::Colour(0xfff59e0b) : juce::Colour(0xff2563eb)))
                                   : juce::Colour(0xff232933));
                g.fillRoundedRectangle(br, 2.5f);
                g.setColour(bAct[b] ? juce::Colours::white : muted);
                g.setFont(juce::Font(juce::FontOptions(6.8f).withStyle("Bold")));
                g.drawText(bLbl[b], br, juce::Justification::centred);
            }

            // Fader + VU-metre L / R
            const int fTop = bRowY + 18;
            const int fBot = juce::jmax(fTop + 26, chBox.getBottom() - 16);
            const int fH   = fBot - fTop;
            const int fX   = chBox.getX() + chBox.getWidth() / 3 - 4;
            proFaderRects[c] = juce::Rectangle<int>(fX - 10, fTop, 22, fH);

            g.setColour(juce::Colour(0xff0b0e13));
            g.fillRect(fX - 1, fTop, 3, fH);
            const float fNorm = juce::jlimit(0.0f, 1.0f, consoleFaderNorm[c]);
            const int capY = fBot - (int)std::round(fH * fNorm);
            g.setColour(juce::Colour(0xfff59e0b));
            g.drawLine((float)(fX - 1), (float)fBot, (float)(fX - 1), (float)capY, 2.0f);
            g.setColour(juce::Colour(0xff3b4352));
            g.fillRoundedRectangle((float)(fX - 8), (float)capY - 5.0f, 16.0f, 10.0f, 2.0f);
            g.setColour(juce::Colour(0xfffbbf24));
            g.fillRect((float)(fX - 6), (float)capY - 1.0f, 12.0f, 2.0f);

            // Vumetres L et R
            const int mLeftX = chBox.getX() + (chBox.getWidth() * 2) / 3 - 4;
            const int mW = 4;
            for (int lr = 0; lr < 2; ++lr)
            {
                const int mx = mLeftX + lr * (mW + 2);
                g.setColour(juce::Colour(0xff0b0e13));
                g.fillRect(mx, fTop, mW, fH);
                const float lvl = juce::jlimit(0.0f, 1.0f, lr == 0 ? consoleMeterL[c] : consoleMeterR[c]);
                const int actH = (int)std::round(fH * lvl);
                if (actH > 0)
                {
                    g.setColour(lvl > 0.85f ? juce::Colour(0xffef4444) : (lvl > 0.65f ? juce::Colour(0xfff59e0b) : juce::Colour(0xff22c55e)));
                    g.fillRect(mx, fBot - actH, mW, actH);
                }
            }

            // Valeur dB en bas de tranche
            const float dbVal = (fNorm <= 0.001f) ? -60.0f : juce::jmap(fNorm, 0.0f, 1.0f, -48.0f, 6.0f);
            g.setColour(juce::Colour(0xfffbbf24));
            g.setFont(juce::Font(juce::FontOptions(7.5f).withStyle("Bold")));
            g.drawText((dbVal > 0.0f ? "+" : "") + juce::String(dbVal, 1) + " dB",
                       chBox.getX() + 2, chBox.getBottom() - 14, chBox.getWidth() - 4, 12, juce::Justification::centred);
        }

        // Colonne centrale : Liste VST3 avec bouton OUVRIR
        auto vstBox = juce::Rectangle<int>(area.getX() + chW * 3 + colGap * 3, area.getY(), vstW, area.getHeight());
        g.setColour(juce::Colour(0xff14181f));
        g.fillRoundedRectangle(vstBox.toFloat(), 5.0f);
        g.setColour(border);
        g.drawRoundedRectangle(vstBox.toFloat(), 5.0f, 1.0f);

        const juce::StringArray defaultNames {
            "Vital", "Surge XT", "LABS", "TDR Nova",
            "Valhalla Supermassive", "Dragonfly Reverb", "Youlean Loudness Meter", "+ Ajouter un plugin..."
        };
        const juce::StringArray defaultMeta {
            "VST3 · Synth", "VST3 · Synth", "VST3 · Instrument", "VST3 · EQ dynamique",
            "VST3 · Reverb / Delay", "VST3 · Reverb", "VST3 · Analyse", "Scan automatique"
        };

        auto listArea = vstBox.reduced(5, 5);
        const int rowGap = 2;
        const int rowH = juce::jmax(14, (listArea.getHeight() - rowGap * 7) / 8);

        for (int r = 0; r < 8; ++r)
        {
            auto rr = juce::Rectangle<int>(listArea.getX(), listArea.getY() + r * (rowH + rowGap), listArea.getWidth(), rowH);
            g.setColour(r == 7 ? juce::Colour(0xff231e14) : juce::Colour(0xff1a1f28));
            g.fillRoundedRectangle(rr.toFloat(), 3.0f);
            g.setColour(r == 7 ? juce::Colour(0xfff59e0b).withAlpha(0.6f) : juce::Colour(0xff2b3340));
            g.drawRoundedRectangle(rr.toFloat(), 3.0f, 1.0f);

            const juce::String pTitle = (r < proPluginNames.size() && proPluginNames[r].isNotEmpty())
                                         ? proPluginNames[r] : defaultNames[r];
            const juce::String pSub   = (r < proPluginMeta.size() && proPluginMeta[r].isNotEmpty())
                                         ? proPluginMeta[r] : defaultMeta[r];

            // Pastille gauche
            g.setColour(r == 7 ? juce::Colour(0xfff59e0b) : juce::Colour(0xff38bdf8));
            g.fillEllipse((float)rr.getX() + 6.0f, (float)rr.getCentreY() - 3.0f, 6.0f, 6.0f);

            const int btnW = juce::jmin(44, rr.getWidth() / 4);
            auto openBtn = juce::Rectangle<int>(rr.getRight() - btnW - 4, rr.getY() + 2, btnW, juce::jmax(10, rr.getHeight() - 4));
            proOpenBtnRects[r] = openBtn;

            g.setColour(juce::Colour(0xff2a313d));
            g.fillRoundedRectangle(openBtn.toFloat(), 2.5f);
            g.setColour(juce::Colour(0xffe2e8f0));
            g.setFont(juce::Font(juce::FontOptions(6.5f).withStyle("Bold")));
            g.drawText("OUVRIR", openBtn, juce::Justification::centred);

            const int textW = juce::jmax(20, openBtn.getX() - (rr.getX() + 16));
            g.setColour(r == 7 ? juce::Colour(0xfffbbf24) : juce::Colour(0xfff1f5f9));
            g.setFont(juce::Font(juce::FontOptions(7.5f).withStyle("Bold")));
            g.drawFittedText(juce::String(r + 1) + " " + pTitle, rr.getX() + 16, rr.getY() + 1, textW, juce::jmax(8, rowH / 2), juce::Justification::centredLeft, 1);

            if (rowH >= 20)
            {
                g.setColour(muted);
                g.setFont(juce::Font(juce::FontOptions(6.2f)));
                g.drawFittedText(pSub, rr.getX() + 16, rr.getY() + rowH / 2, textW, rowH / 2 - 1, juce::Justification::centredLeft, 1);
            }
        }

        // Bloc droit : MASTER (VU LEFT/RIGHT, LUFS, MONO/DIM/LIMIT, Fader + Meter, SPECTRUM)
        auto masterBox = juce::Rectangle<int>(vstBox.getRight() + colGap, area.getY(), masterW, area.getHeight());
        g.setColour(juce::Colour(0xff14181f));
        g.fillRoundedRectangle(masterBox.toFloat(), 5.0f);
        g.setColour(border);
        g.drawRoundedRectangle(masterBox.toFloat(), 5.0f, 1.0f);

        g.setColour(juce::Colour(0xfff8fafc));
        g.setFont(juce::Font(juce::FontOptions(8.0f).withStyle("Bold")));
        g.drawText("MASTER", masterBox.getX() + 6, masterBox.getY() + 3, 60, 12, juce::Justification::centredLeft);

        // Cadrans VU + LUFS en haut du Master
        const int vuH = juce::jmin(42, juce::jmax(26, masterBox.getHeight() / 4));
        const int vuY = masterBox.getY() + 16;
        const int lufsW = juce::jmax(58, masterBox.getWidth() / 3);
        const int vuPairW = juce::jmax(80, masterBox.getWidth() - lufsW - 18);
        const int singleVuW = (vuPairW - 4) / 2;

        for (int v = 0; v < 2; ++v)
        {
            auto vr = juce::Rectangle<int>(masterBox.getX() + 6 + v * (singleVuW + 4), vuY, singleVuW, vuH);
            g.setColour(juce::Colour(0xffe9dec2));
            g.fillRoundedRectangle(vr.toFloat(), 3.0f);
            g.setColour(juce::Colour(0xff292524));
            g.setFont(juce::Font(juce::FontOptions(6.5f).withStyle("Bold")));
            g.drawText(v == 0 ? "VU L" : "VU R", vr.getX(), vr.getY() + 1, vr.getWidth(), 8, juce::Justification::centred);

            const float needleLvl = juce::jlimit(0.0f, 1.0f, v == 0 ? consoleMeterL[3] : consoleMeterR[3]);
            const float ang = juce::jmap(needleLvl, 0.0f, 1.0f, -0.75f, 0.75f) - juce::MathConstants<float>::halfPi;
            const float cx = static_cast<float>(vr.getCentreX());
            const float cy = static_cast<float>(vr.getBottom()) - 4.0f;
            g.setColour(needleLvl > 0.85f ? juce::Colour(0xffdc2626) : juce::Colour(0xff1c1917));
            g.drawLine(cx, cy, cx + std::cos(ang) * (vr.getHeight() * 0.65f), cy + std::sin(ang) * (vr.getHeight() * 0.65f), 1.4f);
        }

        auto lufsBox = juce::Rectangle<int>(masterBox.getX() + 10 + vuPairW, vuY, lufsW, vuH);
        g.setColour(juce::Colour(0xff0b0e13));
        g.fillRoundedRectangle(lufsBox.toFloat(), 3.0f);
        g.setColour(juce::Colour(0xff2d3542));
        g.drawRoundedRectangle(lufsBox.toFloat(), 3.0f, 1.0f);
        g.setColour(juce::Colour(0xfff59e0b));
        g.setFont(juce::Font(juce::FontOptions(6.0f).withStyle("Bold")));
        g.drawText("LUFS", lufsBox.getX() + 3, lufsBox.getY() + 2, lufsBox.getWidth() - 6, 8, juce::Justification::centredLeft);
        g.setColour(juce::Colour(0xfffbbf24));
        g.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
        g.drawText(juce::String(integratedLufs, 1), lufsBox.getX() + 3, lufsBox.getY() + 11, lufsBox.getWidth() - 6, 16, juce::Justification::centredLeft);

        // Boutons MONO / DIM / LIMIT + Fader Master + Spectrum
        const int subTop = vuY + vuH + 6;
        const int subH   = juce::jmax(36, masterBox.getBottom() - subTop - 6);
        const int leftMasterW = juce::jmin(92, masterBox.getWidth() / 2);

        const int mbW = juce::jmax(22, (leftMasterW - 14) / 3);
        proMonoRect  = juce::Rectangle<int>(masterBox.getX() + 6, subTop, mbW, 13);
        proDimRect   = juce::Rectangle<int>(proMonoRect.getRight() + 2, subTop, mbW, 13);
        proLimitRect = juce::Rectangle<int>(proDimRect.getRight() + 2, subTop, mbW, 13);

        auto drawMFlag = [&](juce::Rectangle<int> r, const char* lbl, bool on, juce::Colour onCol) {
            g.setColour(on ? onCol : juce::Colour(0xff232933));
            g.fillRoundedRectangle(r.toFloat(), 2.5f);
            g.setColour(on ? juce::Colours::white : muted);
            g.setFont(juce::Font(juce::FontOptions(6.2f).withStyle("Bold")));
            g.drawText(lbl, r, juce::Justification::centred);
        };
        drawMFlag(proMonoRect,  "MONO",  consoleMono,  juce::Colour(0xff2563eb));
        drawMFlag(proDimRect,   "DIM",   consoleDim,   juce::Colour(0xffd97706));
        drawMFlag(proLimitRect, "LIMIT", consoleLimit, juce::Colour(0xfff59e0b));

        const int mfTop = subTop + 18;
        const int mfBot = juce::jmax(mfTop + 20, masterBox.getBottom() - 15);
        const int mfH   = mfBot - mfTop;
        const int mfX   = masterBox.getX() + 22;
        proMasterFaderRect = juce::Rectangle<int>(mfX - 10, mfTop, 22, mfH);

        g.setColour(juce::Colour(0xff0b0e13));
        g.fillRect(mfX - 1, mfTop, 3, mfH);
        const float mNorm = juce::jlimit(0.0f, 1.0f, consoleFaderNorm[3]);
        const int mCapY = mfBot - (int)std::round(mfH * mNorm);
        g.setColour(juce::Colour(0xfff59e0b));
        g.drawLine((float)(mfX - 1), (float)mfBot, (float)(mfX - 1), (float)mCapY, 2.0f);
        g.setColour(juce::Colour(0xff3b4352));
        g.fillRoundedRectangle((float)(mfX - 8), (float)mCapY - 5.0f, 16.0f, 10.0f, 2.0f);
        g.setColour(juce::Colour(0xfffbbf24));
        g.fillRect((float)(mfX - 6), (float)mCapY - 1.0f, 12.0f, 2.0f);

        // Vumetre Master L/R
        for (int lr = 0; lr < 2; ++lr)
        {
            const int mx = mfX + 18 + lr * 6;
            g.setColour(juce::Colour(0xff0b0e13));
            g.fillRect(mx, mfTop, 4, mfH);
            const float lvl = juce::jlimit(0.0f, 1.0f, lr == 0 ? consoleMeterL[3] : consoleMeterR[3]);
            const int actH = (int)std::round(mfH * lvl);
            if (actH > 0)
            {
                g.setColour(lvl > 0.85f ? juce::Colour(0xffef4444) : (lvl > 0.65f ? juce::Colour(0xfff59e0b) : juce::Colour(0xff22c55e)));
                g.fillRect(mx, mfBot - actH, 4, actH);
            }
        }

        const float mDb = (mNorm <= 0.001f) ? -60.0f : juce::jmap(mNorm, 0.0f, 1.0f, -48.0f, 6.0f);
        g.setColour(juce::Colour(0xfffbbf24));
        g.setFont(juce::Font(juce::FontOptions(7.5f).withStyle("Bold")));
        g.drawText((mDb > 0.0f ? "+" : "") + juce::String(mDb, 1) + " dB",
                   masterBox.getX() + 4, masterBox.getBottom() - 13, leftMasterW, 12, juce::Justification::centred);

        // Analyseur de spectre (SPECTRUM)
        auto specBox = juce::Rectangle<int>(masterBox.getX() + leftMasterW + 10, subTop + 14,
                                           juce::jmax(30, masterBox.getWidth() - leftMasterW - 16),
                                           juce::jmax(24, subH - 16));
        g.setColour(juce::Colour(0xff0b0e13));
        g.fillRoundedRectangle(specBox.toFloat(), 3.0f);
        g.setColour(juce::Colour(0xff2b3340));
        g.drawRoundedRectangle(specBox.toFloat(), 3.0f, 1.0f);
        g.setColour(muted);
        g.setFont(juce::Font(juce::FontOptions(6.2f).withStyle("Bold")));
        g.drawText("SPECTRUM", specBox.getX() + 4, specBox.getY() + 1, specBox.getWidth() - 8, 8, juce::Justification::centredLeft);

        const int bars = 18;
        const auto sInner = specBox.reduced(4, 10);
        const float bw = juce::jmax(2.0f, (sInner.getWidth() - (bars - 1) * 2.0f) / (float)bars);
        const float baseLvl = juce::jlimit(0.05f, 1.0f, consoleMeterL[3]);
        for (int b = 0; b < bars; ++b)
        {
            const float shape = 0.35f + 0.65f * std::sin(((float)b / (float)(bars - 1)) * juce::MathConstants<float>::pi);
            const float hFrac = juce::jlimit(0.08f, 1.0f, baseLvl * shape * (0.75f + 0.25f * std::cos((float)b * 0.9f)));
            const int bh = (int)std::round(sInner.getHeight() * hFrac);
            const float bx = sInner.getX() + b * (bw + 2.0f);
            g.setColour(hFrac > 0.80f ? juce::Colour(0xfff59e0b) : juce::Colour(0xff22c55e));
            g.fillRect(bx, (float)sInner.getBottom() - (float)bh, bw, (float)bh);
        }
    }
    auto status = getStatusBounds();
    g.setColour(juce::Colour(0xffcbd5e1));
    g.setFont(juce::Font(juce::FontOptions(8.5f)));
    g.drawFittedText("ODIGO WAVES ART  -  CONSOLE STUDIO FR  |  48 kHz / 24 BITS",
                     status.getX() + 4, status.getY(), status.getWidth() - 8,
                     status.getHeight(), juce::Justification::centredLeft, 1);}













namespace
{
    int rectIndexAt(const juce::Array<juce::Rectangle<int>>& rects, juce::Point<int> pt)
    {
        for (int i = 0; i < rects.size(); ++i)
            if (rects.getReference(i).contains(pt))
                return i;
        return -1;
    }
}

int ProductionStudioView::menuAt(juce::Point<int> pt) const     { return rectIndexAt(menuRects, pt); }
int ProductionStudioView::categoryAt(juce::Point<int> pt) const { return rectIndexAt(categoryRects, pt); }
int ProductionStudioView::laneAt(juce::Point<int> pt) const     { return rectIndexAt(laneRects, pt); }
int ProductionStudioView::stripAt(juce::Point<int> pt) const    { return rectIndexAt(stripRects, pt); }
int ProductionStudioView::muteAt(juce::Point<int> pt) const     { return rectIndexAt(muteRects, pt); }
int ProductionStudioView::soloAt(juce::Point<int> pt) const     { return rectIndexAt(soloRects, pt); }
int ProductionStudioView::recordAt(juce::Point<int> pt) const
{
    for (int i = 0; i < 5; ++i)
        if (rRects[i].contains(pt))
            return i;

    return -1;
}

juce::Rectangle<int> ProductionStudioView::menuScreenArea(int menuIndex) const
{
if (menuIndex >= 0 && menuIndex < menuRects.size())
    return localAreaToGlobal(menuRects.getReference(menuIndex));
return {};
}









