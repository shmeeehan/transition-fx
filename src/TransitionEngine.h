#pragma once
// The whole sound of Transition FX. No JUCE in here, so it can be tested on its own.

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace tfx
{
constexpr double pi = 3.14159265358979323846;

// ---- Things worth tweaking -------------------------------------------------
constexpr double openHz        = 20000.0; // low-pass position just off zero
constexpr double closedHz      = 30.0;    // low-pass position at 100%, Keep Sub off
constexpr double keepSubHz     = 120.0;   // low-pass position at 100%, Keep Sub on
constexpr double reverbSeconds = 6.0;     // time for the tail to fall by 60 dB
constexpr double reverbLowCut  = 220.0;   // keeps mud out of the tail
constexpr double reverbStart   = 0.15;    // knob position where the reverb appears
constexpr double reverbLevel   = 0.95;    // reverb level at 100%
constexpr double knobGlideMs   = 25.0;    // smoothing, so jumps do not click
// ----------------------------------------------------------------------------

struct Smoothed
{
    double value = 0, target = 0, coeff = 1;
    void prepare (double sr, double ms)  { coeff = 1.0 - std::exp (-1000.0 / (ms * sr)); }
    void snap (double v)                 { value = target = v; }
    double next()
    {
        value += coeff * (target - value);
        if (std::abs (target - value) < 1.0e-6) value = target;
        return value;
    }
};

// State-variable filter that stays stable while its cutoff moves quickly.
struct SvfCoeffs
{
    double a1 = 0, a2 = 0, a3 = 0, k = 1;
    void set (double hz, double q, double sr)
    {
        const double g = std::tan (pi * std::min (hz, 0.45 * sr) / sr);
        k  = 1.0 / q;
        a1 = 1.0 / (1.0 + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }
};

struct Svf
{
    double s1 = 0, s2 = 0, band = 0, low = 0;
    void reset() { s1 = s2 = band = low = 0; }
    double lowpass (double x, const SvfCoeffs& c)
    {
        const double v3 = x - s2;
        band = c.a1 * s1 + c.a2 * v3;
        low  = s2 + c.a2 * s1 + c.a3 * v3;
        s1 = 2.0 * band - s1;
        s2 = 2.0 * low - s2;
        return low;
    }
    double highpass (double x, const SvfCoeffs& c)
    {
        const double l = lowpass (x, c);
        return x - c.k * band - l;
    }
};

struct Delay
{
    std::vector<float> data;
    int pos = 0;
    void prepare (int n)       { data.assign ((size_t) std::max (n, 4), 0.0f); pos = 0; }
    void clear()               { std::fill (data.begin(), data.end(), 0.0f); }
    void push (double x)       { data[(size_t) pos] = (float) x; if (++pos == (int) data.size()) pos = 0; }
    double read (double d) const
    {
        const int size = (int) data.size();
        const int whole = (int) d;
        const double frac = d - whole;
        int a = pos - whole;     if (a < 0) a += size;
        int b = a - 1;           if (b < 0) b += size;
        return data[(size_t) a] * (1.0 - frac) + data[(size_t) b] * frac;
    }
};

struct Diffuser
{
    Delay line; double length = 1;
    void prepare (double samples) { length = std::floor (samples); line.prepare ((int) samples + 4); }
    double process (double x)
    {
        const double d = line.read (length);
        const double v = x + 0.62 * d;
        line.push (v);
        return d - 0.62 * v;
    }
};

class Reverb
{
public:
    void prepare (double sr)
    {
        static constexpr std::array<double, 8> ms { 41.3, 47.9, 55.1, 61.7, 70.3, 79.1, 88.7, 97.3 };
        for (size_t i = 0; i < 8; ++i)
        {
            length[i] = ms[i] * 0.001 * sr;
            lines[i].prepare ((int) length[i] + 32 + (int) (0.001 * sr));
            gain[i]  = std::pow (10.0, -3.0 * ms[i] * 0.001 / reverbSeconds);
            phase[i] = (double) i / 8.0;
            phaseInc[i] = (0.11 + 0.037 * (double) i) / sr;
        }
        static constexpr std::array<double, 4> dl { 4.7, 7.9, 12.3, 19.1 }, dr { 5.3, 8.7, 11.1, 17.9 };
        for (size_t i = 0; i < 4; ++i)
        {
            diffL[i].prepare (dl[i] * 0.001 * sr);
            diffR[i].prepare (dr[i] * 0.001 * sr);
        }
        depth = 0.00025 * sr;
        damp  = 1.0 - std::exp (-2.0 * pi * 6500.0 / sr);
        reset();
    }

    void reset()
    {
        for (auto& l : lines) l.clear();
        for (auto& d : diffL) d.line.clear();
        for (auto& d : diffR) d.line.clear();
        store.fill (0.0);
    }

    void process (double inL, double inR, double& outL, double& outR)
    {
        for (auto& d : diffL) inL = d.process (inL);
        for (auto& d : diffR) inR = d.process (inR);

        std::array<double, 8> v;
        double sum = 0;
        for (size_t i = 0; i < 8; ++i)
        {
            phase[i] += phaseInc[i];
            if (phase[i] >= 1.0) phase[i] -= 1.0;
            const double tri = 4.0 * std::abs (phase[i] - 0.5) - 1.0;
            const double raw = lines[i].read (length[i] + depth * (1.0 + tri));
            store[i] += damp * (raw - store[i]);
            v[i] = store[i] * gain[i];
            sum += v[i];
        }
        outL = 0.5 * (v[0] - v[2] + v[4] - v[6]);
        outR = 0.5 * (v[1] - v[3] + v[5] - v[7]);
        for (size_t i = 0; i < 8; ++i)
            lines[i].push (v[i] - 0.25 * sum + 0.5 * ((i & 1) ? inR : inL));
    }

private:
    std::array<Delay, 8> lines;
    std::array<double, 8> length {}, gain {}, phase {}, phaseInc {}, store {};
    std::array<Diffuser, 4> diffL, diffR;
    double depth = 0, damp = 1;
};

class Engine
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        knob.prepare (sr, knobGlideMs);
        sub.prepare (sr, knobGlideMs);
        cutCoeffs.set (reverbLowCut, 0.70710678, sr);
        reverb.prepare (sr);
        reset();
    }

    void reset()
    {
        for (auto& c : ch) c = {};
        reverb.reset();
        knob.snap (knob.target);
        sub.snap (sub.target);
    }

    // Call from the audio thread, once per block or more often.
    void setTargets (double transition, bool keepSub)
    {
        knob.target = std::clamp (transition, 0.0, 1.0);
        sub.target  = keepSub ? 1.0 : 0.0;
    }

    // Stereo in place. For mono, pass the same pointer twice.
    void process (float* left, float* right, int n)
    {
        const bool mono = left == right;
        for (int i = 0; i < n; ++i)
        {
            const double a = knob.next();
            const double s = sub.next();

            const double t      = std::max (0.0, (a - 0.03) / 0.97);
            const double bottom = closedHz * std::pow (keepSubHz / closedHz, s);
            const double cutoff = openHz * std::pow (bottom / openHz, t);
            const double blend  = std::min (1.0, a / 0.03); // exact dry signal at zero
            lpA.set (cutoff, 0.54119610, sr);
            lpB.set (cutoff, 1.30656296, sr);
            sendLp.set (std::max (cutoff, 1100.0), 0.70710678, sr);

            const double r   = std::clamp ((a - reverbStart) / (1.0 - reverbStart), 0.0, 1.0);
            const double wet = reverbLevel * r * r * (3.0 - 2.0 * r);

            double send[2], dry[2];
            const double in[2] { left[i], right[i] };
            for (int c = 0; c < 2; ++c)
            {
                auto& f = ch[(size_t) c];
                const double swept = f.lp2.lowpass (f.lp1.lowpass (in[c], lpA), lpB);
                dry[c]  = in[c] + blend * (swept - in[c]);
                send[c] = f.sendLp.lowpass (f.sendHp.highpass (in[c], cutCoeffs), sendLp);
            }

            double wl, wr;
            reverb.process (send[0], send[1], wl, wr);

            if (mono)
                left[i] = (float) (dry[0] + wet * 0.5 * (wl + wr));
            else
            {
                left[i]  = (float) (dry[0] + wet * wl);
                right[i] = (float) (dry[1] + wet * wr);
            }
        }
    }

private:
    struct Channel { Svf lp1, lp2, sendHp, sendLp; };
    std::array<Channel, 2> ch;
    SvfCoeffs cutCoeffs, lpA, lpB, sendLp;
    Smoothed knob, sub;
    Reverb reverb;
    double sr = 44100;
};
} // namespace tfx
