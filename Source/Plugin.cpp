#include "Engine.h"
#include "Skin.h"
#include "TrinityPresets.h"

#include <BinaryData.h>
// 16 categories x 20 seeded variations = 320 factory presets
struct Recipe { const char* cat; int wa, wb, oct; float a, d, s, r, cut, env, fm, lfoP, lfoF, chorus, rev; };
inline const Recipe recipes[] {
  {"Lead",0,1,0,0.01f,0.3f,0.8f,0.2f,5000,2,0,0.08f,0,0.2f,0.15f}, {"Bass",0,1,-2,0.002f,0.3f,0.5f,0.1f,350,3,0,0,0,0,0.02f},
  {"Pad",0,2,0,1.2f,1.5f,0.8f,2.5f,1800,1,0,0,0.4f,0.5f,0.45f}, {"Synth",0,1,0,0.01f,0.5f,0.6f,0.4f,2500,3,0,0,0,0.3f,0.2f},
  {"Key",2,1,0,0.003f,0.9f,0.3f,0.3f,3500,1.5f,0.05f,0,0,0.2f,0.2f}, {"Piano",2,0,0,0.002f,2,0,0.4f,2500,2,0.08f,0,0,0,0.2f},
  {"E.Piano",3,3,0,0.002f,1.8f,0.1f,0.4f,6000,0.5f,0.18f,0,0,0.4f,0.2f}, {"Strings",0,0,0,0.5f,1,0.9f,1,3500,0.5f,0,0.05f,0,0.6f,0.35f},
  {"Brass",0,0,0,0.08f,0.4f,0.7f,0.25f,900,3,0,0,0,0.2f,0.2f}, {"Pluck",0,1,0,0.001f,0.25f,0,0.25f,600,4,0,0,0,0.1f,0.25f},
  {"Bell",3,3,1,0.001f,2.5f,0,2,12000,0,0.3f,0,0,0,0.4f}, {"Organ",3,3,0,0.005f,0.1f,1,0.08f,9000,0,0,0.04f,0,0.5f,0.2f},
  {"Texture",2,4,0,0.8f,2,0.6f,2,2000,1,0.25f,0,1,0.4f,0.5f}, {"Atmosphere",2,3,0,2,3,0.7f,4,1500,1,0.1f,0.05f,0.8f,0.5f,0.7f},
  {"SFX",4,1,0,0.3f,2,0.4f,1.5f,1200,3,0.6f,1.2f,2,0.3f,0.4f}, {"Motion",0,1,0,0.02f,0.6f,0.7f,0.6f,900,1,0,0,2.2f,0.4f,0.3f},
  // original sounds in the spirit of: Union, Nord, Nexus, Phase Plant
  {"Wide Lead",0,0,0,0.005f,0.6f,0.85f,0.35f,11000,0.5f,0,0.04f,0,0.25f,0.25f},
  {"Stage Keys",2,3,0,0.003f,1.4f,0.35f,0.35f,4500,1,0.12f,0,0,0.45f,0.2f},
  {"Dance Stack",0,1,0,0.005f,0.4f,0.6f,0.5f,6000,2,0,0,0,0.5f,0.4f},
  {"Morph",2,0,0,0.05f,1,0.7f,0.8f,1600,2,0.35f,0,1.6f,0.3f,0.3f},
  {"808 Bass",3,3,-2,0.001f,2.5f,0,0.4f,900,1,0.08f,0,0,0,0}, {"Sub Bass",3,2,-2,0.005f,0.3f,0.9f,0.15f,250,0,0,0,0,0,0},
  {"Acid",0,1,-1,0.001f,0.2f,0.2f,0.1f,300,4.5f,0,0,0,0,0.1f}, {"Chord Stab",0,0,0,0.003f,0.35f,0.1f,0.3f,3000,2,0,0,0,0.4f,0.3f},
  {"Chip",1,1,0,0.001f,0.1f,0.8f,0.05f,16000,0,0,0.05f,0,0,0.05f}, {"Choir",0,2,0,0.4f,1,0.8f,1.2f,1400,0.3f,0,0.07f,0,0.7f,0.5f},
  {"Flute",2,3,1,0.08f,0.3f,0.85f,0.2f,3000,0.5f,0,0.08f,0,0,0.25f}, {"Guitar Pluck",0,2,-1,0.001f,0.9f,0,0.3f,900,2.5f,0.05f,0,0,0.2f,0.2f},
  {"Lo-Fi Key",2,3,0,0.01f,1.2f,0.3f,0.5f,1500,0.8f,0.05f,0.06f,0,0.6f,0.3f}, {"Cinematic",0,0,-1,1.5f,3,0.8f,4,900,2,0,0,0.6f,0.3f,0.7f},
  {"Trumpet",0,1,0,0.04f,0.25f,0.8f,0.15f,1500,2.2f,0,0.07f,0,0,0.2f}, {"Horn",0,2,-1,0.12f,0.6f,0.75f,0.35f,700,1.8f,0,0.03f,0,0.15f,0.35f},
  // 10 cinematic / emotional categories, 500 each, in the spirit of hybrid, uplifting, organic and dark ambient sounds
  {"Hybrid Texture",2,4,0,0.8f,2,0.6f,2.5f,2500,1.5f,0.3f,0.05f,1.2f,0.5f,0.6f}, {"Ear Candy",5,1,1,0.01f,0.4f,0.2f,0.6f,5000,3,0.4f,0,0.8f,0.3f,0.4f},
  {"Uplift Lead",0,0,0,0.01f,0.5f,0.85f,0.4f,9000,0.8f,0,0.05f,0,0.35f,0.3f}, {"Lush Chord",0,2,0,0.05f,0.8f,0.7f,0.9f,4500,1,0,0,0,0.6f,0.4f},
  {"Hook Pluck",1,0,0,0.001f,0.3f,0,0.3f,3000,3.5f,0.1f,0,0,0.3f,0.25f}, {"Cine Strings",0,0,0,0.7f,1.2f,0.9f,1.5f,3500,0.6f,0,0.04f,0,0.7f,0.5f},
  {"Soft Piano",2,3,0,0.003f,1.8f,0.1f,0.6f,3200,1.5f,0.1f,0,0,0.2f,0.35f}, {"Dark Pad",0,2,-1,1.5f,2.5f,0.8f,3.5f,900,1.2f,0,0,0.4f,0.4f,0.7f},
  {"Lofi Keys",2,3,0,0.01f,1.2f,0.3f,0.6f,1400,0.7f,0.06f,0.07f,0,0.6f,0.3f}, {"Dream Scape",5,2,0,2,3,0.7f,4,1800,1.5f,0.15f,0.05f,0.7f,0.5f,0.8f} };
