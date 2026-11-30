#include "../Source/ReverbCore.h"
#include <cmath>
#include <cstdio>
#include <vector>

namespace
{
constexpr int sampleRate = 48000;
constexpr int numSamples = 16384;

std::vector<float> render (cray::Params p)
{
    cray::VocalSpaceCore core;
    core.prepare (sampleRate);

    std::vector<float> left (numSamples), right (numSamples);
    for (int i = 0; i < numSamples; ++i)
    {
        const float t = (float) i / (float) sampleRate;
        const float env = 0.25f + 0.75f * std::exp (-t * 0.7f);
        const float x = env * (0.16f * std::sin (2.0f * cray::kPi * 440.0f * t)
                             + 0.12f * std::sin (2.0f * cray::kPi * 7100.0f * t));
        left[(size_t) i] = x;
        right[(size_t) i] = x * 0.91f;
    }

    core.process (left.data(), right.data(), numSamples, p);
    std::vector<float> stereo;
    stereo.reserve ((size_t) numSamples * 2);
    for (int i = 0; i < numSamples; ++i)
    {
        stereo.push_back (left[(size_t) i]);
        stereo.push_back (right[(size_t) i]);
    }
    return stereo;
}

double differenceRms (const std::vector<float>& a, const std::vector<float>& b)
{
    double sum = 0.0;
    for (size_t i = 0; i < a.size(); ++i)
    {
        const double d = (double) a[i] - (double) b[i];
        sum += d * d;
    }
    return std::sqrt (sum / (double) a.size());
}

bool finiteAndAudible (const std::vector<float>& x)
{
    double energy = 0.0;
    for (float v : x)
    {
        if (! std::isfinite (v)) return false;
        energy += (double) v * (double) v;
    }
    return energy > 1.0e-12;
}
}

int main()
{
    cray::Params base;
    base.engine = 0;
    base.size = 0.58f;
    base.decaySec = 2.4f;
    base.preDelayMs = 42.0f;
    base.erLevel = 0.55f;
    base.erSpread = 0.62f;
    base.modRate = 0.9f;
    base.modDepth = 0.55f;
    base.lowCut = 140.0f;
    base.highCut = 10500.0f;
    base.damping = 0.45f;
    base.deEss = 0.55f;
    base.deEssFreq = 7100.0f;
    base.deEssThreshold = -38.0f;
    base.deEssRange = 8.0f;
    base.deEssAttack = 1.5f;
    base.deEssRelease = 110.0f;
    base.duck = 0.35f;
    base.mix = 1.0f;

    const auto reference = render (base);
    if (! finiteAndAudible (reference))
    {
        std::fprintf (stderr, "FAIL: reference render is silent or non-finite\n");
        return 1;
    }

    struct Case { const char* name; void (*change) (cray::Params&); };
    const Case cases[] = {
        { "engine", [] (cray::Params& p) { p.engine = 1; } },
        { "size", [] (cray::Params& p) { p.size = 0.82f; } },
        { "decay", [] (cray::Params& p) { p.decaySec = 4.8f; } },
        { "preDelay", [] (cray::Params& p) { p.preDelayMs = 105.0f; } },
        { "ER level", [] (cray::Params& p) { p.erLevel = 0.05f; } },
        { "ER spread", [] (cray::Params& p) { p.erSpread = 0.10f; } },
        { "mod rate", [] (cray::Params& p) { p.modRate = 3.8f; } },
        { "mod depth", [] (cray::Params& p) { p.modDepth = 0.95f; } },
        { "low cut", [] (cray::Params& p) { p.lowCut = 520.0f; } },
        { "high cut", [] (cray::Params& p) { p.highCut = 4200.0f; } },
        { "damping", [] (cray::Params& p) { p.damping = 0.92f; } },
        { "de-ess amount", [] (cray::Params& p) { p.deEss = 0.0f; } },
        { "de-ess frequency", [] (cray::Params& p) { p.deEssFreq = 3500.0f; } },
        { "de-ess threshold", [] (cray::Params& p) { p.deEssThreshold = -18.0f; } },
        { "de-ess range", [] (cray::Params& p) { p.deEssRange = 2.0f; } },
        { "de-ess attack", [] (cray::Params& p) { p.deEssAttack = 12.0f; } },
        { "de-ess release", [] (cray::Params& p) { p.deEssRelease = 320.0f; } },
        { "de-ess post mode", [] (cray::Params& p) { p.deEssMode = 1; } },
        { "de-ess dual mode", [] (cray::Params& p) { p.deEssMode = 2; } },
        { "de-ess wide type", [] (cray::Params& p) { p.deEssType = 0; } },
        { "de-ess audition", [] (cray::Params& p) { p.deEssAudition = true; } },
        { "de-ess stereo link", [] (cray::Params& p) { p.deEssStereoLink = false; } },
        { "duck", [] (cray::Params& p) { p.duck = 1.0f; } },
        { "mix", [] (cray::Params& p) { p.mix = 0.25f; } }
    };

    int failures = 0;
    for (const auto& test : cases)
    {
        auto changed = base;
        test.change (changed);
        const auto output = render (changed);
        const double delta = differenceRms (reference, output);
        const bool ok = finiteAndAudible (output) && delta > 1.0e-7;
        std::printf ("%s: %s (delta RMS %.9f)\n", test.name, ok ? "PASS" : "FAIL", delta);
        if (! ok) ++failures;
    }

    // MIX=0 debe ser dry puro, sin duplicacion ni alteracion.
    auto dryParams = base;
    dryParams.mix = 0.0f;
    cray::VocalSpaceCore dryCore;
    dryCore.prepare (sampleRate);
    std::vector<float> l (256), r (256), originalL (256), originalR (256);
    for (int i = 0; i < 256; ++i)
    {
        l[(size_t) i] = originalL[(size_t) i] = 0.2f * std::sin (0.07f * (float) i);
        r[(size_t) i] = originalR[(size_t) i] = 0.17f * std::sin (0.07f * (float) i);
    }
    dryCore.process (l.data(), r.data(), 256, dryParams);
    double dryError = 0.0;
    for (int i = 0; i < 256; ++i)
        dryError += std::abs ((double) l[(size_t) i] - originalL[(size_t) i])
                  + std::abs ((double) r[(size_t) i] - originalR[(size_t) i]);
    const bool dryOk = dryError < 1.0e-5;
    std::printf ("MIX=0 dry transparency: %s (error %.9f)\n", dryOk ? "PASS" : "FAIL", dryError);
    if (! dryOk) ++failures;

    std::printf ("Core parameter smoke tests: %d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
