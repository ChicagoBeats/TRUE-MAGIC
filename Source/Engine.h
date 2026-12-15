#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
using APVTS = juce::AudioProcessorValueTreeState;
constexpr int numOsc = 16;
inline juce::String oid(int i, const char* n) { return "o" + juce::String(i + 1) + "_" + n; }
inline const juce::StringArray waves { "Saw", "Pulse", "Tri", "Sine", "Noise", "Table" }, filterTypes { "Low", "Band", "High" };

struct Spec { const char* id; const char* name; float lo, hi, def, skew; };
inline const Spec oscSpecs[] { {"oct","Oct",-3,3,0,1}, {"semi","Semi",-12,12,0,1}, {"fine","Fine",-100,100,0,1},
  {"pan","Pan",-1,1,0,1}, {"pw","PW",0.05f,0.95f,0.5f,1}, {"phase","Phase",0,1,0,1}, {"level","Level",0,1,0,1} };
inline const Spec globals[] {
  {"cut","Cutoff",20,18000,9000,0.3f}, {"res","Reso",0.5f,10,0.8f,0.5f}, {"drive","Drive",1,10,1,0.5f},
  {"fenv","Env Amt",0,6,2,1}, {"ktrk","Key Trk",0,1,0.3f,1},
  {"lrate","LFO Rate",0.05f,20,4,0.4f}, {"lpitch","LFO Pitch",0,2,0,0.5f}, {"lcut","LFO Filter",0,3,0,1},
  {"dtime","Delay Time",0.02f,1.5f,0.35f,0.6f}, {"dfb","Feedback",0,0.9f,0.35f,1}, {"dmix","Delay Mix",0,1,0,1},
  {"rsize","Rev Size",0,1,0.6f,1}, {"rdamp","Rev Damp",0,1,0.4f,1}, {"rmix","Rev Mix",0,1,0.15f,1},
  {"aa","A",0.001f,8,0.01f,0.3f}, {"ad","D",0.001f,8,0.3f,0.3f}, {"as","S",0,1,0.8f,1}, {"ar","R",0.001f,10,0.3f,0.3f},
  {"fa","A",0.001f,8,0.01f,0.3f}, {"fd","D",0.001f,8,0.5f,0.3f}, {"fs","S",0,1,0.3f,1}, {"fr","R",0.001f,10,0.4f,0.3f},
  {"master","Master",0,1,0.7f,1},
  {"slev","Sample",0,1,0.8f,1}, {"stune","Tune",-24,24,0,1}, {"sstart","Start",0,0.9f,0,1}, {"srev","Reverse",0,1,0,1},
  {"fm","FM Amt",0,1,0,1}, {"ratio","FM Ratio",0.5f,12,2,0.5f},
  {"cmix","Chorus",0,1,0,1}, {"pmix","Phaser",0,1,0,1}, {"lmix","Flanger",0,1,0,1},
  {"eqlo","EQ Low",-12,12,0,1}, {"eqmid","EQ Mid",-12,12,0,1}, {"eqhi","EQ High",-12,12,0,1}, {"eqfq","EQ Freq",200,6000,1000,0.4f},
  {"wtpos","Position",0,1,0,1}, {"wtscan","Scan",0,1,0,1}, {"wtenv","Morph",0,1,0,1}, {"wtlev","Level",0,1,1,1},
  {"uvoices","Voices",1,7,1,1}, {"udet","Detune",0,1,0.25f,1}, {"uspread","Spread",0,1,0.5f,1},
  {"morphx","Morph X",0,1,0.5f,1}, {"morphy","Morph Y",0,1,0.5f,1}, {"morphmix","Morph Mix",0,1,0.6f,1},
  {"fmfine","FM Tune",-12,12,0,1}, {"fmfb","FM Feedback",0,1,0,1} };
// 8 frames, 5 band-limited copies (64 down to 4 harmonics), built from a seed
struct Table : juce::ReferenceCountedObject { float d[5][8][2049]; };
struct TableSlot { juce::SpinLock lock; juce::ReferenceCountedObjectPtr<Table> current; };
struct Sample : juce::ReferenceCountedObject { juce::AudioBuffer<float> data; double rate = 44100; };
struct Slot { juce::SpinLock lock; juce::ReferenceCountedObjectPtr<Sample> current; };

