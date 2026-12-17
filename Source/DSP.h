#pragma once

#include <algorithm>
#include <array>
#include <cmath>

// KAPUKA drum-bus engine: serie (Drive -> Peso -> Cola -> Brilho -> Harmonic EQ)
// + 4 paralelos (Sub, Low, Grit somados; Loud em crossfade que preserva o pico).
// Desenho original. Nenhum codigo ou dados de plugins comerciais.
// Independente do JUCE, para poder ser testado isoladamente.

namespace kapuka
{
constexpr double kPi = 3.14159265358979323846;
constexpr double kButter = 0.70710678118;

inline double kDensity = 0.5, kDensGain = 1.6;   // densidade em serie (soft clip relativo ao pico)
inline double kBodyGain = 1.2;   // reforco de corpo do modulo Harmonics

inline double dbToGain (double db) { return std::pow (10.0, db / 20.0); }

// tanh rapido (Pade), monotono e limitado a +-1
inline double softTanh (double x) noexcept
{
    if (x > 3.0)  return 1.0;
    if (x < -3.0) return -1.0;
    const double x2 = x * x;
    return x * (27.0 + x2) / (27.0 + 9.0 * x2);
}

// saturador assimetrico com ganho unitario para sinais pequenos
struct Shaper
{
    double k = 1.0, b = 0.0, tb = 0.0, norm = 1.0;
    void set (double drive, double bias) noexcept
    {
        k = drive; b = bias; tb = softTanh (b);
        const double slope = (softTanh (b + 1.0e-4) - softTanh (b - 1.0e-4)) / 2.0e-4;
        norm = 1.0 / (k * slope);
    }
    inline double operator() (double x) const noexcept { return (softTanh (k * x + b) - tb) * norm; }
};

//==============================================================================
class Biquad
{
public:
    void reset() noexcept { z1 = z2 = 0.0; }

    inline double process (double x) noexcept
    {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }

    void lowpass (double fs, double f, double q) noexcept
    {
        const Pre p (fs, f, q);
        set ((1 - p.cs) * 0.5, 1 - p.cs, (1 - p.cs) * 0.5, 1 + p.al, -2 * p.cs, 1 - p.al);
    }
    void highpass (double fs, double f, double q) noexcept
    {
        const Pre p (fs, f, q);
        set ((1 + p.cs) * 0.5, -(1 + p.cs), (1 + p.cs) * 0.5, 1 + p.al, -2 * p.cs, 1 - p.al);
    }
    void bandpass (double fs, double f, double q) noexcept   // 0 dB no centro
    {
        const Pre p (fs, f, q);
        set (p.al, 0.0, -p.al, 1 + p.al, -2 * p.cs, 1 - p.al);
    }
    void peak (double fs, double f, double q, double db) noexcept
    {
        const Pre p (fs, f, q);
        const double A = std::pow (10.0, db / 40.0);
        set (1 + p.al * A, -2 * p.cs, 1 - p.al * A, 1 + p.al / A, -2 * p.cs, 1 - p.al / A);
    }

private:
    struct Pre
    {
        double cs, al;
        Pre (double fs, double f, double q) noexcept
        {
            const double w = 2.0 * kPi * std::min (std::max (f, 5.0), fs * 0.45) / fs;
            cs = std::cos (w);
            al = std::sin (w) / (2.0 * q);
        }
    };
    void set (double B0, double B1, double B2, double A0, double A1, double A2) noexcept
    {
        b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0;
    }
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
};

inline double onePole (double fs, double ms) { return 1.0 - std::exp (-1.0 / (ms * 0.001 * fs)); }

struct Follower
{
    double a = 1.0, r = 1.0, v = 0.0;
    void set (double fs, double attMs, double relMs) noexcept { a = onePole (fs, attMs); r = onePole (fs, relMs); }
    inline double process (double x) noexcept { v += (x > v ? a : r) * (x - v); return v; }
    void reset() noexcept { v = 0.0; }
};

struct Smooth
{
    double v = 0.0, target = 0.0;
    inline double next (double c) noexcept { v += c * (target - v); return v; }
    void snap() noexcept { v = target; }
};

//==============================================================================
struct Params
{
    bool  driveOn = true;  int color = 0;  float drive = 0.8f;  bool hpf = true;
    bool  harmOn = true;   int harmFreq = 1;  float harm = 0.35f;            // 0 = 50 Hz, 1 = 80 Hz
    bool  compOn = true;   int compMode = 1;  float comp = 0.08f, compMix = 0.9f; // 0 = A (SC 100), 1 = B (SC 40)
    bool  liftOn = true;   float lift = 0.3f;
    bool  eqOn = false;     float eq[5] = { 1.0f, 0.0f, 0.5f, 0.0f, 0.0f };      // dB: 40, 100, 3k, 10k, 20k
    bool  tapPostEq = false;
    bool  parOn[4] = { false, false, false, false };                              // sub, low, loud, grit
    float par[4] = { 0.30f, 0.25f, 0.35f, 0.15f };
};

//==============================================================================
class Engine
{
public:
    static constexpr int kStages = 8;   // "8 canais de consola em serie"

