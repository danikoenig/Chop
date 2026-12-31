#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <memory>
#include "Slicer.h"
#include "Effects.h"
#include "LoopInfo.h"

#include "KeyRange.h"

namespace ChopIds
{
    constexpr int numPads = 16;
    // Pad 1 liegt auf keyRange.note() (Standard C1), alle anderen Noten wandern mit
    inline juce::String ch (int i, const char* what) { return "c" + juce::String (i + 1) + "_" + what; }

    struct DelayPreset { const char* name; int time; float fb, tone, ret; bool pp; };
    struct RoomPreset  { const char* name; float size, decay, tone, ret; };
    // Zeit-Index: 0 1/16, 1 1/8, 2 1/8D, 3 1/4, 4 1/4D, 5 1/2, 6 1/8T, 7 1/4T
    inline const std::array<DelayPreset, 5>& delayPresets()
    {
        static const std::array<DelayPreset, 5> p { {
            { "CLEAN", 2, 30.0f,  0.0f,  -8.0f, false },
            { "SLAP",  0, 10.0f,  0.6f, -10.0f, false },
            { "TAPE",  1, 55.0f, -0.35f, -8.0f, false },
            { "DUB",   4, 75.0f, -0.7f,  -6.0f, true },
            { "THROW", 3, 95.0f, -0.85f, -4.0f, true } } };
        return p;
    }
    inline const std::array<RoomPreset, 5>& roomPresets()
    {
        static const std::array<RoomPreset, 5> p { {
            { "TIGHT",  0.10f, 0.10f,  0.0f, -12.0f },
            { "BOOTH",  0.30f, 0.30f,  0.0f, -12.0f },
            { "STUDIO", 0.50f, 0.50f, -0.3f, -12.0f },
            { "GARAGE", 0.55f, 0.75f,  0.5f, -12.0f },
            { "WIDE",   0.85f, 0.60f, -0.5f, -12.0f } } };
        return p;
    }
    inline juce::StringArray delayTimeNames() { return { "1/16", "1/8", "1/8D", "1/4", "1/4D", "1/2", "1/8T", "1/4T" }; }
    inline double delayTimeBeats (int i)
    {
        static const double b[8] = { 0.25, 0.5, 0.75, 1.0, 1.5, 2.0, 1.0 / 3.0, 2.0 / 3.0 };
        return b[juce::jlimit (0, 7, i)];
    }
}

// Unveraenderliche Momentaufnahme von Sample und Slices (wird bei jeder Aenderung ersetzt)
struct SampleData
{
    std::shared_ptr<const juce::AudioBuffer<float>> audio;   // immer stereo
    double sampleRate = 44100.0;
    juce::String name, path;                                  // path = Originaldatei
    juce::String storedName;                                  // Name der Kopie im Projekt-Ordner
    std::vector<int> slices;                                  // Startpunkte, aufsteigend, erster = 0
    std::vector<int> inactive;                                // Marker ueber dem 16er-Limit (grau)
    std::vector<int> locked, removed, moved;                  // Handarbeit im Transient-Mode
    bool isLocked (int pos) const { return std::find (locked.begin(), locked.end(), pos) != locked.end(); }
    std::array<int, ChopIds::numPads> padSlice {};            // Slice je Pad, -1 = leer
    int length() const { return audio ? audio->getNumSamples() : 0; }
    int sliceStart (int s) const { return slices[(size_t) s]; }
    int sliceEnd (int s) const { return s + 1 < (int) slices.size() ? slices[(size_t) s + 1] : length(); }
};

// Mixer-Snapshot: entweder ein eingebauter Groove (nur Fader, nach Position im Schlag)
// oder ein eigener Snapshot (alle 16 Kanaele plus Delay und Room)
struct ChopSnapshot
{
    juce::String name;
    bool groove = false;
    std::array<float, 4> pattern {};                                   // dB auf 1, e, &, a
    std::array<std::array<float, 7>, ChopIds::numPads> ch {};          // color, dly, rm, gain, vol, grp, pitch (echte Werte)
    std::array<float, 9> fx {};                                        // dl_time, dl_fb, dl_tone, dl_ret, dl_pp, rm_size, rm_decay, rm_tone, rm_ret
};