inline APVTS::ParameterLayout makeLayout() {
  APVTS::ParameterLayout l;
  auto f = [&l](juce::String id, juce::String name, const Spec& s, float def) {
    float step = (juce::String(s.id) == "oct" || juce::String(s.id) == "semi" || juce::String(s.id) == "srev" || juce::String(s.id) == "uvoices") ? 1.0f : 0.0f;
    l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{id, 1}, name,
          juce::NormalisableRange<float>(s.lo, s.hi, step, s.skew), def)); };
  for (int i = 0; i < numOsc; ++i) {
    auto p = "Osc " + juce::String(i + 1) + " ";
    l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{oid(i,"on"), 1}, p + "On", i == 0));
    l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{oid(i,"wave"), 1}, p + "Wave", waves, 0));
    for (auto& s : oscSpecs) f(oid(i, s.id), p + s.name, s, juce::String(s.id) == "level" ? 0.7f : s.def);
  }
  l.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"ftype", 1}, "Filter Type", filterTypes, 0));
  for (auto& s : globals) f(s.id, juce::String(s.id) + " " + s.name, s, s.def);
  l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"morphon", 1}, "XY Morph On", false));
  return l;
}

struct Params {
  std::atomic<float>* osc[numOsc][9];  // oct semi fine pan pw phase level on wave
  std::map<juce::String, std::atomic<float>*> g;
  std::atomic<float> *cut, *res, *drive, *fenv, *ktrk, *lrate, *lpitch, *lcut, *ftype, *amp[4], *flt[4], *x[6];
  Slot slot; TableSlot tslot; std::atomic<float>* wt[4]; std::atomic<float> *uv, *ud, *us, *fmt, *fmf, modw { 0 };
  // Morphable controls are read through eff[], a blend of the knob value and the XY pad, so the knobs themselves never move
  std::atomic<float> eff[128]; std::map<juce::String, int> idx;
  void attach(APVTS& a, const juce::StringArray& ids = {}) {
    for (int i = 0; i < ids.size(); ++i) { idx[ids[i]] = i; eff[i] = a.getRawParameterValue(ids[i])->load(); }
    auto p = [this, &a](const juce::String& id) -> std::atomic<float>* { auto it = idx.find(id); return it != idx.end() ? &eff[it->second] : a.getRawParameterValue(id); };
    for (int i = 0; i < numOsc; ++i) {
      for (int k = 0; k < 7; ++k) osc[i][k] = p(oid(i, oscSpecs[k].id));
      osc[i][7] = p(oid(i, "on")); osc[i][8] = p(oid(i, "wave"));
    }
    cut=p("cut"); res=p("res"); drive=p("drive"); fenv=p("fenv"); ktrk=p("ktrk"); lrate=p("lrate");
    lpitch=p("lpitch"); lcut=p("lcut"); ftype=p("ftype");
    const char* xn[] {"slev","stune","sstart","srev","fm","ratio"}; for (int i = 0; i < 6; ++i) x[i] = p(xn[i]);
    const char* tn[] {"wtpos","wtscan","wtenv","wtlev"}; for (int i = 0; i < 4; ++i) wt[i] = p(tn[i]);
    uv = p("uvoices"); ud = p("udet"); us = p("uspread"); fmt = p("fmfine"); fmf = p("fmfb");
    const char* an[] {"aa","ad","as","ar"}; const char* fn[] {"fa","fd","fs","fr"};
    for (int i = 0; i < 4; ++i) { amp[i] = p(an[i]); flt[i] = p(fn[i]); }
  }
};

struct Sound : juce::SynthesiserSound {
  bool appliesToNote(int) override { return true; }
  bool appliesToChannel(int) override { return true; }
};

