// Lokaler Rauchtest: Loop erzeugen, laden, schneiden, spielen, exportieren, Zustand, Oberflaeche rendern
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <cstdio>

using namespace juce;

static File makeLoop (double sr, double bpm, int bars)
{
    const int len = (int) (sr * 60.0 / bpm * 4 * bars);
    AudioBuffer<float> b (2, len);
    b.clear();
    Random rng (7);
    const int step = len / (16 * bars);
    for (int s = 0; s < 16 * bars; ++s)
    {
        const int at = s * step + (s % 2 ? step / 6 : 0);   // etwas Swing
        const bool kick = s % 8 == 0, snare = s % 8 == 4;
        for (int i = 0; i < step && at + i < len; ++i)
        {
            const float t = (float) i / (float) sr;
            float v = 0.0f;
            if (kick)  v += std::sin (2.0f * MathConstants<float>::pi * (50.0f + 120.0f * std::exp (-t * 30.0f)) * t) * std::exp (-t * 9.0f) * 0.9f;
            if (snare) v += (rng.nextFloat() * 2.0f - 1.0f) * std::exp (-t * 18.0f) * 0.6f;
            v += (rng.nextFloat() * 2.0f - 1.0f) * std::exp (-t * 70.0f) * 0.25f;   // Hi-Hat
            b.addSample (0, at + i, v); b.addSample (1, at + i, v * 0.95f);
        }
    }
    auto f = File::getSpecialLocation (File::tempDirectory).getChildFile ("chop_test_loop.wav");
    f.deleteFile();
    WavAudioFormat wav;
    std::unique_ptr<AudioFormatWriter> w (wav.createWriterFor (new FileOutputStream (f), sr, 2, 24, {}, 0));
    w->writeFromAudioSampleBuffer (b, 0, len);
    return f;
}

