// pages.h - the ten ERAs pages. Each decade's era.h picks which built-in models each page offers
// (a name, an algorithm and a few voicing numbers); the user's NAM / IR files are listed after them.
// SPDX-License-Identifier: MIT
#pragma once
#include "common.h"
#include "dsp/svf.h"
#include "dsp/delay_line.h"
#include "blocks.h"
#include "dist.h"
#include "amp.h"
#include "mod.h"
#include "delay.h"
#include "filter.h"
#include "files.h"
#include "dsp/delay_line.h"
#include "dsp/tempo.h"
#include <algorithm>
#include <cmath>

namespace eras {

using namespace m6;

struct ModelDef { const char* name; int algo; float v[6]; };
constexpr int kBuiltins = 8;           // built-in models per page in every decade

// Shared 3-band + shelves EQ helper.
struct Shelves
{
    Biquad b[2][5];
    int n = 0;
    void reset() { for (auto& c : b) for (auto& q : c) q.reset(); }
    void set(const BiquadCoeffs* cs, int count) { n = count; for (int c = 0; c < 2; ++c) for (int i = 0; i < count; ++i) b[c][i].setCoeffs(cs[i]); }
    inline float run(float x, int c) { for (int i = 0; i < n; ++i) x = b[c][i].process(x); return x; }
};

// Saturation curves used by preamps, master machines and drive stages.
inline float saturate(int type, float x)
{
    switch (type)
    {
        case 1: return fastTanh(x + 0.18f) - 0.178f;                         // tube: even harmonics
        case 2: { const float y = fastTanh(x); return y - 0.12f * y * y * y; } // transformer: odd, rounded
        case 3: return x / (1.0f + 0.28f * std::fabs(x) + 0.12f * x * x);     // tape: soft knee
        case 4: return clampf(x, -1.0f, 1.0f);                               // digital: clean then hard
        default: return x;                                                   // clean
    }
}

// ================================================================================================ INPUT
// Preamp voicing v[]: saturation type, low shelf dB (90 Hz), mid dB, mid Hz, high shelf dB (8 kHz), low-pass Hz.
// Built-in mics: 0 none, 1 dynamic, 2 ribbon, 3 condenser, 4 room, 5 telephone, 6 tape room, 7 overhead.
class InputPage
{
public:
    void prepare(float sr) { sr_ = sr; room_.prepare(sr); reset(); }
    void reset() { eq_.reset(); micEq_.reset(); hp_[0].reset(); hp_[1].reset(); room_.reset(); }
    void set(const ModelDef* pre, int micAlgo, float gainDb, float warmth, float lowCutHz, float airDb)
    {
        sat_ = pre ? (int)pre->v[0] : 0;
        drive_ = dbToGain(gainDb) * (1.0f + warmth * 3.0f);
        trim_ = 1.0f / (1.0f + warmth * 1.6f);
        warm_ = warmth;
        BiquadCoeffs c[5]; int n = 0;
        if (pre)
        {
            c[n++] = BiquadCoeffs::lowShelf(sr_, 90.0f, 0.7f, pre->v[1]);
            c[n++] = BiquadCoeffs::peak(sr_, std::max(200.0f, pre->v[3]), 0.8f, pre->v[2]);
            c[n++] = BiquadCoeffs::highShelf(sr_, 8000.0f, 0.7f, pre->v[4] + airDb);
            c[n++] = BiquadCoeffs::lowpass(sr_, clampf(pre->v[5], 1000.0f, 0.45f * sr_), 0.7f);
        }
        else c[n++] = BiquadCoeffs::highShelf(sr_, 8000.0f, 0.7f, airDb);
        eq_.set(c, n);
        for (int ch = 0; ch < 2; ++ch) hp_[ch].setLP(lowCutHz, sr_);
        mic_ = micAlgo;
        BiquadCoeffs m[5]; int k = 0;
        switch (micAlgo)
        {
            case 1: m[k++] = BiquadCoeffs::highpass(sr_, 70.0f, 0.7f); m[k++] = BiquadCoeffs::peak(sr_, 4500.0f, 1.0f, 4.0f);
                    m[k++] = BiquadCoeffs::lowpass(sr_, 13000.0f, 0.7f); m[k++] = BiquadCoeffs::lowShelf(sr_, 200.0f, 0.7f, 2.0f); break;
            case 2: m[k++] = BiquadCoeffs::lowShelf(sr_, 150.0f, 0.7f, 3.0f); m[k++] = BiquadCoeffs::lowpass(sr_, 7500.0f, 0.6f);
                    m[k++] = BiquadCoeffs::peak(sr_, 2500.0f, 0.7f, -2.0f); break;
            case 3: m[k++] = BiquadCoeffs::highShelf(sr_, 10000.0f, 0.7f, 3.5f); m[k++] = BiquadCoeffs::peak(sr_, 200.0f, 0.8f, 1.5f); break;
            case 4: m[k++] = BiquadCoeffs::lowShelf(sr_, 300.0f, 0.7f, 2.0f); m[k++] = BiquadCoeffs::lowpass(sr_, 10000.0f, 0.7f); break;
            case 5: m[k++] = BiquadCoeffs::highpass(sr_, 400.0f, 0.9f); m[k++] = BiquadCoeffs::lowpass(sr_, 3200.0f, 0.9f);
                    m[k++] = BiquadCoeffs::peak(sr_, 1500.0f, 1.0f, 5.0f); break;
            case 6: m[k++] = BiquadCoeffs::lowpass(sr_, 9000.0f, 0.7f); m[k++] = BiquadCoeffs::peak(sr_, 120.0f, 0.9f, 2.5f); break;
            case 7: m[k++] = BiquadCoeffs::highpass(sr_, 120.0f, 0.7f); m[k++] = BiquadCoeffs::highShelf(sr_, 9000.0f, 0.7f, 2.5f); break;
            default: break;
        }
        micEq_.set(m, k);
        roomMix_ = (micAlgo == 4) ? 0.35f : (micAlgo == 6 ? 0.25f : (micAlgo == 7 ? 0.2f : 0.0f));
    }
    // Built-in chain (preamp shaping + mic colour). NAM / IR players are run by the plugin.
    inline void processPre(float& l, float& r)
    {
        float io[2] = { l, r };
        for (int c = 0; c < 2; ++c)
        {
            float x = hp_[c].hp(io[c]) * drive_;
            x = saturate(sat_, x * (0.5f + warm_)) / (0.5f + warm_);
            io[c] = eq_.run(x, c) * trim_;
        }
        l = io[0]; r = io[1];
    }
    inline void processMic(float& l, float& r)
    {
        if (mic_ == 0) return;
        l = micEq_.run(l, 0); r = micEq_.run(r, 1);
        if (roomMix_ > 0.0f) { const float s = 0.5f * (l + r); l += room_.process(s, 0) * roomMix_; r += room_.process(s, 1) * roomMix_; }
    }
private:
    float sr_ = 44100.0f, drive_ = 1.0f, trim_ = 1.0f, warm_ = 0.0f, roomMix_ = 0.0f;
    int sat_ = 0, mic_ = 0;
    Shelves eq_, micEq_;
    OnePole hp_[2];
    Room room_;
};

// ================================================================================================ DYNAMICS
// Algorithms: 0 noise gate, 1 swell, 2 comp + gate, 3 opto, 4 FET, 5 vari-mu, 6 VCA bus, 7 limiter, 8 pedal squash.
// Voicing v[]: knee dB, saturation amount, program-dependent release (0..1), detector RMS (0/1).
class DynPage
{
public:
    void prepare(float sr) { sr_ = sr; reset(); }
    void reset() { env_ = 0.0f; gEnv_ = 0.0f; gain_ = 1.0f; gateG_ = 1.0f; swell_ = 0.0f; rms_ = 0.0f; slowRel_ = 0.0f; }
    void set(const ModelDef& m, float thrDb, float ratio, float attMs, float relMs, float gateDb)
    {
        algo_ = m.algo; knee_ = std::max(0.0f, m.v[0]); sat_ = m.v[1]; prog_ = m.v[2]; rmsDet_ = m.v[3] > 0.5f;
        thr_ = thrDb; ratio_ = std::max(1.0f, ratio);
        if (algo_ == 7) ratio_ = 30.0f;
        if (algo_ == 8) { ratio_ = std::max(ratio_, 8.0f); }
        att_ = mpc::dsp::onePoleCoeff(std::max(0.05f, attMs), sr_);
        rel_ = mpc::dsp::onePoleCoeff(std::max(5.0f, relMs), sr_);
        relSlow_ = mpc::dsp::onePoleCoeff(std::max(5.0f, relMs) * 6.0f, sr_);
        gateThr_ = dbToGain(gateDb); gateOn_ = gateDb > -89.0f;
        gAtt_ = mpc::dsp::onePoleCoeff(0.5f, sr_); gRel_ = mpc::dsp::onePoleCoeff(std::max(20.0f, relMs), sr_);
        rmsC_ = mpc::dsp::onePoleCoeff(10.0f, sr_);
        swellC_ = mpc::dsp::onePoleCoeff(std::max(20.0f, attMs * 4.0f), sr_);
        // Auto make-up: half of the gain reduction at the threshold, more for the squash pedal.
        makeup_ = (algo_ == 0 || algo_ == 1) ? 1.0f : dbToGain(-thr_ * (1.0f - 1.0f / ratio_) * (algo_ == 8 ? 0.7f : 0.45f));
    }
    inline void process(float& l, float& r)
    {
        const float a = std::max(std::fabs(l), std::fabs(r));
        float det = a;
        if (rmsDet_) { rms_ += rmsC_ * (a * a - rms_); det = std::sqrt(std::max(rms_, 0.0f)); }
        // Gate (also used by Swell's retrigger).
        float g = 1.0f;
        if (gateOn_ || algo_ == 0)
        {
            const float target = det > gateThr_ ? 1.0f : 0.0f;
            gateG_ += (target > gateG_ ? gAtt_ : gRel_) * (target - gateG_);
            g = gateG_;
        }
        if (algo_ == 0) { l *= g; r *= g; return; }
        if (algo_ == 1)
        {
            // Swell: every new note fades in (violin-style volume swell).
            const bool on = det > dbToGainFast(thr_);
            if (!on) swell_ += rel_ * (0.0f - swell_);
            else swell_ += swellC_ * (1.0f - swell_);
            const float s = swell_ * swell_;
            l *= s; r *= s; return;
        }
        env_ += (det > env_ ? att_ : (prog_ > 0.0f ? lerp(rel_, relSlow_, std::min(1.0f, slowRel_) * prog_) : rel_)) * (det - env_);
        slowRel_ += 0.00002f * ((env_ > dbToGainFast(thr_) ? 1.0f : 0.0f) - slowRel_);
        const float lev = 20.0f * std::log10(env_ + 1e-9f);
        float over = lev - thr_;
        float red = 0.0f;
        if (knee_ > 0.0f && over > -knee_ * 0.5f && over < knee_ * 0.5f)
        { const float t = over + knee_ * 0.5f; red = (1.0f / ratio_ - 1.0f) * t * t / (2.0f * knee_); }
        else if (over > 0.0f) red = over * (1.0f / ratio_ - 1.0f);
        const float gr = dbToGainFast(red) * makeup_ * g;
        l *= gr; r *= gr;
        if (sat_ > 0.0f) { const float k = 1.0f + sat_ * 2.0f; l = fastTanh(l * k) / k; r = fastTanh(r * k) / k; }
    }
    float reductionDb() const { return 0.0f; }
private:
    static inline float dbToGainFast(float db) { return std::exp(db * 0.1151292546f); }
    float sr_ = 44100.0f, thr_ = -20.0f, ratio_ = 4.0f, knee_ = 6.0f, sat_ = 0.0f, prog_ = 0.0f, makeup_ = 1.0f;
    float att_ = 0.1f, rel_ = 0.01f, relSlow_ = 0.001f, env_ = 0.0f, gain_ = 1.0f, slowRel_ = 0.0f;
    float gateThr_ = 0.0f, gAtt_ = 0.1f, gRel_ = 0.01f, gateG_ = 1.0f, gEnv_ = 0.0f, rms_ = 0.0f, rmsC_ = 0.01f;
    float swell_ = 0.0f, swellC_ = 0.001f;
    int algo_ = 3; bool rmsDet_ = false, gateOn_ = false;
};

// ================================================================================================ PITCH
// Modes: 0 shift, 1 octave down, 2 octave up (analog rectifier), 3 drop tune, 4 harmony (scale),
// 5 pitch correct, 6 detune (doubler), 7 octaves (up + down). Mono pitch tracking for 4 and 5.
class PitchTracker
{
public:
    void prepare(float sr)
    {
        sr_ = sr; dec_ = sr > 60000.0f ? 8 : 4;
        buf_.assign(kN * 2, 0.0f); d_.assign(kN / 2, 0.0f);
        lp1_.setLP(1200.0f, sr); lp2_.setLP(1200.0f, sr);
        pos_ = 0; cnt_ = 0; hop_ = 0; hz_ = 0.0f;
    }
    // Feed one input sample; returns the latest pitch in Hz (0 = unvoiced).
    inline float push(float x)
    {
        if (++cnt_ < dec_) return hz_;
        cnt_ = 0;
        const float y = lp2_.lp(lp1_.lp(x));
        buf_[(size_t)pos_] = y; buf_[(size_t)(pos_ + kN)] = y;
        if (++pos_ >= kN) pos_ = 0;
        if (++hop_ >= kHop) { hop_ = 0; analyse(); fresh_ = true; }
        return hz_;
    }
    float hz() const { return hz_; }
    bool takeFresh() { const bool f = fresh_; fresh_ = false; return f; }
private:
    static constexpr int kN = 512, kHop = 64;
    void analyse()
    {
        const float* w = &buf_[(size_t)pos_];          // oldest .. newest, kN samples
        const float rate = sr_ / (float)dec_;
        const int W = kN / 2;
        const int tauMin = (int)(rate / 1000.0f), tauMax = std::min(W - 1, (int)(rate / 60.0f));
        float energy = 0.0f;
        for (int i = 0; i < W; ++i) energy += w[i] * w[i];
        if (energy < 1e-5f) { hz_ = 0.0f; return; }
        // YIN difference + cumulative mean normalised difference.
        float run = 0.0f; int best = -1;
        d_[0] = 1.0f;
        for (int tau = 1; tau <= tauMax; ++tau)
        {
            float s = 0.0f;
            for (int i = 0; i < W; i += 2) { const float df = w[i] - w[i + tau]; s += df * df; }
            run += s;
            d_[(size_t)tau] = run > 0.0f ? s * (float)tau / run : 1.0f;
            if (tau > tauMin + 1 && best < 0 && d_[(size_t)tau - 1] < 0.15f && d_[(size_t)tau - 1] < d_[(size_t)tau]) { best = tau - 1; break; }
        }
        if (best < 0) { hz_ = 0.0f; return; }
        // Parabolic interpolation.
        const float a = d_[(size_t)best - 1], b = d_[(size_t)best], c = d_[(size_t)best + 1];
        const float den = a - 2.0f * b + c;
        const float t = (float)best + (std::fabs(den) > 1e-9f ? 0.5f * (a - c) / den : 0.0f);
        hz_ = rate / t;
    }
    float sr_ = 44100.0f, hz_ = 0.0f;
    int dec_ = 2, pos_ = 0, cnt_ = 0, hop_ = 0;
    bool fresh_ = false;
    std::vector<float> buf_, d_;
    OnePole lp1_, lp2_;
};

class PitchPage
{
public:
    void prepare(float sr)
    {
        sr_ = sr;
        for (auto& p : sh_) p.prepare(sr);
        trk_.prepare(sr);
        ratioS_.setTime(25.0f, sr);
        oct_[0].setLP(80.0f, sr); oct_[1].setLP(80.0f, sr);
        lpDown_[0].setLP(900.0f, sr); lpDown_[1].setLP(900.0f, sr);
        reset();
    }
    void reset() { for (auto& p : sh_) p.reset(); ratioS_.snap(0.0f); }
    // semis: -24..24 (harmony: scale steps -7..7), fine cents, key 0..11, scale index, speed 0..1, mix 0..1.
    void set(int mode, int semis, float fine, int key, int scale, float speed, float mix)
    {
        mode_ = mode; semis_ = semis; fine_ = fine; key_ = key; scale_ = scale; mix_ = mix;
        ratioS_.setTime(1.0f + speed * 180.0f, sr_);
        if (mode_ == 0 || mode_ == 3) { sh_[0].setSemis((float)semis + fine * 0.01f); sh_[1].setSemis((float)semis + fine * 0.01f); }
        if (mode_ == 1) { sh_[0].setSemis(-12.0f); sh_[1].setSemis(-12.0f); }
        if (mode_ == 6) { sh_[0].setSemis(-std::max(3.0f, std::fabs(fine)) * 0.01f); sh_[1].setSemis(std::max(3.0f, std::fabs(fine)) * 0.01f); }
        if (mode_ == 7) { sh_[0].setSemis(12.0f); sh_[1].setSemis(-12.0f); }
    }
    inline void process(float& l, float& r)
    {
        const float dl = l, dr = r, m = 0.5f * (l + r);
        float wl = dl, wr = dr;
        switch (mode_)
        {
            case 0: case 3: wl = sh_[0].process(dl); wr = sh_[1].process(dr); break;
            case 1: wl = lpDown_[0].lp(sh_[0].process(dl)); wr = lpDown_[1].lp(sh_[1].process(dr)); break;
            case 2: { const float a = oct_[0].hp(std::fabs(dl)) * 1.6f, b = oct_[1].hp(std::fabs(dr)) * 1.6f; wl = fastTanh(a + dl * 0.4f); wr = fastTanh(b + dr * 0.4f); break; }
            case 4: case 5:
            {
                const float hz = trk_.push(m);
                float target = semisNow_;
                if (hz > 0.0f && trk_.takeFresh())
                {
                    const float note = 69.0f + 12.0f * std::log2(hz / 440.0f);
                    if (mode_ == 5) { const float snapped = snap(note); target = snapped - note; }
                    else { target = harmony(note) - note; }
                    semisNow_ = target;
                }
                const float s = ratioS_.next(semisNow_);
                if (std::fabs(s - lastSet_) > 0.01f) { sh_[0].setSemis(s); lastSet_ = s; }
                const float y = sh_[0].process(m);
                wl = wr = y;
                if (mode_ == 4) { wl = dl + y; wr = dr + y; }
                break;
            }
            case 6: wl = 0.5f * (dl + sh_[0].process(m)); wr = 0.5f * (dr + sh_[1].process(m)); break;
            case 7: { const float u = sh_[0].process(m), d = lpDown_[0].lp(sh_[1].process(m)); wl = dl + 0.6f * u + 0.8f * d; wr = dr + 0.6f * u + 0.8f * d; break; }
            default: break;
        }
        const float mx = (mode_ == 3) ? 1.0f : mix_;
        l = dl + (wl - dl) * mx; r = dr + (wr - dr) * mx;
    }
private:
    static const int* scaleSteps(int s, int& n)
    {
        static const int maj[7] = {0, 2, 4, 5, 7, 9, 11}, minr[7] = {0, 2, 3, 5, 7, 8, 10}, dor[7] = {0, 2, 3, 5, 7, 9, 10},
                         mix[7] = {0, 2, 4, 5, 7, 9, 10}, pmaj[5] = {0, 2, 4, 7, 9}, pmin[5] = {0, 3, 5, 7, 10},
                         blues[6] = {0, 3, 5, 6, 7, 10}, chrom[12] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
        switch (s) { case 0: n = 7; return maj; case 1: n = 7; return minr; case 2: n = 7; return dor; case 3: n = 7; return mix;
                     case 4: n = 5; return pmaj; case 5: n = 5; return pmin; case 6: n = 6; return blues; default: n = 12; return chrom; }
    }
    float snap(float note) const
    {
        int n; const int* st = scaleSteps(scale_, n);
        float best = note, bd = 99.0f;
        const int base = (int)std::floor(note) - 12;
        for (int o = base; o <= base + 24; ++o)
        {
            const int pc = ((o - key_) % 12 + 12) % 12;
            for (int i = 0; i < n; ++i) if (st[i] == pc) { const float d = std::fabs((float)o - note); if (d < bd) { bd = d; best = (float)o; } }
        }
        return best;
    }
    float harmony(float note) const
    {
        int n; const int* st = scaleSteps(scale_, n);
        const float s = snap(note);
        const int si = (int)std::lround(s);
        const int pc = ((si - key_) % 12 + 12) % 12;
        int idx = 0; for (int i = 0; i < n; ++i) if (st[i] == pc) idx = i;
        int steps = clampi(semis_, -7, 7);
        int oct = 0, j = idx + steps;
        while (j < 0) { j += n; --oct; }
        while (j >= n) { j -= n; ++oct; }
        const int target = si - st[idx] + st[j] + 12 * oct;
        return (float)target + (note - s);           // keep the player's own intonation
    }
    static int clampi(int v, int a, int b) { return v < a ? a : (v > b ? b : v); }
    float sr_ = 44100.0f, fine_ = 0.0f, mix_ = 0.5f, semisNow_ = 0.0f, lastSet_ = 99.0f;
    int mode_ = 0, semis_ = 0, key_ = 0, scale_ = 0;
    m6::Pitch sh_[2];
    PitchTracker trk_;
    Smooth ratioS_;
    OnePole oct_[2], lpDown_[2];
};

// ================================================================================================ DISTORTION
// Algorithms: 0..7 = Model 6 clippers (Screamer, Blues OD, Grit, Crunch Box, Big Fuzz, Round Fuzz,
// Octave Fuzz, Bit Wreck), 8 treble booster, 9 heavy metal, 10 grunge, 11 wave fold, 12 clean boost.
class DistPage
{
public:
    void prepare(float sr)
    {
        sr_ = sr; core_.prepare(sr);
        for (auto& b : extra_) b.reset();
        reset();
    }
    void reset() { core_.reset(); for (int c = 0; c < 2; ++c) { pre_[c].reset(); post_[c].reset(); dc_[c].reset(); } tone_.reset(); }
    void set(int algo, float drive, float tone, float levelDb, float character)
    {
        algo_ = algo;
        // Tone -1..1 tilts bass vs treble; Character is a mid boost / cut.
        const float bass = -tone * 5.0f, treble = tone * 9.0f, mid = character * 10.0f;
        if (algo_ < 8) { core_.set(algo_, drive, bass, mid, treble, levelDb); return; }
        drive_ = drive;
        float preHp = 60.0f, maxG = 40.0f, lp = 6500.0f, midHz = 800.0f, midOff = 0.0f;
        switch (algo_)
        {
            case 8:  preHp = 900.0f; maxG = 30.0f; lp = 9000.0f; midHz = 1800.0f; break;   // treble booster
            case 9:  preHp = 120.0f; maxG = 62.0f; lp = 5200.0f; midHz = 750.0f; midOff = -8.0f; break;  // heavy metal
            case 10: preHp = 80.0f;  maxG = 56.0f; lp = 7000.0f; midHz = 900.0f; midOff = -5.0f; break;  // grunge
            case 11: preHp = 40.0f;  maxG = 30.0f; lp = 12000.0f; break;                    // wave fold
            default: preHp = 30.0f;  maxG = 20.0f; lp = 16000.0f; break;                    // clean boost
        }
        gain_ = dbToGain(2.0f + drive * maxG);
        level_ = dbToGain(levelDb - (algo_ == 12 ? 0.0f : 6.0f * drive)) * (algo_ == 12 ? 1.0f : 0.5f);
        BiquadCoeffs c[3] = { BiquadCoeffs::lowShelf(sr_, 140.0f, 0.7f, bass), BiquadCoeffs::peak(sr_, midHz, 0.8f, mid + midOff),
                              BiquadCoeffs::highShelf(sr_, 2800.0f, 0.7f, treble) };
        tone_.set(c, 3);
        for (int ch = 0; ch < 2; ++ch) { pre_[ch].setLP(preHp, sr_); post_[ch].setLP(lp, sr_); dc_[ch].setLP(12.0f, sr_); }
    }
    inline float process(float x, int c)
    {
        if (algo_ < 8) return core_.process(x, c);
        float y = pre_[c].hp(x) * gain_;
        switch (algo_)
        {
            case 8:  y = fastTanh(y * 0.9f + 0.2f) - 0.197f; break;
            case 9:  y = fastTanh(y); y = fastTanh(y * 4.0f); y = clampf(y * 1.3f, -1.0f, 1.0f); break;
            case 10: y = fastTanh(y * 1.2f + 0.08f * y * y); y = fastTanh(y * 3.0f); break;
            case 11: { const float k = 1.0f + drive_ * 3.0f; y = std::sin(y * 0.5f * k); break; }
            default: y = mpc::dsp::softClip(y * 0.7f); break;
        }
        y = dc_[c].hp(y);
        y = tone_.run(y, c);
        y = post_[c].lp(y);
        return flushDenormal(y * level_);
    }
private:
    float sr_ = 44100.0f, gain_ = 1.0f, level_ = 1.0f, drive_ = 0.5f;
    int algo_ = 0;
    DistPedal core_;
    OnePole pre_[2], post_[2], dc_[2];
    Shelves tone_;
    Biquad extra_[2];
};

// ================================================================================================ AMP
class AmpPage
{
public:
    void prepare(float sr) { sr_ = sr; amp_.prepare(sr); reset(); }
    void reset() { amp_.reset(); post_.reset(); }
    void set(int algo, float gain, float bass, float mid, float treble, float pres, float masterDb)
    {
        amp_.set(algo, kNoCab, gain, bass, mid, treble, pres, 0.0f, masterDb);
        // EQ used after a NAM amp: a passive-style stack.
        BiquadCoeffs c[4] = { BiquadCoeffs::lowShelf(sr_, 110.0f, 0.7f, bass), BiquadCoeffs::peak(sr_, 650.0f, 0.7f, mid),
                              BiquadCoeffs::highShelf(sr_, 2600.0f, 0.7f, treble), BiquadCoeffs::highShelf(sr_, 4500.0f, 0.7f, pres) };
        post_.set(c, 4);
        namIn_ = dbToGain(-12.0f + gain * 30.0f);
        master_ = dbToGain(masterDb);
    }
    inline void process(float& l, float& r) { amp_.process(l, r); }
    float namInputGain() const { return namIn_; }
    inline void postNam(float& l, float& r) { l = post_.run(l, 0) * master_; r = post_.run(r, 1) * master_; }
private:
    float sr_ = 44100.0f, namIn_ = 1.0f, master_ = 1.0f;
    AmpModeler amp_;
    Shelves post_;
};

// ================================================================================================ CAB
// Built-in cabinet algorithms (filter models): v[] = hp, res Hz, res dB, box Hz, box dB, presence Hz / dB, lp.
struct CabShape { float hp, resHz, resDb, boxHz, boxDb, presHz, presDb, lp; };
static const CabShape kCabs[] = {
    { 100.0f, 130.0f, 3.0f, 450.0f, -3.0f, 2400.0f, 3.0f, 4800.0f },   // 0 1x12 open back
    {  90.0f, 110.0f, 3.0f, 500.0f, -2.0f, 2600.0f, 4.0f, 5600.0f },   // 1 2x12 blue alnico (chimey)
    {  85.0f, 115.0f, 3.5f, 420.0f, -3.5f, 2200.0f, 2.5f, 5200.0f },   // 2 2x12 open
    {  80.0f, 140.0f, 2.5f, 500.0f, -2.0f, 2800.0f, 3.5f, 5800.0f },   // 3 4x10
    {  70.0f, 100.0f, 4.5f, 400.0f, -4.0f, 2000.0f, 2.0f, 4300.0f },   // 4 4x12 greenback
    {  75.0f,  95.0f, 5.0f, 380.0f, -5.0f, 2700.0f, 4.0f, 5000.0f },   // 5 4x12 V-type (modern)
    {  40.0f,  70.0f, 4.0f, 350.0f, -2.0f, 1500.0f, 1.5f, 3800.0f },   // 6 1x15 bass
    {  45.0f,  85.0f, 3.0f, 450.0f, -1.5f, 2500.0f, 2.5f, 5500.0f },   // 7 8x10 bass
    { 200.0f, 250.0f, 4.0f, 700.0f, -3.0f, 2000.0f, 5.0f, 3800.0f },   // 8 1x8 tiny
    {  80.0f, 110.0f, 3.0f, 450.0f, -2.0f, 3200.0f, 2.0f, 6500.0f },   // 9 2x12 closed modern
};
constexpr int kNumCabShapes = (int)(sizeof(kCabs) / sizeof(kCabs[0]));

class CabPage
{
public:
    void prepare(float sr) { sr_ = sr; room_.prepare(sr); reset(); }
    void reset() { eq_.reset(); post_.reset(); room_.reset(); }
    // mic: 0 dynamic, 1 ribbon, 2 condenser. position 0 centre .. 1 edge. room 0..1.
    void set(int algo, int mic, float position, float room, float lowCut, float highCut)
    {
        const CabShape& k = kCabs[std::max(0, std::min(algo, kNumCabShapes - 1))];
        BiquadCoeffs c[5] = { BiquadCoeffs::highpass(sr_, k.hp, 0.8f), BiquadCoeffs::peak(sr_, k.resHz, 1.4f, k.resDb),
                              BiquadCoeffs::peak(sr_, k.boxHz, 1.0f, k.boxDb), BiquadCoeffs::peak(sr_, k.presHz, 1.2f, k.presDb),
                              BiquadCoeffs::lowpass(sr_, k.lp, 0.75f) };
        eq_.set(c, 5);
        float micHi = 0.0f, micLp = 16000.0f, micLow = 0.0f;
        if (mic == 0) { micHi = 2.0f; micLp = 11000.0f; }
        else if (mic == 1) { micHi = -4.0f; micLp = 7000.0f; micLow = 2.5f; }
        else { micHi = 2.5f; micLp = 18000.0f; micLow = 1.0f; }
        const float posDb = 3.0f - position * 11.0f;          // edge of the cone is darker
        BiquadCoeffs p[5] = { BiquadCoeffs::highShelf(sr_, 3000.0f, 0.7f, micHi + posDb), BiquadCoeffs::lowShelf(sr_, 160.0f, 0.7f, micLow - position * 2.0f),
                              BiquadCoeffs::lowpass(sr_, clampf(std::min(micLp, highCut), 1000.0f, 0.45f * sr_), 0.7f),
                              BiquadCoeffs::highpass(sr_, clampf(lowCut, 20.0f, 1000.0f), 0.7f), BiquadCoeffs::peak(sr_, 1000.0f, 0.7f, 0.0f) };
        post_.set(p, 5);
        room_mix_ = room * 0.5f;
        builtin_ = true;
    }
    inline void processBuiltin(float& l, float& r) { l = eq_.run(l, 0); r = eq_.run(r, 1); }
    inline void processPost(float& l, float& r, bool micColour)
    {
        if (micColour) { l = post_.run(l, 0); r = post_.run(r, 1); }
        if (room_mix_ > 0.001f) { const float s = 0.5f * (l + r); l += room_.process(s, 0) * room_mix_; r += room_.process(s, 1) * room_mix_; }
    }
private:
    float sr_ = 44100.0f, room_mix_ = 0.0f;
    bool builtin_ = true;
    Shelves eq_, post_;
    Room room_;
};

// ================================================================================================ MODULATION
// Algorithms: 0..8 Model 6 mod (chorus, flanger, phaser, vibe, tremolo, vibrato, rotary, ring mod, auto pan),
// 10..17 Model 6 filters (env up, env down, auto wah, step wah, talk box, slow sweep, synth oct, throb),
// 20 slice / chop, 21 reverse, 22 harmonic tremolo, 23 harmonic resonator.
class ModPage
{
public:
    void prepare(float sr)
    {
        sr_ = sr; mod_.prepare(sr); filt_.prepare(sr);
        revMax_ = (int)(sr * 4.4f); rev_.prepare(revMax_ + 4); for (auto& c : comb_) c.prepare((int)(sr / 40.0f) + 4);
                reset();
    }
    void reset() { mod_.reset(); filt_.reset(); rev_.reset(); for (auto& c : comb_) c.reset(); phase_ = 0.0; revPos_ = 0; gate_ = 0.0f; }
    // rateHz from the Rate knob or the synced division; depth, tweak, mix 0..1; beatsPerCycle for slice / reverse.
    void set(int algo, float rateHz, float depth, float tweak, float mix, float spread)
    {
        algo_ = algo; depth_ = depth; tweak_ = tweak; mix_ = mix; rate_ = rateHz; spread_ = spread;
        if (algo_ < 10) mod_.set(algo_, rateHz, depth, tweak, mix);
        else if (algo_ < 20)
            filt_.set(algo_ - 10, 150.0f * std::pow(30.0f, depth), 0.2f + 0.75f * tweak, tweak, rateHz, mix);
        else
        {
            lo_[0].setCoeffs(BiquadCoeffs::lowpass(sr_, 700.0f, 0.707f)); lo_[1].setCoeffs(BiquadCoeffs::lowpass(sr_, 700.0f, 0.707f));
            combLen_ = sr_ / (55.0f * std::pow(16.0f, tweak));                     // resonator pitch: 55 Hz .. 880 Hz
            revLen_ = std::max(2000, std::min((int)(sr_ * 2.0f), (int)(sr_ / std::max(0.25f, rateHz))));
        }
    }
    inline void process(float& l, float& r)
    {
        if (algo_ < 10) { mod_.process(l, r); applySpread(l, r); return; }
        if (algo_ < 20) { filt_.process(l, r); applySpread(l, r); return; }
        const float dl = l, dr = r;
        float wl = dl, wr = dr;
        phase_ += (double)rate_ / (double)sr_;
        if (phase_ >= 1.0) phase_ -= 1.0;
        const float p = (float)phase_;
        switch (algo_)
        {
            case 20:   // slice: a gated stutter, 16 steps per cycle, Tweak sets the duty / pattern
            {
                const int step = (int)(p * 16.0f);
                const float frac = p * 16.0f - (float)step;
                static const uint16_t pats[4] = { 0xFFFF, 0xBBBB, 0xB6B6, 0x9249 };
                const uint16_t pat = pats[std::min(3, (int)(tweak_ * 4.0f))];
                const bool on = ((pat >> (15 - step)) & 1) && frac < (0.35f + 0.6f * depth_);
                gate_ += ((on ? 1.0f : 0.0f) - gate_) * 0.02f;
                wl = dl * gate_; wr = dr * gate_;
                break;
            }
            case 21:   // reverse: records a chunk, plays it backwards
            {
                rev_.write(0.5f * (dl + dr));
                const int k = revPos_ % revLen_;
                const float env = std::min(1.0f, std::min((float)k, (float)(revLen_ - k)) / 400.0f);
                const float y = rev_.readInt(std::min(revMax_, 2 * k + 1)) * env;
                ++revPos_;
                wl = wr = y;
                break;
            }
            case 22:   // harmonic tremolo: lows and highs pulse in opposite phase
            {
                const float s = 0.5f + 0.5f * Phasor::sine(p);
                const float a = 1.0f - depth_ * s, b = 1.0f - depth_ * (1.0f - s);
                const float ll = lo_[0].process(dl), lr = lo_[1].process(dr);
                wl = ll * a + (dl - ll) * b; wr = lr * a + (dr - lr) * b;
                break;
            }
            default:   // resonator: tuned comb with feedback, LFO sweeps it slightly
            {
                const float len = combLen_ * (1.0f + 0.05f * depth_ * Phasor::sine(p));
                const float fb = 0.6f + 0.35f * depth_;
                const float yl = comb_[0].readLinear(len), yr = comb_[1].readLinear(len * 1.01f);
                comb_[0].write(flushDenormal(dl + yl * fb)); comb_[1].write(flushDenormal(dr + yr * fb));
                wl = yl * (1.0f - fb) * 2.0f; wr = yr * (1.0f - fb) * 2.0f;
                break;
            }
        }
        l = dl + (wl - dl) * mix_; r = dr + (wr - dr) * mix_;
        applySpread(l, r);
    }
private:
    inline void applySpread(float& l, float& r) const
    {
        // Spread 0.5 = as designed; lower narrows towards mono, higher widens.
        const float m = 0.5f * (l + r), s = 0.5f * (l - r) * (spread_ * 2.0f);
        l = m + s; r = m - s;
    }
    float sr_ = 44100.0f, depth_ = 0.5f, tweak_ = 0.5f, mix_ = 1.0f, rate_ = 1.0f, spread_ = 0.5f, combLen_ = 400.0f, gate_ = 0.0f;
    double phase_ = 0.0;
    int algo_ = 0, revPos_ = 0, revLen_ = 22050, revMax_ = 1;
    ModPedal mod_;
    FilterPedal filt_;
    mpc::dsp::DelayLine rev_, comb_[2];
    Biquad lo_[2];
};

// ================================================================================================ DELAY
// Algorithms 0..8 = Model 6 delays (digital, tape echo, analog BBD, multi-head, ping pong, reverse, lo-fi,
// sweep / mod, ducking); 9 smear (diffused repeats); 10 slapback (tape, short).
class DelayPage
{
public:
    void prepare(float sr)
    {
        sr_ = sr; dly_.prepare(sr);
        static const int d[4] = { 142, 107, 379, 277 };
        for (int i = 0; i < 4; ++i) { diff_[i].prepare((int)((float)d[i] * sr / 44100.0f)); diff_[i].g = 0.62f; }
        reset();
    }
    void reset() { dly_.reset(); for (auto& d : diff_) d.reset(); }
    void set(int algo, float timeSamples, float feedback, float tone, float wobble, float mix)
    {
        algo_ = algo;
        int core = algo;
        if (algo == 9) core = 0;
        if (algo == 10) { core = 1; timeSamples = std::min(timeSamples, 0.2f * sr_); }
        mix_ = mix;
        dly_.set(core, timeSamples, feedback, tone, wobble, mix);
    }
    void snap() { dly_.snap(); }
    // Model 6's delay returns dry * dryG + wet * wetG. Smear feeds it a diffused copy and puts the plain dry back.
    inline void process(float& l, float& r)
    {
        if (algo_ == 9)
        {
            const float dl = l, dr = r;
            const float ia = diff_[1].process(diff_[0].process(l)), ib = diff_[3].process(diff_[2].process(r));
            float a = ia, b = ib;
            dly_.process(a, b);
            const float dryG = mix_ < 0.5f ? 1.0f : 2.0f * (1.0f - mix_);
            l = dl * dryG + (a - ia * dryG);
            r = dr * dryG + (b - ib * dryG);
            return;
        }
        dly_.process(l, r);
    }
private:
    float sr_ = 44100.0f, mix_ = 0.3f;
    int algo_ = 0;
    DelayPedal dly_;
    AllpassDL diff_[4];
};

// ================================================================================================ REVERB
// Algorithms: 0 room, 1 plate, 2 hall, 3 concert, 4 spring, 5 chamber, 6 shimmer, 7 cloud, 8 gated, 9 reverse.
// Voicing v[]: size, decay scale, damping, modulation, early reflections 0..1, pre-delay ms added.
class ReverbPage
{
public:
    void prepare(float sr)
    {
        sr_ = sr; v_.prepare(sr, 3.0f); v2_.prepare(sr, 3.0f); er_.prepare(sr);
        pre_[0].prepare((int)(sr * 0.5f) + 8); pre_[1].prepare((int)(sr * 0.5f) + 8);
        shim_.prepare(sr); revMax_ = (int)(sr * 3.4f); revBuf_[0].prepare(revMax_ + 4); revBuf_[1].prepare(revMax_ + 4);
        env_.set(1.0f, 60.0f, sr);
        reset();
    }
    void reset()
    {
        v_.reset(); v2_.reset(); er_.reset(); pre_[0].reset(); pre_[1].reset(); shim_.reset();
        for (auto& a : chirp_) for (auto& s : a) s.reset();
        revBuf_[0].reset(); revBuf_[1].reset(); env_.reset(); shimFb_[0] = shimFb_[1] = 0.0f; gateG_ = 0.0f; hold_ = 0; revPos_ = 0;
        tone_[0].reset(); tone_[1].reset(); lowc_[0].reset(); lowc_[1].reset();
    }
    // decay, tone, size, mod 0..1; preMs pre-delay.
    void set(const ModelDef& m, float decay, float preMs, float tone, float size, float mod, float mix)
    {
        algo_ = m.algo;
        const float sz = m.v[0] * (0.5f + size), rt = (0.2f + 9.8f * decay * decay) * m.v[1];
        v_.set(sz, rt, clampf(m.v[2] + (0.5f - tone) * 0.8f, 0.0f, 0.95f), m.v[3] + mod * 0.6f, false);
        if (algo_ == 7) v2_.set(sz * 1.3f, rt * 1.4f, clampf(m.v[2] + (0.5f - tone) * 0.6f, 0.0f, 0.95f), 0.6f + mod * 0.4f, false);
        er_mix_ = m.v[4];
        preT_ = (preMs + m.v[5]) * 0.001f * sr_;
        mix_ = mix;
        shimAmt_ = (algo_ == 6) ? 0.25f + 0.45f * mod : 0.0f;
        shim_.setSemis(12.0f);
        for (int c = 0; c < 2; ++c) { tone_[c].setLP(2000.0f * std::pow(8.0f, tone), sr_); lowc_[c].setLP(algo_ == 4 ? 200.0f : 70.0f, sr_); }
        gateLen_ = (int)(sr_ * (0.15f + 0.45f * decay));
        revLen_ = std::max(4000, (int)(sr_ * (0.4f + 1.2f * decay)));
        irMode_ = false;
    }
    void setIrMode(float preMs, float tone, float mix)
    {
        irMode_ = true; preT_ = preMs * 0.001f * sr_; mix_ = mix;
        for (int c = 0; c < 2; ++c) { tone_[c].setLP(2000.0f * std::pow(8.0f, tone), sr_); lowc_[c].setLP(60.0f, sr_); }
    }
    // Pre-delay + input conditioning; returns the signal to feed the reverb (built-in or IR).
    inline void predelay(float& l, float& r)
    {
        pre_[0].write(l); pre_[1].write(r);
        if (preT_ >= 1.0f) { l = pre_[0].readLinear(preT_); r = pre_[1].readLinear(preT_); }
        l = lowc_[0].hp(l); r = lowc_[1].hp(r);
    }
    // The built-in reverb: wet only.
    inline void wet(float inL, float inR, float& wl, float& wr)
    {
        float a = inL, b = inR;
        if (algo_ == 4)   // spring: dispersive chirp before a small tank
        {
            for (int i = 0; i < 8; ++i) { a = chirp_[0][i].process(a, -0.62f); b = chirp_[1][i].process(b, -0.6f); }
        }
        if (shimAmt_ > 0.0f) { a += shimFb_[0] * shimAmt_; b += shimFb_[1] * shimAmt_; }
        v_.process(a, b, wl, wr);
        if (algo_ == 7) { float x, y; v2_.process(wl, wr, x, y); wl = 0.4f * wl + 0.8f * x; wr = 0.4f * wr + 0.8f * y; }
        if (shimAmt_ > 0.0f) { const float s = shim_.process(0.5f * (wl + wr)); shimFb_[0] = shimFb_[1] = s; }
        if (er_mix_ > 0.0f) { const float s = 0.5f * (inL + inR); wl += er_.process(s, 0) * er_mix_; wr += er_.process(s, 1) * er_mix_; }
        if (algo_ == 8)   // gated: the tail is cut a fixed time after each hit
        {
            const float e = env_.process(0.5f * (inL + inR));
            if (e > 0.05f) hold_ = gateLen_;
            const float target = hold_ > 0 ? 1.0f : 0.0f;
            if (hold_ > 0) --hold_;
            gateG_ += (target - gateG_) * (target > gateG_ ? 0.05f : 0.004f);
            wl *= gateG_ * 1.4f; wr *= gateG_ * 1.4f;
        }
        if (algo_ == 9)   // reverse: play chunks of the tail backwards (swelling into the next hit)
        {
            revBuf_[0].write(wl); revBuf_[1].write(wr);
            const int k = revPos_ % revLen_;
            const float env = (float)k / (float)revLen_;
            wl = revBuf_[0].readInt(std::min(revMax_, 2 * k + 1)) * env * 1.6f;
            wr = revBuf_[1].readInt(std::min(revMax_, 2 * k + 1)) * env * 1.6f;
            ++revPos_;
        }
        wl = tone_[0].lp(wl); wr = tone_[1].lp(wr);
    }
    inline void toneIr(float& wl, float& wr) { wl = tone_[0].lp(wl); wr = tone_[1].lp(wr); }
    float mix() const { return mix_; }
private:
    float sr_ = 44100.0f, er_mix_ = 0.0f, preT_ = 0.0f, mix_ = 0.3f, shimAmt_ = 0.0f, shimFb_[2] = {0, 0}, gateG_ = 0.0f;
    int algo_ = 1, gateLen_ = 10000, hold_ = 0, revLen_ = 20000, revPos_ = 0, revMax_ = 1;
    bool irMode_ = false;
    Verb4 v_, v2_;
    Room er_;
    mpc::dsp::DelayLine pre_[2], revBuf_[2];
    m6::Pitch shim_;
    Allpass1 chirp_[2][8];
    m6::Envelope env_;
    OnePole tone_[2], lowc_[2];
};

// ================================================================================================ MASTER
// Machines: v[] = saturation type, drive scale, low shelf dB, high shelf dB, high-cut Hz, wow / flutter 0..1.
class MasterPage
{
public:
    void prepare(float sr)
    {
        sr_ = sr; wowLine_[0].prepare((int)(sr * 0.02f)); wowLine_[1].prepare((int)(sr * 0.02f));
        wow_.setHz(0.55f, sr); flut_.setHz(6.5f, sr); reset();
    }
    void reset() { colour_.reset(); eq_.reset(); wowLine_[0].reset(); wowLine_[1].reset(); for (auto& c : crush_) c = Crusher(); }
    void set(const ModelDef* m, float drive, float lowCut, float lowDb, float midDb, float highDb, float highCut)
    {
        sat_ = m ? (int)m->v[0] : 0;
        const float dscale = m ? m->v[1] : 1.0f;
        drv_ = dbToGain(drive * 18.0f * dscale);
        trim_ = 1.0f / (1.0f + drive * dscale * 1.5f);
        wowAmt_ = m ? m->v[5] : 0.0f;
        lofi_ = m && m->algo == 1;           // 12-bit sampler colour
        if (lofi_) for (auto& c : crush_) c.set(12.0f, 1);
        BiquadCoeffs c[3]; int n = 0;
        if (m)
        {
            c[n++] = BiquadCoeffs::lowShelf(sr_, 100.0f, 0.7f, m->v[2]);
            c[n++] = BiquadCoeffs::highShelf(sr_, 9000.0f, 0.7f, m->v[3]);
            c[n++] = BiquadCoeffs::lowpass(sr_, clampf(m->v[4], 2000.0f, 0.45f * sr_), 0.7f);
        }
        colour_.set(c, n);
        BiquadCoeffs e[5] = { BiquadCoeffs::highpass(sr_, clampf(lowCut, 10.0f, 500.0f), 0.7f), BiquadCoeffs::lowShelf(sr_, 100.0f, 0.7f, lowDb),
                              BiquadCoeffs::peak(sr_, 1000.0f, 0.6f, midDb), BiquadCoeffs::highShelf(sr_, 10000.0f, 0.7f, highDb),
                              BiquadCoeffs::lowpass(sr_, clampf(highCut, 1000.0f, 0.45f * sr_), 0.7f) };
        eq_.set(e, 5);
    }
    float namInput(float drive) const { return dbToGain(-6.0f + drive * 18.0f); }
    // Built-in machine colour.
    inline void colour(float& l, float& r)
    {
        float io[2] = { l, r };
        if (wowAmt_ > 0.0f)
        {
            const float d = 2.0f + wowAmt_ * (0.0035f * sr_ * (0.5f + 0.5f * Phasor::sine(wow_.tick())) + 0.0004f * sr_ * Phasor::sine(flut_.tick()));
            for (int c = 0; c < 2; ++c) { wowLine_[c].write(io[c]); io[c] = wowLine_[c].readLinear(d); }
        }
        for (int c = 0; c < 2; ++c)
        {
            float x = io[c];
            if (sat_ > 0) x = saturate(sat_, x * drv_) * trim_ * (sat_ == 4 ? 1.0f : 1.0f);
            if (lofi_) x = crush_[c].process(x);
            io[c] = colour_.run(x, c);
        }
        l = io[0]; r = io[1];
    }
    inline void eq(float& l, float& r) { l = eq_.run(l, 0); r = eq_.run(r, 1); }
private:
    float sr_ = 44100.0f, drv_ = 1.0f, trim_ = 1.0f, wowAmt_ = 0.0f;
    int sat_ = 0; bool lofi_ = false;
    Shelves colour_, eq_;
    mpc::dsp::DelayLine wowLine_[2];
    Phasor wow_, flut_;
    Crusher crush_[2];
};

} // namespace eras
