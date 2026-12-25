// ERAs - a decade-themed multi-FX for the MPC, by ECHOSCAPE.
//
// One engine, seven decades: each plugin folder's era.h names the decade, picks the built-in models for
// every page and holds that decade's presets. The user's own NAM captures and IRs (Content/NAM, Content/IR)
// are listed after the built-in models on the Input, Distortion, Amp, Cab, Reverb and Master pages.
//
// Signal flow:
//   in -> INPUT (preamp / NAM, mic / IR) -> [DYN pre] -> PITCH -> DIST (pedal / NAM) -> AMP (head / NAM)
//      -> CAB (cabinet / IR) -> MOD -> DELAY -> REVERB (algorithm / IR) -> [DYN post] -> MASTER (machine / NAM, EQ)
//      -> Mix with the dry input -> Volume -> out
// Every page has an On switch that crossfades; Delay and Reverb let their tails ring out when switched off.
// SPDX-License-Identifier: MIT

#include "mpc_plugin.h"
#include "dsp/math.h"
#include "dsp/tempo.h"
#include "pages.h"

#include <cctype>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <string>
#include <vector>

namespace {

// Parameter order is permanent once projects exist: append new ones at the end. Same in every decade.
enum P
{
    kVolume = 0, kMix,
    kInOn, kPitchOn, kDistOn, kDelayOn, kModOn, kAmpOn, kCabOn, kDynOn, kRevOn, kMasterOn,
    // INPUT
    kPreamp, kMic, kInGain, kWarmth, kInLowCut, kAir, kNamHq,
    // PITCH
    kPitchMode, kSemis, kFine, kKey, kScale, kSpeed, kPitchMix,
    // DISTORTION
    kDistModel, kDrive, kDistTone, kDistLevel, kCharacter, kDistMix,
    // DELAY
    kDlyModel, kDlyTime, kDlyDiv, kFeedback, kDlyTone, kWobble, kDlyMix,
    // MOD
    kModModel, kRate, kModDiv, kDepth, kTweak, kModMix, kSpread,
    // AMP
    kAmpModel, kAmpGain, kBass, kMiddle, kTreble, kPresence, kAmpMaster,
    // CAB
    kCabModel, kMicType, kMicPos, kRoom, kCabLowCut, kCabHighCut,
    // DYNAMICS
    kDynModel, kDynPos, kThreshold, kRatio, kAttack, kRelease, kGate,
    // REVERB
    kRevModel, kDecay, kPreDelay, kRevTone, kSize, kRevMod, kRevMix,
    // MASTER
    kMachine, kMDrive, kMLowCut, kMLow, kMMid, kMHigh, kMHighCut,
    kNumParams
};
constexpr int kNumPages = 10;
constexpr int kFileModels = eras::kBuiltins + eras::kMaxFiles;   // built-ins, then the user's files

} // namespace

#include "era.h"