    void prepare (double sampleRate) noexcept
    {
        fs = sampleRate;
        sm = onePole (fs, 15.0);

        for (auto& c : ch)
        {
            c.hpf.highpass (fs, 25.0, kButter);
            c.liftHp.highpass (fs, 6000.0, kButter);
            c.darkLp.lowpass (fs, 11000.0, 0.55);
            c.darkShelf.peak (fs, 7000.0, 0.5, -1.0);
            c.subLp.lowpass (fs, 80.0, kButter);
            c.lowBp.bandpass (fs, 400.0, 0.667);       // ~200..800 Hz
            c.gritHp.highpass (fs, 150.0, kButter);
            c.eqBp[0].bandpass (fs, 40.0, 1.0);
            c.eqBp[1].bandpass (fs, 100.0, 0.9);
            c.eqBp[2].bandpass (fs, 3000.0, 1.0);
            c.eqBp[3].bandpass (fs, 10000.0, 0.6);
            c.eqBp[4].bandpass (fs, 20000.0, 0.6);
        }

        dcR = 1.0 - 2.0 * kPi * 5.0 / fs;
        compRms = onePole (fs, 10.0);
        fast.set (fs, 30.0, 100.0);
        slow.set (fs, 200.0, 800.0);
        subEnv.set (fs, 5.0, 120.0);
        gritFast.set (fs, 0.3, 30.0);
        gritSlow.set (fs, 15.0, 100.0);
        loudEnv.set (fs, 0.5, 70.0);
        loudRel = std::exp (-1.0 / (0.2 * fs));
        serRel = std::exp (-1.0 / (0.25 * fs));
        lastColor = lastHarmF = lastCompMode = -1;
        first = true;
        reset();
    }

    void reset() noexcept
    {
        for (auto& c : ch) c.reset();
        fast.reset(); slow.reset(); subEnv.reset(); gritFast.reset(); gritSlow.reset(); loudEnv.reset();
        compMs = 0.0; loudPk = 0.0; blockGr = 0.0; serPk = 0.0;
    }

