// JP-8 engine offline bench / demo renderer
#include "../Source/Dsp/Jp8Engine.h"
#include <cstdio>
#include <cstdint>
#include <cmath>
#include <vector>
#include <chrono>
#include <string>
#include <filesystem>
#include <algorithm>

using namespace jp8;

static void writeWav (const char* path, const std::vector<float>& l, const std::vector<float>& r, double sr)
{
    std::filesystem::create_directories (std::filesystem::path (path).parent_path());
    FILE* f = fopen (path, "wb");
    if (! f) { printf ("cannot write %s\n", path); return; }
    uint32_t n = (uint32_t) l.size();
    uint32_t dataBytes = n * 4; // 2 ch * 16 bit
    uint32_t riff = dataBytes + 36;
    uint32_t fmt = 16, rate = (uint32_t) sr, byteRate = (uint32_t) sr * 4;
    uint16_t pcm = 1, ch = 2, align = 4, bps = 16;
    fwrite ("RIFF", 1, 4, f); fwrite (&riff, 4, 1, f); fwrite ("WAVEfmt ", 1, 8, f);
    fwrite (&fmt, 4, 1, f); fwrite (&pcm, 2, 1, f); fwrite (&ch, 2, 1, f);
    fwrite (&rate, 4, 1, f); fwrite (&byteRate, 4, 1, f); fwrite (&align, 2, 1, f); fwrite (&bps, 2, 1, f);
    fwrite ("data", 1, 4, f); fwrite (&dataBytes, 4, 1, f);
    std::vector<int16_t> buf (n * 2);
    for (uint32_t i = 0; i < n; ++i)
    {
        float a = std::min (1.0f, std::max (-1.0f, l[i]));
        float b = std::min (1.0f, std::max (-1.0f, r[i]));
        buf[2 * i] = (int16_t) std::lround (a * 32767.0f);
        buf[2 * i + 1] = (int16_t) std::lround (b * 32767.0f);
    }
    fwrite (buf.data(), 2, buf.size(), f);
    fclose (f);
}

struct Ev { double t; int type; int note; }; // type 0 on, 1 off

static void render (const Params& p, const std::vector<Ev>& evs, double seconds, const char* wavPath, double sr = 48000.0)
{
    Engine e;
    e.prepare (sr);
    e.setParams (p);
    int n = (int) (seconds * sr);
    std::vector<float> L ((size_t) n), R ((size_t) n);
    std::vector<Ev> sorted = evs;
    std::sort (sorted.begin(), sorted.end(), [](const Ev& a, const Ev& b) { return a.t < b.t; });
    size_t ei = 0;
    const int block = 64;
    for (int pos = 0; pos < n; )
    {
        double t = pos / sr;
        while (ei < sorted.size() && sorted[ei].t <= t)
        {
            if (sorted[ei].type == 0) e.noteOn (sorted[ei].note);
            else e.noteOff (sorted[ei].note);
            ++ei;
        }
        int m = std::min (block, n - pos);
        e.process (L.data() + pos, R.data() + pos, m);
        pos += m;
    }
    if (wavPath)
    {
        writeWav (wavPath, L, R, sr);
        double peak = 0, sq = 0;
        for (int i = 0; i < n; ++i) { peak = std::max (peak, (double) std::fabs (L[i])); sq += L[i] * L[i]; }
        printf ("%-34s peak %.3f  rms %.4f\n", wavPath, peak, std::sqrt (sq / std::max (1, n)));
    }
}

static int countZeroCross (const std::vector<float>& x, int from, int to)
{
    int c = 0;
    for (int i = from + 1; i < to; ++i)
        if (x[i - 1] <= 0.0f && x[i] > 0.0f) ++c;
    return c;
}