constexpr int numCats = 62;
// Lead, Pad, Key, Piano, Brass, Flute, Trumpet, Horn hold 2000 each; the others 20
inline const int bigCats[] {0,2,4,5,8,26,30,31};
constexpr int basePresets = 32 * 20, extra = 1980, emoStart = basePresets + 8 * extra, trinityStart = emoStart + 5000, numPresets = trinityStart + 500;
inline int recipeOf(int i) { return i < basePresets ? i / 20 : i < emoStart ? bigCats[(i - basePresets) / extra] : i < trinityStart ? 32 + (i - emoStart) / 500 : 42 + (i - trinityStart) / 25; }
inline int variantOf(int i) { return i < basePresets ? i % 20 : i < emoStart ? 20 + (i - basePresets) % extra : i < trinityStart ? (i - emoStart) % 500 : (i - trinityStart) % 25; }
inline juce::String catName(int c) { return c < 42 ? juce::String(recipes[c].cat) : juce::String(triDept[c - 42]); }
inline juce::String presetName(int i) {
  if (i >= trinityStart) return triNames[i - trinityStart];
  if (i == 320) return "Default Wide Lead";
  static const char* w[] {"Crimson","Chrome","Velvet","Solar","Lunar","Neon","Magic","Royal","Ember","Frost",
                          "Cosmic","Shadow","Golden","Electric","Crystal","Storm","Dream","Titan","Ruby","Phantom"};
  static const char* n[] {"Sky","River","Crown","City","Flame","Wave","Star","Halo","Glass","Desert",
                          "Ocean","Engine","Mirage","Pulse","Horizon","Tiger","Comet","Temple","Garden","Signal"};
  const int v = variantOf(i);
  juce::String s = juce::String(w[v % 20]) + " ";
  if (v >= 20) s << n[(v / 20) % 20] << " ";
  s << recipes[recipeOf(i)].cat;
  if (v >= 400) s << " " << (v / 400 + 1);
  return s;
}

// Looks for the XY pad corners: each region picks a random style. Ranges are real parameter units.
struct Theme { const char* n; float cut[2], res[2], fenv[2], aa[2], ad[2], as[2], ar[2], fm[2], wt[2], det[2], rv[2], dl[2], ch[2], ph[2]; };
inline const Theme themes[] {
  {"Dreamy R&B Pad",{400,2200},{0.6f,1.6f},{0.3f,1.8f},{0.6f,2.5f},{1,3},{0.6f,0.95f},{1.5f,5},{0,0.12f},{0,1},{0.2f,0.5f},{0.4f,0.8f},{0.1f,0.3f},{0.5f,0.9f},{0,0.2f}},
  {"Space",{800,5000},{0.8f,2.5f},{0.5f,2.5f},{0.8f,3},{2,4},{0.5f,0.9f},{3,8},{0.1f,0.5f},{0,1},{0.3f,0.7f},{0.7f,1},{0.3f,0.5f},{0.3f,0.7f},{0.2f,0.5f}},
  {"Lush Strings",{1500,6000},{0.6f,1.4f},{0.2f,1.2f},{0.4f,1.2f},{0.8f,2},{0.7f,1},{1,3},{0,0.08f},{0,0.6f},{0.3f,0.6f},{0.4f,0.7f},{0.05f,0.2f},{0.6f,1},{0,0.15f}},
  {"Silky Lead",{3000,12000},{0.6f,2},{0.3f,2},{0.005f,0.05f},{0.3f,0.8f},{0.7f,1},{0.2f,0.8f},{0,0.15f},{0,0.5f},{0.15f,0.4f},{0.2f,0.5f},{0.2f,0.4f},{0.2f,0.5f},{0,0.15f}},
  {"Nord Keys",{2500,9000},{0.6f,1.8f},{1,3.5f},{0.002f,0.01f},{0.6f,1.8f},{0.1f,0.4f},{0.2f,0.7f},{0.1f,0.4f},{0,0.4f},{0.05f,0.25f},{0.15f,0.4f},{0.05f,0.2f},{0.3f,0.7f},{0,0.1f}},
  {"Lush Pluck",{2000,10000},{0.6f,2},{2,4},{0.001f,0.01f},{0.4f,1.2f},{0,0.2f},{0.4f,1.5f},{0.2f,0.6f},{0,1},{0.1f,0.4f},{0.3f,0.6f},{0.15f,0.4f},{0.3f,0.7f},{0,0.25f}} };

