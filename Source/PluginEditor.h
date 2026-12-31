#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "Look.h"
#include "LoopBrowser.h"

class ChopEditor;

// Drehregler oder Fader mit Label und Wert, an einen Parameter gebunden (umbindbar fuer Bank A/B)
class ParamKnob : public juce::Component
{
public:
    ParamKnob (ChopEditor& e, const juce::String& label, bool showText, bool ring, bool fader = false);
    bool side = false;   // Label und Wert rechts neben dem Knopf
    void bind (juce::RangedAudioParameter* p);
    void paint (juce::Graphics&) override;
    void resized() override;
    juce::Slider slider;
private:
    ChopEditor& ed;
    juce::String label;
    bool showText, fader;
    juce::RangedAudioParameter* param = nullptr;
    std::unique_ptr<juce::SliderParameterAttachment> att;
};

// LED-Schalter mit Text
class LedButton : public juce::Component
{
public:
    LedButton (ChopEditor& e, juce::RangedAudioParameter* p, const juce::String& label);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
private:
    ChopEditor& ed;
    juce::RangedAudioParameter* param;
    juce::String label;
    std::unique_ptr<juce::ParameterAttachment> att;
    bool on = false;
};

// Reihe aus Buttons fuer einen Auswahl-Parameter
class Segmented : public juce::Component
{
public:
    Segmented (juce::RangedAudioParameter* p, juce::StringArray labels);
    void resized() override;
private:
    void update (int idx);
    juce::RangedAudioParameter* param;
    juce::OwnedArray<juce::TextButton> buttons;
    std::unique_ptr<juce::ParameterAttachment> att;
};

// Wellenform mit Markern, zoombar (Mausrad), Marker sperrbar (wie ReCycle)
class WaveView : public juce::Component
{
public:
    explicit WaveView (ChopEditor& e);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseMagnify (const juce::MouseEvent&, float scale) override;
    void refresh();
    void zoomAll();
private:
    struct Mk { int pos; bool active, locked; };
    double xToPos (float x) const;
    int xToSample (float x) const;
    float sampleToX (double s) const;
    int markerAt (juce::Point<float> p) const; // Index in mk, -1 = keiner; trifft Linie und Nummern-Schild
    float tabWidth (int num, bool locked) const;
    bool nearMarker (float x, float px) const;
    int sliceAt (int sample) const;
    void rebuildMarks();
    void zoomAround (float x, double factor);
    void scrollBy (double samples);
    void clampView();
    juce::Rectangle<float> overviewBar() const;
    bool zoomed() const;
    void showMarkerMenu (int index);
    void showViewMenu (float x);
    ChopEditor& ed;
    std::shared_ptr<const SampleData> data;
    std::vector<Mk> mk;
    std::vector<float> peaks;   // min/max je Pixelspalte
    int peaksW = 0, version = -1;
    double peaksStart = -1.0, peaksLen = -1.0;
    double viewStart = 0.0, viewLen = 0.0;   // sichtbarer Ausschnitt in Samples
    int dragMarker = -1, pressSlice = -1, dragOrigPos = 0;
    bool draggingSlice = false, draggingOverview = false, freeDrag = false, dragOut = false, previewing = false;
    static constexpr float laneH = 16.0f;   // Marker-Leiste oben: Klick setzt einen Marker
    double overviewGrab = 0.0;
    const void* audioId = nullptr;
};

