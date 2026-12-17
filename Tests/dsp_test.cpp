// Testes do motor KAPUKA. Sai com codigo != 0 se algo falhar.
#include "DSP.h"
#include <cstdio>
#include <cstdlib>
#include <vector>

using namespace kapuka;
static const double fs = 96000.0;
static int failures = 0;

static void check (bool ok, const char* what, double value)
{
    std::printf ("%s  %-52s %8.3f\n", ok ? "ok  " : "FAIL", what, value);
    if (! ok) ++failures;
}

typedef std::vector<float> Buf;

static Buf sine (double f, double amp, double seconds = 2.0)
{
    Buf b ((size_t) (fs * seconds));
    for (size_t i = 0; i < b.size(); ++i) b[i] = (float) (amp * std::sin (2.0 * kPi * f * (double) i / fs));
    return b;
}

// bateria sintetica a 140 BPM: kick, tarola, hats; pico a -6 dBFS
static Buf drums()
{
    Buf b ((size_t) (fs * 6.0), 0.0f);
    const double beat = 60.0 / 140.0;
    unsigned seed = 1;
    for (size_t i = 0; i < b.size(); ++i)
    {
        const double t = (double) i / fs;
        const double tk = std::fmod (t, beat), ts = std::fmod (t + beat, 2 * beat), th = std::fmod (t, beat / 2);
        seed = seed * 1664525u + 1013904223u;
        const double noise = (double) (seed >> 8) / 8388608.0 - 1.0;
        double v = 0.9 * std::sin (2 * kPi * (50 * tk + 3.0 * (1 - std::exp (-tk * 40)))) * std::exp (-tk * 9);
        v += std::exp (-ts * 22) * (0.45 * noise + 0.35 * std::sin (2 * kPi * 190 * ts));
        v += 0.12 * noise * std::exp (-th * 90);
        b[i] = (float) v;
    }
    float pk = 0;
    for (float v : b) pk = std::max (pk, std::abs (v));
    for (float& v : b) v *= 0.501f / pk;
    return b;
}

static Params neutral()
{
    Params p;
    p.driveOn = p.harmOn = p.compOn = p.liftOn = p.eqOn = false;
    for (bool& on : p.parOn) on = false;
    return p;
}

static Buf run (const Params& p, const Buf& in, double* maxGr = nullptr)
{
    Engine e;
    e.prepare (fs);
    Buf l = in, r = in;
    double gr = 0;
    for (size_t i = 0; i < l.size(); i += 512)
    {
        const int n = (int) std::min<size_t> (512, l.size() - i);
        e.setParams (p);
        e.process (l.data() + i, r.data() + i, n);
        const double g = e.takeGainReduction();
        if (i > l.size() / 4) gr = std::max (gr, g);
    }
    if (maxGr) *maxGr = gr;
    return l;
}

static double db (double g) { return 20.0 * std::log10 (g + 1e-12); }
static double peak (const Buf& b) { double p = 0; for (size_t i = b.size() / 4; i < b.size(); ++i) p = std::max (p, (double) std::abs (b[i])); return p; }
static double rms (const Buf& b)  { double s = 0; for (size_t i = b.size() / 4; i < b.size(); ++i) s += (double) b[i] * b[i]; return std::sqrt (s / (double) (b.size() - b.size() / 4)); }

static double tone (const Buf& b, double f)   // amplitude na frequencia f
{
    double re = 0, im = 0;
    const size_t start = b.size() / 2, n = b.size() - start;
    for (size_t i = start; i < b.size(); ++i)
    {
        const double w = 2 * kPi * f * (double) i / fs;
        re += b[i] * std::cos (w); im += b[i] * std::sin (w);
    }
    return 2.0 * std::sqrt (re * re + im * im) / (double) n;
}

