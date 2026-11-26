#include "IRBuilder.h"
#include <algorithm>
#include <cmath>

namespace
{
    // Passe-haut biquad (RBJ), 12 dB/oct
    struct HighPass
    {
        double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
        double x1 = 0, x2 = 0, y1 = 0, y2 = 0;

        HighPass (double fc, double sr)
        {
            const double w0 = juce::MathConstants<double>::twoPi * fc / sr;
            const double cw = std::cos (w0), sw = std::sin (w0);
            const double q = 0.7071, alpha = sw / (2.0 * q);
            const double a0 = 1.0 + alpha;
            b0 = ((1.0 + cw) * 0.5) / a0;
            b1 = -(1.0 + cw) / a0;
            b2 = b0;
            a1 = (-2.0 * cw) / a0;
            a2 = (1.0 - alpha) / a0;
        }

        float process (float x)
        {
            const double y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
            x2 = x1; x1 = x; y2 = y1; y1 = y;
            return (float) y;
        }
    };
}

static juce::AudioBuffer<float> buildClassic (const IRSettings& s, double sr)
{
    const int L = juce::jmax (16, s.lengthSamples);
    juce::AudioBuffer<float> ir (2, L);

    // Bruit déterministe : la même IR est reconstruite à chaque fois (pas de "saut" de son)
    juce::Random rngA (0x5e7a1), rngB (0x5e7b2);

    // Courbe de décroissance : plus "shape" est haut, plus la montée inversée est tardive
    const double k = juce::jmap ((double) s.shape, 1.2, 11.0);

    // Filtrage qui s'assombrit au fil de la queue (comme une vraie salle)
    const double nyqSafe = 0.45 * sr;
    const double fcStart = juce::jmin (18000.0, nyqSafe);
    const double fcEnd   = juce::jmin (nyqSafe, 500.0 * std::pow (30.0, (double) s.tone)); // 500 Hz .. 15 kHz

    const float  w     = juce::jlimit (0.0f, 1.0f, s.width);
    const float  normW = 1.0f / std::sqrt ((1.0f - w) * (1.0f - w) + w * w);

    const int fadeIn  = juce::jmax (1, (int) (0.003 * sr));  // 3 ms : adoucit l'attaque de la queue
    const int fadeOut = juce::jmax (1, L / 8);                // la fin de queue part du silence

    double lpA1 = 0, lpA2 = 0, lpB1 = 0, lpB2 = 0;
    HighPass hpL (s.lowCutHz, sr), hpR (s.lowCutHz, sr);

    auto* l = ir.getWritePointer (0);
    auto* r = ir.getWritePointer (1);

    for (int n = 0; n < L; ++n)
    {
        const double t  = (double) n / (double) L;
        const double fc = fcStart * std::pow (fcEnd / fcStart, t);
        const double a  = 1.0 - std::exp (-juce::MathConstants<double>::twoPi * fc / sr);

        const double na = rngA.nextFloat() * 2.0 - 1.0;
        const double nb = rngB.nextFloat() * 2.0 - 1.0;

        // deux passe-bas 1 pôle en cascade (12 dB/oct)
        lpA1 += a * (na - lpA1);  lpA2 += a * (lpA1 - lpA2);
        lpB1 += a * (nb - lpB1);  lpB2 += a * (lpB1 - lpB2);

        double env = std::exp (-k * t);
        if (n < fadeIn)
            env *= 0.5 - 0.5 * std::cos (juce::MathConstants<double>::pi * n / fadeIn);
        if (n >= L - fadeOut)
        {
            const double u = (double) (L - 1 - n) / (double) fadeOut;
            env *= 0.5 - 0.5 * std::cos (juce::MathConstants<double>::pi * u);
        }

        const float left  = (float) (lpA2 * env);
        const float right = (float) (((1.0f - w) * lpA2 + w * lpB2) * normW * env);

        l[n] = hpL.process (left);
        r[n] = hpR.process (right);
    }

    // Normalisation en énergie : volume perçu stable quelle que soit la longueur
    double energy = 0.0;
    for (int ch = 0; ch < 2; ++ch)
    {
        auto* d = ir.getReadPointer (ch);
        for (int n = 0; n < L; ++n)
            energy += (double) d[n] * d[n];
    }
    energy *= 0.5;
    if (energy > 0.0)
        ir.applyGain ((float) (0.8 / std::sqrt (energy)));

    // Inversion dans le temps : c'est ce qui crée l'effet "reverse"
    for (int ch = 0; ch < 2; ++ch)
    {
        auto* d = ir.getWritePointer (ch);
        std::reverse (d, d + L);
    }

    return ir;
}