class ERAs : public mpc::Plugin
{
public:
    ERAs() : mpc::Plugin(makeInfo())
    {
        using namespace mpc;
        auto pct = [this](const char* id, const char* name, float def) { addParam(floatParam(id, name, 0.0f, 100.0f, def, "%", 0)); };
        auto bip = [this](const char* id, const char* name, float def) { addParam(floatParam(id, name, -100.0f, 100.0f, def, "%", 0)); };
        auto db  = [this](const char* id, const char* name, float lo, float hi, float def) { addParam(floatParam(id, name, lo, hi, def, "dB", 1)); };
        // --- Global and switches ----------------------------------------------------------------------
        db("volume", "Volume", -24.0f, 12.0f, 0.0f);
        pct("mix", "Mix", 100.0f);
        const char* onIds[kNumPages]   = { "in_on", "pitch_on", "dist_on", "delay_on", "mod_on", "amp_on", "cab_on", "dyn_on", "rev_on", "master_on" };
        const char* onNames[kNumPages] = { "Input On", "Pitch On", "Dist On", "Delay On", "Mod On", "Amp On", "Cab On", "Dyn On", "Reverb On", "Master On" };
        for (int i = 0; i < kNumPages; ++i) addParam(boolParam(onIds[i], onNames[i], kEraDefaultOn[i]));
        // --- INPUT -------------------------------------------------------------------------------------
        addParam(intParam("preamp", "Preamp", 0, kFileModels - 1, 0));
        addParam(intParam("mic", "Mic", 0, kFileModels - 1, 0));
        db("in_gain", "In Gain", -12.0f, 24.0f, 0.0f);
        pct("warmth", "Warmth", 25.0f);
        addParam(logParam("in_lowcut", "Low Cut", 20.0f, 400.0f, 30.0f, "Hz", 0));
        db("air", "Air", -6.0f, 9.0f, 0.0f);
        addParam(boolParam("nam_hq", "NAM HQ", false));
        // --- PITCH -------------------------------------------------------------------------------------
        addParam(choiceParam("pitch_mode", "Pitch Mode", {"Shift", "Octave Down", "Octave Up", "Drop Tune", "Harmony", "Correct", "Doubler", "Octaves"}, 1));
        addParam(intParam("semis", "Semis", -24, 24, -12, "st"));
        addParam(floatParam("fine", "Fine", -50.0f, 50.0f, 0.0f, "ct", 0));
        addParam(choiceParam("key", "Key", {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"}, 0));
        addParam(choiceParam("scale", "Scale", {"Major", "Minor", "Dorian", "Mixolydian", "Penta Maj", "Penta Min", "Blues", "Chromatic"}, 0));
        pct("speed", "Speed", 30.0f);
        pct("pitch_mix", "Pitch Mix", 50.0f);
        // --- DISTORTION --------------------------------------------------------------------------------
        addParam(intParam("dist_model", "Dist Model", 0, kFileModels - 1, 0));
        pct("drive", "Drive", 50.0f);
        bip("dist_tone", "Dist Tone", 0.0f);
        db("dist_level", "Dist Level", -24.0f, 12.0f, 0.0f);
        bip("character", "Character", 0.0f);
        pct("dist_mix", "Dist Mix", 100.0f);
        // --- DELAY -------------------------------------------------------------------------------------
        addParam(intParam("dly_model", "Dly Model", 0, eras::kBuiltins - 1, 0));
        addParam(logParam("dly_time", "Dly Time", 20.0f, 2000.0f, 350.0f, "ms", 0));
        addParam(choiceParam("dly_div", "Dly Div", freeDivs(), 0));
        pct("feedback", "Feedback", 35.0f);
        pct("dly_tone", "Dly Tone", 55.0f);
        pct("wobble", "Wobble", 20.0f);
        pct("dly_mix", "Dly Mix", 30.0f);
        // --- MOD ---------------------------------------------------------------------------------------
        addParam(intParam("mod_model", "Mod Model", 0, eras::kBuiltins - 1, 0));
        addParam(logParam("rate", "Rate", 0.05f, 12.0f, 0.8f, "Hz", 2));
        addParam(choiceParam("mod_div", "Mod Div", freeDivs(), 0));
        pct("depth", "Depth", 50.0f);
        pct("tweak", "Tweak", 40.0f);
        pct("mod_mix", "Mod Mix", 50.0f);
        pct("spread", "Spread", 50.0f);
        // --- AMP ---------------------------------------------------------------------------------------
        addParam(intParam("amp_model", "Amp Model", 0, kFileModels - 1, 0));
        pct("amp_gain", "Amp Gain", 45.0f);
        db("bass", "Bass", -12.0f, 12.0f, 0.0f);
        db("middle", "Middle", -12.0f, 12.0f, 0.0f);
        db("treble", "Treble", -12.0f, 12.0f, 0.0f);
        db("presence", "Presence", -12.0f, 12.0f, 0.0f);
        db("amp_master", "Amp Master", -24.0f, 12.0f, 0.0f);
        // --- CAB ---------------------------------------------------------------------------------------
        addParam(intParam("cab_model", "Cab Model", 0, kFileModels - 1, 0));
        addParam(choiceParam("mic_type", "Mic Type", {"Dynamic", "Ribbon", "Condenser"}, 0));
        pct("mic_pos", "Mic Pos", 30.0f);
        pct("room", "Room", 10.0f);
        addParam(logParam("cab_lowcut", "Cab Low Cut", 20.0f, 400.0f, 60.0f, "Hz", 0));
        addParam(logParam("cab_highcut", "Cab High Cut", 2000.0f, 20000.0f, 12000.0f, "Hz", 0));
        // --- DYNAMICS ----------------------------------------------------------------------------------
        addParam(intParam("dyn_model", "Dyn Model", 0, eras::kBuiltins - 1, 0));
        addParam(choiceParam("dyn_pos", "Dyn Position", {"Pre", "Post"}, 0));
        db("threshold", "Threshold", -60.0f, 0.0f, -20.0f);
        addParam(floatParam("ratio", "Ratio", 1.0f, 20.0f, 4.0f, ":1", 1));
        addParam(logParam("attack", "Attack", 0.1f, 200.0f, 10.0f, "ms", 1));
        addParam(logParam("release", "Release", 10.0f, 2000.0f, 150.0f, "ms", 0));
        addParam(floatParam("gate", "Gate", -90.0f, -20.0f, -90.0f, "", 1));
        // --- REVERB ------------------------------------------------------------------------------------
        addParam(intParam("rev_model", "Rev Model", 0, kFileModels - 1, 0));
        pct("decay", "Decay", 45.0f);
        addParam(floatParam("predelay", "Pre-Delay", 0.0f, 250.0f, 10.0f, "ms", 0));
        pct("rev_tone", "Rev Tone", 50.0f);
        pct("size", "Size", 50.0f);
        pct("rev_mod", "Rev Mod", 20.0f);
        pct("rev_mix", "Rev Mix", 25.0f);
        // --- MASTER ------------------------------------------------------------------------------------
        addParam(intParam("machine", "Machine", 0, kFileModels - 1, 0));
        pct("m_drive", "M Drive", 20.0f);
        addParam(logParam("m_lowcut", "M Low Cut", 10.0f, 300.0f, 20.0f, "Hz", 0));
        db("m_low", "M Low", -12.0f, 12.0f, 0.0f);
        db("m_mid", "M Mid", -12.0f, 12.0f, 0.0f);
        db("m_high", "M High", -12.0f, 12.0f, 0.0f);
        addParam(logParam("m_highcut", "M High Cut", 2000.0f, 20000.0f, 20000.0f, "Hz", 0));

        // Presets ship as MPC preset files (presets/presets.json -> Presets/*.xpl), not built-in programs.

        // The user's files: scanned once, loaded on the worker as they are picked.
        banks_[kBPre].scan("NAM/Preamp", ".nam");
        banks_[kBDrive].scan("NAM/Drive", ".nam");
        banks_[kBAmp].scan("NAM/Amp", ".nam");
        banks_[kBMaster].scan("NAM/Master", ".nam");
        banks_[kBMic].scan("IR/Mic", ".wav");
        banks_[kBCab].scan("IR/Cab", ".wav");
        banks_[kBRev].scan("IR/Reverb", ".wav");
        slots_[kBPre].init(eras::AssetSlot::Nam, &banks_[kBPre], 1, 0);
        slots_[kBDrive].init(eras::AssetSlot::Nam, &banks_[kBDrive], 1, 0);
        slots_[kBAmp].init(eras::AssetSlot::Nam, &banks_[kBAmp], 1, 0);
        slots_[kBMaster].init(eras::AssetSlot::Nam, &banks_[kBMaster], 2, 0);
        slots_[kBMic].init(eras::AssetSlot::Ir, &banks_[kBMic], 2, 2048);
        slots_[kBCab].init(eras::AssetSlot::Ir, &banks_[kBCab], 2, 2048);
        slots_[kBRev].init(eras::AssetSlot::Ir, &banks_[kBRev], 2, 44100 * 3);
        const int chans[kNumBanks] = { 1, 1, 1, 2, 2, 2, 2 };
        for (int b = 0; b < kNumBanks; ++b) players_[b].init(&slots_[b], chans[b]);
        std::vector<eras::AssetSlot*> all;
        for (auto& s : slots_) all.push_back(&s);
        loader_.start(all);
    }
    ~ERAs() override
    {
        loader_.stop();
        for (auto& p : players_) p.release();
    }

    void prepare(double sampleRate, int maxBlockSize) override
    {
        sr_ = (float)sampleRate;
        maxBlock_ = std::max(64, maxBlockSize);
        for (int c = 0; c < 4; ++c) { buf_[c].assign((size_t)maxBlock_, 0.0f); }
        dryL_.assign((size_t)maxBlock_, 0.0f); dryR_.assign((size_t)maxBlock_, 0.0f);
        input_.prepare(sr_); dyn_.prepare(sr_); pitch_.prepare(sr_); dist_.prepare(sr_); amp_.prepare(sr_);
        cab_.prepare(sr_); mod_.prepare(sr_); delay_.prepare(sr_); reverb_.prepare(sr_); master_.prepare(sr_);
        for (auto& p : players_) p.prepare(sr_);
        dlyTail_.prepare(sr_); revTail_.prepare(sr_);
        volS_.setTime(20.0f, sr_); mixS_.setTime(20.0f, sr_);
        for (auto& s : onS_) s.setTime(12.0f, sr_);
        dcL_.setLP(6.0f, sr_); dcR_.setLP(6.0f, sr_);
        loader_.setSampleRate(sr_);
        reset();
        // Not on the audio thread here: load the files the current settings use right away, so a project
        // (or an offline bounce) starts with its captures in place. Twice: the first pass may retire an old asset.
        for (int pass = 0; pass < 2; ++pass)
        {
            for (auto& s : slots_) s.service(sr_);
            for (auto& p : players_) { p.update(); p.finishFade(); }
        }
    }

    void reset() override
    {
        input_.reset(); dyn_.reset(); pitch_.reset(); dist_.reset(); amp_.reset();
        cab_.reset(); mod_.reset(); delay_.reset(); reverb_.reset(); master_.reset();
        dlyTail_.active = false; revTail_.active = false;
        mpc::Transport t;
        update(t);
        delay_.snap();
        volS_.snap(m6::dbToGain(get(kVolume))); mixS_.snap(get(kMix) * 0.01f);
        for (int i = 0; i < kNumPages; ++i) onS_[i].snap(getBool(kInOn + i) ? 1.0f : 0.0f);
    }

    bool formatValue(int index, float plain, std::string& out) override
    {
        const int v = (int)std::lround(plain);
        switch (index)
        {
            case kPreamp:    return fileName(kEraPreamps, kBPre, v, out);
            case kMic:       return fileName(kEraMics, kBMic, v, out);
            case kDistModel: return fileName(kEraDists, kBDrive, v, out);
            case kAmpModel:  return fileName(kEraAmps, kBAmp, v, out);
            case kCabModel:  return fileName(kEraCabs, kBCab, v, out);
            case kRevModel:  return fileName(kEraReverbs, kBRev, v, out);
            case kMachine:   return fileName(kEraMachines, kBMaster, v, out);
            case kDlyModel:  out = kEraDelays[clampi(v, 0, eras::kBuiltins - 1)].name; return true;
            case kModModel:  out = kEraMods[clampi(v, 0, eras::kBuiltins - 1)].name; return true;
            case kDynModel:  out = kEraDyns[clampi(v, 0, eras::kBuiltins - 1)].name; return true;
            case kGate:      { if (plain <= -89.5f) out = "Off"; else { char b[24]; std::snprintf(b, sizeof b, "%.1f dB", plain); out = b; } return true; }
            default: return false;
        }
    }

    void process(mpc::ProcessContext& ctx) override
    {
        if (ctx.numOutputs < 1 || ctx.outputs == nullptr) return;
        update(ctx.transport);
        for (auto& p : players_) p.update();
        float* outL = ctx.outputs[0];
        float* outR = ctx.numOutputs > 1 ? ctx.outputs[1] : nullptr;
        const float* inL = (ctx.inputs && ctx.numInputs > 0) ? ctx.inputs[0] : nullptr;
        const float* inR = (ctx.inputs && ctx.numInputs > 1) ? ctx.inputs[1] : inL;
        int done = 0;
        while (done < ctx.numFrames)
        {
            const int n = std::min(maxBlock_, ctx.numFrames - done);
            float* L = buf_[0].data(); float* R = buf_[1].data();
            for (int i = 0; i < n; ++i)
            {
                L[i] = inL ? inL[done + i] : 0.0f;
                R[i] = inR ? inR[done + i] : L[i];
                dryL_[(size_t)i] = L[i]; dryR_[(size_t)i] = R[i];
            }
            runChain(L, R, n);
            for (int i = 0; i < n; ++i)
            {
                float l = dcL_.hp(L[i]), r = dcR_.hp(R[i]);
                const float mix = mixS_.next(mixT_), vol = volS_.next(volT_);
                l = (dryL_[(size_t)i] + (l - dryL_[(size_t)i]) * mix) * vol;
                r = (dryR_[(size_t)i] + (r - dryR_[(size_t)i]) * mix) * vol;
                outL[done + i] = safety(mpc::dsp::sanitize(l));
                if (outR) outR[done + i] = safety(mpc::dsp::sanitize(r));
            }
            done += n;
        }
    }

    // The user's files are remembered by NAME as well as by list position, so a project or preset keeps its
    // capture when files are added to (or removed from) a Content folder. Format: "ERF1" u8 count
    // { u8 bank, u16 length, file name }*. Read back after the parameters, on the UI thread.
    void saveExtraState(std::vector<uint8_t>& out) override
    {
        std::vector<std::pair<int, std::string>> refs;
        for (const auto& fp : kFileParams)
        {
            const int f = fileIndex(fp.bank, getInt(fp.param));
            if (f >= 0) refs.emplace_back(fp.bank, banks_[fp.bank].files[(size_t)f]);
        }
        if (refs.empty()) return;
        out.insert(out.end(), { 'E', 'R', 'F', '1' });
        out.push_back((uint8_t)refs.size());
        for (const auto& r : refs)
        {
            const size_t len = std::min<size_t>(r.second.size(), 65535);
            out.push_back((uint8_t)r.first);
            out.push_back((uint8_t)(len & 255)); out.push_back((uint8_t)(len >> 8));
            out.insert(out.end(), r.second.begin(), r.second.begin() + (long)len);
        }
    }
    void loadExtraState(const uint8_t* data, size_t size) override
    {
        if (size < 5 || std::memcmp(data, "ERF1", 4) != 0) return;
        size_t pos = 5;
        const int count = data[4];
        for (int k = 0; k < count && pos + 3 <= size; ++k)
        {
            const int bank = data[pos];
            const size_t len = (size_t)data[pos + 1] | ((size_t)data[pos + 2] << 8);
            pos += 3;
            if (pos + len > size) return;
            const std::string name(reinterpret_cast<const char*>(data + pos), len);
            pos += len;
            if (bank < 0 || bank >= kNumBanks) continue;
            const int f = findFile(bank, name);
            if (f < 0) continue;                                     // not installed: keep the stored position
            for (const auto& fp : kFileParams)
                if (fp.bank == bank) set(fp.param, (float)(eras::kBuiltins + f));
        }
    }

private:
    enum Bank { kBPre = 0, kBDrive, kBAmp, kBMaster, kBMic, kBCab, kBRev, kNumBanks };
    struct FileParam { int param; int bank; };
    static constexpr FileParam kFileParams[7] = { { kPreamp, kBPre }, { kMic, kBMic }, { kDistModel, kBDrive }, { kAmpModel, kBAmp },
                                                  { kCabModel, kBCab }, { kRevModel, kBRev }, { kMachine, kBMaster } };
    int findFile(int bank, const std::string& name) const
    {
        const auto& files = banks_[bank].files;
        for (size_t i = 0; i < files.size(); ++i) if (files[i] == name) return (int)i;
        auto lower = [](std::string s) { for (auto& c : s) c = (char)std::tolower((unsigned char)c); return s; };
        const std::string ln = lower(name);
        for (size_t i = 0; i < files.size(); ++i) if (lower(files[i]) == ln) return (int)i;
        return -1;
    }

    // "Free" (use the ms / Hz knob) followed by the tempo divisions.
    static std::vector<std::string> freeDivs()
    {
        std::vector<std::string> v{ "Free" };
        for (const auto& d : mpc::dsp::divisionNames()) v.push_back(d);
        return v;
    }
    static int clampi(int v, int a, int b) { return v < a ? a : (v > b ? b : v); }
    float pc(int i) const { return get(i) * 0.01f; }

    bool fileName(const eras::ModelDef* defs, int bank, int v, std::string& out) const
    {
        if (v < eras::kBuiltins) { out = defs[clampi(v, 0, eras::kBuiltins - 1)].name; return true; }
        const int f = v - eras::kBuiltins;
        if (f >= banks_[bank].count()) { out = "(no file)"; return true; }
        out = banks_[bank].names[(size_t)f];
        if (slots_[bank].failed() && players_[bank].index() == f) out += " (unsupported)";
        return true;
    }
    // Index of the user's file for a model value, or -1 for a built-in / empty slot.
    int fileIndex(int bank, int v) const
    {
        const int f = v - eras::kBuiltins;
        return (f >= 0 && f < banks_[bank].count()) ? f : -1;
    }

    // Soft safety limiter: transparent below -2 dBFS.
    static float safety(float x)
    {
        const float t = 0.8f, a = std::fabs(x);
        if (a <= t) return x;
        const float y = t + (1.0f - t) * m6::fastTanh((a - t) / (1.0f - t));
        return x < 0.0f ? -y : y;
    }

    // Per-block settings.
    void update(const mpc::Transport& tr)
    {
        const double bpm = tr.tempoValid ? tr.bpm : 120.0;
        volT_ = m6::dbToGain(get(kVolume)); mixT_ = pc(kMix);
        for (int i = 0; i < kNumPages; ++i) onT_[i] = getBool(kInOn + i) ? 1.0f : 0.0f;
        const bool hq = getBool(kNamHq);

        // INPUT
        const int pre = getInt(kPreamp), mic = getInt(kMic);
        preFile_ = fileIndex(kBPre, pre); micFile_ = fileIndex(kBMic, mic);
        slots_[kBPre].request(preFile_, hq); slots_[kBMic].request(micFile_, hq);
        input_.set(pre < eras::kBuiltins ? &kEraPreamps[pre] : nullptr,
                   mic < eras::kBuiltins ? kEraMics[mic].algo : 0, get(kInGain), pc(kWarmth), get(kInLowCut), get(kAir));
        preNamGain_ = m6::dbToGain(get(kInGain)) * (1.0f + pc(kWarmth));

        // DYNAMICS
        dyn_.set(kEraDyns[clampi(getInt(kDynModel), 0, 7)], get(kThreshold), get(kRatio), get(kAttack), get(kRelease), get(kGate));
        dynPost_ = getInt(kDynPos) == 1;

        // PITCH
        pitch_.set(getInt(kPitchMode), getInt(kSemis), get(kFine), getInt(kKey), getInt(kScale), pc(kSpeed), pc(kPitchMix));

        // DISTORTION
        const int dm = getInt(kDistModel);
        distFile_ = fileIndex(kBDrive, dm);
        slots_[kBDrive].request(distFile_, hq);
        dist_.set(dm < eras::kBuiltins ? kEraDists[dm].algo : 12, pc(kDrive), pc(kDistTone), get(kDistLevel), pc(kCharacter));
        distNamIn_ = m6::dbToGain(-6.0f + pc(kDrive) * 30.0f);
        distNamOut_ = m6::dbToGain(get(kDistLevel));
        distMix_ = pc(kDistMix);

        // AMP
        const int am = getInt(kAmpModel);
        ampFile_ = fileIndex(kBAmp, am);
        slots_[kBAmp].request(ampFile_, hq);
        amp_.set(am < eras::kBuiltins ? kEraAmps[am].algo : 0, pc(kAmpGain), get(kBass), get(kMiddle), get(kTreble), get(kPresence), get(kAmpMaster));

        // CAB
        const int cm = getInt(kCabModel);
        cabFile_ = fileIndex(kBCab, cm);
        slots_[kBCab].request(cabFile_, hq);
        cab_.set(cm < eras::kBuiltins ? kEraCabs[cm].algo : 0, getInt(kMicType), pc(kMicPos), pc(kRoom), get(kCabLowCut), get(kCabHighCut));

        // MOD
        float rate = get(kRate);
        if (getInt(kModDiv) > 0) rate = mpc::dsp::beatsToHz(mpc::dsp::divisionBeats(getInt(kModDiv) - 1), bpm);
        mod_.set(kEraMods[clampi(getInt(kModModel), 0, 7)].algo, rate, pc(kDepth), pc(kTweak), pc(kModMix), pc(kSpread));

        // DELAY
        float dt = get(kDlyTime) * 0.001f * sr_;
        if (getInt(kDlyDiv) > 0) dt = mpc::dsp::beatsToSamples(mpc::dsp::divisionBeats(getInt(kDlyDiv) - 1), bpm, sr_);
        delay_.set(kEraDelays[clampi(getInt(kDlyModel), 0, 7)].algo, dt, pc(kFeedback), pc(kDlyTone), pc(kWobble), pc(kDlyMix));
        dlyMix_ = pc(kDlyMix);

        // REVERB
        const int rm = getInt(kRevModel);
        revFile_ = fileIndex(kBRev, rm);
        slots_[kBRev].request(revFile_, hq);
        if (rm < eras::kBuiltins) reverb_.set(kEraReverbs[rm], pc(kDecay), get(kPreDelay), pc(kRevTone), pc(kSize), pc(kRevMod), pc(kRevMix));
        else reverb_.setIrMode(get(kPreDelay), pc(kRevTone), pc(kRevMix));
        revBuiltin_ = rm < eras::kBuiltins;

        // MASTER
        const int mm = getInt(kMachine);
        masterFile_ = fileIndex(kBMaster, mm);
        slots_[kBMaster].request(masterFile_, hq);
        master_.set(mm < eras::kBuiltins ? &kEraMachines[mm] : nullptr, pc(kMDrive), get(kMLowCut), get(kMLow), get(kMMid), get(kMHigh), get(kMHighCut));
        masterNamIn_ = master_.namInput(pc(kMDrive));
        preBuiltin_ = pre < eras::kBuiltins; micBuiltin_ = mic < eras::kBuiltins;
        distBuiltin_ = dm < eras::kBuiltins; ampBuiltin_ = am < eras::kBuiltins; cabBuiltin_ = cm < eras::kBuiltins;
        masterBuiltin_ = mm < eras::kBuiltins;
    }

    // Crossfade helper for one page: proc[] holds the processed copy of io[].
    inline void blend(float* L, float* R, const float* pl, const float* pr, int n, int page)
    {
        for (int i = 0; i < n; ++i)
        {
            const float on = onS_[page].next(onT_[page]);
            L[i] += (pl[i] - L[i]) * on; R[i] += (pr[i] - R[i]) * on;
        }
    }
    bool pageActive(int page) const { return onT_[page] > 0.0f || onS_[page].v > 1.0e-4f; }
    void skipPage(int page, int n) { for (int i = 0; i < n; ++i) onS_[page].next(onT_[page]); }

    void runChain(float* L, float* R, int n)
    {
        float* pl = buf_[2].data(); float* pr = buf_[3].data();
        auto copyIn = [&] { std::copy(L, L + n, pl); std::copy(R, R + n, pr); };

        // INPUT ---------------------------------------------------------------------------------------
        if (pageActive(0))
        {
            copyIn();
            if (preBuiltin_) for (int i = 0; i < n; ++i) input_.processPre(pl[i], pr[i]);
            else
            {
                for (int i = 0; i < n; ++i) { pl[i] = 0.5f * (pl[i] + pr[i]) * preNamGain_; }
                players_[kBPre].processNam(pl, pr, n);
                std::copy(pl, pl + n, pr);
            }
            if (micBuiltin_) for (int i = 0; i < n; ++i) input_.processMic(pl[i], pr[i]);
            else if (players_[kBMic].ready() || players_[kBMic].busy())
                for (int i = 0; i < n; ++i) { pl[i] = players_[kBMic].convSample(pl[i], 0); pr[i] = players_[kBMic].convSample(pr[i], 1); }
            blend(L, R, pl, pr, n, 0);
        }
        else skipPage(0, n);

        // DYNAMICS (pre) --------------------------------------------------------------------------------
        if (!dynPost_) runDyn(L, R, n);

        // PITCH -------------------------------------------------------------------------------------------
        if (pageActive(1)) { copyIn(); for (int i = 0; i < n; ++i) pitch_.process(pl[i], pr[i]); blend(L, R, pl, pr, n, 1); }
        else skipPage(1, n);

        // DISTORTION -------------------------------------------------------------------------------------
        if (pageActive(2))
        {
            copyIn();
            if (distBuiltin_) for (int i = 0; i < n; ++i) { pl[i] = dist_.process(pl[i], 0); pr[i] = dist_.process(pr[i], 1); }
            else
            {
                for (int i = 0; i < n; ++i) pl[i] = 0.5f * (pl[i] + pr[i]) * distNamIn_;
                players_[kBDrive].processNam(pl, pr, n);
                for (int i = 0; i < n; ++i) { pl[i] *= distNamOut_; pr[i] = pl[i]; }
            }
            for (int i = 0; i < n; ++i) { pl[i] = L[i] + (pl[i] - L[i]) * distMix_; pr[i] = R[i] + (pr[i] - R[i]) * distMix_; }
            blend(L, R, pl, pr, n, 2);
        }
        else skipPage(2, n);

        // AMP ---------------------------------------------------------------------------------------------
        if (pageActive(5))
        {
            copyIn();
            if (ampBuiltin_) for (int i = 0; i < n; ++i) amp_.process(pl[i], pr[i]);
            else
            {
                const float g = amp_.namInputGain();
                for (int i = 0; i < n; ++i) pl[i] = 0.5f * (pl[i] + pr[i]) * g;
                players_[kBAmp].processNam(pl, pr, n);
                for (int i = 0; i < n; ++i) { pr[i] = pl[i]; amp_.postNam(pl[i], pr[i]); }
            }
            blend(L, R, pl, pr, n, 5);
        }
        else skipPage(5, n);

        // CAB ---------------------------------------------------------------------------------------------
        if (pageActive(6))
        {
            copyIn();
            if (cabBuiltin_) for (int i = 0; i < n; ++i) { cab_.processBuiltin(pl[i], pr[i]); cab_.processPost(pl[i], pr[i], true); }
            else
            {
                for (int i = 0; i < n; ++i)
                {
                    pl[i] = players_[kBCab].convSample(pl[i], 0); pr[i] = players_[kBCab].convSample(pr[i], 1);
                    cab_.processPost(pl[i], pr[i], false);
                }
            }
            blend(L, R, pl, pr, n, 6);
        }
        else skipPage(6, n);

        // MOD ---------------------------------------------------------------------------------------------
        if (pageActive(4)) { copyIn(); for (int i = 0; i < n; ++i) mod_.process(pl[i], pr[i]); blend(L, R, pl, pr, n, 4); }
        else skipPage(4, n);

        // DELAY (tails ring out) ---------------------------------------------------------------------------
        {
            const bool onNow = onT_[3] > 0.0f;
            if (dlyTail_.running(onNow))
            {
                for (int i = 0; i < n; ++i)
                {
                    const float on = onS_[3].next(onT_[3]);
                    float a = L[i] * on, b = R[i] * on;
                    delay_.process(a, b);
                    const float wl = a - L[i] * on, wr = b - R[i] * on;
                    dlyTail_.track(onNow, wl, wr);
                    L[i] = a + L[i] * (1.0f - on); R[i] = b + R[i] * (1.0f - on);
                }
            }
            else skipPage(3, n);
        }

        // REVERB (tails ring out) --------------------------------------------------------------------------
        {
            const bool onNow = onT_[8] > 0.0f;
            if (revTail_.running(onNow))
            {
                const float mix = reverb_.mix();
                const float dryG = mix < 0.5f ? 1.0f : 2.0f * (1.0f - mix), wetG = mix < 0.5f ? 2.0f * mix : 1.0f;
                eras::AssetPlayer& ir = players_[kBRev];
                const bool useIr = !revBuiltin_ && (ir.ready() || ir.busy());
                for (int i = 0; i < n; ++i)
                {
                    const float on = onS_[8].next(onT_[8]);
                    float a = L[i] * on, b = R[i] * on;
                    reverb_.predelay(a, b);
                    float wl, wr;
                    if (revBuiltin_) reverb_.wet(a, b, wl, wr);
                    else if (useIr) { const float m = 0.5f * (a + b); wl = ir.convSample(m, 0); wr = ir.convSample(m, 1); reverb_.toneIr(wl, wr); }
                    else { wl = 0.0f; wr = 0.0f; }
                    revTail_.track(onNow, wl, wr);
                    L[i] = L[i] * (1.0f - on + on * dryG) + wl * wetG;
                    R[i] = R[i] * (1.0f - on + on * dryG) + wr * wetG;
                }
            }
            else skipPage(8, n);
        }

        // DYNAMICS (post) ---------------------------------------------------------------------------------
        if (dynPost_) runDyn(L, R, n);

        // MASTER ------------------------------------------------------------------------------------------
        if (pageActive(9))
        {
            copyIn();
            if (masterBuiltin_) for (int i = 0; i < n; ++i) master_.colour(pl[i], pr[i]);
            else
            {
                for (int i = 0; i < n; ++i) { pl[i] *= masterNamIn_; pr[i] *= masterNamIn_; }
                players_[kBMaster].processNam(pl, pr, n);
                const float back = 1.0f / std::max(0.25f, masterNamIn_);
                for (int i = 0; i < n; ++i) { pl[i] *= back; pr[i] *= back; }
            }
            for (int i = 0; i < n; ++i) master_.eq(pl[i], pr[i]);
            blend(L, R, pl, pr, n, 9);
        }
        else skipPage(9, n);
    }

    void runDyn(float* L, float* R, int n)
    {
        if (!pageActive(7)) { skipPage(7, n); return; }
        float* pl = buf_[2].data(); float* pr = buf_[3].data();
        std::copy(L, L + n, pl); std::copy(R, R + n, pr);
        for (int i = 0; i < n; ++i) dyn_.process(pl[i], pr[i]);
        blend(L, R, pl, pr, n, 7);
    }

    struct Prog
    {
        ERAs* self;
        struct Set { int p; float v; };
        void operator()(const char* name, std::initializer_list<Set> sets)
        {
            std::vector<float> v((size_t)kNumParams);
            for (int i = 0; i < kNumParams; ++i) v[(size_t)i] = self->param(i).def;
            for (const Set& s : sets) v[(size_t)s.p] = s.v;
            self->addProgram(name, v);
        }
    };
    void addPrograms() { Prog prog{ this }; addEraPrograms(prog); }

    static mpc::PluginInfo makeInfo()
    {
        mpc::PluginInfo info;
        info.name = kEraName;
        info.vendor = "ECHOSCAPE";
        info.uniqueId = MPC_FOURCC(kEraUid[0], kEraUid[1], kEraUid[2], kEraUid[3]);
        info.version = 1100;
        info.isInstrument = false;
        info.numInputs = 2;
        info.numOutputs = 2;
        info.tailSamples = 44100 * 12;
        return info;
    }

    float sr_ = 44100.0f;
    int maxBlock_ = 512;
    std::vector<float> buf_[4], dryL_, dryR_;
    eras::InputPage input_;
    eras::DynPage dyn_;
    eras::PitchPage pitch_;
    eras::DistPage dist_;
    eras::AmpPage amp_;
    eras::CabPage cab_;
    eras::ModPage mod_;
    eras::DelayPage delay_;
    eras::ReverbPage reverb_;
    eras::MasterPage master_;
    eras::FileBank banks_[kNumBanks];
    eras::AssetSlot slots_[kNumBanks];
    eras::AssetPlayer players_[kNumBanks];
    eras::Loader loader_;
    m6::Tail dlyTail_, revTail_;
    m6::Smooth volS_, mixS_, onS_[kNumPages];
    m6::OnePole dcL_, dcR_;
    float volT_ = 1.0f, mixT_ = 1.0f, onT_[kNumPages] = {};
    float preNamGain_ = 1.0f, distNamIn_ = 1.0f, distNamOut_ = 1.0f, distMix_ = 1.0f, masterNamIn_ = 1.0f, dlyMix_ = 0.3f;
    int preFile_ = -1, micFile_ = -1, distFile_ = -1, ampFile_ = -1, cabFile_ = -1, revFile_ = -1, masterFile_ = -1;
    bool dynPost_ = false, revBuiltin_ = true, preBuiltin_ = true, micBuiltin_ = true, distBuiltin_ = true;
    bool ampBuiltin_ = true, cabBuiltin_ = true, masterBuiltin_ = true;
};

MPC_PLUGIN_ENTRY(ERAs)