struct Processor : juce::AudioProcessor {
  void applyTrinity(int n) {
    for (auto* q : getParameters()) if (auto* x = dynamic_cast<juce::RangedAudioParameter*>(q))
      if (x->paramID != "master") x->setValueNotifyingHost(x->getDefaultValue());
    const float* d = triData[n]; static const int wave[] { 3, 0, 1, 2, 4, 3 };   // sine saw square triangle noise organ -> ours
    const float lv = d[31] / 0.7f;
    for (int o = 0; o < 2; ++o) {
      const float total = d[6] + (o == 1 ? d[4] : 0.0f); const int oct = (int) std::round(total / 12.0f);
      set(oid(o,"on"), 1); set(oid(o,"wave"), (float) wave[(int) d[o]]); set(oid(o,"oct"), (float) oct); set(oid(o,"semi"), total - 12 * oct);
      set(oid(o,"fine"), d[7] + (o == 1 ? d[5] : 0.0f)); set(oid(o,"pan"), d[8]); set(oid(o,"level"), juce::jlimit(0.0f, 1.0f, d[2 + o] * lv));
    }
    set("ftype", d[9]); set("cut", d[10]); set("res", d[11]); set("fenv", juce::jmax(0.0f, d[12]) * 4.0f);
    const char* id[] {"fa","fd","fs","fr","aa","ad","as","ar"}; for (int k = 0; k < 8; ++k) set(id[k], d[13 + k]);
    set("lpitch", d[21] * 1.5f); set("lrate", d[22]); set("cmix", d[23]); set("dmix", d[24]); set("dtime", d[25]); set("dfb", d[26]);
    set("rmix", d[27]); set("rsize", d[28]); set("eqlo", d[29]); set("eqhi", d[30]); set("slev", 0);
    state.state.setProperty("preset", preset, nullptr);
  }
  void applyPreset(int i) {
    preset = juce::jlimit(0, numPresets - 1, i);
    if (preset >= trinityStart) { applyTrinity(preset - trinityStart); return; }
    const auto& k = recipes[recipeOf(preset)]; juce::Random r(preset * 7919 + 17);
    auto v = [&r](float a, float b) { return a + r.nextFloat() * (b - a); };
    for (auto* q : getParameters()) if (auto* x = dynamic_cast<juce::RangedAudioParameter*>(q))
      if (x->paramID != "master") x->setValueNotifyingHost(x->getDefaultValue());
    const int n = 2 + r.nextInt(3); const bool organ = juce::String(k.cat) == "Organ";
    for (int o = 0; o < n; ++o) {
      set(oid(o,"on"), 1); set(oid(o,"wave"), (float) (o % 2 ? k.wb : k.wa));
      set(oid(o,"oct"), (float) (k.oct + (organ ? o : (o == 2 ? 1 : 0))));
      set(oid(o,"fine"), organ ? 0 : v(-14, 14)); set(oid(o,"pan"), o == 0 ? 0 : v(-0.7f, 0.7f));
      set(oid(o,"pw"), v(0.2f, 0.5f)); set(oid(o,"level"), o == 0 ? 0.8f : v(0.25f, 0.6f));
    }
    set("cut", k.cut * v(0.7f, 1.5f)); set("res", v(0.6f, 2.2f)); set("drive", v(1, 2)); set("fenv", k.env * v(0.7f, 1.2f));
    set("aa", k.a * v(0.7f, 1.4f)); set("ad", k.d * v(0.7f, 1.4f)); set("as", k.s); set("ar", k.r * v(0.7f, 1.4f));
    set("fd", k.d * v(0.4f, 1)); set("fm", k.fm * v(0.6f, 1.4f)); set("ratio", (float) (1 + r.nextInt(4)));
    set("lrate", v(0.2f, 7)); set("lpitch", k.lfoP * v(0.6f, 1.2f)); set("lcut", k.lfoF * v(0.6f, 1.2f));
    set("cmix", k.chorus * v(0.5f, 1)); set("rmix", k.rev); set("dmix", v(0, 0.2f)); set("slev", 0);
    if (juce::String(k.cat) == "Wide Lead") {   // seven-saw detuned stack
      const float fine[] {0,-9,9,-17,17,-26,26}, pan[] {0,-0.4f,0.4f,-0.7f,0.7f,-1,1};
      const float width = preset == 320 ? 1.0f : v(0.5f, 1.4f);
      for (int o = 0; o < 7; ++o) {
        set(oid(o,"on"), 1); set(oid(o,"wave"), 0); set(oid(o,"oct"), 0); set(oid(o,"phase"), (float) o / 7);
        set(oid(o,"fine"), fine[o] * width); set(oid(o,"pan"), pan[o]); set(oid(o,"level"), o == 0 ? 0.7f : 0.45f);
      }
    }
    const juce::String cn = k.cat;
    if (cn == "Pad" || cn == "Strings" || cn == "Choir" || cn == "Cinematic" || cn == "Chord Stab" || cn == "Lush Chord" || cn == "Cine Strings" || cn == "Dark Pad" || cn == "Dream Scape") {
      set("uvoices", (float) (3 + 2 * r.nextInt(2))); set("udet", v(0.15f, 0.45f)); set("uspread", v(0.4f, 0.9f));
    }
    if (variantOf(preset) >= 20) {   // the big banks vary tone more widely
      set("cut", juce::jlimit(150.0f, 18000.0f, k.cut * v(0.45f, 2.2f))); set("eqmid", v(-4, 4)); set("eqfq", v(400, 3500));
      const int rc = recipeOf(preset);
      if ((rc == 0 || rc == 2 || rc == 4 || rc == 33 || rc >= 40) && r.nextFloat() < 0.4f) { setTable(preset); set(oid(0,"wave"), 5); set("wtpos", v(0, 1)); set("wtscan", v(0, 0.5f)); }
    }
    state.state.setProperty("preset", preset, nullptr);
  }
  int preset = -1; std::atomic<int> pitchWheel { -1 };
  // XY morph: four corner sounds. The pad blends from your knob settings towards the blended corners by the Mix amount.
  // Knobs are never changed; the blend is applied on the way into the sound engine, and only when XY is switched on.
  juce::StringArray morphIds; std::atomic<float> corner[4][128]; std::atomic<bool> morphReady { false };
  std::vector<juce::RangedAudioParameter*> pars; std::vector<std::atomic<float>*> raws; std::atomic<float> *rx = nullptr, *ry = nullptr, *rmx = nullptr, *ron = nullptr;
  void initMorph() {
    for (auto id : {"cut","res","drive","fenv","ktrk","lrate","lpitch","lcut","dtime","dfb","dmix","rsize","rdamp","rmix","aa","ad","as","ar",
                    "fa","fd","fs","fr","wtpos","wtscan","wtenv","wtlev","udet","uspread","fm","ratio","cmix","pmix","lmix","eqlo","eqmid","eqhi","eqfq","stune","slev"})
      morphIds.add(id);
    for (int o = 0; o < numOsc; ++o) for (auto k : {"level","pan","fine","pw"}) morphIds.add(oid(o, k));
    for (auto& id : morphIds) { pars.push_back(state.getParameter(id)); raws.push_back(state.getRawParameterValue(id)); }
    rx = state.getRawParameterValue("morphx"); ry = state.getRawParameterValue("morphy"); rmx = state.getRawParameterValue("morphmix"); ron = state.getRawParameterValue("morphon");
  }
  void updateEff() {
    const bool on = ron->load() > 0.5f && morphReady; const float x = rx->load(), y = ry->load(), mix = rmx->load();
    for (int i = 0; i < morphIds.size(); ++i) {
      const float nb = pars[i]->convertTo0to1(raws[i]->load()); float v = nb;
      if (on) { const float top = corner[0][i] + (corner[1][i] - corner[0][i]) * x, bot = corner[2][i] + (corner[3][i] - corner[2][i]) * x; v = nb + (top + (bot - top) * y - nb) * mix; }
      params.eff[i].store(pars[i]->convertFrom0to1(juce::jlimit(0.0f, 1.0f, v)));
    }
  }
  std::vector<float> capture() { std::vector<float> v; for (int i = 0; i < morphIds.size(); ++i) v.push_back(pars[i]->convertTo0to1(raws[i]->load())); return v; }
  bool morphLocked() { return (bool) state.state.getProperty("morphlock", false); }
  void ensureReady() { if (!morphReady) { auto b = capture(); for (auto& c : corner) for (int i = 0; i < (int) b.size(); ++i) c[i] = b[i]; morphReady = true; saveMorph(); } }
  void turnOn() { state.getParameter("morphon")->setValueNotifyingHost(1.0f); }
  // each region (A-D) rolls a random style; the master button gives all four regions different styles
  void randomiseCorner(int c, int theme = -1) {
    if (morphLocked()) return;
    ensureReady(); auto& r = juce::Random::getSystemRandom(); const auto base = capture(); const auto& t = themes[theme < 0 ? r.nextInt(6) : theme];
    for (int i = 0; i < (int) base.size(); ++i) corner[c][i] = base[i];
    auto rr = [&r](const float* a) { return a[0] + r.nextFloat() * (a[1] - a[0]); };
    auto put = [this, c](const char* id, float real) { const int i = morphIds.indexOf(id); corner[c][i] = juce::jlimit(0.0f, 1.0f, pars[i]->convertTo0to1(real)); };
    put("cut", rr(t.cut)); put("res", rr(t.res)); put("fenv", rr(t.fenv)); put("aa", rr(t.aa)); put("ad", rr(t.ad)); put("as", rr(t.as)); put("ar", rr(t.ar));
    put("fm", rr(t.fm)); put("wtpos", rr(t.wt)); put("udet", rr(t.det)); put("uspread", 0.4f + r.nextFloat() * 0.5f); put("rmix", rr(t.rv));
    put("rsize", juce::jmin(1.0f, rr(t.rv) + 0.2f)); put("dmix", rr(t.dl)); put("dfb", rr(t.dl) * 1.5f); put("cmix", rr(t.ch)); put("pmix", rr(t.ph));
    for (int o = 0; o < 9; ++o) for (auto k : {"fine","pan"}) { const int i = morphIds.indexOf(oid(o, k)); corner[c][i] = juce::jlimit(0.0f, 1.0f, base[i] + (r.nextFloat() - 0.5f) * 0.12f); }
    saveMorph(); turnOn();
  }
  void randomiseAll() {
    if (morphLocked()) return;
    auto& r = juce::Random::getSystemRandom(); const int start = r.nextInt(6);
    for (int c = 0; c < 4; ++c) randomiseCorner(c, (start + c) % 6);
    set("morphx", 0.25f + r.nextFloat() * 0.5f); set("morphy", 0.25f + r.nextFloat() * 0.5f);
  }
  void saveMorph() {
    for (int c = 0; c < 4; ++c) { juce::StringArray t; for (int i = 0; i < morphIds.size(); ++i) t.add(juce::String(corner[c][i].load(), 4)); state.state.setProperty("mc" + juce::String(c), t.joinIntoString(","), nullptr); }
  }
  void loadMorph() {
    morphReady = false;
    for (int c = 0; c < 4; ++c) {
      juce::StringArray t; t.addTokens(state.state["mc" + juce::String(c)].toString(), ",", ""); t.removeEmptyStrings();
      if (t.size() != morphIds.size()) return;
      for (int i = 0; i < t.size(); ++i) corner[c][i] = t[i].getFloatValue();
    }
    morphReady = true;
  }
  juce::dsp::Chorus<float> chorus, flanger; juce::dsp::Phaser<float> phaser;
  juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, juce::dsp::IIR::Coefficients<float>> eq[3];
  Processor() : AudioProcessor(BusesProperties().withOutput("Out", juce::AudioChannelSet::stereo(), true)),
                state(*this, nullptr, "TRUEMAGIC", makeLayout()) {
    initMorph(); params.attach(state, morphIds);
    for (int i = 0; i < 16; ++i) synth.addVoice(new Voice(params));
    synth.addSound(new Sound());
    juce::PropertiesFile::Options o; o.applicationName = "TrueMagic"; o.filenameSuffix = ".settings"; o.osxLibrarySubFolder = "Application Support";
    props.setStorageParameters(o); formats.registerBasicFormats();
    setTable(1);
    scan(juce::File(props.getUserSettings()->getValue("folder")));
  }
  // one-shot library: the folder is remembered for every project and instance
  void scan(const juce::File& dir) {
    if (!dir.isDirectory()) return;
    files = dir.findChildFiles(juce::File::findFiles, true, "*.wav;*.aif;*.aiff"); files.sort(); index = -1;
    props.getUserSettings()->setValue("folder", dir.getFullPathName()); props.saveIfNeeded();
  }
  void load(const juce::File& f) {
    std::unique_ptr<juce::AudioFormatReader> rd(formats.createReaderFor(f));
    if (rd == nullptr || rd->lengthInSamples < 2) return;
    juce::ReferenceCountedObjectPtr<Sample> s = new Sample();
    const int n = (int) juce::jmin<juce::int64>(rd->lengthInSamples, (juce::int64) (rd->sampleRate * 30));
    s->data.setSize((int) juce::jmin(2u, rd->numChannels), n); rd->read(&s->data, 0, n, 0, true, true); s->rate = rd->sampleRate;
    for (int i = pool.size(); --i >= 0;) if (pool[i]->getReferenceCount() == 1) pool.remove(i);
    pool.add(s);   // the pool frees old samples here, never on the audio thread
    { juce::SpinLock::ScopedLockType l(params.slot.lock); params.slot.current = s; }
    sampleName = f.getParentDirectory().getFileName() + " / " + f.getFileName();
    state.state.setProperty("sample", f.getFullPathName(), nullptr);
  }
  void setTable(int seed) {   // also used by the big preset banks
    seed = juce::jmax(1, seed);
    juce::ReferenceCountedObjectPtr<Table> t = new Table();
    juce::Random r(seed * 2654435761LL);
    float sine[2048]; for (int n = 0; n < 2048; ++n) sine[n] = std::sin(juce::MathConstants<float>::twoPi * n / 2048);
    float amp[2][64]; int ph[64];
    for (auto& a : amp) { const float tilt = 0.5f + r.nextFloat() * 1.3f, keep = 0.2f + r.nextFloat() * 0.8f;
      for (int h = 0; h < 64; ++h) a[h] = r.nextFloat() < keep ? r.nextFloat() / std::pow(h + 1.0f, tilt) : 0.0f;
      a[0] += 0.3f; }
    for (auto& q : ph) q = r.nextInt(2048);
    for (int f = 0; f < 8; ++f) {
      float acc[2048] {}; int level = 4;
      for (int h = 0; h < 64; ++h) {
        const float a = amp[0][h] + (amp[1][h] - amp[0][h]) * f / 7.0f;
        for (int n = 0; n < 2048; ++n) acc[n] += a * sine[((h + 1) * n + ph[h]) & 2047];
        if (h + 1 == (64 >> level)) { for (int n = 0; n <= 2048; ++n) t->d[level][f][n] = acc[n & 2047]; --level; }
      }
      float peak = 0.001f; for (float v : t->d[0][f]) peak = juce::jmax(peak, std::abs(v));
      for (int m = 0; m < 5; ++m) for (float& v : t->d[m][f]) v /= peak;
    }
    for (int i = tables.size(); --i >= 0;) if (tables[i]->getReferenceCount() == 1) tables.remove(i);
    tables.add(t);
    { juce::SpinLock::ScopedLockType l(params.tslot.lock); params.tslot.current = t; }
    tableSeed = seed; state.state.setProperty("wt", seed, nullptr);
  }
  void useTable(int seed) {   // load a table and switch the sounding oscillators to it
    setTable(seed);
    for (int i = 0; i < numOsc; ++i) if (state.getRawParameterValue(oid(i,"on"))->load() > 0.5f) set(oid(i,"wave"), 5);
  }
  void newTable() { useTable(1 + juce::Random::getSystemRandom().nextInt(2000000000)); }
  juce::ReferenceCountedArray<Table> tables; int tableSeed = 1;
  void step(int d) {
    if (files.isEmpty()) return;
    index = index < 0 ? 0 : (index + d + files.size()) % files.size(); load(files[index]);
  }
  void set(const juce::String& id, float v) {
    auto* q = state.getParameter(id); q->beginChangeGesture(); q->setValueNotifyingHost(q->convertTo0to1(v)); q->endChangeGesture();
  }
  // variations of the current sound only: always starts again from the same base, so it never drifts away
  void vary() {
    if (preset != baseFor) { base.reset(); getStateInformation(base); baseFor = preset; }
    else setStateInformation(base.getData(), (int) base.getSize());
    auto& r = juce::Random::getSystemRandom();
    auto v = [&r](float a, float b) { return a + r.nextFloat() * (b - a); };
    auto mul = [this, &v](const juce::String& id, float a, float b) { set(id, state.getRawParameterValue(id)->load() * v(a, b)); };
    for (int i = 0; i < numOsc; ++i) if (state.getRawParameterValue(oid(i,"on"))->load() > 0.5f) {
      set(oid(i,"fine"), state.getRawParameterValue(oid(i,"fine"))->load() + v(-7, 7));
      set(oid(i,"pw"), v(0.2f, 0.8f)); mul(oid(i,"level"), 0.75f, 1.2f); mul(oid(i,"pan"), 0.6f, 1.4f);
    }
    mul("cut", 0.5f, 2); mul("res", 0.7f, 1.6f); mul("fenv", 0.6f, 1.5f); mul("drive", 0.8f, 1.3f);
    mul("aa", 0.6f, 1.6f); mul("ad", 0.6f, 1.6f); mul("ar", 0.6f, 1.6f);
    set("udet", v(0.1f, 0.45f)); set("uspread", v(0.3f, 0.9f)); set("wtpos", v(0, 1));
    set("fm", state.getRawParameterValue("fm")->load() + v(-0.08f, 0.12f));
    set("dmix", v(0, 0.3f)); set("rmix", v(0.05f, 0.4f)); set("cmix", v(0, 0.45f));
  }
  juce::MemoryBlock base; int baseFor = -2;
  void randomise() {
    auto& r = juce::Random::getSystemRandom();
    auto rnd = [&r](float a, float b) { return a + r.nextFloat() * (b - a); };
    const int used = 1 + r.nextInt(4);
    for (int i = 0; i < numOsc; ++i) {
      set(oid(i,"on"), i < used); if (i >= used) continue;
      set(oid(i,"wave"), (float) r.nextInt(4)); set(oid(i,"oct"), (float) (r.nextInt(3) - 1));
      set(oid(i,"semi"), 0); set(oid(i,"fine"), rnd(-12, 12)); set(oid(i,"pan"), rnd(-0.7f, 0.7f));
      set(oid(i,"pw"), rnd(0.2f, 0.8f)); set(oid(i,"level"), rnd(0.4f, 0.8f));
    }
    set("cut", rnd(400, 9000)); set("res", rnd(0.5f, 3)); set("drive", rnd(1, 3)); set("fenv", rnd(0, 4));
    set("aa", rnd(0.001f, 0.6f)); set("ad", rnd(0.1f, 2)); set("as", rnd(0.2f, 1)); set("ar", rnd(0.05f, 2));
    set("fm", r.nextFloat() < 0.3f ? rnd(0, 0.5f) : 0); set("ratio", (float) (1 + r.nextInt(5)));
    set("dmix", rnd(0, 0.35f)); set("rmix", rnd(0, 0.4f));
    if (r.nextBool()) newTable();
    if (!files.isEmpty()) { index = r.nextInt(files.size()); load(files[index]); }
  }
  float val(const char* id) {
    auto it = params.idx.find(juce::String(id)); if (it != params.idx.end()) return params.eff[it->second].load();
    return state.getRawParameterValue(id)->load();
  }
  void prepareToPlay(double sr, int bs) override {
    const juce::dsp::ProcessSpec spec { sr, (juce::uint32) juce::jmax(bs, 4096), 2 };
    chorus.prepare(spec); flanger.prepare(spec); phaser.prepare(spec); for (auto& e : eq) e.prepare(spec);
    synth.setCurrentPlaybackSampleRate(sr);
    for (int i = 0; i < synth.getNumVoices(); ++i) static_cast<Voice*>(synth.getVoice(i))->prepare(sr);
    delay.setMaximumDelayInSamples((int) (sr * 1.6)); delay.prepare({sr, 4096, 2}); reverb.setSampleRate(sr);
    time.reset(sr, 0.2); time.setCurrentAndTargetValue(val("dtime") * (float) sr);
  }
  void releaseResources() override {}
  bool isBusesLayoutSupported(const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
  void processBlock(juce::AudioBuffer<float>& b, juce::MidiBuffer& m) override {
    juce::ScopedNoDenormals nd; b.clear(); updateEff();
    keys.processNextMidiBuffer(m, 0, b.getNumSamples(), true);
    for (const auto meta : m) { const auto msg = meta.getMessage(); if (msg.isControllerOfType(1)) params.modw = msg.getControllerValue() / 127.0f; }
    const int wheel = pitchWheel.exchange(-1); if (wheel >= 0) m.addEvent(juce::MidiMessage::pitchWheel(1, wheel), 0);
    synth.renderNextBlock(b, m, 0, b.getNumSamples());
    const float fb = val("dfb"), mix = val("dmix"), rm = val("rmix");
    time.setTargetValue(val("dtime") * (float) getSampleRate());
    for (int s = 0; s < b.getNumSamples(); ++s) {
      const float d = time.getNextValue();
      for (int c = 0; c < 2; ++c) {
        const float in = b.getSample(c, s), echo = delay.popSample(c, d);
        delay.pushSample(c, in + echo * fb); b.setSample(c, s, in + echo * mix);
      }
    }
    juce::dsp::AudioBlock<float> block(b); juce::dsp::ProcessContextReplacing<float> ctx(block);
    chorus.setRate(0.8f); chorus.setDepth(0.3f); chorus.setCentreDelay(12); chorus.setMix(val("cmix")); chorus.process(ctx);
    phaser.setRate(0.4f); phaser.setDepth(0.8f); phaser.setFeedback(0.4f); phaser.setMix(val("pmix")); phaser.process(ctx);
    flanger.setRate(0.25f); flanger.setDepth(0.5f); flanger.setCentreDelay(2); flanger.setFeedback(0.6f); flanger.setMix(val("lmix")); flanger.process(ctx);
    using AC = juce::dsp::IIR::ArrayCoefficients<float>; const double sr = getSampleRate();
    auto gain = [this](const char* id) { return juce::Decibels::decibelsToGain(val(id)); };
    *eq[0].state = AC::makeLowShelf(sr, 200.0f, 0.7f, gain("eqlo"));
    *eq[1].state = AC::makePeakFilter(sr, val("eqfq"), 0.8f, gain("eqmid"));
    *eq[2].state = AC::makeHighShelf(sr, 6000.0f, 0.7f, gain("eqhi"));
    for (auto& e : eq) e.process(ctx);
    reverb.setParameters({val("rsize"), val("rdamp"), rm * 0.5f, 1.0f - rm * 0.5f, 1.0f, 0.0f});
    reverb.processStereo(b.getWritePointer(0), b.getWritePointer(1), b.getNumSamples());
    b.applyGain(val("master"));
    meter = b.getMagnitude(0, b.getNumSamples());
  }
  juce::AudioProcessorEditor* createEditor() override;
  bool hasEditor() const override { return true; }
  const juce::String getName() const override { return "TRUE MAGIC"; }
  bool acceptsMidi() const override { return true; }
  bool producesMidi() const override { return false; }
  double getTailLengthSeconds() const override { return 10; }
  int getNumPrograms() override { return 1; }
  int getCurrentProgram() override { return 0; }
  void setCurrentProgram(int) override {}
  const juce::String getProgramName(int) override { return {}; }
  void changeProgramName(int, const juce::String&) override {}
  void getStateInformation(juce::MemoryBlock& d) override { if (auto x = state.copyState().createXml()) copyXmlToBinary(*x, d); }
  void setStateInformation(const void* d, int n) override {
    if (auto x = getXmlFromBinary(d, n)) if (x->hasTagName("TRUEMAGIC")) { state.replaceState(juce::ValueTree::fromXml(*x)); load(juce::File(state.state["sample"].toString())); preset = state.state.getProperty("preset", -1); setTable(state.state.getProperty("wt", 1)); loadMorph(); }
  }
  APVTS state; Params params; juce::Synthesiser synth; juce::MidiKeyboardState keys;
  juce::dsp::DelayLine<float> delay; juce::SmoothedValue<float> time; juce::Reverb reverb;
  std::atomic<float> meter { 0 };
  juce::ApplicationProperties props; juce::AudioFormatManager formats; juce::Array<juce::File> files;
  juce::ReferenceCountedArray<Sample> pool; juce::String sampleName { "No sample loaded" }; int index = -1;
};

struct Deep : juce::Component {
  Deep(APVTS& a) {
    for (int i = 0; i < 6; ++i) {
      auto& g = globals[23 + i];
      auto* s = knobs.add(new juce::Slider(juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox));
      s->setBounds(30 + i * 125, 40, 80, 80); s->setPopupDisplayEnabled(true, true, this); addAndMakeVisible(s);
      at.add(new APVTS::SliderAttachment(a, g.id, *s));
      auto* l = names.add(new juce::Label({}, g.name)); l->setBounds(20 + i * 125, 122, 100, 20);
      l->setJustificationType(juce::Justification::centred); addAndMakeVisible(l);
    }
  }
  void paint(juce::Graphics& g) override {
    g.fillAll(juce::Colour(0xfa140406)); g.setColour(juce::Colour(0xffff1f2d)); g.drawRect(getLocalBounds(), 2);
    g.setColour(juce::Colours::white); g.setFont(18.0f); g.drawText("Deep design: one-shot and FM", 0, 8, getWidth(), 24, juce::Justification::centred);
  }
  juce::OwnedArray<juce::Slider> knobs; juce::OwnedArray<juce::Label> names; juce::OwnedArray<APVTS::SliderAttachment> at;
};

struct Panel : juce::Component {
  struct Label { juce::String text; juce::Rectangle<int> r; float size; };
  Panel(Processor& pr, Skin& sk) : p(pr), skin(sk), kb(pr.keys, juce::MidiKeyboardComponent::horizontalKeyboard), deep(pr.state) {
    for (int i = 0; i < numOsc; ++i) {
      const int x = i * 100;
      toggle(oid(i, "on"), "OSC " + juce::String(i + 1), {x + 12, 92, 76, 24});
      combo(oid(i, "wave"), waves, {x + 10, 120, 80, 22});
      for (int k = 0; k < 6; ++k) knob(oid(i, oscSpecs[k].id), oscSpecs[k].name, {x + (k % 2) * 50, 150 + (k / 2) * 64, 50, 50});
      fader(oid(i, "level"), "Level", {x + 25, 345, 50, 150});
    }
    text("Filter", {20, 525, 300, 22}, 18); combo("ftype", filterTypes, {20, 555, 90, 24});
    const int gx[] {120,190,260,85,190}, gy[] {550,550,550,640,640};
    for (int i = 0; i < 5; ++i) knob(globals[i].id, globals[i].name, {gx[i], gy[i], 60, 60});
    text("LFO", {350, 525, 90, 22}, 18);
    for (int i = 0; i < 3; ++i) knob(globals[5 + i].id, globals[5 + i].name, {355, 550 + i * 72, 60, 52});
    text("Delay and reverb", {450, 525, 240, 22}, 18);
    for (int i = 0; i < 6; ++i) knob(globals[8 + i].id, globals[8 + i].name, {460 + (i % 3) * 80, 555 + (i / 3) * 100, 64, 64});
    text("Amp envelope", {730, 525, 260, 22}, 18); text("Filter envelope", {1030, 525, 260, 22}, 18);
    for (int i = 0; i < 8; ++i) fader(globals[14 + i].id, globals[14 + i].name, {730 + i * 65 + (i / 4) * 40, 555, 55, 190});
    text("Master", {1340, 525, 100, 22}, 18); fader("master", "Level", {1350, 555, 60, 190});
    anim.setButtonText("Animate"); anim.setToggleState(true, juce::dontSendNotification);
    anim.setBounds(1470, 28, 100, 30); addAndMakeVisible(anim);
    kb.setKeyWidth(1600.0f / 50); kb.setAvailableRange(24, 108); kb.setBounds(0, 780, 1600, 120); addAndMakeVisible(kb);
    auto button = [this](juce::TextButton& b, const char* t, int x, int w, std::function<void()> fn) {
      b.setButtonText(t); b.setBounds(x, 28, w, 30); b.onClick = [this, fn] { fn(); repaint(); }; addAndMakeVisible(b); };
    button(folder, "Samples folder", 380, 130, [this] {
      chooser = std::make_unique<juce::FileChooser>("Choose your one-shot folder");
      chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
        [this](const juce::FileChooser& c) { p.scan(c.getResult()); p.step(1); repaint(); }); });
    button(prev, "<", 520, 40, [this] { p.step(-1); }); button(next, ">", 1010, 40, [this] { p.step(1); });
    button(random, "Randomize", 1070, 140, [this] { p.vary(); });
    button(deeper, "Deep", 1230, 80, [this] { deep.setVisible(!deep.isVisible()); });
    deep.setBounds(420, 180, 760, 160); addChildComponent(deep);
    setSize(1600, 900);
  }
  void text(juce::String t, juce::Rectangle<int> r, float size) { labels.push_back({t, r, size}); }
  juce::Slider& slider(const juce::String& id, juce::Rectangle<int> r, juce::Slider::SliderStyle style) {
    auto* s = sliders.add(new juce::Slider(style, juce::Slider::NoTextBox));
    s->setBounds(r); s->setPopupDisplayEnabled(true, true, this); addAndMakeVisible(s);
    sa.add(new APVTS::SliderAttachment(p.state, id, *s)); return *s;
  }
  void knob(const juce::String& id, const char* n, juce::Rectangle<int> r) {
    slider(id, r, juce::Slider::RotaryHorizontalVerticalDrag); text(n, {r.getX() - 10, r.getBottom() - 2, r.getWidth() + 20, 14}, 12);
  }
  void fader(const juce::String& id, const char* n, juce::Rectangle<int> r) {
    slider(id, r, juce::Slider::LinearVertical); text(n, {r.getX() - 5, r.getBottom(), r.getWidth() + 10, 16}, 12);
  }
  void toggle(const juce::String& id, const juce::String& n, juce::Rectangle<int> r) {
    auto* b = buttons.add(new juce::ToggleButton(n)); b->setBounds(r); addAndMakeVisible(b);
    ba.add(new APVTS::ButtonAttachment(p.state, id, *b));
  }
  void combo(const juce::String& id, const juce::StringArray& items, juce::Rectangle<int> r) {
    auto* c = combos.add(new juce::ComboBox()); c->addItemList(items, 1); c->setBounds(r); addAndMakeVisible(c);
    ca.add(new APVTS::ComboBoxAttachment(p.state, id, *c));
  }
  void paint(juce::Graphics& g) override {
    skin.background(g, getWidth(), getHeight());
    g.setColour(juce::Colour(0xe0080809));
    for (int i = 0; i < numOsc; ++i) g.fillRoundedRectangle(i * 100 + 3.0f, 86, 94, 430, 6);
    for (auto r : { juce::Rectangle<int>(10,520,320,245), {340,520,100,245}, {450,520,255,245}, {715,520,295,245}, {1020,520,295,245}, {1330,520,120,245} })
      g.fillRoundedRectangle(r.toFloat(), 6);
    g.setColour(juce::Colour(0xffe8eaee)); g.setFont(juce::Font(50.0f, juce::Font::bold | juce::Font::italic));
    g.drawText("TRUE MAGIC", 20, 10, 340, 60, juce::Justification::centred);
    g.setFont(18.0f); g.drawText(p.sampleName, 570, 28, 430, 30, juce::Justification::centred);
    for (auto& l : labels) { g.setFont(l.size); g.drawText(l.text, l.r, juce::Justification::centred); }
    for (int i = 0; i < 26; ++i) {                              // real output meter
      g.setColour(i < skin.level * 26 ? skin.accent : juce::Colour(0xff35090c));
      g.fillRect(1480, 750 - i * 9, 40, 6);
    }
  }
  Processor& p; Skin& skin; juce::MidiKeyboardComponent kb; juce::ToggleButton anim; Deep deep; juce::TextButton folder, prev, next, random, deeper; std::unique_ptr<juce::FileChooser> chooser; std::vector<Label> labels;
  juce::OwnedArray<juce::Slider> sliders; juce::OwnedArray<juce::ToggleButton> buttons; juce::OwnedArray<juce::ComboBox> combos;
  juce::OwnedArray<APVTS::SliderAttachment> sa; juce::OwnedArray<APVTS::ButtonAttachment> ba; juce::OwnedArray<APVTS::ComboBoxAttachment> ca;
};