// ============================================================ Moteur "salle" (v2.2)
// Réseau de lignes à retard rétro-bouclées (FDN 16 lignes, matrice de Hadamard),
// précédé d'allpass de diffusion. Chaque ligne a un filtre d'absorption : les aigus
// meurent plus vite que les basses, comme dans une vraie salle. Les retards sont
// légèrement modulés (anti-résonance métallique) et les sorties gauche / droite
// sont prises sur des combinaisons différentes des lignes (stéréo décorrélée).
namespace
{
    struct LowPass   // biquad RBJ, 12 dB/oct
    {
        double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
        double x1 = 0, x2 = 0, y1 = 0, y2 = 0;

        LowPass (double fc, double sr)
        {
            const double w0 = juce::MathConstants<double>::twoPi * fc / sr;
            const double cw = std::cos (w0), sw = std::sin (w0);
            const double alpha = sw / (2.0 * 0.7071);
            const double a0 = 1.0 + alpha;
            b0 = ((1.0 - cw) * 0.5) / a0;
            b1 = (1.0 - cw) / a0;
            b2 = b0;
            a1 = (-2.0 * cw) / a0;
            a2 = (1.0 - alpha) / a0;
        }

        double process (double x)
        {
            const double y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
            x2 = x1; x1 = x; y2 = y1; y1 = y;
            return y;
        }
    };

    struct Allpass   // allpass de Schroeder
    {
        std::vector<double> buf;
        int idx = 0;
        double g = 0.7;

        Allpass (int len, double gain) : buf ((size_t) juce::jmax (1, len), 0.0), g (gain) {}

        double process (double x)
        {
            const double d = buf[(size_t) idx];
            const double w = x + g * d;
            buf[(size_t) idx] = w;
            if (++idx >= (int) buf.size()) idx = 0;
            return d - g * w;
        }
    };

    struct ModDelay  // ligne à retard à lecture fractionnaire modulée
    {
        std::vector<double> buf;
        int mask = 0, w = 0;
        double base = 0, depth = 0, phase = 0, inc = 0;

        void init (double baseSamples, double depthSamples, double rateHz, double phase0, double sr)
        {
            base  = baseSamples;
            depth = juce::jmin (depthSamples, baseSamples * 0.25);
            const int need = (int) std::ceil (base + depth) + 4;
            int size = 1;
            while (size < need) size <<= 1;
            buf.assign ((size_t) size, 0.0);
            mask  = size - 1;
            phase = phase0;
            inc   = juce::MathConstants<double>::twoPi * rateHz / sr;
        }

        double read()
        {
            const double d  = base + depth * std::sin (phase);
            phase += inc;
            const double rp = (double) w - d;
            const double fl = std::floor (rp);
            const double fr = rp - fl;
            const int i = (int) fl;
            return buf[(size_t) (i & mask)] * (1.0 - fr) + buf[(size_t) ((i + 1) & mask)] * fr;
        }

        void write (double x)
        {
            buf[(size_t) w] = x;
            w = (w + 1) & mask;
        }
    };

    // Hadamard 16x16 normalisé (orthogonal : énergie conservée dans la boucle)
    inline void hadamard16 (double* v)
    {
        for (int h = 1; h < 16; h <<= 1)
            for (int i = 0; i < 16; i += h << 1)
                for (int j = i; j < i + h; ++j)
                {
                    const double a = v[j], b = v[j + h];
                    v[j] = a + b;
                    v[j + h] = a - b;
                }
        for (int i = 0; i < 16; ++i)
            v[i] *= 0.25;
    }

    // Entier impair qui n'est divisible ni par 3, 5 ou 7 (évite les résonances communes)
    int roughPrime (double x)
    {
        int n = juce::jmax (3, (int) std::round (x)) | 1;
        while (n % 3 == 0 || n % 5 == 0 || n % 7 == 0)
            n += 2;
        return n;
    }

