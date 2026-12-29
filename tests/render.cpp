// render <in.f32> <out.f32> <automation.f32> <keepSub 0|1> <sampleRate> <block>
// in/out: interleaved stereo float32. automation: one knob value per sample frame.
#include "../src/TransitionEngine.h"
#include <cstdio>
#include <cstdlib>
#include <chrono>
static std::vector<float> load (const char* p)
{
    std::vector<float> v; if (auto* f = std::fopen (p, "rb")) { std::fseek (f, 0, SEEK_END); v.resize ((size_t) std::ftell (f) / 4);
    std::rewind (f); if (std::fread (v.data(), 4, v.size(), f) != v.size()) v.clear(); std::fclose (f); } return v;
}
int main (int argc, char** argv)
{
    if (argc < 7) return 2;
    auto x = load (argv[1]), k = load (argv[3]);
    const bool keep = std::atoi (argv[4]) != 0; const double sr = std::atof (argv[5]); const int block = std::atoi (argv[6]);
    const int n = (int) std::min (x.size() / 2, k.size()); if (n == 0 || block < 1) return 3;
    tfx::Engine e; e.setTargets (k[0], keep); e.prepare (sr);
    std::vector<float> l ((size_t) block), r ((size_t) block);
    const auto t0 = std::chrono::steady_clock::now();
    for (int p = 0; p < n; p += block)
    {
        const int m = std::min (block, n - p);
        for (int i = 0; i < m; ++i) { l[(size_t) i] = x[(size_t) (2 * (p + i))]; r[(size_t) i] = x[(size_t) (2 * (p + i) + 1)]; }
        e.setTargets (k[(size_t) p], keep); e.process (l.data(), r.data(), m);
        for (int i = 0; i < m; ++i) { x[(size_t) (2 * (p + i))] = l[(size_t) i]; x[(size_t) (2 * (p + i) + 1)] = r[(size_t) i]; }
    }
    std::printf ("%.4f\n", std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / (n / sr));
    auto* f = std::fopen (argv[2], "wb"); std::fwrite (x.data(), 4, (size_t) n * 2, f); std::fclose (f);
}