class Voice : public juce::SynthesiserVoice {
public:
  explicit Voice(Params& pp) : p(pp) {}
  void prepare(double sr) {
    filter.prepare({sr, 32, 2}); env.setSampleRate(sr); fe.setSampleRate(sr);
  }
  bool canPlaySound(juce::SynthesiserSound* s) override { return dynamic_cast<Sound*>(s) != nullptr; }
  void startNote(int n, float v, juce::SynthesiserSound*, int wheel) override {
    note = n; vel = v; lfo = 0; mphase = 0;
    { juce::SpinLock::ScopedTryLockType tl(p.slot.lock); if (tl.isLocked()) smp = p.slot.current; else smp = nullptr; }
    { juce::SpinLock::ScopedTryLockType tl(p.tslot.lock); if (tl.isLocked()) tbl = p.tslot.current; }
    pos = smp != nullptr ? p.x[2]->load() * smp->data.getNumSamples() : 0.0; pitchWheelMoved(wheel);
    for (int i = 0; i < numOsc; ++i) for (int u = 0; u < 7; ++u) phase[i][u] = std::fmod(p.osc[i][5]->load() + u * 0.618f, 1.0f);
    filter.reset(); setEnvs(); env.reset(); fe.reset(); env.noteOn(); fe.noteOn();
  }
  void stopNote(float, bool tail) override {
    if (tail) { env.noteOff(); fe.noteOff(); } else { env.reset(); clearCurrentNote(); }
  }
  void pitchWheelMoved(int w) override { bend = 2.0f * (w - 8192) / 8192.0f; }
  void controllerMoved(int, int) override {}
  void renderNextBlock(juce::AudioBuffer<float>& out, int start, int num) override {
    if (!isVoiceActive()) return;
    setEnvs();
    const float sr = (float) getSampleRate();
    filter.setType((juce::dsp::StateVariableTPTFilterType) (p.ftype->load() < 0.5f ? 0 : p.ftype->load() < 1.5f ? 1 : 2));
    filter.setResonance(p.res->load());
    const float drive = p.drive->load(), norm = 1.0f / std::tanh(drive);
    while (num > 0) {
      const int n = juce::jmin(num, 32);
      const float mod = std::sin(juce::MathConstants<float>::twoPi * lfo);
      lfo = std::fmod(lfo + p.lrate->load() * n / sr, 1.0f);
      float inc[numOsc], gl[numOsc], gr[numOsc], pw[numOsc]; int w[numOsc], act[numOsc], count = 0;
      for (int i = 0; i < numOsc; ++i) {
        auto& o = p.osc[i];
        if (o[7]->load() < 0.5f) continue;
        float st = note + bend + 12 * o[0]->load() + o[1]->load() + o[2]->load() / 100 + mod * (p.lpitch->load() + 0.6f * p.modw.load());
        inc[i] = juce::jmin(0.45f, 440.0f * std::pow(2.0f, (st - 69) / 12) / sr);
        float pan = o[3]->load(), lv = o[6]->load() * 0.25f;
        gl[i] = lv * std::sqrt((1 - pan) * 0.5f); gr[i] = lv * std::sqrt((1 + pan) * 0.5f);
        pw[i] = o[4]->load(); w[i] = (int) o[8]->load(); act[count++] = i;
      }
      const float fm = p.x[4]->load(), fb = p.fmf->load(), minc = p.x[5]->load() * 440.0f * std::pow(2.0f, (note + bend - 69 + p.fmt->load()) / 12) / sr;
      const double step = smp != nullptr ? smp->rate / sr * std::pow(2.0, (note - 60 + bend + p.x[1]->load()) / 12.0) : 0.0;
      const float slev = p.x[0]->load() * 0.7f; const bool rev = p.x[3]->load() > 0.5f;
      float envNow = 0;
      for (int s = 0; s < n; ++s) envNow = fe.getNextSample();
      float oct = envNow * p.fenv->load() + mod * p.lcut->load() + p.ktrk->load() * (note - 60) / 12.0f;
      filter.setCutoffFrequency(juce::jlimit(20.0f, juce::jmin(18000.0f, sr * 0.45f), p.cut->load() * std::pow(2.0f, oct)));
      const float wp = 7 * juce::jlimit(0.0f, 1.0f, p.wt[0]->load() + 0.5f * mod * p.wt[1]->load() + envNow * p.wt[2]->load());
      const int f0 = juce::jmin(6, (int) wp); const float ff = wp - f0, wl = p.wt[3]->load();
      int mip[numOsc];
      for (int k = 0; k < count; ++k) { const int i = act[k]; int m = 0; while (m < 4 && (64 >> m) * inc[i] > 0.5f) ++m; mip[i] = m; }
      const int nu = juce::jlimit(1, 7, (int) p.uv->load());
      float ur[7], ul[7], urr[7];
      for (int u = 0; u < nu; ++u) {
        const float at = nu == 1 ? 0.0f : 2.0f * u / (nu - 1) - 1;
        ur[u] = std::pow(2.0f, at * p.ud->load() * 0.5f / 12);
        ul[u] = (1 - at * p.us->load()) / std::sqrt((float) nu); urr[u] = (1 + at * p.us->load()) / std::sqrt((float) nu);
      }
      for (int s = 0; s < n; ++s) {
        float l = 0, r = 0;
        const float sv = std::sin(juce::MathConstants<float>::twoPi * mphase + fb * 2.5f * prevSin); prevSin = sv; const float pm = 0.5f * fm * sv;
        mphase = std::fmod(mphase + minc, 1.0f);
        for (int k = 0; k < count; ++k) {
          const int i = act[k];
          for (int u = 0; u < nu; ++u) { float& t = phase[i][u]; const float dt = juce::jmin(0.49f, inc[i] * ur[u]); float x = 0;
          float m = t + pm; m -= std::floor(m);
          switch (w[i]) {
            case 0: x = 2 * m - 1 - blep(m, dt); break;
            case 1: x = (m < pw[i] ? 1.0f : -1.0f) + blep(m, dt) - blep(std::fmod(m + 1 - pw[i], 1.0f), dt) - (2 * pw[i] - 1); break;
            case 2: x = 4 * std::abs(m - 0.5f) - 1; break;
            case 3: x = std::sin(juce::MathConstants<float>::twoPi * m); break;
            case 5: if (tbl != nullptr) {
              const float at = m * 2048; const int a = juce::jmin(2047, (int) at); const float fr = at - a;
              const float* u = tbl->d[mip[i]][f0]; const float* v = tbl->d[mip[i]][f0 + 1];
              const float y0 = u[a] + fr * (u[a + 1] - u[a]), y1 = v[a] + fr * (v[a + 1] - v[a]);
              x = (y0 + ff * (y1 - y0)) * wl; } break;
            default: x = rnd.nextFloat() * 2 - 1;
          }
          t += dt; if (t >= 1) t -= 1;
          l += x * gl[i] * ul[u]; r += x * gr[i] * urr[u]; }
        }
        if (smp != nullptr && pos < smp->data.getNumSamples() - 1) {
          const int len = smp->data.getNumSamples();
          const double at = rev ? len - 1 - pos : pos; const int i0 = juce::jmin((int) at, len - 2); const float fr = (float) (at - i0);
          for (int c = 0; c < 2; ++c) {
            const float* d = smp->data.getReadPointer(juce::jmin(c, smp->data.getNumChannels() - 1));
            (c == 0 ? l : r) += (d[i0] + fr * (d[i0 + 1] - d[i0])) * slev;
          }
          pos += step;
        }
        const float a = env.getNextSample() * vel;
        out.addSample(0, start + s, filter.processSample(0, std::tanh(l * drive) * norm) * a);
        out.addSample(1, start + s, filter.processSample(1, std::tanh(r * drive) * norm) * a);
      }
      start += n; num -= n;
      if (!env.isActive()) { clearCurrentNote(); break; }
    }
  }
private:
  static float blep(float t, float dt) {
    if (t < dt) { t /= dt; return t + t - t * t - 1; }
    if (t > 1 - dt) { t = (t - 1) / dt; return t * t + t + t + 1; }
    return 0;
  }
  void setEnvs() {
    env.setParameters({p.amp[0]->load(), p.amp[1]->load(), p.amp[2]->load(), p.amp[3]->load()});
    fe.setParameters({p.flt[0]->load(), p.flt[1]->load(), p.flt[2]->load(), p.flt[3]->load()});
  }
  Params& p; juce::ADSR env, fe; juce::dsp::StateVariableTPTFilter<float> filter; juce::Random rnd;
  float phase[numOsc][7] {}, lfo = 0, bend = 0, vel = 0; int note = 60;
  float mphase = 0, prevSin = 0; double pos = 0; juce::ReferenceCountedObjectPtr<Sample> smp; juce::ReferenceCountedObjectPtr<Table> tbl;
};