    struct CharacterSpec
    {
        double minDelayMs, maxDelayMs;     // retards du FDN
        int    nbDiffusers;                // allpass en série avant le FDN
        double diffMinMs, diffMaxMs, diffGain;
        double hfMin, hfMax;               // RT60 des aigus / RT60 médium (selon TONE)
        double lowMult;                    // RT60 des basses / RT60 médium
        double modMs, modRate;             // modulation des retards
        double erLevel, erMinMs, erMaxMs;  // réflexions précoces (0 = aucune)
        double directDiffuse;              // part de la diffusion envoyée directement en sortie
        double bloom;                      // 0 = attaque immédiate, sinon constante (fraction de L)
    };

    const CharacterSpec& specFor (int c)
    {
        static const CharacterSpec room  { 7.0,  37.0,  4, 1.1,  5.3, 0.62, 0.40, 0.90, 1.05, 0.20, 0.55, 0.40, 3.0,  48.0, 0.55, 0.0 };
        static const CharacterSpec hall  { 23.0, 113.0, 4, 3.9, 13.1, 0.68, 0.28, 0.75, 1.20, 0.65, 0.40, 0.14, 11.0, 85.0, 0.35, 0.0 };
        static const CharacterSpec plate { 5.0,  27.0,  6, 0.7,  6.1, 0.74, 0.60, 1.00, 0.90, 0.22, 0.85, 0.0,  0.0,  0.0,  0.60, 0.0 };
        static const CharacterSpec cloud { 37.0, 149.0, 6, 7.3, 31.0, 0.74, 0.32, 0.80, 1.25, 1.40, 0.30, 0.0,  0.0,  0.0,  0.25, 0.16 };
        switch (c)
        {
            case IRBuilder::room:  return room;
            case IRBuilder::plate: return plate;
            case IRBuilder::cloud: return cloud;
            default:               return hall;
        }
    }