    void setParams (const Params& p) noexcept
    {
        if (p.color != lastColor)      updateColor (p.color);
        if (p.harmFreq != lastHarmF)   updateHarm (p.harmFreq);
        if (p.compMode != lastCompMode)
        {
            for (auto& c : ch) c.scHp.highpass (fs, p.compMode == 0 ? 100.0 : 40.0, kButter);
            lastCompMode = p.compMode;
        }

        // Drive: 8 estagios suaves + compensacao para manter o pico calibrado (-6 dBFS)
        const double k = 0.10 + 0.45 * p.drive;
        const double bias = p.color == 1 ? 0.16 : (p.color == 2 ? 0.08 : 0.02);
        stage.set (p.color == 2 ? k * 1.2 : k, bias);
        double up = 0.5, dn = -0.5;
        for (int i = 0; i < kStages; ++i) { up = stage (up); dn = stage (dn); }
        driveMakeup.target = 0.5 / std::max (std::abs (up), std::abs (dn));

        liftSat.set (0.3 + 1.1 * p.lift, 0.22);
        liftMakeup.target = 0.5 / std::max (std::abs (liftSat (0.5)), std::abs (liftSat (-0.5)));

        sDrive.target = p.driveOn ? 1.0 : 0.0;
        sHpf.target   = (p.driveOn && p.hpf) ? 1.0 : 0.0;
        sHarm.target  = p.harmOn ? p.harm : 0.0;
        sComp.target  = p.compOn ? p.compMix : 0.0;
        thresholdDb   = -13.0 - 16.0 * p.comp;
        makeupDb      = 2.0 * p.comp;
        sLift.target  = p.liftOn ? p.lift : 0.0;
        sDark.target  = (p.driveOn || p.liftOn || p.eqOn) ? 1.0 : 0.0;
        for (int b = 0; b < 5; ++b)
            sEq[(size_t) b].target = p.eqOn ? dbToGain (p.eq[b]) - 1.0 : 0.0;

        // taper dos faders paralelos
        const auto taper = [&p] (int i, double max) { return p.parOn[i] ? max * std::pow ((double) p.par[i], 1.5) : 0.0; };
        sSub.target  = taper (0, 1.2);
        sLow.target  = taper (1, 1.4);
        sLoud.target = p.parOn[2] ? (double) p.par[2] : 0.0;
        sGrit.target = taper (3, 1.0);
        tapPost = p.tapPostEq;

        if (first)
        {
            for (auto* s : { &driveMakeup, &liftMakeup, &sDrive, &sHpf, &sDark, &sHarm, &sComp, &sLift,
                             &sSub, &sLow, &sLoud, &sGrit }) s->snap();
            for (auto& s : sEq) s.snap();
            first = false;
        }
    }

    // maxima reducao de ganho (dB, positiva) desde o ultimo takeGainReduction()
    double takeGainReduction() noexcept { const double g = blockGr; blockGr = 0.0; return g; }