int main (int argc, char** argv)
{
    double sr = 48000.0;

    // ---------- basic voice test: tuning, level, envelope ----------
    {
        Params p;
        p.sourceMix = 0.0f; p.vco1Wave = W1_SAW; p.vcfCutoff = 0.85f; p.vcfRes = 0.0f;
        p.vcfEnvAmt = 0.0f; p.vcfKbd = 0.0f; p.env2A = 0.0f; p.env2D = 0.0f; p.env2S = 1.0f; p.env2R = 0.0f;
        p.vcaLevel = 1.0f; p.volume = 0.72f;
        Engine e; e.prepare (sr); e.setParams (p);
        e.noteOn (60);
        std::vector<float> L (96000), R (96000);
        for (int i = 0; i < 96000; i += 64) e.process (L.data() + i, R.data() + i, 64);
        int zc = countZeroCross (L, 24000, 72000);
        double freq = zc / 1.0;
        double peak = 0, sq = 0;
        for (int i = 48000; i < 96000; ++i) { peak = std::max (peak, (double) std::fabs (L[i])); sq += L[i] * L[i]; }
        printf ("tuning test: ~%.2f Hz (expect 261.63), peak %.3f rms %.4f\n", freq, peak, std::sqrt (sq / 48000));
        e.noteOff (60);
        for (int i = 0; i < 48000; i += 64) e.process (L.data() + i, R.data() + i, 64);
        double tail = 0; for (int i = 38400; i < 48000; ++i) tail = std::max (tail, (double) std::fabs (L[i]));
        printf ("release tail peak 0.3..0.5s after noteOff (env2R=0): %.6f\n", tail);
    }

    // ---------- resonance / self oscillation check ----------
    for (float res : { 0.0f, 0.3f, 0.6f, 0.85f, 0.95f, 1.0f })
    {
        Params p;
        p.vcfCutoff = 0.55f; p.vcfRes = res; p.vcfEnvAmt = 0.0f; p.vcfKbd = 0.0f;
        p.env2A = 0.0f; p.env2D = 0.0f; p.env2S = 1.0f; p.env2R = 0.05f;
        p.sourceMix = 0.0f; p.vco1Wave = W1_SAW;
        Engine e; e.prepare (sr); e.setParams (p);
        e.noteOn (48);
        std::vector<float> L (96000), R (96000);
        for (int i = 0; i < 96000; i += 64) e.process (L.data() + i, R.data() + i, 64);
        double sq = 0, peak = 0;
        for (int i = 48000; i < 96000; ++i) { sq += L[i] * L[i]; peak = std::max (peak, (double) std::fabs (L[i])); }
        printf ("res %.2f : rms %.4f peak %.3f  12dB rms ", res, std::sqrt (sq / 48000), peak);
        p.vcfSlope = SLOPE_12;
        Engine e2; e2.prepare (sr); e2.setParams (p); e2.noteOn (48);
        for (int i = 0; i < 96000; i += 64) e2.process (L.data() + i, R.data() + i, 64);
        sq = 0; peak = 0;
        for (int i = 48000; i < 96000; ++i) { sq += L[i] * L[i]; peak = std::max (peak, (double) std::fabs (L[i])); }
        printf ("%.4f peak %.3f\n", std::sqrt (sq / 48000), peak);
    }

    // ---------- self-oscillation: sub-audible VCO, high resonance, watch zero-crossing rate ----------
    for (float res : { 0.85f, 0.92f, 1.0f })
    {
        Params p;
        p.vcfCutoff = 0.50f; p.vcfRes = res; p.vcfEnvAmt = 0.0f; p.vcfKbd = 0.0f;
        p.sourceMix = 1.0f; p.vco2Wave = W2_SINE; p.vco2LowFreq = true; p.vco2Range = 0; p.vco1Range = 0;
        p.env2A = 0.0f; p.env2D = 0.0f; p.env2S = 1.0f; p.env2R = 0.1f;
        p.vcaLevel = 1.0f;
        Engine e; e.prepare (sr); e.setParams (p);
        e.noteOn (12); // VCO-2 = ~1 Hz, far below the 566 Hz cutoff
        std::vector<float> L (144000), R (144000);
        for (int i = 0; i < 144000; i += 64) e.process (L.data() + i, R.data() + i, 64);
        int zc = countZeroCross (L, 96000, 134400); // 0.8 s window from 2s..2.8s
        double sq = 0, peak = 0;
        for (int i = 96000; i < 144000; ++i) { sq += L[i] * L[i]; peak = std::max (peak, (double) std::fabs (L[i])); }
        printf ("self-osc res %.2f : approx %.0f Hz  rms %.4f peak %.3f\n", res, zc / 0.8, std::sqrt (sq / 48000), peak);
    }

    // ---------- benchmark ----------
    {
        Params p; p.arpMode = ARP_OFF;
        Engine e; e.prepare (sr); e.setParams (p);
        for (int n : { 48, 52, 55, 59, 60, 64, 67, 72 }) e.noteOn (n);
        std::vector<float> L (sr * 5), R (sr * 5);
        auto t0 = std::chrono::high_resolution_clock::now();
        for (size_t i = 0; i < L.size(); i += 64) e.process (L.data() + i, R.data() + i, 64);
        auto t1 = std::chrono::high_resolution_clock::now();
        double sec = std::chrono::duration<double> (t1 - t0).count();
        printf ("benchmark 8 voices 5.0s audio in %.3fs => %.2fx realtime\n", sec, 5.0 / sec);
    }

    // ---------- demo renders ----------
    const Patch* patches = factoryPatches();
    int np = numFactoryPatches();
    printf ("factory patches: %d\n", np);
    std::string out = argc > 1 ? argv[1] : "D:/work/jp8/build/out/";

    auto path = [&](const char* name) { return out + name; };

    // 1) Brass chord + melody (A1 JP BRASS)
    {
        std::vector<Ev> ev;
        for (int n : { 48, 55, 60, 64 }) { ev.push_back ({ 0.05, 0, n }); }
        ev.push_back ({ 1.6, 1, 48 }); ev.push_back ({ 1.6, 1, 55 }); ev.push_back ({ 1.6, 1, 60 }); ev.push_back ({ 1.6, 1, 64 });
        ev.push_back ({ 1.8, 0, 53 }); ev.push_back ({ 1.8, 0, 57 }); ev.push_back ({ 1.8, 0, 60 }); ev.push_back ({ 1.8, 0, 65 });
        ev.push_back ({ 2.4, 0, 60 + 7 });
        render (patches[0].p, ev, 3.6, path ("jp8_demo_brass.wav").c_str(), sr);
    }
    // 2) Warm pad
    {
        std::vector<Ev> ev;
        for (int n : { 45, 52, 57, 60, 64 }) ev.push_back ({ 0.05, 0, n });
        for (int n : { 45, 52, 57, 60, 64 }) ev.push_back ({ 3.0, 1, n });
        render (patches[8].p, ev, 4.6, path ("jp8_demo_pad.wav").c_str(), sr);
    }
    // 3) Sync lead phrase (C1 SYNC SWEEP)
    {
        std::vector<Ev> ev;
        int notes[] = { 60, 67, 64, 72, 67, 60 };
        double t = 0.1;
        for (int n : notes) { ev.push_back ({ t, 0, n }); ev.push_back ({ t + 0.28, 1, n }); t += 0.34; }
        render (patches[16].p, ev, 2.5, path ("jp8_demo_sync.wav").c_str(), sr);
    }
    // 4) Arpeggio
    {
        std::vector<Ev> ev;
        for (int n : { 48, 55, 60, 64 }) ev.push_back ({ 0.02, 0, n });
        for (int n : { 48, 55, 60, 64 }) ev.push_back ({ 4.2, 1, n });
        render (patches[24].p, ev, 5.2, path ("jp8_demo_arp.wav").c_str(), sr);
    }
    // 5) Unison lead (H1 JUMP LEAD)
    {
        std::vector<Ev> ev;
        int notes[] = { 62, 65, 69, 72, 69, 65 };
        double t = 0.1;
        for (int n : notes) { ev.push_back ({ t, 0, n }); ev.push_back ({ t + 0.3, 1, n }); t += 0.36; }
        render (patches[56].p, ev, 2.6, path ("jp8_demo_unison.wav").c_str(), sr);
    }
    // 6) Bass line (A8 FAT BASS)
    {
        std::vector<Ev> ev;
        int notes[] = { 36, 36, 43, 36, 41, 36, 43, 46 };
        double t = 0.05;
        for (int n : notes) { ev.push_back ({ t, 0, n }); ev.push_back ({ t + 0.18, 1, n }); t += 0.22; }
        render (patches[7].p, ev, 2.1, path ("jp8_demo_bass.wav").c_str(), sr);
    }
    // 7) Super Saw riff (H2 SUPER SAW)
    {
        std::vector<Ev> ev;
        int notes[] = { 64, 67, 69, 71, 69, 67, 64, 71, 74 };
        double t = 0.08;
        for (int n : notes) { ev.push_back ({ t, 0, n }); ev.push_back ({ t + 0.34, 1, n }); t += 0.4; }
        render (patches[57].p, ev, 4.2, path ("jp8_demo_supersaw.wav").c_str(), sr);
    }
    // 8) Super Saw Pad chord (H3 SUPER SAW PAD)
    {
        std::vector<Ev> ev;
        for (int n : { 45, 52, 57, 60, 64 }) ev.push_back ({ 0.05, 0, n });
        for (int n : { 45, 52, 57, 60, 64 }) ev.push_back ({ 4.0, 1, n });
        render (patches[58].p, ev, 5.6, path ("jp8_demo_supersaw_pad.wav").c_str(), sr);
    }
    return 0;
}