int main()
{
    const Buf d = drums();

    {   // tudo desligado = transparente
        const Buf o = run (neutral(), d);
        double err = 0;
        for (size_t i = 0; i < d.size(); ++i) err = std::max (err, (double) std::abs (o[i] - d[i]));
        check (err < 1e-5, "modulos desligados: transparente (erro max)", err);
    }
    for (int color = 0; color < 3; ++color)
    {
        Params p = neutral(); p.driveOn = true; p.color = color; p.hpf = false;
        const Buf o = run (p, sine (1000, 0.5));
        const double h = (tone (o, 2000) + tone (o, 3000)) / tone (o, 1000);
        check (h > 0.002 && h < 0.2, "drive: harmonicos / fundamental a 1 kHz", h);
        check (std::abs (db (peak (o)) - db (0.5)) < 1.5, "drive: desvio do pico (dB)", db (peak (o)) - db (0.5));
    }
    {
        Params p = neutral(); p.driveOn = true; p.hpf = true;
        const double a = db (tone (run (p, sine (15, 0.25, 4)), 15) / 0.25), b = db (tone (run (p, sine (100, 0.25)), 100) / 0.25);
        check (a < -8, "hi-pass: atenuacao a 15 Hz (dB)", a);
        check (std::abs (b) < 2, "hi-pass: nivel a 100 Hz (dB)", b);
    }
    for (int f = 0; f < 2; ++f)
    {
        const double f0 = f == 0 ? 50 : 80;
        Params p = neutral(); p.harmOn = true; p.harmFreq = f; p.harm = 0.7f;
        const Buf o = run (p, sine (f0, 0.3));
        check (tone (o, 2 * f0) / 0.3 > 0.08, "harmonics: 2a harmonica relativa", tone (o, 2 * f0) / 0.3);
    }
    for (int mode = 0; mode < 2; ++mode)
    {
        Params p = neutral(); p.compOn = true; p.compMode = mode; p.comp = 0.5f;
        double gr = 0;
        run (p, d, &gr);
        check (gr >= 0.9 && gr <= 2.0, mode == 0 ? "comp A: GR max em bateria calibrada (dB)" : "comp B: GR max em bateria calibrada (dB)", gr);
    }
    {   // sinal denso exactamente no alvo: pico -6 dBFS, RMS -12 dBFS
        Buf dense = sine (150, 0.352);
        for (size_t i = 0; i < dense.size(); i += 9600) dense[i] = 0.501f;
        for (int mode = 0; mode < 2; ++mode)
        {
            Params p = neutral(); p.compOn = true; p.compMode = mode; p.comp = 0.5f;
            double gr = 0;
            run (p, dense, &gr);
            check (gr >= 1.0 && gr <= 2.0, "comp: GR no alvo entre 1 e 2 dB", gr);
            p.comp = 1.0f; p.compMix = 1.0f;
            Buf hot = dense; for (float& v : hot) v *= 2.0f;
            run (p, hot, &gr);
            check (gr <= 2.0, "comp: no maximo e a 0 dBFS nao passa de 2 dB", gr);
        }
    }
    {
        Params p = neutral(); p.liftOn = true; p.lift = 0.7f;
        const double g = db (tone (run (p, sine (8000, 0.1)), 8000) / 0.1);
        check (g > -3.0 && g < 7.0, "lift: ganho a 8 kHz (dB)", g);
    }
    {
        const double freqs[5] = { 40, 100, 3000, 10000, 19000 };
        for (int b = 0; b < 5; ++b)
        {
            Params p = neutral(); p.eqOn = true;
            for (float& v : p.eq) v = 0;
            const double ref = tone (run (p, sine (freqs[b], 0.1)), freqs[b]);
            p.eq[b] = 3.0f;
            const double g = db (tone (run (p, sine (freqs[b], 0.1)), freqs[b]) / ref);
            check (g > 1.8 && g < 3.8, "harmonic eq: boost de 3 dB na banda (dB)", g);
        }
    }
    {
        const Params n = neutral();
        const char* names[4] = { "sub: nivel a 50 Hz sobe (dB)", "low: nivel a 400 Hz sobe (dB)", "", "grit: rms da bateria sobe (dB)" };
        Params p = n; p.parOn[0] = true; p.par[0] = 0.8f;
        double g = db (tone (run (p, sine (50, 0.2)), 50) / 0.2);
        check (g > 1.0, names[0], g);
        for (double f : { 60.0, 80.0, 120.0 })
        {
            g = db (tone (run (p, sine (f, 0.2)), f) / 0.2);
            check (g > -1.5, "sub: sem cancelamento de fase na soma (dB)", g);
        }
        p = n; p.parOn[1] = true; p.par[1] = 0.8f;
        g = db (tone (run (p, sine (400, 0.2)), 400) / 0.2);
        check (g > 1.0, names[1], g);
        p = n; p.parOn[3] = true; p.par[3] = 0.8f;
        g = db (rms (run (p, d)) / rms (d));
        check (g > 0.3, names[3], g);
    }
    {
        Params p = neutral(); p.parOn[2] = true; p.par[2] = 1.0f;
        const Buf o = run (p, d);
        check (peak (o) <= peak (d) * 1.001, "loud: nao sobe o pico (dB)", db (peak (o) / peak (d)));
        check (db (rms (o) / rms (d)) > 2.0, "loud: rms sobe (dB)", db (rms (o) / rms (d)));
    }
    {   // preset por defeito, a serio
        Params p;
        double gr = 0;
        const Buf o = run (p, d, &gr);
        std::printf ("    defeito: pico %.2f dBFS (entrada %.2f), rms %.2f dBFS (entrada %.2f), GR %.2f dB\n",
                     db (peak (o)), db (peak (d)), db (rms (o)), db (rms (d)), gr);
        check (peak (o) < 1.0, "defeito: sem clip", db (peak (o)));
        check (gr >= 0.4 && gr <= 1.5, "defeito: GR baixo (bateria sintetica espacada)", gr);
    }
    {   // extremos: tudo no maximo, a 0 dBFS
        Params p; p.drive = p.harm = p.comp = p.compMix = p.lift = 1.0f; p.eqOn = true; for (bool& on : p.parOn) on = true;
        for (float& v : p.eq) v = 6.0f;
        for (float& v : p.par) v = 1.0f;
        Buf in = d; for (float& v : in) v *= 2.0f;
        const Buf o = run (p, in);
        bool finite = true; for (float v : o) finite = finite && std::isfinite (v);
        check (finite && peak (o) < 10.0, "extremos: saida finita (pico, dB)", db (peak (o)));
        const Buf z = run (p, Buf (96000, 0.0f));
        check (peak (z) < 1e-4, "silencio entra, silencio sai", peak (z));
    }

    std::printf ("\n%d falha(s)\n", failures);
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