#include "Face.h"

struct Editor : juce::AudioProcessorEditor, juce::Timer {
  Editor(Processor& pr) : AudioProcessorEditor(pr), p(pr), panel(pr, skin), face(pr, skin) {
    setLookAndFeel(&skin); addChildComponent(panel); addAndMakeVisible(face); addAndMakeVisible(view);
    view.onClick = [this] { const bool full = !panel.isVisible(); panel.setVisible(full); face.setVisible(!full);
                            view.setButtonText(full ? "Main view" : "16 oscillators"); };
    setResizable(true, true); setResizeLimits(480, 270, 3200, 1800); getConstrainer()->setFixedAspectRatio(16.0 / 9.0);
    for (int pct = 30; pct <= 200; pct += 10) zoom.addItem(juce::String(pct) + "%", pct);
    addAndMakeVisible(zoom);
    zoom.onChange = [this] {
      const int pct = zoom.getSelectedId(); if (pct == 0) return;
      setSize(16 * pct, 9 * pct);   // 100% = 1600 x 900
    };
    setSize(800, 450);   // always opens at 50%
    startTimerHz(30);
  }
  ~Editor() override { setLookAndFeel(nullptr); }
  void resized() override {
    const float s = getWidth() / 1600.0f;
    zoom.setBounds(4, 4, juce::jmax(100, juce::roundToInt(150 * s)), juce::jmax(20, juce::roundToInt(28 * s)));
    zoom.setText("Size " + juce::String(juce::roundToInt(getWidth() / 16.0f)) + "%", juce::dontSendNotification);
    panel.setTransform(juce::AffineTransform::scale(s));
    face.setTransform(juce::AffineTransform::scale(s * 1600 / 1774).translated(0, 50 * s));
    view.setBounds(juce::Rectangle<float>(1320 * s, 12 * s, 140 * s, 30 * s).toNearestInt());
  }
  void timerCallback() override {
    skin.level = juce::jmin(1.0f, juce::jmax(p.meter.load(), skin.level * 0.85f));
    if (panel.anim.getToggleState()) skin.time += 1.0f / 30;
    if (face.isVisible()) face.repaint(); else panel.repaint();
  }
  Processor& p; SignatureSkin skin; Panel panel; Face face; juce::TextButton view { "16 oscillators" }; juce::ComboBox zoom;
};
juce::AudioProcessorEditor* Processor::createEditor() { return new Editor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Processor(); }