    void process (float* L, float* R, int n) noexcept
    {
        float* io[2] = { L, R };

        for (int i = 0; i < n; ++i)
        {
            const double dMix = sDrive.next (sm), dMk = driveMakeup.next (sm), hp = sHpf.next (sm);
            const double harm = sHarm.next (sm);
            double x[2];

            // ---- 1 Drive + HPF   ---- 2 Peso (harmonicos 50/80)
            for (int c = 0; c < 2; ++c)
            {
                auto& s = ch[(size_t) c];
                const double in = io[c][i];

                double d = in;
                for (int k = 0; k < kStages; ++k) d = stage (d);
                d = s.colorB.process (s.colorA.process (d * dMk));
                d = s.dc1.process (d, dcR);
                double y = in + dMix * (d - in);
                y += hp * (s.hpf.process (y) - y);

                const double low = s.harmLp2.process (s.harmLp1.process (y));
                const double env = s.harmEnv.process (std::abs (low));
                const double u = std::max (-1.0, std::min (1.0, low / (env + 1.0e-6)));
                double h = env * (0.65 * (2.0 * u * u - 1.0) + 0.35 * (4.0 * u * u * u - 3.0 * u));
                h = s.harmPostLp.process (s.harmPostHp.process (h));
                y += harm * (1.3 * h + 0.35 * s.harmBp.process (y) + kBodyGain * s.harmBody.process (y));
                x[c] = y;
            }

            // ---- 3 Cola (stereo linked, attack 30 ms, release automatico)
            {
                const double a = ch[0].scHp.process (x[0]), b = ch[1].scHp.process (x[1]);
                compMs += compRms * (std::max (a * a, b * b) - compMs);
                const double over = 10.0 * std::log10 (compMs + 1.0e-12) - thresholdDb;
                constexpr double knee = 6.0, slope = 0.5;   // 2:1
                double gr = 0.0;
                if (2.0 * over > knee)           gr = slope * over;
                else if (2.0 * over > -knee)     gr = slope * (over + knee * 0.5) * (over + knee * 0.5) / (2.0 * knee);
                gr = std::max (fast.process (gr), slow.process (gr));
                if (gr > 1.0) gr = 1.0 + softTanh (gr - 1.0);   // teto: nunca passa de 2 dB

                const double mix = sComp.next (sm);
                const double g = dbToGain (makeupDb - gr);
                blockGr = std::max (blockGr, mix > 0.001 ? gr * mix : 0.0);
                x[0] *= 1.0 + mix * (g - 1.0);
                x[1] *= 1.0 + mix * (g - 1.0);
            }

            // ---- densidade em serie: soft clip relativo ao pico recente; o pico nao sobe
            {
                serPk = std::max (std::max (std::abs (x[0]), std::abs (x[1])), serPk * serRel);
                const double a = kDensity * dMix;
                if (serPk > 1.0e-6 && a > 0.0)
                {
                    const double norm = serPk / std::tanh (kDensGain);
                    for (int c = 0; c < 2; ++c)
                        x[c] += a * (std::tanh (kDensGain * x[c] / serPk) * norm - x[c]);
                }
            }

            // ---- 4 Brilho (pentodo + ar)   ---- Harmonic EQ
            const double lift = sLift.next (sm), lMk = liftMakeup.next (sm), dark = sDark.next (sm);
            double eqAmt[5];
            for (int b = 0; b < 5; ++b) eqAmt[b] = sEq[(size_t) b].next (sm);

            double mainOut[2], tap[2];
            for (int c = 0; c < 2; ++c)
            {
                auto& s = ch[(size_t) c];
                double y = x[c];
                const double sat = s.dc2.process (liftSat (y) * lMk, dcR);
                const double air = s.liftHp.process (y);
                y += 0.8 * lift * (sat - y) + lift * 0.22 * (air + 0.35 * softTanh (3.0 * air));

                {   // roll-off analogico: antes do EQ, para os boosts do EQ continuarem a valer
                    const double tone = y + 0.3 * dark * (s.darkLp.process (y) - y);
                    const double shelved = s.darkShelf.process (tone);
                    y = tone + dark * (shelved - tone);
                }

                double boost = 0.0;
                for (int b = 0; b < 5; ++b)
                {
                    const double band = s.eqBp[(size_t) b].process (y);
                    // parte linear + harmonicos pares e impares, proporcionais ao ganho
                    boost += eqAmt[b] * eqShaper (band);
                }
                const double eqd = y + s.dc3.process (boost, dcR);
                mainOut[c] = eqd;
                tap[c] = tapPost ? eqd : y;
            }

            // ---- paralelos SUB / LOW / GRIT
            const double gSub = sSub.next (sm), gLow = sLow.next (sm), gGrit = sGrit.next (sm);
            {
                double sub[2], grit[2];
                for (int c = 0; c < 2; ++c)
                {
                    sub[c] = ch[(size_t) c].subLp.process (tap[c]);
                    grit[c] = ch[(size_t) c].gritHp.process (tap[c]);
                }

                const double sEnvNow = subEnv.process (std::max (std::abs (sub[0]), std::abs (sub[1])));
                const double subGain = sEnvNow > 0.1 ? std::pow (0.1 / sEnvNow, 0.6) : 1.0;   // ~2.5:1

                const double pk = std::max (std::abs (grit[0]), std::abs (grit[1]));
                const double f = gritFast.process (pk), sl = gritSlow.process (pk);
                const double trans = f > 1.0e-6 ? std::max (0.0, std::min (1.0, (f - sl) / f)) : 0.0;

                for (int c = 0; c < 2; ++c)
                {
                    auto& s = ch[(size_t) c];
                    const double subSat = softTanh (2.2 * sub[c] * subGain) / 1.4;
                    const double lowSig = lowShaper (s.lowBp.process (tap[c]));
                    const double gritSat = s.dc4.process (softTanh (8.0 * grit[c] + 0.35) - softTanh (0.35), dcR)
                                           * 0.5 * (0.45 + 1.4 * trans);
                    mainOut[c] += gSub * subSat + gLow * lowSig + gGrit * gritSat;
                }
            }

            // ---- paralelo LOUD: compressao paralela agressiva (tipo all-buttons), peak-safe
            {
                const double loud = sLoud.next (sm);
                loudPk = std::max (std::max (std::abs (mainOut[0]), std::abs (mainOut[1])), loudPk * loudRel);
                const double env = loudEnv.process (std::max (std::abs (mainOut[0]), std::abs (mainOut[1])));
                if (loudPk > 1.0e-6)
                {
                    // limiar 15 dB abaixo do pico recente, ratio ~10:1, ataque 0,5 ms, release 70 ms
                    const double over = 20.0 * std::log10 ((env + 1.0e-9) / (loudPk * 0.178));
                    const double gr = over > 0.0 ? over * 0.9 : 0.0;
                    const double g = dbToGain (15.0 - gr);   // makeup agressivo: a 0 dB do pico o ganho fica ~+1,5 dB
                    for (int c = 0; c < 2; ++c)
                    {
                        const double z = std::tanh (mainOut[c] * g / loudPk) * loudPk;
                        mainOut[c] += loud * (z - mainOut[c]);
                    }
                }
            }

            L[i] = (float) mainOut[0];
            R[i] = (float) mainOut[1];
        }
    }

private:
    static inline double eqShaper (double b) noexcept
    {
        return (softTanh (1.6 * b + 0.25) - softTanh (0.25)) * 0.665;
    }
    static inline double lowShaper (double b) noexcept
    {
        return (softTanh (2.5 * b + 0.2) - softTanh (0.2)) * 0.5;
    }

