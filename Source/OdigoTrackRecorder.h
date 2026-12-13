#pragma once
#include <JuceHeader.h>
#include "OdigoUi.h"
#include <atomic>
#include <cmath>
#include <vector>

// ODIGO_PHASE1 : moteur d'enregistrement.
//  - le thread audio ne prend AUCUN verrou et n'alloue RIEN (plus de trous ni de clics dans le WAV)
//  - les echantillons partent directement sur le disque (ThreadedWriter : FIFO + thread dedie)
//  - les pics de l'onde en direct sont ecrits dans un tableau pre-alloue (60 pics / seconde)
namespace odigo
{
    class TrackRecorder final : public juce::ChangeBroadcaster
    {
    public:
        static constexpr int numTracks = 4;
        static constexpr int maxPeaks = 60 * 60 * 60;          // 1 heure de pics
        static constexpr double peaksPerSecond = 60.0;

        TrackRecorder()
        {
            peaks.assign((size_t) maxPeaks, 0.0f);
            writerThread.startThread();
        }

        ~TrackRecorder() override
        {
            recording.store(false);
            closeWriter();
            writerThread.stopThread(2000);
        }

        void prepare(double sr, int)
        {
            sampleRate.store(sr > 0.0 ? sr : 44100.0);
        }

        void setSelectedTrack(int t)
        {
            selectedTrack.store(juce::jlimit(0, numTracks - 1, t));
            sendChangeMessage();
        }

        int getSelectedTrack() const { return selectedTrack.load(); }
        bool isRecording() const { return recording.load(); }

        bool startRecording(int trackIndex = -1, juce::String* error = nullptr)
        {
            if (recording.load())
                return true;

            const int trk = trackIndex >= 0 ? juce::jlimit(0, numTracks - 1, trackIndex) : selectedTrack.load();
            selectedTrack.store(trk);

            auto dir = recordingsDir();
            dir.createDirectory();
            static const char* names[4] = { "DRUMS", "BASS", "MUSIC", "VOCAL" };
            const auto stamp = juce::Time::getCurrentTime().formatted("%Y%m%d_%H%M%S");
            currentFile = dir.getChildFile(juce::String("REC_") + names[trk] + "_" + stamp + ".wav");

            std::unique_ptr<juce::FileOutputStream> stream(currentFile.createOutputStream());
            if (stream == nullptr || ! stream->openedOk())
            {
                if (error != nullptr) *error = "Impossible de creer " + currentFile.getFullPathName();
                currentFile = juce::File();
                return false;
            }

            juce::WavAudioFormat wav;
            std::unique_ptr<juce::AudioFormatWriter> writer(wav.createWriterFor(stream.get(), sampleRate.load(), 2, 24, {}, 0));
            if (writer == nullptr)
            {
                if (error != nullptr) *error = "Format WAV 24 bits refuse";
                stream.reset();
                currentFile.deleteFile();
                currentFile = juce::File();
                return false;
            }
            stream.release();                                   // le writer en prend la propriete

            threadedWriter.reset(new juce::AudioFormatWriter::ThreadedWriter(writer.release(), writerThread, 1 << 18));

            recordedSamples.store(0);
            peakCount.store(0);
            maxPeakLin.store(0.0f);
            overruns.store(0);
            peakAccum = 0.0f;
            peakCounter = 0;

            activeWriter.store(threadedWriter.get());
            recording.store(true);
            sendChangeMessage();
            return true;
        }

        // Arrete et ferme le fichier. Retourne le WAV (File vide si rien n'a ete capture).
        juce::File stopRecording()
        {
            if (! recording.load())
                return {};

            recording.store(false);
            const auto f = closeWriter();
            sendChangeMessage();
            return f;
        }

        void toggleRecording(int trackIndex = -1, std::function<void(const juce::String&)> onMsg = nullptr)
        {
            if (! isRecording())
            {
                juce::String err;
                const bool ok = startRecording(trackIndex, &err);
                if (onMsg) onMsg(ok ? "REC ACTIF - PISTE " + juce::String(selectedTrack.load() + 1) : "ERREUR REC : " + err);
            }
            else
            {
                auto f = stopRecording();
                if (onMsg)
                    onMsg(f.existsAsFile() ? ("ENREGISTREMENT SAUVE : " + f.getFileName()) : "ENREGISTREMENT ARRETE");
            }
        }

        // Compatibilite (ancien point d'entree). La capture normale passe par captureInputBlock.
        void captureBlock(const juce::AudioBuffer<float>& buffer, int startSample, int numSamples)
        {
            if (buffer.getNumChannels() <= 0) return;
            const float* p[2] = { buffer.getReadPointer(0, startSample),
                                  buffer.getReadPointer(juce::jmin(1, buffer.getNumChannels() - 1), startSample) };
            captureInputBlock(p, 2, numSamples);
        }

