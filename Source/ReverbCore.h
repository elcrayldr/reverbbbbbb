// CRAY LDR VOCAL SPACE - motor de reverb (C++ puro, sin dependencias de JUCE)
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace cray
{
constexpr float kPi = 3.14159265358979323846f;

struct Params
{
    int   engine = 0;                       // 0 HALL, 1 ROOM, 2 PLATE, 3 CHAMBER
    float size = 0.5f, decaySec = 2.0f, preDelayMs = 0.0f;
    float erLevel = 0.5f, erSpread = 0.5f;
    float modRate = 0.8f, modDepth = 0.3f;
    float lowCut = 80.0f, highCut = 12000.0f, damping = 0.4f;
    float deEss = 0.0f, deEssFreq = 7200.0f, deEssThreshold = -30.0f, deEssRange = 6.0f;
    float deEssAttack = 2.0f, deEssRelease = 90.0f;
    int deEssMode = 0, deEssType = 1;
    bool deEssAudition = false, deEssStereoLink = true;
    float duck = 0.0f;
    float mix = 1.0f;
};

struct DelayLine
{
    std::vector<float> buf;
    int w = 0, mask = 0;
    void prepare (int maxSamples)
    {
        int n = 1;
        while (n < maxSamples + 4) n <<= 1;
        buf.assign ((size_t) n, 0.0f);
        mask = n - 1;
        w = 0;
    }
    void clear() { std::fill (buf.begin(), buf.end(), 0.0f); w = 0; }
    inline void push (float x) { buf[(size_t) w] = x; w = (w + 1) & mask; }
    // d >= 1 (muestras de retardo, fraccional)
    inline float read (float d) const
    {
        const int di = (int) d;
        const float fr = d - (float) di;
        const float a = buf[(size_t) ((w - di) & mask)];
        const float b = buf[(size_t) ((w - di - 1) & mask)];
        return a + fr * (b - a);
    }
};

struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void reset() { z1 = z2 = 0; }
    inline float process (float x)
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
    void set (float nb0, float nb1, float nb2, float a0, float na1, float na2)
    {
        b0 = nb0 / a0; b1 = nb1 / a0; b2 = nb2 / a0; a1 = na1 / a0; a2 = na2 / a0;
    }
    static float clampFc (float fc, float sr) { return std::min (std::max (fc, 10.0f), sr * 0.45f); }
    void lowpass (float fc, float q, float sr)
    {
        const float w = 2 * kPi * clampFc (fc, sr) / sr, c = std::cos (w), s = std::sin (w), al = s / (2 * q);
        set ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void highpass (float fc, float q, float sr)
    {
        const float w = 2 * kPi * clampFc (fc, sr) / sr, c = std::cos (w), s = std::sin (w), al = s / (2 * q);
        set ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void bandpass (float fc, float q, float sr)
    {
        const float w = 2 * kPi * clampFc (fc, sr) / sr, c = std::cos (w), s = std::sin (w), al = s / (2 * q);
        set (al, 0, -al, 1 + al, -2 * c, 1 - al);
    }
};

struct Allpass
{
    DelayLine d;
    float g = 0.6f, delay = 100.0f;
    inline float process (float x)
    {
        const float z = d.read (delay);
        const float v = x - g * z;
        d.push (v);
        return z + g * v;
    }
};

struct Smooth
{
    float v = 0, c = 0.01f;
    void setTime (float sec, float sr) { c = 1.0f - std::exp (-1.0f / (sec * sr)); }
    inline float next (float t) { v += c * (t - v); return v; }
};

class VocalSpaceCore
{
public:
    void prepare (double sampleRate)
    {
        sr = (float) sampleRate;
        for (int c = 0; c < 2; ++c)
        {
            pre[c].prepare ((int) (0.27f * sr));
            erLine[c].prepare ((int) (0.27f * sr));
            for (int k = 0; k < 4; ++k) ap[c][k].d.prepare ((int) (0.04f * sr));
        }
        for (int i = 0; i < 8; ++i) fdn[i].prepare ((int) (0.34f * sr));

        for (auto* s : { &sizeSm, &decSm, &erSm }) s->setTime (0.15f, sr);
        pdSm.setTime (0.08f, sr);
        for (auto* s : { &mixSm, &erLvSm, &duckSm, &modSm }) s->setTime (0.03f, sr);

        dsAtk = 1.0f - std::exp (-1.0f / (0.001f * sr));
        dsRel = 1.0f - std::exp (-1.0f / (0.080f * sr));
        dkAtk = 1.0f - std::exp (-1.0f / (0.005f * sr));
        dkRel = 1.0f - std::exp (-1.0f / (0.200f * sr));

        for (int k = 0; k < 8; ++k)
        {
            erGain[k] = (k & 1 ? -1.0f : 1.0f) * 0.75f * std::pow (0.80f, (float) k);
            erTapL[k] = kErL[k];
            erTapR[k] = kErR[k];
        }
        primed = false;
        reset();
    }

    void reset()
    {
        for (int c = 0; c < 2; ++c)
        {
            pre[c].clear(); erLine[c].clear();
            for (int k = 0; k < 4; ++k) ap[c][k].d.clear();
            hp[c].reset(); lp[c].reset(); preDsBp[c].reset(); postDsBp[c].reset();
        }
        for (int i = 0; i < 8; ++i) { fdn[i].clear(); fdnLp[i] = 0; g[i] = 0; dlen[i] = 100; }
        for (int c = 0; c < 2; ++c) preDsEnv[c] = postDsEnv[c] = 0.0f;
        preDsLinkedEnv = postDsLinkedEnv = dkEnv = 0; lfoPhase = 0; counter = 0;
        grLast = wetLast = 0;
    }

    float getGrDb() const { return grLast; }
    float getWetLevel() const { return wetLast; }

    void process (float* L, float* R, int n, const Params& p)
    {
        const Cfg cfg = engineCfg (p.engine);
        const float dampT = std::min (std::max (p.damping + cfg.dampOffset, 0.0f), 1.0f);
        dampA = std::exp (-2.0f * kPi * (16000.0f * std::pow (0.09f, dampT)) / sr);

        for (int c = 0; c < 2; ++c)
        {
            hp[c].highpass (p.lowCut, 0.7071f, sr);
            lp[c].lowpass (p.highCut, 0.7071f, sr);
            preDsBp[c].bandpass (p.deEssFreq, 1.4f, sr);
            postDsBp[c].bandpass (p.deEssFreq, 1.4f, sr);
            for (int k = 0; k < 4; ++k)
            {
                ap[c][k].g = cfg.diffusion;
                ap[c][k].delay = std::max (1.0f, kApMs[k] * (c == 0 ? 1.0f : 1.07f) * 0.001f * sr);
            }
        }
        const float dsThr = std::min (std::max (p.deEssThreshold, -60.0f), -6.0f);
        const float dsRange = std::min (std::max (p.deEssRange * p.deEss, 0.0f), 18.0f);
        const float dsAtk = 1.0f - std::exp (-1.0f / (std::max (0.1f, p.deEssAttack) * 0.001f * sr));
        const float dsRel = 1.0f - std::exp (-1.0f / (std::max (10.0f, p.deEssRelease) * 0.001f * sr));
        const bool dsPre = p.deEssMode == 0 || p.deEssMode == 2;
        const bool dsPost = p.deEssMode == 1 || p.deEssMode == 2;
        const float stageRange = p.deEssMode == 2 ? dsRange * 0.5f : dsRange;
        const float tgtSize = (0.4f + 1.6f * p.size) * cfg.sizeMul;
        const float tgtDec = std::min (std::max (p.decaySec, 0.1f), 30.0f);
        const float tgtPd = std::max (1.0f, p.preDelayMs * 0.001f * sr);
        const float tgtEr = 0.4f + 1.6f * p.erSpread;
        const float tgtErLv = p.erLevel * cfg.erMul;
        const float tgtMod = p.modDepth * 0.0015f * sr;
        const float lfoInc = p.modRate / sr;

        if (! primed)
        {
            sizeSm.v = tgtSize; decSm.v = tgtDec; pdSm.v = tgtPd; erSm.v = tgtEr;
            mixSm.v = p.mix; erLvSm.v = tgtErLv; duckSm.v = p.duck; modSm.v = tgtMod;
            updateGains (tgtSize, tgtDec);
            primed = true;
        }

        float grMax = 0.0f, wetPk = 0.0f;

        for (int s = 0; s < n; ++s)
        {
            const float dl = L[s], dr = R[s];
            const float size = sizeSm.next (tgtSize);
            const float dec = decSm.next (tgtDec);
            const float pd = pdSm.next (tgtPd);
            const float ersp = erSm.next (tgtEr);
            const float mixv = mixSm.next (p.mix);
            const float erLv = erLvSm.next (tgtErLv);
            const float duckv = duckSm.next (p.duck);
            const float modS = modSm.next (tgtMod);
            if ((counter++ & 7) == 0) updateGains (size, dec);

            // envolvente del dry para ducking
            const float lvl = std::max (std::fabs (dl), std::fabs (dr));
            dkEnv += (lvl > dkEnv ? dkAtk : dkRel) * (lvl - dkEnv);

            // PRE de-esser: limpia la excitacion antes de entrar en la reverb.
            float sl = dl, sr2 = dr, grDb = 0.0f;
            if (p.deEss > 0.001f && dsPre)
            {
                const float bandL = preDsBp[0].process (dl);
                const float bandR = preDsBp[1].process (dr);
                preDsEnv[0] += (std::fabs (bandL) > preDsEnv[0] ? dsAtk : dsRel) * (std::fabs (bandL) - preDsEnv[0]);
                preDsEnv[1] += (std::fabs (bandR) > preDsEnv[1] ? dsAtk : dsRel) * (std::fabs (bandR) - preDsEnv[1]);
                const float linkedDet = std::max (std::fabs (bandL), std::fabs (bandR));
                preDsLinkedEnv += (linkedDet > preDsLinkedEnv ? dsAtk : dsRel) * (linkedDet - preDsLinkedEnv);
                const float envL = p.deEssStereoLink ? preDsLinkedEnv : preDsEnv[0];
                const float envR = p.deEssStereoLink ? preDsLinkedEnv : preDsEnv[1];
                const float grL = std::min (std::max (20.0f * std::log10 (envL + 1.0e-9f) - dsThr, 0.0f), stageRange);
                const float grR = std::min (std::max (20.0f * std::log10 (envR + 1.0e-9f) - dsThr, 0.0f), stageRange);
                const float gainL = std::pow (10.0f, -grL / 20.0f);
                const float gainR = std::pow (10.0f, -grR / 20.0f);
                if (p.deEssType == 0) { sl *= gainL; sr2 *= gainR; }
                else { sl -= bandL * (1.0f - gainL); sr2 -= bandR * (1.0f - gainR); }
                grDb = std::max (grL, grR);
                if (p.deEssAudition) { sl = bandL; sr2 = bandR; }
                grMax = std::max (grMax, grDb);
            }

            // pre-delay
            pre[0].push (sl); pre[1].push (sr2);
            const float pl = pre[0].read (pd), pr = pre[1].read (pd);

            // primeras reflexiones
            erLine[0].push (pl); erLine[1].push (pr);
            float erl = 0, err = 0;
            for (int k = 0; k < 8; ++k)
            {
                erl += erLine[0].read (std::max (1.0f, erTapL[k] * 0.001f * sr * ersp)) * erGain[k];
                err += erLine[1].read (std::max (1.0f, erTapR[k] * 0.001f * sr * ersp)) * erGain[k];
            }

            // difusion de entrada
            float xl = pl, xr = pr;
            for (int k = 0; k < 4; ++k) { xl = ap[0][k].process (xl); xr = ap[1][k].process (xr); }

            // FDN 8 lineas
            float y[8], v[8];
            for (int i = 0; i < 8; ++i)
            {
                const float lfo = std::sin (2.0f * kPi * (lfoPhase + (float) i * 0.125f));
                y[i] = fdn[i].read (std::max (1.0f, dlen[i] + lfo * modS));
            }
            lfoPhase += lfoInc;
            if (lfoPhase >= 1.0f) lfoPhase -= 1.0f;

            const float oL = (y[0] - y[2] + y[4] - y[6]) * 0.5f;
            const float oR = (y[1] - y[3] + y[5] - y[7]) * 0.5f;

            for (int i = 0; i < 8; ++i)
            {
                fdnLp[i] = (1.0f - dampA) * y[i] + dampA * fdnLp[i];
                v[i] = fdnLp[i] * g[i];
            }
            hadamard8 (v);
            static constexpr float sgn[8] = { 1, 1, -1, 1, -1, -1, 1, -1 };
            for (int i = 0; i < 8; ++i)
                fdn[i].push (v[i] + ((i & 1) ? xr : xl) * sgn[i] * kInject);

            float wl = oL * kFdnOut + erl * erLv;
            float wr = oR * kFdnOut + err * erLv;

            // tono
            wl = hp[0].process (lp[0].process (wl));
            wr = hp[1].process (lp[1].process (wr));

            // POST de-esser: controla sibilancia ya presente en el retorno.
            if (p.deEss > 0.001f && dsPost)
            {
                const float bandL = postDsBp[0].process (wl);
                const float bandR = postDsBp[1].process (wr);
                postDsEnv[0] += (std::fabs (bandL) > postDsEnv[0] ? dsAtk : dsRel) * (std::fabs (bandL) - postDsEnv[0]);
                postDsEnv[1] += (std::fabs (bandR) > postDsEnv[1] ? dsAtk : dsRel) * (std::fabs (bandR) - postDsEnv[1]);
                const float linkedDet = std::max (std::fabs (bandL), std::fabs (bandR));
                postDsLinkedEnv += (linkedDet > postDsLinkedEnv ? dsAtk : dsRel) * (linkedDet - postDsLinkedEnv);
                const float envL = p.deEssStereoLink ? postDsLinkedEnv : postDsEnv[0];
                const float envR = p.deEssStereoLink ? postDsLinkedEnv : postDsEnv[1];
                const float grL = std::min (std::max (20.0f * std::log10 (envL + 1.0e-9f) - dsThr, 0.0f), stageRange);
                const float grR = std::min (std::max (20.0f * std::log10 (envR + 1.0e-9f) - dsThr, 0.0f), stageRange);
                const float gainL = std::pow (10.0f, -grL / 20.0f);
                const float gainR = std::pow (10.0f, -grR / 20.0f);
                if (p.deEssType == 0) { wl *= gainL; wr *= gainR; }
                else { wl -= bandL * (1.0f - gainL); wr -= bandR * (1.0f - gainR); }
                grDb = std::max (grL, grR);
                if (p.deEssAudition) { wl = bandL; wr = bandR; }
                grMax = std::max (grMax, grDb);
            }

            // ducking
            const float dg = 1.0f - duckv * std::min (1.0f, dkEnv * 4.0f);
            wl *= dg; wr *= dg;
            wetPk = std::max (wetPk, std::max (std::fabs (wl), std::fabs (wr)));

            const float wetG = std::sin (mixv * kPi * 0.5f);
            const float dryG = std::cos (mixv * kPi * 0.5f);
            L[s] = dl * dryG + wl * wetG;
            R[s] = dr * dryG + wr * wetG;
        }
        grLast = grMax;
        wetLast = wetPk;
    }

private:
    struct Cfg { float sizeMul, diffusion, erMul, dampOffset; };
    static Cfg engineCfg (int e)
    {
        switch (e)
        {
            case 1:  return { 0.45f, 0.50f, 1.00f,  0.05f };   // ROOM
            case 2:  return { 0.60f, 0.75f, 0.15f, -0.15f };   // PLATE
            case 3:  return { 0.75f, 0.55f, 0.90f,  0.15f };   // CHAMBER
            default: return { 1.30f, 0.65f, 0.70f,  0.00f };   // HALL
        }
    }

    static inline void hadamard8 (float* v)
    {
        for (int s = 1; s < 8; s <<= 1)
            for (int i = 0; i < 8; i += 2 * s)
                for (int j = i; j < i + s; ++j)
                {
                    const float a = v[j], b = v[j + s];
                    v[j] = a + b; v[j + s] = a - b;
                }
        for (int i = 0; i < 8; ++i) v[i] *= 0.35355339f;
    }

    void updateGains (float size, float decay)
    {
        for (int i = 0; i < 8; ++i)
        {
            const float lenSec = kBaseMs[i] * size * 0.001f;
            dlen[i] = std::max (2.0f, lenSec * sr);
            g[i] = std::pow (10.0f, -3.0f * lenSec / decay);
        }
    }

    static constexpr float kBaseMs[8] = { 29.7f, 37.1f, 41.1f, 43.7f, 53.3f, 59.9f, 67.1f, 73.3f };
    static constexpr float kErL[8] = { 7.3f, 12.9f, 19.1f, 26.3f, 34.7f, 43.1f, 52.9f, 63.7f };
    static constexpr float kErR[8] = { 9.1f, 15.7f, 22.3f, 29.9f, 38.3f, 47.9f, 58.1f, 69.3f };
    static constexpr float kApMs[4] = { 4.7f, 7.9f, 11.3f, 14.9f };
    static constexpr float kInject = 0.35f;
    static constexpr float kFdnOut = 1.6f;

    float sr = 48000.0f;
    DelayLine pre[2], erLine[2], fdn[8];
    Allpass ap[2][4];
    Biquad hp[2], lp[2], preDsBp[2], postDsBp[2];
    Smooth sizeSm, decSm, pdSm, erSm, mixSm, erLvSm, duckSm, modSm;
    float erGain[8] {}, erTapL[8] {}, erTapR[8] {};
    float fdnLp[8] {}, g[8] {}, dlen[8] {};
    float dampA = 0.5f, lfoPhase = 0, dkEnv = 0, dkAtk = 0.1f, dkRel = 0.001f;
    float preDsEnv[2] {}, postDsEnv[2] {}, preDsLinkedEnv = 0.0f, postDsLinkedEnv = 0.0f;
    float grLast = 0, wetLast = 0;
    int counter = 0;
    bool primed = false;
};
} // namespace cray