class ChopProcessor : public juce::AudioProcessor, private juce::Timer,
                      private juce::AudioProcessorValueTreeState::Listener
{
public:
    ChopProcessor();
    ~ChopProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "CHOP"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    KeyRange keyRange;
    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    // Sample und Slices (Message-Thread)
    // guessBars: Taktzahl erkennen und BARS setzen. frames > 0: genau so viele Samples nehmen (Projekt laden)
    bool loadFile (const juce::File& f, bool guessBars = false, int frames = 0);
    juce::File loadedSource() const;
    void swapLastLoop();                                          // A / B: zwischen den letzten zwei Loops
    bool canSwapLoop() const { return lastData != nullptr; }
    bool isRunning() const { return hostPlaying.load(); }         // DAW spielt: Klick im Browser tauscht
    bool hasHostTempo() const { return hostTempo.load(); }
    bool previewLoop (const juce::File& f);
    void stopLoopPreview();
    juce::File previewSource() const { return previewFile; }
    bool liveOffset = true;                                       // OFFSET live verzoegern (aus beim Rendern)   // guessBars: BARS nach Host-Tempo waehlen
    void unloadSample();                                          // Sample-Slot leeren
    void initAll();                                               // alles auf Anfang, ohne Sample
    std::shared_ptr<const SampleData> getData() const;
    void setSlices (std::vector<int> starts, bool keepPadMap);   // manuelle Marker
    void assignSliceToPad (int slice, int pad);
    void reslice();                                               // nach Mode / Sensitivity / Slices / Snap

    // Marker von Hand (Transient: gesetzte und verschobene Marker werden gesperrt; Grid: direkt)
    bool isTransientMode() const { return pMode->load() < 0.5f; }
    void addMarker (int pos, bool zeroCross);
    bool splitSlice (int slice, int parts);     // SPLIT: Slice in 2 oder 4 Teile
    void moveMarker (int from, int to, bool zeroCross);
    void deleteMarker (int pos);
    void setMarkerLocked (int pos, bool lock);
    void unlockAllMarkers();
    void lockAllMarkers();
    void resetMarkers();                                          // alles zurueck auf automatisch
    double getLoopBpm() const;
    double getHostBpm() const { return hostBpm.load(); }
    void setHostBpm (double b) { hostBpm.store (b); hostTempo.store (b > 20.0); }

    // Spielen aus der Oberflaeche
    void triggerPad (int pad, float velocity = 1.0f);
    void releasePad (int pad);                                    // Maus losgelassen: Note-Off (GATE)
    void previewSlice (int slice);
    void stopPreview();                                           // Vorhoeren beim Loslassen beenden

    // Export fuer Drag-and-Drop
    juce::File exportSlice (int slice);
    juce::File exportMidi();
    juce::File exportRender();   // Loop offline durch Mixer und Effekte rechnen
    juce::File exportTake();     // die letzten Takte aus dem Mitschnitt
    bool hasTake() const { return takeWritten.load() > 0; }
    void setOfflineBpm (double bpm) { forcedBpm.store (bpm); }

    // Snapshots (Message-Thread, ausser recall per MIDI-Note)
    int snapFirstNote() const { return 60 + keyRange.shift(); }   // C3
    using SnapList = std::vector<ChopSnapshot>;
    std::shared_ptr<const SnapList> getSnapshots() const;
    void reloadSnapshots();
    bool saveSnapshot (const juce::String& name);
    void deleteSnapshot (const juce::String& name);
    void recallSnapshot (int index);
    bool canUndoSnapshot() const { return haveUndo.load(); }
    void undoSnapshot();
    static juce::File snapshotDir();
    std::atomic<int> currentSnap { -1 };
    std::atomic<bool> snapEdited { false };
    juce::String currentSnapName;

    // Anzeige
    std::array<std::atomic<int>, ChopIds::numPads> padHits {};
    std::atomic<float> outPeakL { 0.0f }, outPeakR { 0.0f };
    std::atomic<int> dataVersion { 0 };

    // Zustand der Oberflaeche (wird im Projekt gespeichert)
    int uiBank = 0, uiDelayPreset = 0, uiRoomPreset = 2, uiSelectedPad = 0;
    bool uiBrowser = false;
    bool uiFoldTail = true;   // DRAG AUDIO: Effekt-Fahnen an den Loop-Anfang falten

private:
    void timerCallback() override;
    void parameterChanged (const juce::String& id, float value) override;
    void applySnapshot (const ChopSnapshot& s, int index, const SampleData* d);
    static void setReal (juce::RangedAudioParameter* p, float v) { p->setValueNotifyingHost (p->convertTo0to1 (v)); }
    static float getReal (juce::RangedAudioParameter* p) { return p->convertFrom0to1 (p->getValue()); }
    void publishSnapshots (std::shared_ptr<const SnapList> l);

    struct GestureWatch : juce::AudioProcessorParameter::Listener
    {
        std::unique_ptr<std::atomic<bool>[]> on;
        void parameterValueChanged (int, float) override {}
        void parameterGestureChanged (int i, bool s) override { on[(size_t) i].store (s); }
    } gestures;
    bool inGesture (juce::RangedAudioParameter* p) const { return gestures.on[(size_t) p->getParameterIndex()].load(); }
    std::array<std::array<juce::RangedAudioParameter*, 7>, ChopIds::numPads> chParam {};
    std::array<juce::RangedAudioParameter*, 9> fxParam {};
    juce::RangedAudioParameter *linkParam = nullptr, *depthParam = nullptr;
    mutable juce::SpinLock snapsLock;
    std::shared_ptr<const SnapList> snaps, snapsAudio;
    std::vector<std::shared_ptr<const SnapList>> snapsKeep;   // nie auf dem Audio-Thread freigeben
    std::array<float, ChopIds::numPads> curTarget {};
    std::atomic<float> appliedDepth { 1.0f };
    std::array<float, ChopIds::numPads * 7 + 9> undoVals {};
    std::atomic<bool> haveUndo { false };
    void publish (std::shared_ptr<SampleData> d);
    Slicer::Settings currentSettings() const;
    void rebuild (std::shared_ptr<SampleData> d, bool keepPads);  // Slices aus Analyse + Handarbeit
    int snapZc (const SampleData& d, int pos) const;
    static juce::File cacheDir();

    struct Voice
    {
        bool active = false, stopping = false, preview = false;
        int note = -1;   // ausloesende MIDI-Note (fuer GATE), -1 = Oberflaeche
        int chan = 0, slice = 0, start = 0, end = 0;
        double pos = 0.0, step = 1.0;
        int dir = 1;          // 1 = vorwaerts, -1 = rueckwaerts (BOUNCE)
        float gain = 1.0f, fade = 1.0f, fadeStep = 0.0f;
        int age = 0;
        int fadeMode = 0;     // FADE des Kanals
        double total = -1.0;  // Laenge der Slice in Samples (fuer FADE)
    };
    Voice* startVoice (int chan, int slice, float velocity, const SampleData& d);
    void renderVoices (const SampleData& d, int offset, int n);

    static constexpr int maxVoices = 32;
    std::array<Voice, maxVoices> voices;

    // Sample-Austausch zwischen Threads
    mutable juce::SpinLock dataLock;
    std::shared_ptr<SampleData> data;               // Message-Thread-Sicht
    std::shared_ptr<const SampleData> audioData;    // nur Audio-Thread
    std::vector<std::shared_ptr<const SampleData>> graveyard;
    juce::SpinLock graveLock;
    Slicer::Analysis analysis;
    Slicer::Settings lastSettings;
    bool haveSettings = false;

    // Pads aus der Oberflaeche
    juce::SpinLock uiMidiLock;
    juce::MidiBuffer uiMidi;
    std::atomic<int> previewRequest { -1 };
    std::atomic<bool> previewStopRequest { false };

    // Mixer und Effekte
    double sr = 44100.0;
    juce::AudioBuffer<float> chanBuf, dlyBus, rmBus;
    std::array<ChopFx::DjFilter, ChopIds::numPads> color;
    std::array<float, ChopIds::numPads> lastGain {}, lastDly {}, lastRm {};
    std::array<int, ChopIds::numPads> idle {};
    ChopFx::TapeDelay delay;
    ChopFx::Room room;
    ChopFx::Clipper clipper;
    float lastDlRet = 0.0f, lastRmRet = 0.0f, lastOut = 1.0f;
    std::atomic<double> hostBpm { 120.0 }, forcedBpm { 0.0 };
    std::atomic<bool> hostPlaying { false }, hostTempo { false };
    // A / B und Vorhoeren
    std::shared_ptr<SampleData> lastData;
    Slicer::Analysis lastAnalysis;
    int lastBars = 0;
    static juce::String ensureStored (const SampleData& d);
    struct LoopPlayer { juce::AudioBuffer<float> audio; double rate = 44100.0; };
    juce::SpinLock loopLock;
    std::shared_ptr<LoopPlayer> loopNext, loopNow;
    std::vector<std::shared_ptr<LoopPlayer>> loopKeep;
    juce::File previewFile;
    double loopPos = 0.0;
    float loopGain = 0.0f;
    void renderLoopPreview (float* l, float* r, int n);
    // OFFSET: verzoegerte Noten
    struct Pending { int at; int note; float vel; bool on; };
    std::array<Pending, 256> pend {};
    int numPend = 0;
    juce::MidiBuffer merged;
    std::array<std::atomic<float>*, 16> pOff {}, pRev {}, pFade {};
    std::atomic<float>* pShift = nullptr;

    // Mitschnitt fuer DRAG TAKE: Ringpuffer des Ausgangs plus Takt-Positionen
    juce::AudioBuffer<float> take;
    std::atomic<juce::int64> takeWritten { 0 };          // Samples insgesamt geschrieben
    struct TakeMark { juce::int64 pos; double ppq; double bpm; double barQ; };
    static constexpr int numMarks = 8192;
    std::array<TakeMark, numMarks> marks {};
    std::atomic<int> marksWritten { 0 };
    juce::AudioBuffer<float> dryBuf;

    juce::AudioFormatManager formats;

    struct ChanParams { std::atomic<float>* color; std::atomic<float>* dly; std::atomic<float>* rm;
                        std::atomic<float>* gain; std::atomic<float>* vol; std::atomic<float>* grp; std::atomic<float>* pitch; };
    std::array<ChanParams, ChopIds::numPads> cp {};
    std::atomic<float> *pTrOn, *pTrAtt, *pTrSus, *pDlTime, *pDlFb, *pDlTone, *pDlRet, *pDlPp,
                       *pDlAll = nullptr, *pRmAll = nullptr, *pRmSize, *pRmDecay, *pRmTone, *pRmRet, *pClOn, *pClHard, *pClDrive, *pClMix, *pOut, *pVel, *pGate, *pBounce, *pMono = nullptr,
                       *pMode, *pSens, *pBars, *pSlices, *pSnap;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChopProcessor)
};
