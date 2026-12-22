/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SCHATTENMANN) */
/* A man in the shadow behind the blinds, and what he follows: the note as a dotted line, the band on its harmonic as the bright one. */
#include "FxCanvas.h"
using juce::Colour;

namespace
{
struct Pic : FxDisplay {
    static constexpr int N = 150; float f[N], am[N] = {}; float amt = 0, freq = 0, gain = 0, shown = -1, look = 0; int harm = 0, still = 0, n = 0; bool midi = false;
    Pic() { for (auto &v : f) v = 0; }
    bool advance(const fx::View &v) override
    {
        amt = v.meter(1); if (v.meter(0) > 1) freq = v.meter(0); gain = v.meter(2); harm = (int)(v.value(1) + 0.5f) + 1; midi = v.value(7) > 0.5f; look += ((amt > 0.3f ? 1.0f : 0.0f) - look) * 0.08f;
        bool any = false; for (int i = 0; i + 1 < N; i++) { f[i] = f[i + 1]; am[i] = am[i + 1]; any = any || am[i] > 0.02f; } f[N - 1] = freq; am[N - 1] = amt;
        const float s = (any ? (float)(++n % 97) : 0) + (float)harm + (midi ? 50.0f : 0.0f) + look; still = std::abs(s - shown) < 0.002f ? still + 1 : 0; shown = s; return still < 3;
    }
    static juce::String note(float hz) { const char *nm[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"}; const int k = juce::roundToInt(69 + 12 * std::log2(hz / 440)); return nm[((k % 12) + 12) % 12] + juce::String(k / 12 - 1); }
    void draw(const fx::View &, const fx::Layer &layer) override
    {
        layer([](fx::Canvas &c) { c.g.setGradientFill({Colour(0xff06090b), 0, 0, Colour(0xff020304), 0, 100, false}); c.g.fillAll(); const float X = c.A * 0.20f; juce::ColourGradient g(c.a.interpolatedWith(juce::Colours::white, 0.35f).withAlpha(0.95f), X, 44, c.a.withAlpha(0.0f), X + 58, 44, true); g.addColour(0.45, c.a.withAlpha(0.45f)); c.g.setGradientFill(g); c.g.fillRect(juce::Rectangle<float>(0, 0, X + 60, 100));
            for (int k = 0; k < 12; k++) c.rect(-1, (float)k * 9 - 2, c.A * 0.40f, 3.8f, Colour(0xe6030405)); }, 0.12f);
        layer([this](fx::Canvas &c) {     /* he lifts his head a little when he has found something */
            const float x = c.A * 0.20f, d = 1.2f - 1.8f * look; const Colour k(0xff020203); juce::Path p;
            c.g.setColour(k); c.g.fillEllipse(x - 21, 26.6f + d, 42, 8.8f);
            p.startNewSubPath(x - 12.5f, 31 + d); p.cubicTo(x - 13, 14 + d, x - 8, 13 + d, x - 3, 16 + d); p.cubicTo(x, 17.5f + d, x + 2, 16.5f + d, x + 5, 14.5f + d); p.cubicTo(x + 11, 13 + d, x + 12.5f, 20 + d, x + 12.5f, 31 + d); p.closeSubPath();
            p.startNewSubPath(x - 9, 31 + d); p.cubicTo(x - 9.5f, 45 + d, x - 5, 52 + d, x, 52 + d); p.cubicTo(x + 6, 52 + d, x + 9.5f, 45 + d, x + 9, 31 + d); p.closeSubPath();
            p.startNewSubPath(x - 29, 101); p.cubicTo(x - 29, 68, x - 22, 63, x - 9, 59); p.lineTo(x - 12, 47); p.lineTo(x - 3, 54); p.lineTo(x + 4, 54); p.lineTo(x + 13, 46); p.lineTo(x + 10, 59); p.cubicTo(x + 22, 63, x + 29, 68, x + 30, 101); p.closeSubPath(); c.fill(p, k);
        }, 0);
        const auto Y = [](float hz) { return juce::jlimit(17.0f, 87.0f, 86 - 70 * std::log(juce::jmax(30.0f, hz) / 32) / std::log(5000.0f / 32)); };
        const auto each = [&](fx::Canvas &c, float mul, auto put) { const float x0 = c.A * 0.42f, x1 = c.A - 9; for (int i = 1; i < N; i++) if (f[i] > 1 && f[i - 1] > 1 && am[i] > 0.02f) put(i, x0 + (x1 - x0) * (float)(i - 1) / (N - 1), Y(f[i - 1] * mul), x0 + (x1 - x0) * (float)i / (N - 1), Y(f[i] * mul), am[i]); };
        layer([](fx::Canvas &c) { for (int i = 0; i < 6; i++) c.line(c.A * 0.42f, 17 + (float)i * 14, c.A - 9, 17 + (float)i * 14, 0.2f, c.a.withAlpha(0.25f)); }, 0);
        layer([&](fx::Canvas &c) { for (int h = 1; h <= 6; h++) if (h != harm) each(c, (float)h, [&](int i, float x0, float y0, float x1, float y1, float a) { if (h == 1 && i % 4 > 1) return; c.line(x0, y0, x1, y1, h == 1 ? 0.9f : 0.5f, c.a.withAlpha((h == 1 ? 0.9f : 0.30f) * a)); }); }, 0.4f);
        layer([&](fx::Canvas &c) { each(c, (float)harm, [&](int, float x0, float y0, float x1, float y1, float a) { c.line(x0, y0, x1 + 0.2f, y1, 2.4f, c.a.interpolatedWith(juce::Colours::white, 0.3f).withAlpha(a)); }); }, 0.9f);
        layer([&](fx::Canvas &c) { if (amt > 0.05f) c.dot(c.A - 10, Y(freq * (float)harm), 2.4f, juce::Colours::white.withAlpha(amt)); }, 1.4f);
        layer([&](fx::Canvas &c) {
            const char *nm[] = {"FUNDAMENTAL", "2nd HARMONIC", "3rd HARMONIC", "4th HARMONIC", "5th HARMONIC", "6th HARMONIC"};
            c.text(amt > 0.3f && freq > 1 ? "FOLLOWING  " + note(freq) + "  " + juce::String(juce::roundToInt(freq)) + " Hz" : juce::String("WAITING FOR A NOTE"), c.A * 0.42f, 12, 7.6f, c.hi);
            c.text("AUDIO", c.A * 0.42f, 95.5f, 6.6f, midi ? c.a.withAlpha(0.35f) : c.hi); c.text("|", c.A * 0.42f + 21, 95.5f, 6.6f, c.a.withAlpha(0.5f)); c.text("MIDI", c.A * 0.42f + 24.5f, 95.5f, 6.6f, midi ? c.hi : c.a.withAlpha(0.35f));
            c.text(nm[juce::jlimit(0, 5, harm - 1)] + juce::String("  ") + (gain > 0.05f ? "+" : "") + juce::String(std::abs(gain) < 0.05f ? 0.0f : gain, 1) + " dB", c.A - 9, 95.5f, 6.6f, c.a, 1);
        }, 0.45f);
    }
};
} // namespace
std::unique_ptr<FxDisplay> fxMakeDisplay() { return std::make_unique<Pic>(); }
