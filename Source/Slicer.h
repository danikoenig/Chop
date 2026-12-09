#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>

// Slicing eines Loops: Transienten-Erkennung (wie ReCycle Sensitivity) oder gleichmaessiges Raster
// mit optionalem Snap auf Transienten. Jeder Schnitt landet auf einem Nulldurchgang.
namespace Slicer
{
    constexpr int maxSlices = 16;

    struct Settings
    {
        bool  transientMode = true;   // false = Grid
        float sensitivity = 0.5f;     // 0..1
        int   gridSlices = 16;        // 4, 8, 16
        bool  snap = true;            // nur Grid: Marker auf naechsten Transienten
    };

    // Onset-Staerke je Hop (fuer Transienten-Erkennung)
    struct Analysis
    {
        int hop = 256;
        std::vector<float> flux;      // Onset-Funktion
        std::vector<int> peaks;       // Kandidaten (Sample-Positionen), nach Staerke absteigend
        std::vector<float> peakStrength;
    };

    Analysis analyse (const juce::AudioBuffer<float>& audio, double sampleRate);

    // Liefert aufsteigende Startpunkte (erster = 0), hoechstens maxSlices
    std::vector<int> computeSlices (const juce::AudioBuffer<float>& audio, double sampleRate,
                                    const Analysis& an, const Settings& s);

    // naechster Nulldurchgang (Mono-Summe) innerhalb von +-maxDist Samples, bevorzugt davor
    int snapToZeroCrossing (const juce::AudioBuffer<float>& audio, int pos, int maxDist);
}