        // Appele par le THREAD AUDIO : aucun verrou, aucune allocation.
        void captureInputBlock(const float* const* channels, int numChannels, int numSamples)
        {
            if (! recording.load() || channels == nullptr || numChannels <= 0 || numSamples <= 0)
                return;

            busy.fetch_add(1);

            auto* w = activeWriter.load();
            const float* ch0 = channels[0];

            if (recording.load() && w != nullptr && ch0 != nullptr)
            {
                const float* ch1 = (numChannels > 1 && channels[1] != nullptr) ? channels[1] : ch0;
                const float* data[2] = { ch0, ch1 };

                if (! w->write(data, numSamples))
                    overruns.fetch_add(1);

                const int hop = juce::jmax(64, (int) (sampleRate.load() / peaksPerSecond));
                float blockMax = 0.0f;
                int idx = peakCount.load(std::memory_order_relaxed);

                for (int i = 0; i < numSamples; ++i)
                {
                    const float mag = juce::jmax(std::abs(ch0[i]), std::abs(ch1[i]));
                    if (mag > peakAccum) peakAccum = mag;
                    if (mag > blockMax) blockMax = mag;

                    if (++peakCounter >= hop)
                    {
                        if (idx < maxPeaks)
                            peaks[(size_t) idx++] = juce::jmin(1.0f, peakAccum);
                        peakAccum = 0.0f;
                        peakCounter = 0;
                    }
                }

                peakCount.store(idx, std::memory_order_release);
                if (blockMax > maxPeakLin.load(std::memory_order_relaxed))
                    maxPeakLin.store(blockMax, std::memory_order_relaxed);

                recordedSamples.fetch_add(numSamples);
            }

            busy.fetch_sub(1);
        }

        void copyLivePeaks(std::vector<float>& dst) const
        {
            const int n = juce::jlimit(0, maxPeaks, peakCount.load(std::memory_order_acquire));
            dst.assign(peaks.begin(), peaks.begin() + n);
        }

        double getRecordedSeconds() const
        {
            const double sr = sampleRate.load();
            return sr > 0.0 ? (double) recordedSamples.load() / sr : 0.0;
        }

        float getMaxPeak() const { return maxPeakLin.load(); }
        int getOverruns() const { return overruns.load(); }

        static juce::File recordingsDir()
        {
            return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                       .getChildFile("OdigoWavesArt").getChildFile("Recordings");
        }

    private:
        juce::File closeWriter()
        {
            activeWriter.store(nullptr);
            for (int i = 0; i < 300 && busy.load() > 0; ++i)    // laisse finir le callback audio en cours
                juce::Thread::sleep(1);

            threadedWriter.reset();                             // vide la FIFO et ferme le fichier

            auto f = currentFile;
            currentFile = juce::File();
            if (recordedSamples.load() <= 0 && f.existsAsFile())
            {
                f.deleteFile();
                f = juce::File();
            }
            return f;
        }

        juce::TimeSliceThread writerThread { "Odigo REC writer" };   // declare AVANT le writer
        std::unique_ptr<juce::AudioFormatWriter::ThreadedWriter> threadedWriter;
        std::atomic<juce::AudioFormatWriter::ThreadedWriter*> activeWriter { nullptr };
        std::atomic<int> busy { 0 };
        std::atomic<int> selectedTrack { 0 };
        std::atomic<bool> recording { false };
        std::atomic<double> sampleRate { 44100.0 };
        std::atomic<juce::int64> recordedSamples { 0 };
        std::atomic<int> peakCount { 0 };
        std::atomic<float> maxPeakLin { 0.0f };
        std::atomic<int> overruns { 0 };
        std::vector<float> peaks;
        float peakAccum = 0.0f;       // thread audio uniquement
        int peakCounter = 0;          // thread audio uniquement
        juce::File currentFile;
    };

    class LiveWaveformOverlay final : public juce::Component, private juce::Timer
    {
    public:
        explicit LiveWaveformOverlay(TrackRecorder& r) : recorder(r)
        {
            setInterceptsMouseClicks(false, false);
            startTimerHz(30);
        }

        void paint(juce::Graphics& g) override
        {
            if (! recorder.isRecording()) return;
            recorder.copyLivePeaks(peaks);
            if (peaks.empty()) return;

            auto b = getLocalBounds().toFloat().reduced(6.0f);
            const float midY = b.getCentreY();
            const float halfH = juce::jmax(8.0f, b.getHeight() * 0.45f);

            g.setColour(juce::Colour(0x88101622));
            g.fillRoundedRectangle(b, 4.0f);
            g.setColour(juce::Colour(0x66ef4444));
            g.drawRoundedRectangle(b, 4.0f, 1.0f);

            const int count = (int) peaks.size();
            const int maxBars = juce::jmax(1, (int) b.getWidth() / 2);
            const int startIdx = juce::jmax(0, count - maxBars);
            const int shown = count - startIdx;
            const float stepX = b.getWidth() / (float) juce::jmax(1, shown);

            g.setColour(juce::Colour(0xeeff5a5f));
            for (int i = 0; i < shown; ++i)
            {
                const float amp = juce::jlimit(0.03f, 1.0f, peaks[(size_t) (startIdx + i)]);
                const float barH = amp * halfH;
                const float x = b.getX() + (float) i * stepX;
                g.fillRect(x, midY - barH, juce::jmax(1.2f, stepX * 0.75f), barH * 2.0f);
            }

            static const char* names[4] = { "DRUMS", "BASS", "MUSIC", "VOCAL" };
            const juce::String info = juce::String("REC ") + names[juce::jlimit(0, 3, recorder.getSelectedTrack())]
                                    + "  " + juce::String(recorder.getRecordedSeconds(), 1) + "s";
            g.setColour(juce::Colours::white);
            g.setFont(fnt(10.5f, true));
            g.drawText(info, b.reduced(8.0f, 3.0f).toNearestInt(), juce::Justification::topRight);
        }

    private:
        void timerCallback() override
        {
            if (recorder.isRecording()) repaint();
        }

        TrackRecorder& recorder;
        std::vector<float> peaks;
    };
}
