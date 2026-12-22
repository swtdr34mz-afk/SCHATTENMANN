/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SCHATTENMANN) */
/* SCHATTENMANN: an EQ band that shadows the note. The pitch comes from the sound itself (one voice at a time; the
 * normalised square difference of McLeod and Wyvill) or from MIDI; the band sits on the fundamental or on one of its
 * harmonics and glides along. When the detection is unsure the band stays where it was and fades out - it never jumps. */
#include "FxCore.h"
using namespace fx;

enum { GAIN, HARMONIC, WIDTH, SENSE, RANGE, ATTACK, RELEASE, SOURCE, MIX };
static const char *const kHarm[] = {"FUNDAMENTAL", "2nd", "3rd", "4th", "5th", "6th"};
static const char *const kRange[] = {"BASS", "MID", "HIGH", "ALL"};
static const char *const kSource[] = {"AUDIO", "MIDI"};
const Spec &fxSpec()
{
    static const Spec s{
        "SCHATTENMANN", "SCHATTENMANN", "schattenmann", "PITCH FOLLOWING EQ", 0xff2fe0ffu, 3, Lay::L4,
        {{"gain", "Gain", -18, 18, 5, Unit::Db}, {"harmonic", "Harmonic", 0, 5, 0, Unit::Choice, 0, kHarm},
         {"width", "Width", 0.1f, 2, 0.6f, Unit::Plain, 0.6f}, {"sense", "Sense", 0, 1, 0.5f},
         {"range", "Range", 0, 3, 3, Unit::Choice, 0, kRange},
         {"attack", "Attack", 1, 500, 25, Unit::Ms, 40}, {"release", "Release", 10, 2000, 180, Unit::Ms, 200},
         {"source", "Source", 0, 1, 0, Unit::Choice, 0, kSource}, {"mix", "Mix", 0, 1, 1}},
        GAIN, "GAIN", {HARMONIC, WIDTH, SENSE, MIX}, {HARMONIC, WIDTH, SENSE, RANGE, ATTACK, RELEASE, SOURCE, MIX},
        {{"INIT", {}},
         {"EVEN BASS", {{GAIN, 5}, {RANGE, 0}, {WIDTH, 0.5f}, {ATTACK, 20}, {RELEASE, 250}}},
         {"VOICE BODY", {{GAIN, 3.5f}, {HARMONIC, 1}, {RANGE, 1}, {WIDTH, 0.7f}, {ATTACK, 60}, {RELEASE, 300}}},
         {"LESS BOOM", {{GAIN, -7}, {RANGE, 0}, {WIDTH, 0.35f}, {SENSE, 0.7f}, {ATTACK, 10}}}}};
    return s;
}
namespace
{
struct Shadow : Engine {
    double sr = 48000, dsr = 12000; int dec = 4, cnt = 0, hop = 0, at = 0; static constexpr int W = 1024;
    Biquad lp[2], eq[2]; std::array<float, W> ring{}, x{}; std::array<float, 420> ns{};
    float f0 = 0, conf = 0, target = 0, freq = 200, amt = 0; int agree = 0; Smooth sG, sMix, sW; int tick = 0;
    void prepare(double r, int) override { sr = r; dec = std::max(1, (int)(sr / 11000)); dsr = sr / dec; for (auto &b : lp) b.lp(2200, 0.7071, sr); for (auto *s : {&sG, &sMix, &sW}) s->prepare(sr, 25); reset(); }
    void reset() override { ring.fill(0); for (int c = 0; c < 2; c++) { lp[c].reset(); eq[c] = {}; } f0 = conf = target = amt = 0; freq = 200; agree = 0; cnt = hop = at = tick = 0; for (auto *s : {&sG, &sMix, &sW}) s->first = true; }
    void detect(float lo, float hi)
    {
        const int tMin = std::max(3, (int)(dsr / hi)), tMax = std::min(400, (int)(dsr / lo) + 2), N = W - tMax;
        for (int i = 0; i < W; i++) x[(size_t)i] = ring[(size_t)((at + i) & (W - 1))];
        double e = 0; for (int i = 0; i < N; i++) e += x[(size_t)i] * x[(size_t)i];
        conf = 0; if (e / N < 1e-8) return;
        double e2 = 0; for (int i = tMin - 1; i < tMin - 1 + N; i++) e2 += x[(size_t)i] * x[(size_t)i];
        float best = 0;
        for (int t = tMin - 1; t <= tMax; t++) {
            float s = 0; const float *a = x.data(), *b = x.data() + t; for (int i = 0; i < N; i++) s += a[i] * b[i];
            ns[(size_t)t] = (float)(2 * s / (e + e2 + 1e-12)); best = std::max(best, t >= tMin && t < tMax ? ns[(size_t)t] : 0);
            e2 += x[(size_t)std::min(W - 1, t + N)] * x[(size_t)std::min(W - 1, t + N)] - x[(size_t)t] * x[(size_t)t];
        }
        /* the first peak nearly as high as the highest: the fundamental, not an octave below */
        for (int t = tMin; t < tMax; t++) {
            const float a = ns[(size_t)t - 1], b = ns[(size_t)t], c = ns[(size_t)t + 1];
            if (b < 0.88f * best || b < a || b < c) continue;
            const float q = a - 2 * b + c, d = std::fabs(q) > 1e-9f ? 0.5f * (a - c) / q : 0; f0 = (float)(dsr / (t + clamp(d, -0.5f, 0.5f))); conf = b; return;
        }
    }
    void process(float *L, float *R, int n, const float *p, const Host &h) override
    {
        static const float lo[] = {32, 75, 150, 35}, hi[] = {260, 520, 1300, 1000};
        const int rg = (int)(p[RANGE] + 0.5f), harm = (int)(p[HARMONIC] + 0.5f) + 1; const bool midi = p[SOURCE] > 0.5f;
        const float need = 0.97f - 0.30f * p[SENSE], kA = coef(p[ATTACK], sr), kR = coef(p[RELEASE], sr), kF = coef(12, sr);
        for (int i = 0; i < n; i++) {
            if (midi) {
                if (h.note >= 0) { f0 = 440 * std::exp2(((float)h.note - 69) / 12); if (target <= 0 || amt < 0.02f) freq = f0; target = f0; conf = 1; agree = 3; } else { conf = 0; agree = 0; }
            } else {
                const float mono = lp[1](lp[0](0.5f * (L[i] + R[i])));
                if (++cnt >= dec) { cnt = 0; ring[(size_t)at] = mono; at = (at + 1) & (W - 1);
                    if (++hop >= (int)(dsr * 0.006)) { hop = 0; const float before = f0; detect(lo[rg], hi[rg]);
                        if (conf >= need) { agree = std::fabs(std::log2(f0 / std::max(1.0f, before))) < 0.08f ? std::min(6, agree + 1) : 1; if (agree >= 2) { if (target <= 0 || amt < 0.02f) freq = f0; target = f0; } }
                        else { agree = 0; f0 = before; } } }
            }
            const bool sure = agree >= 2 && target > 0;
            amt = (sure ? 1.0f : 0.0f) + (sure ? kA : kR) * (amt - (sure ? 1.0f : 0.0f));
            if (target > 0) freq *= std::exp2((1 - kF) * std::log2(target / freq));
            const float g = sG(p[GAIN]), w = sMix(p[MIX]), bw = sW(p[WIDTH]);
            if ((tick++ & 15) == 0) { const double f = std::min(freq * (float)harm, (float)sr * 0.45f), Q = std::sqrt(std::pow(2.0, bw)) / (std::pow(2.0, bw) - 1);
                Biquad c; c.peak(f, Q, g * amt, sr); for (auto &b : eq) { b.b0 = c.b0; b.b1 = c.b1; b.b2 = c.b2; b.a1 = c.a1; b.a2 = c.a2; } }
            const float l = eq[0](L[i]), r = eq[1](R[i]); L[i] += w * (l - L[i]); R[i] += w * (r - R[i]);
        }
        m[0] = freq; m[1] = amt; m[2] = p[GAIN] * amt; m[3] = conf;
    }
};
} // namespace
std::unique_ptr<Engine> fxMakeEngine() { return std::make_unique<Shadow>(); }