    juce::AudioBuffer<float> buildRoomEngine (const IRSettings& s, double sr)
    {
        juce::ScopedNoDenormals noDenormals;

        const int L = juce::jmax (16, s.lengthSamples);
        const auto& cs = specFor (s.character);
        constexpr int N = 16;

        // Décroissance : même logique que la v2 (SHAPE règle la pente sur la durée de la montée).
        // L'amplitude perd k népers sur L : RT60 (60 dB = 6,908 népers) = 6,908 * L / k
        const double k     = juce::jmap ((double) s.shape, 1.2, 11.0);
        const double rt60  = 6.908 * ((double) L / sr) / k;
        const double tone  = juce::jlimit (0.0, 1.0, (double) s.tone);
        const double rtLow = rt60 * cs.lowMult;
        const double rtHf  = rt60 * juce::jmap (tone, cs.hfMin, cs.hfMax);

        // --- Retards du FDN (série géométrique, légèrement décalée de façon déterministe)
        juce::Random rng (0x5e11 + s.character * 977);
        ModDelay lines[N];
        double   gDc[N], pole[N], state[N];
        for (int i = 0; i < N; ++i)
        {
            const double t  = (double) i / (N - 1);
            const double ms = cs.minDelayMs * std::pow (cs.maxDelayMs / cs.minDelayMs, t)
                            * (1.0 + 0.06 * (rng.nextDouble() - 0.5));
            const double m  = (double) roughPrime (ms * 0.001 * sr);
            const double rate = cs.modRate * (0.7 + 0.6 * rng.nextDouble());
            lines[i].init (m, cs.modMs * 0.001 * sr, rate, rng.nextDouble() * juce::MathConstants<double>::twoPi, sr);

            // Filtre d'absorption 1 pôle (Jot) : gain gLow au grave, gHf à Nyquist
            const double gLow = std::pow (10.0, -3.0 * m / (rtLow * sr));
            const double gHf  = std::pow (10.0, -3.0 * m / (rtHf  * sr));
            pole[i]  = (gLow - gHf) / (gLow + gHf);
            gDc[i]   = gLow * (1.0 - pole[i]);
            state[i] = 0.0;
        }

        // Vecteurs de sortie gauche / droite : signes pseudo-aléatoires différents
        double outL[N], outR[N], inG[N];
        for (int i = 0; i < N; ++i)
        {
            outL[i] = rng.nextBool() ? 1.0 : -1.0;
            outR[i] = rng.nextBool() ? 1.0 : -1.0;
            inG[i]  = rng.nextBool() ? 1.0 : -1.0;
        }
        // garantit des sorties bien différentes (au moins la moitié des signes opposés)
        for (int i = 0; i < N; i += 2)
            outR[i] = -outL[i];

        // --- Diffusion : deux chaînes (G / D) d'allpass aux longueurs différentes
        std::vector<Allpass> diffL, diffR;
        for (int d = 0; d < cs.nbDiffusers; ++d)
        {
            const double t  = cs.nbDiffusers > 1 ? (double) d / (cs.nbDiffusers - 1) : 0.0;
            const double ms = cs.diffMinMs * std::pow (cs.diffMaxMs / cs.diffMinMs, t);
            diffL.emplace_back (roughPrime (ms * 0.001 * sr), cs.diffGain);
            diffR.emplace_back (roughPrime (ms * 1.13 * 0.001 * sr), cs.diffGain);
        }

        // --- Réflexions précoces (pièce / salle) : impulsions éparses, différentes à G et D
        std::vector<std::pair<int, double>> erL, erR;
        if (cs.erLevel > 0.0)
        {
            const int nbTaps = 12;
            for (int ch = 0; ch < 2; ++ch)
                for (int t = 0; t < nbTaps; ++t)
                {
                    const double u   = ((double) t + rng.nextDouble()) / nbTaps;
                    const double ms  = cs.erMinMs + (cs.erMaxMs - cs.erMinMs) * u * u;
                    const int    pos = (int) (ms * 0.001 * sr);
                    const double amp = cs.erLevel * (1.0 - 0.75 * u) * (rng.nextBool() ? 1.0 : -1.0);
                    if (pos < L)
                        (ch == 0 ? erL : erR).push_back ({ pos, amp });
                }
        }

        std::vector<double> rawL ((size_t) L, 0.0), rawR ((size_t) L, 0.0);
        double v[N];
        const double inScale = 1.0 / std::sqrt ((double) N);

        for (int n = 0; n < L; ++n)
        {
            const double x  = (n == 0) ? 1.0 : 0.0;
            const double dl = diffL.empty() ? x : [&] { double y = x; for (auto& a : diffL) y = a.process (y); return y; }();
            const double dr = diffR.empty() ? x : [&] { double y = x; for (auto& a : diffR) y = a.process (y); return y; }();

            double yl = 0.0, yr = 0.0;
            for (int i = 0; i < N; ++i)
            {
                const double o = lines[i].read();
                state[i] = gDc[i] * o + pole[i] * state[i];   // absorption
                v[i] = state[i];
                yl += outL[i] * state[i];
                yr += outR[i] * state[i];
            }

            hadamard16 (v);
            for (int i = 0; i < N; ++i)
                lines[i].write (v[i] + inG[i] * inScale * ((i & 1) ? dr : dl));

            rawL[(size_t) n] = yl * inScale + cs.directDiffuse * dl;
            rawR[(size_t) n] = yr * inScale + cs.directDiffuse * dr;
        }

        for (auto& [pos, amp] : erL) rawL[(size_t) pos] += amp;
        for (auto& [pos, amp] : erR) rawR[(size_t) pos] += amp;

        // --- Mise en forme : couleur (TONE), coupe-bas 24 dB/oct, largeur, fondus
        const double nyqSafe = 0.45 * sr;
        const double bright  = s.character == IRBuilder::plate ? 1.4 : (s.character == IRBuilder::cloud ? 0.9 : 1.0);
        const double toneFc  = juce::jmin (nyqSafe, bright * 3000.0 * std::pow (6.0, tone)); // 3 kHz .. 18 kHz
        LowPass lpL (toneFc, sr), lpR (toneFc, sr);
        const double lc = juce::jlimit (10.0, nyqSafe, (double) s.lowCutHz);
        HighPass hpL1 (lc, sr), hpL2 (lc, sr), hpR1 (lc, sr), hpR2 (lc, sr);

        const double w = juce::jlimit (0.0, 1.0, (double) s.width);
        const int fadeIn  = juce::jmax (1, (int) (0.003 * sr));
        const int fadeOut = juce::jmax (1, L / 8);
        // Nuage : attaque douce (max 70 ms) -> une fois inversé, le souffle se pose sur le transient
        const double bloomTau = juce::jmin (cs.bloom * (double) L, 0.070 * sr);

        juce::AudioBuffer<float> ir (2, L);
        auto* l = ir.getWritePointer (0);
        auto* r = ir.getWritePointer (1);

        for (int n = 0; n < L; ++n)
        {
            double a = hpL2.process (hpL1.process ((float) lpL.process (rawL[(size_t) n])));
            double b = hpR2.process (hpR1.process ((float) lpR.process (rawR[(size_t) n])));

            const double mid  = 0.5 * (a + b);
            const double side = 0.5 * (a - b) * w;
            a = mid + side;
            b = mid - side;

            double env = 1.0;
            if (n < fadeIn)
                env *= 0.5 - 0.5 * std::cos (juce::MathConstants<double>::pi * n / fadeIn);
            if (bloomTau > 0.0)
                env *= 1.0 - std::exp (-(double) n / bloomTau);
            if (n >= L - fadeOut)
            {
                const double u = (double) (L - 1 - n) / (double) fadeOut;
                env *= 0.5 - 0.5 * std::cos (juce::MathConstants<double>::pi * u);
            }

            l[n] = (float) (a * env);
            r[n] = (float) (b * env);
        }

        return ir;
    }
}