    struct DcBlock
    {
        double x1 = 0.0, y1 = 0.0;
        inline double process (double x, double r) noexcept { const double y = x - x1 + r * y1; x1 = x; y1 = y; return y; }
    };

    struct Channel
    {
        Biquad colorA, colorB, hpf, harmLp1, harmLp2, harmPostHp, harmPostLp, harmBp, harmBody,
               scHp, liftHp, subLp, lowBp, gritHp, darkLp, darkShelf;
        std::array<Biquad, 5> eqBp;
        Follower harmEnv;
        DcBlock dc1, dc2, dc3, dc4;

        void reset() noexcept
        {
            for (auto* b : { &colorA, &colorB, &hpf, &harmLp1, &harmLp2, &harmPostHp, &harmPostLp,
                             &harmBody, &harmBp, &scHp, &liftHp, &subLp, &lowBp, &gritHp, &darkLp, &darkShelf }) b->reset();
            for (auto& b : eqBp) b.reset();
            harmEnv.reset();
            dc1 = dc2 = dc3 = dc4 = DcBlock();
        }
    };

    void updateColor (int color) noexcept
    {
        for (auto& c : ch)
        {
            // A: limpa/focada   B: quente   C: densa
            c.colorA.peak (fs, 120.0, 0.7, color == 1 ? 0.8 : (color == 2 ? 0.4 : 0.0));
            c.colorB.peak (fs, color == 2 ? 320.0 : 5000.0, 0.6, color == 2 ? 0.9 : (color == 0 ? 0.5 : -0.4));
        }
        lastColor = color;
    }

    void updateHarm (int index) noexcept
    {
        const double f0 = index == 0 ? 50.0 : 80.0;
        for (auto& c : ch)
        {
            c.harmLp1.lowpass (fs, f0 * 1.5, kButter);
            c.harmLp2.lowpass (fs, f0 * 1.5, kButter);
            c.harmPostHp.highpass (fs, f0 * 1.4, kButter);
            c.harmPostLp.lowpass (fs, f0 * 6.0, kButter);
            c.harmBp.bandpass (fs, f0, 1.2);
            c.harmBody.bandpass (fs, index == 0 ? 100.0 : 130.0, 0.7);   // corpo: 100 a 200 Hz
            c.harmEnv.set (fs, 2.0, 80.0);
        }
        lastHarmF = index;
    }

    double fs = 96000.0, sm = 0.001, dcR = 0.999;
    std::array<Channel, 2> ch;
    Shaper stage, liftSat;
    Smooth driveMakeup, liftMakeup, sDrive, sHpf, sDark, sHarm, sComp, sLift, sSub, sLow, sLoud, sGrit;
    std::array<Smooth, 5> sEq;
    Follower fast, slow, subEnv, gritFast, gritSlow, loudEnv;
    double compRms = 0.001, compMs = 0.0, thresholdDb = -14.0, makeupDb = 1.0;
    double loudPk = 0.0, loudRel = 0.999, blockGr = 0.0, serPk = 0.0, serRel = 0.9998;
    int lastColor = -1, lastHarmF = -1, lastCompMode = -1;
    bool tapPost = false, first = true;
};
} // namespace kapuka