class PadView : public juce::Component, public juce::DragAndDropTarget
{
public:
    PadView (ChopEditor& e, int index);
    ~PadView() override { release(); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { release(); }
    bool isInterestedInDragSource (const SourceDetails&) override;
    void itemDragEnter (const SourceDetails&) override { hover = true; repaint(); }
    void itemDragExit (const SourceDetails&) override { hover = false; repaint(); }
    void itemDropped (const SourceDetails&) override;
    float glow = 0.0f;
    int lastHits = 0;
private:
    void release();
    bool held = false;   // Note-On geschickt, Note-Off steht aus
    ChopEditor& ed;
    int index;
    bool hover = false;
};

// Zieht eine Datei (WAV oder MIDI) aus dem Plugin in die DAW
class DragExportButton : public juce::TextButton
{
public:
    DragExportButton (const juce::String& name, std::function<juce::File()> make) : juce::TextButton (name), makeFile (std::move (make)) {}
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override { started = false; juce::TextButton::mouseUp (e); }
private:
    std::function<juce::File()> makeFile;
    bool started = false;
};

// Combo-artiger Button, oeffnet ein Pop-up
class PopButton : public juce::Button
{
public:
    PopButton() : juce::Button ("") {}
    void paintButton (juce::Graphics&, bool, bool) override;
};

class MenuButton : public juce::Button
{
public:
    MenuButton() : juce::Button ("Settings") {}
    void paintButton (juce::Graphics&, bool, bool) override;
};

// Ein Kanalzug im Mixer
struct ChannelStrip
{
    ChannelStrip (ChopEditor& e);
    void bind (int chan);
    std::unique_ptr<ParamKnob> color, dly, rm, gain, pitch, vol;
    juce::ComboBox grp;
    juce::TextButton off { "OFFSET" }, rev { "REV" }, fade { "FADE" };
    std::unique_ptr<juce::ParameterAttachment> offAtt, revAtt, fadeAtt;
    juce::TextButton sel { "SEL" };
    std::unique_ptr<juce::ComboBoxParameterAttachment> grpAtt;
    int chan = 0;
    ChopEditor& ed;
};

class ChopEditor : public juce::AudioProcessorEditor,
                   public juce::DragAndDropContainer,
                   public juce::FileDragAndDropTarget,
                   private juce::Timer
{
public:
    explicit ChopEditor (ChopProcessor&);
    ~ChopEditor() override;
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (T().bgBottom); }
    void showBrowser (bool open);
    int fullW() const { return W + (proc.uiBrowser ? browserW : 0); }
    juce::TextButton browseBtn { "LOOPS" }, shiftL { "<" }, shiftR { ">" }, split2 { "SPLIT 2" }, split4 { "SPLIT 4" };
    juce::Label shiftVal;
    std::unique_ptr<juce::ParameterAttachment> shiftAtt;
    std::unique_ptr<LoopBrowser> browser;

    bool isInterestedInFileDrag (const juce::StringArray&) override;
    void filesDropped (const juce::StringArray&, int, int) override;

    ChopProcessor& proc;
    ChopLook lnf;
    const ChopColours::Theme& T() const { return lnf.theme(); }
    juce::RangedAudioParameter* P (const juce::String& id) { return proc.apvts.getParameter (id); }

    void readout (const juce::String& name, const juce::String& value);
    void selectPad (int pad);
    void selectSlice (int slice);
    int selectedSlice() const;
    void openFileChooser();
    void refreshAll();

    static constexpr int W = 1640, H = 820, browserW = 300;

private:
    struct Content : juce::Component
    {
        explicit Content (ChopEditor& e) : ed (e) {}
        void paint (juce::Graphics& g) override { ed.paintContent (g); }
        void mouseDown (const juce::MouseEvent&) override;
        void mouseMove (const juce::MouseEvent&) override;
        void mouseExit (const juce::MouseEvent&) override;
        ChopEditor& ed;
    };
    void paintContent (juce::Graphics&);
    void timerCallback() override;
    void applyTheme (int idx);
    void showSettings();
    void showPresetMenu (bool delay);
    void applyDelayPreset (int i);
    void applyRoomPreset (int i);
    void setParam (const juce::String& id, float value);
    void setBank (int b);
    void doReset();
    bool mixerAtDefaults();
    void showSnapMenu();
    juce::Rectangle<int> ejectRect() const;
    bool isMouseOverEject = false;
    void askSnapshotName();
    void updateSnapButton();
    void layout();

    Content content { *this };
    int themeIdx = -1;
    int lastKeyBase = -1;

    MenuButton menuBtn;
    WaveView wave { *this };
    std::unique_ptr<Segmented> modeSeg, barsSeg, slicesSeg;
    std::unique_ptr<ParamKnob> sensKnob;
    std::unique_ptr<LedButton> snapLed, gateLed, bounceLed, monoLed;
    juce::OwnedArray<PadView> pads;
    DragExportButton dragSlice, dragMidi, dragAudio, dragTake;
    std::unique_ptr<ParamKnob> velKnob;

    juce::TextButton resetBtn { "RESET" }, bankA { "A  1-8" }, bankB { "B  9-16" };
    juce::OwnedArray<ChannelStrip> strips;
    std::vector<float> resetSnapshot;
    bool undoMode = false;
    PopButton snapBtn;
    std::unique_ptr<ParamKnob> depthKnob;
    std::unique_ptr<LedButton> linkLed;
    juce::String snapText;

    std::unique_ptr<LedButton> trOn, clOn;
    std::unique_ptr<ParamKnob> trAtt, trSus, dlTime, dlFb, dlTone, dlRet, dlAll, rmAll, rmSize, rmDecay, rmTone, rmRet, clDrive, clMix, outGain;
    std::unique_ptr<Segmented> clMode;
    PopButton dlPreset, rmPreset;

    juce::String readName, readValue;
    int readTimer = 0;
    int lastVersion = -1;
    int selSlice = 0;
    float meterL = 0.0f, meterR = 0.0f;
    std::unique_ptr<juce::FileChooser> chooser;

    friend class WaveView;
    friend class PadView;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChopEditor)
};