juce::AudioBuffer<float> IRBuilder::build (const IRSettings& s, double sr)
{
    if (s.character == classic)
        return buildClassic (s, sr);

    auto ir = buildRoomEngine (s, sr);
    const int L = ir.getNumSamples();

    // Normalisation en énergie (comme la v2) : volume perçu stable quels que soient longueur et caractère
    double energy = 0.0;
    for (int ch = 0; ch < 2; ++ch)
    {
        auto* d = ir.getReadPointer (ch);
        for (int n = 0; n < L; ++n)
            energy += (double) d[n] * d[n];
    }
    energy *= 0.5;
    if (energy > 0.0)
        ir.applyGain ((float) (0.8 / std::sqrt (energy)));

    // Inversion dans le temps : c'est ce qui crée l'effet "reverse"
    for (int ch = 0; ch < 2; ++ch)
    {
        auto* d = ir.getWritePointer (ch);
        std::reverse (d, d + L);
    }
    return ir;
}

std::vector<float> IRBuilder::envelope (const juce::AudioBuffer<float>& ir, int nbBins)
{
    std::vector<float> env ((size_t) nbBins, 0.0f);
    const int L = ir.getNumSamples();
    if (L == 0 || nbBins <= 0)
        return env;

    float peak = 0.0f;
    for (int b = 0; b < nbBins; ++b)
    {
        const int start = (int) ((int64_t) b * L / nbBins);
        const int end   = juce::jmax (start + 1, (int) ((int64_t) (b + 1) * L / nbBins));
        double sum = 0.0;
        for (int ch = 0; ch < ir.getNumChannels(); ++ch)
        {
            auto* d = ir.getReadPointer (ch);
            for (int n = start; n < end; ++n)
                sum += (double) d[n] * d[n];
        }
        const float rms = (float) std::sqrt (sum / ((end - start) * ir.getNumChannels()));
        env[(size_t) b] = rms;
        peak = juce::jmax (peak, rms);
    }

    if (peak > 0.0f)
        for (auto& v : env)
            v /= peak;

    return env;
}

std::vector<float> IRBuilder::peaks (const juce::AudioBuffer<float>& buf, int nbCols)
{
    std::vector<float> out ((size_t) juce::jmax (0, nbCols) * 2, 0.0f);
    const int L = buf.getNumSamples();
    const int nch = buf.getNumChannels();
    if (L == 0 || nbCols <= 0 || nch == 0)
        return out;

    float peak = 0.0f;
    for (int c = 0; c < nbCols; ++c)
    {
        const int start = (int) ((int64_t) c * L / nbCols);
        const int end   = juce::jmax (start + 1, (int) ((int64_t) (c + 1) * L / nbCols));
        float mn = 0.0f, mx = 0.0f;
        for (int n = start; n < end && n < L; ++n)
        {
            float v = 0.0f;   // mono (moyenne des canaux), comme l'affichage d'un DAW
            for (int ch = 0; ch < nch; ++ch)
                v += buf.getSample (ch, n);
            v /= (float) nch;
            mn = juce::jmin (mn, v);
            mx = juce::jmax (mx, v);
        }
        out[(size_t) c * 2]     = mn;
        out[(size_t) c * 2 + 1] = mx;
        peak = juce::jmax (peak, juce::jmax (-mn, mx));
    }
    if (peak > 0.0f)
        for (auto& v : out)
            v /= peak;
    return out;
}
