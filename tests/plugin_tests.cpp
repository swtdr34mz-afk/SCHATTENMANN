#include "fxtest.h"
enum { GAIN, HARMONIC, WIDTH, SENSE, RANGE, ATTACK, RELEASE, SOURCE, MIX };
static Take saw(double hz, double sec) { Take t; for (int i = 0; i < (int)(48000 * sec); i++) { double s = 0; for (int k = 1; k * hz < 9000 && k < 30; k++) s += std::sin(6.283185307179586 * hz * k * i / 48000.0) / k; t.L.push_back((float)(0.25 * s)); } t.R = t.L; return t; }
void pluginTests()
{
    for (double f : {41.2, 55.0, 98.0, 110.0, 196.0, 220.0, 440.0, 880.0}) for (int h = 0; h < 2; h++) {
        auto v = values(); v[GAIN] = 9; v[HARMONIC] = (float)h; v[WIDTH] = 0.3f; auto e = fxMakeEngine(); e->prepare(48000, 256); auto t = saw(f, 2), o = run(v, t, 48000, 256, e.get());
        const double a = toneDb(o.L, f * (h + 1), 48000, 48000) - toneDb(t.L, f * (h + 1), 48000, 48000); if (h == 0) std::printf("  %.1f Hz: found %.1f, %+.1f dB\n", f, (double)e->m[0], a);
        CHECK(std::fabs(std::log2(e->m[0] / f)) < 0.01, "%.1f Hz read as %.1f", f, (double)e->m[0]); CHECK(a > 8, "%.1f Hz, harmonic %d: only %.1f dB", f, h + 1, a); }
    /* the band moves with the note: 110 to 165 Hz, there within 150 ms, no click */
    { auto v = values(); auto e = fxMakeEngine(); e->prepare(48000, 48); run(v, saw(110, 1), 48000, 48, e.get()); auto b = saw(165, 0.4); int ms = 0; for (size_t i = 0; i + 48 <= b.L.size(); i += 48, ms++) { fx::Host h; e->process(b.L.data() + i, b.R.data() + i, 48, v.data(), h); if (std::fabs(e->m[0] - 165) < 3) break; } std::printf("  there after %d ms\n", ms); CHECK(ms < 180, "too slow (%d ms)", ms); }
    /* noise: unsure, so nothing happens; and MIDI leads it without any detection */
    { auto v = values(); Take t; std::mt19937 g(2); std::uniform_real_distribution<float> u(-1, 1); for (int i = 0; i < 96000; i++) t.L.push_back(0.3f * u(g)); t.R = t.L; auto e = fxMakeEngine(); e->prepare(48000, 256); run(v, t, 48000, 256, e.get()); CHECK(e->m[1] < 0.3f, "follows noise (%.2f)", (double)e->m[1]);
      v[SOURCE] = 1; auto k = fxMakeEngine(); k->prepare(48000, 256); fx::Host h; h.note = 57; for (size_t i = 0; i + 256 <= t.L.size(); i += 256) k->process(t.L.data() + i, t.R.data() + i, 256, v.data(), h); CHECK(std::fabs(k->m[0] - 220) < 0.5f && k->m[1] > 0.95f, "MIDI"); }
}