int main()
{
    ScopedJuceInitialiser_GUI gui;
    int fails = 0;
    auto check = [&] (bool ok, const char* what) { std::printf ("%s  %s\n", ok ? "ok  " : "FAIL", what); if (! ok) ++fails; };

    ChopProcessor p;
    p.setPlayConfigDetails (0, 2, 48000.0, 512);
    p.prepareToPlay (48000.0, 512);
    auto loop = makeLoop (44100.0, 96.0, 2);
    p.apvts.getParameter ("bars")->setValueNotifyingHost (p.apvts.getParameter ("bars")->convertTo0to1 (1.0f));   // 2 Takte
    check (p.loadFile (loop), "Loop laden");
    auto d = p.getData();
    check (d && d->slices.size() >= 8 && d->slices.size() <= 16, "Transienten: 8-16 Slices");
    std::printf ("      %d Slices, Loop-BPM %.2f\n", (int) d->slices.size(), p.getLoopBpm());
    check (std::abs (p.getLoopBpm() - 96.0) < 0.1, "Loop-BPM 96");

    // Sensitivity-Wirkung
    for (float s : { 0.0f, 0.5f, 1.0f })
    {
        p.apvts.getParameter ("sens")->setValueNotifyingHost (s);
        p.reslice();
        std::printf ("      Sensitivity %.1f -> %d Slices\n", s, (int) p.getData()->slices.size());
    }
    p.apvts.getParameter ("mode")->setValueNotifyingHost (1.0f);   // Grid
    p.reslice();
    check (p.getData()->slices.size() == 16, "Grid: 16 Slices");

    // Spielen
    AudioBuffer<float> out (2, 512);
    MidiBuffer midi;
    float peak = 0.0f; bool finite = true;
    for (int blk = 0; blk < 400; ++blk)
    {
        midi.clear();
        if (blk % 20 == 0) midi.addEvent (MidiMessage::noteOn (1, 36 + (blk / 20) % 16, (uint8) 110), 17);
        p.processBlock (out, midi);
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < 512; ++i) { const float v = out.getSample (c, i); finite &= std::isfinite (v); peak = jmax (peak, std::abs (v)); }
    }
    check (finite, "Ausgang ohne NaN/Inf");
    check (peak > 0.05f && peak < 2.0f, "Pads klingen");
    std::printf ("      Spitze %.3f\n", peak);

    // Sends, Effekte, Mute Group
    for (int i = 0; i < 16; ++i)
    {
        p.apvts.getParameter (ChopIds::ch (i, "dly"))->setValueNotifyingHost (0.6f);
        p.apvts.getParameter (ChopIds::ch (i, "rm"))->setValueNotifyingHost (0.6f);
        p.apvts.getParameter (ChopIds::ch (i, "color"))->setValueNotifyingHost (i % 2 ? 0.2f : 0.8f);
        p.apvts.getParameter (ChopIds::ch (i, "grp"))->setValueNotifyingHost (0.25f);
    }
    p.apvts.getParameter ("dl_fb")->setValueNotifyingHost (1.0f);   // 110 %
    p.apvts.getParameter ("cl_drive")->setValueNotifyingHost (1.0f);
    p.apvts.getParameter ("tr_att")->setValueNotifyingHost (1.0f);
    p.apvts.getParameter ("tr_sus")->setValueNotifyingHost (0.0f);
    peak = 0.0f; finite = true;
    for (int blk = 0; blk < 1500; ++blk)
    {
        midi.clear();
        if (blk % 7 == 0) midi.addEvent (MidiMessage::noteOn (1, 36 + blk % 16, (uint8) 127), 0);
        p.processBlock (out, midi);
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < 512; ++i) { const float v = out.getSample (c, i); finite &= std::isfinite (v); peak = jmax (peak, std::abs (v)); }
    }
    check (finite, "Volle Effekte ohne NaN/Inf");
    check (peak < 1.6f, "Clipper haelt den Pegel");
    std::printf ("      Spitze mit Feedback 110 %% und Drive 24 dB: %.3f\n", peak);

    // Export
    auto wavF = p.exportSlice (2);
    check (wavF.existsAsFile() && wavF.getSize() > 1000, "Slice als WAV");
    auto midF = p.exportMidi();
    check (midF.existsAsFile() && midF.getSize() > 30, "MIDI-Export");

    // Zustand
    p.assignSliceToPad (5, 0);
    MemoryBlock state;
    p.getStateInformation (state);
    ChopProcessor q;
    q.setStateInformation (state.getData(), (int) state.getSize());
    auto qd = q.getData();
    check (qd && qd->slices == p.getData()->slices, "Zustand: Slices");
    check (qd && qd->padSlice[0] == 5, "Zustand: Pad-Zuordnung");
    check (std::abs (q.apvts.getRawParameterValue ("c1_dly")->load() - 0.6f) < 0.01f, "Zustand: Parameter");

    // Oberflaeche in allen Themes rendern
    for (int t = 0; t < 4; ++t)
    {
        p.apvts.getParameter ("theme")->setValueNotifyingHost (p.apvts.getParameter ("theme")->convertTo0to1 ((float) t));
        std::unique_ptr<AudioProcessorEditor> ed (p.createEditor());
        ed->setSize (ChopEditor::W, ChopEditor::H);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds());
        auto f = File ("/home/claude/chop-shots/theme" + String (t) + ".png");
        f.getParentDirectory().createDirectory();
        f.deleteFile();
        FileOutputStream os (f);
        PNGImageFormat().writeImageToStream (img, os);
        check (img.getWidth() == ChopEditor::W, "Editor rendert");
    }
    {
        // sauberer Screenshot fuers Handbuch
        ChopProcessor c;
        c.setPlayConfigDetails (0, 2, 48000.0, 512);
        c.prepareToPlay (48000.0, 512);
        c.apvts.getParameter ("bars")->setValueNotifyingHost (c.apvts.getParameter ("bars")->convertTo0to1 (1.0f));
        c.loadFile (loop);
        c.apvts.getParameter ("c3_dly")->setValueNotifyingHost (0.45f);
        c.apvts.getParameter ("c2_color")->setValueNotifyingHost (0.35f);
        c.apvts.getParameter ("c5_rm")->setValueNotifyingHost (0.3f);
        c.apvts.getParameter ("c3_grp")->setValueNotifyingHost (0.25f);
        c.apvts.getParameter ("c4_grp")->setValueNotifyingHost (0.25f);
        std::unique_ptr<AudioProcessorEditor> ed (c.createEditor());
        ed->setSize (ChopEditor::W, ChopEditor::H);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds());
        File f ("/home/claude/chop-shots/manual.png");
        f.deleteFile();
        FileOutputStream os (f);
        PNGImageFormat().writeImageToStream (img, os);
    }
    std::printf (fails == 0 ? "\nALLE TESTS OK\n" : "\n%d FEHLER\n", fails);
    return fails;
}
