#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
using namespace juce;
using APVTS = AudioProcessorValueTreeState;

constexpr int NP = 18;
struct Info { const char* id; const char* name; float lo, hi, step, mid; };
static const Info info[NP] = {
 {"wave","Onda",0,3,1,0}, {"detune","Detune",0,30,0.1f,0}, {"shine","Octava",0,1,0.01f,0},
 {"att","Attack",0.001f,3,0.001f,0.3f}, {"dec","Decay",0.05f,4,0.001f,0.6f}, {"sus","Sustain",0,1,0.01f,0},
 {"rel","Release",0.02f,6,0.001f,1}, {"snap","Pluck",0,1,0.01f,0}, {"vib","Vibrato",0,1,0.01f,0},
 {"hpf","High Pass",20,2000,1,250}, {"lpf","Low Pass",200,20000,1,3000}, {"chorus","Chorus",0,1,0.01f,0},
 {"dmix","Delay Mix",0,1,0.01f,0}, {"dtime","Delay 1/4 1/8. 1/8",0,2,1,0}, {"fb","Feedback",0,0.85f,0.01f,0},
 {"rmix","Reverb Mix",0,1,0.01f,0}, {"size","Reverb Size",0,1,0.01f,0}, {"gain","Volumen",0,1,0.01f,0} };

// onda: 0 saw, 1 square, 2 triangle, 3 sine
struct Preset { const char* name; float v[NP]; };
static const Preset presets[21] = {
//                 wav det  shn  att   dec  sus  rel  snp vib  hpf  lpf   cho  dly dt fb   rev  size gain
 {"PAD Orbita",     {0,14, .1f, .8f,  1,  .8f,  2.5f, 0, 0,   150, 3500, .5f, .15f,0,.3f, .45f,.8f, .6f}},
 {"PAD Nebulosa",   {2,18, .3f, 1.2f, 1,  .9f,  3,    0, .1f, 180, 5000, .7f, .2f, 0,.4f, .55f,.9f, .7f}},
 {"PAD Luna Fria",  {3,9,  .4f, .6f,  1,  .8f,  2.5f, 0, .15f,200, 8000, .4f, .2f, 1,.35f,.5f, .85f,.7f}},
 {"PAD Marte",      {1,12, 0,   .5f,  1,  .7f,  1.8f, 0, 0,   120, 1800, .5f, .1f, 0,.3f, .35f,.7f, .55f}},
 {"PAD Cosmos",     {0,24, .2f, 1.5f, 2,  .8f,  4,    0, 0,   250, 4500, .6f, .25f,0,.45f,.6f, .95f,.55f}},
 {"PAD Aurora",     {2,8,  .6f, .4f,  1.5f,.7f, 2,    0, .1f, 300, 9000, .5f, .25f,1,.4f, .45f,.8f, .65f}},
 {"PAD Eclipse",    {0,10, 0,   1,    1,  .9f,  3,    0, .05f,80,  900,  .3f, .1f, 0,.3f, .4f, .85f,.7f}},
 {"LEAD Cometa",    {0,10, .2f, .01f, .5f,.8f,  .4f,  0, .25f,200, 7000, .3f, .25f,1,.4f, .25f,.6f, .55f}},
 {"LEAD Astronauta",{1,7,  0,   .02f, .6f,.7f,  .5f,  0, .3f, 250, 4500, .4f, .3f, 0,.4f, .3f, .7f, .5f}},
 {"LEAD Cristal",   {3,5,  .7f, .01f, .8f,.6f,  .8f,  0, .2f, 300, 12000,.3f, .3f, 1,.45f,.35f,.75f,.65f}},
 {"LEAD Sirena",    {2,6,  .2f, .08f, 1,  .9f,  .7f,  0, .6f, 220, 6000, .4f, .25f,0,.35f,.35f,.8f, .7f}},
 {"LEAD Laser",     {0,20, .4f, .005f,.3f,.7f,  .25f, .3f,0,  300, 9000, .2f, .2f, 2,.35f,.2f, .5f, .5f}},
 {"LEAD Flauta UFO",{3,3,  .15f,.06f, .5f,.85f, .4f,  0, .4f, 250, 10000,.2f, .25f,1,.35f,.3f, .7f, .7f}},
 {"PLUCK Estrella", {0,9,  .2f, .002f,.35f,0,   .35f, .9f,0,  250, 9000, .3f, .3f, 1,.45f,.3f, .7f, .7f}},
 {"PLUCK Gota",     {3,4,  .5f, .001f,.5f, 0,   .6f,  0, 0,   300, 12000,.2f, .35f,1,.45f,.35f,.8f, .75f}},
 {"PLUCK Satelite", {1,6,  0,   .001f,.2f, 0,   .2f,  .7f,0,  350, 6000, .2f, .3f, 2,.5f, .2f, .6f, .6f}},
 {"PLUCK Cuarzo",   {2,5,  .9f, .001f,.7f, 0,   .9f,  .2f,0,  400, 15000,.3f, .25f,0,.35f,.4f, .85f,.75f}},
 {"PLUCK Oscuro",   {0,8,  0,   .002f,.4f, 0,   .4f,  .8f,0,  120, 2000, .3f, .2f, 1,.35f,.25f,.65f,.75f}},
 {"PLUCK Campana",  {3,12, 1,   .001f,1.5f,0,   1.8f, 0, 0,   280, 11000,.3f, .2f, 0,.3f, .45f,.9f, .65f}},
 {"PLUCK Galaxia",  {0,16, .5f, .003f,.6f, .1f, 1,    .7f,0,  300, 8000, .6f, .35f,1,.5f, .45f,.85f,.6f}},
 {"TRAP Brillo",    {0,9,  .55f,.002f,.7f, .25f,.7f,  .55f,.05f,320,11000,.45f,.25f,1,.38f,.32f,.75f,.65f}} };

struct Snd : SynthesiserSound { bool appliesToNote(int) override { return true; } bool appliesToChannel(int) override { return true; } };

struct Voice : SynthesiserVoice {
  APVTS& s; ADSR env; double ph[4] {}, lfo = 0; float vel = 0, bend = 1, fe = 1, zl = 0, zr = 0;
  Voice(APVTS& a) : s(a) {}
  float p(int i) { return s.getRawParameterValue(info[i].id)->load(); }
  bool canPlaySound(SynthesiserSound*) override { return true; }
  void startNote(int, float v, SynthesiserSound*, int w) override {
    vel = v; fe = 1; zl = zr = 0; pitchWheelMoved(w);
    env.setSampleRate(getSampleRate()); env.setParameters({p(3), p(4), p(5), p(6)}); env.noteOn(); }
  void stopNote(float, bool tail) override { if (tail) env.noteOff(); else { env.reset(); clearCurrentNote(); } }
  void pitchWheelMoved(int w) override { bend = std::pow(2.f, (w - 8192) / 8192.f * 2 / 12); }
  void controllerMoved(int, int) override {}
  static float blep(double t, double d) {
    if (t < d) { t /= d; return float(t + t - t * t - 1); }
    if (t > 1 - d) { t = (t - 1) / d; return float(t * t + t + t + 1); }
    return 0; }
  float osc(int i, double d, int w) {
    double t = ph[i]; ph[i] += d; ph[i] -= std::floor(ph[i]);
    if (w == 0) return float(2 * t - 1) - blep(t, d);
    if (w == 1) return (t < 0.5 ? 1.f : -1.f) + blep(t, d) - blep(std::fmod(t + 0.5, 1.0), d);
    if (w == 2) return float(1 - 4 * std::abs(t - 0.5));
    return (float) std::sin(MathConstants<double>::twoPi * t); }
  void renderNextBlock(AudioBuffer<float>& out, int start, int n) override {
    if (!isVoiceActive()) return;
    int w = (int) p(0); float det = p(1), shine = p(2), snap = p(7), vib = p(8);
    double sr = getSampleRate(), base = MidiMessage::getMidiNoteInHertz(getCurrentlyPlayingNote()) / sr;
    double up = std::pow(2.0, det / 1200.0); float fall = (float) std::exp(-1.0 / (sr * p(4) * 0.3));
    for (int k = start; k < start + n; ++k) {
      lfo += 5.5 / sr; lfo -= std::floor(lfo);
      double d = base * bend * (1 + 0.012 * vib * std::sin(MathConstants<double>::twoPi * lfo));
      float c = osc(0, d, w), a = osc(1, d * up, w), b = osc(2, d / up, w), o = osc(3, d * 2, 3) * shine;
      float coef = 1 - snap * (0.97f - 0.97f * fe); fe *= fall;
      zl += coef * ((c + a) * 0.5f + o - zl); zr += coef * ((c + b) * 0.5f + o - zr);
      float g = env.getNextSample() * vel * 0.2f;
      out.addSample(0, k, zl * g); out.addSample(1, k, zr * g);
      if (!env.isActive()) { clearCurrentNote(); break; } } }
};

struct Nebula : AudioProcessor {
  APVTS s; Synthesiser synth; int current = 0;
  dsp::StateVariableTPTFilter<float> hp, lp; dsp::Chorus<float> chorus; Reverb reverb;
  AudioBuffer<float> delay; int pos = 0; double sr = 44100;

  static APVTS::ParameterLayout layout() {
    APVTS::ParameterLayout l;
    for (int i = 0; i < NP; ++i) { auto& f = info[i];
      NormalisableRange<float> r(f.lo, f.hi, f.step); if (f.mid > 0) r.setSkewForCentre(f.mid);
      l.add(std::make_unique<AudioParameterFloat>(ParameterID{f.id, 1}, f.name, r, presets[0].v[i])); }
    return l; }
  Nebula() : AudioProcessor(BusesProperties().withOutput("Out", AudioChannelSet::stereo(), true)), s(*this, nullptr, "state", layout()) {
    for (int i = 0; i < 16; ++i) synth.addVoice(new Voice(s));
    synth.addSound(new Snd()); }
  float p(const char* id) { return s.getRawParameterValue(id)->load(); }

  void prepareToPlay(double rate, int block) override {
    sr = rate; synth.setCurrentPlaybackSampleRate(rate);
    dsp::ProcessSpec spec { rate, (uint32) block, 2 };
    hp.prepare(spec); lp.prepare(spec); chorus.prepare(spec);
    hp.setType(dsp::StateVariableTPTFilterType::highpass); lp.setType(dsp::StateVariableTPTFilterType::lowpass);
    reverb.setSampleRate(rate); delay.setSize(2, int(rate * 4)); delay.clear(); pos = 0; }
  void releaseResources() override {}
  bool isBusesLayoutSupported(const BusesLayout& l) const override { return l.getMainOutputChannelSet() == AudioChannelSet::stereo(); }

  void processBlock(AudioBuffer<float>& buf, MidiBuffer& midi) override {
    ScopedNoDenormals nd; buf.clear(); int n = buf.getNumSamples();
    synth.renderNextBlock(buf, midi, 0, n);
    float top = float(sr * 0.45);
    hp.setCutoffFrequency(p("hpf")); lp.setCutoffFrequency(jmin(p("lpf"), top));
    dsp::AudioBlock<float> block(buf); dsp::ProcessContextReplacing<float> ctx(block);
    hp.process(ctx); lp.process(ctx);
    chorus.setRate(0.6f); chorus.setDepth(0.3f); chorus.setCentreDelay(9); chorus.setMix(p("chorus") * 0.5f); chorus.process(ctx);

    double bpm = 120;
    if (auto* h = getPlayHead()) if (auto i = h->getPosition()) if (auto b = i->getBpm()) bpm = *b;
    const double beats[] = { 1.0, 0.75, 0.5 };
    int len = delay.getNumSamples();
    int d = jlimit(1, len - 1, int(sr * 60 / jmax(30.0, bpm) * beats[(int) p("dtime")]));
    float mix = p("dmix"), fb = p("fb");
    auto* L = buf.getWritePointer(0); auto* R = buf.getWritePointer(1);
    auto* dl = delay.getWritePointer(0); auto* dr = delay.getWritePointer(1);
    for (int k = 0; k < n; ++k) {
      int r = (pos - d + len) % len; float a = dl[r], b = dr[r];
      dl[pos] = (L[k] + R[k]) * 0.5f + b * fb; dr[pos] = a * fb;   // ping-pong
      L[k] += a * mix; R[k] += b * mix; pos = (pos + 1) % len; }

    float rm = p("rmix"); Reverb::Parameters rp;
    rp.roomSize = p("size"); rp.damping = 0.4f; rp.width = 1; rp.wetLevel = rm * 0.45f; rp.dryLevel = 0.5f * (1 - rm * 0.5f);
    reverb.setParameters(rp); reverb.processStereo(L, R, n);
    buf.applyGain(p("gain") * 2); }

  int getNumPrograms() override { return 21; }
  int getCurrentProgram() override { return current; }
  const String getProgramName(int i) override { return presets[i].name; }
  void changeProgramName(int, const String&) override {}
  void setCurrentProgram(int i) override {
    if (i == current || i < 0 || i >= 21) return;
    current = i;
    for (int k = 0; k < NP; ++k) { auto* q = s.getParameter(info[k].id); q->setValueNotifyingHost(q->convertTo0to1(presets[i].v[k])); } }
  void getStateInformation(MemoryBlock& m) override {
    auto t = s.copyState(); t.setProperty("preset", current, nullptr);
    if (auto x = t.createXml()) copyXmlToBinary(*x, m); }
  void setStateInformation(const void* data, int size) override {
    if (auto x = getXmlFromBinary(data, size)) { auto t = ValueTree::fromXml(*x); current = t.getProperty("preset", 0); s.replaceState(t); } }

  const String getName() const override { return "Nebula"; }
  bool acceptsMidi() const override { return true; }
  bool producesMidi() const override { return false; }
  double getTailLengthSeconds() const override { return 8; }
  bool hasEditor() const override { return true; }
  AudioProcessorEditor* createEditor() override;
};

struct Editor : AudioProcessorEditor, Timer {
  Nebula& n; ComboBox box; Slider k[NP]; Label l[NP]; std::unique_ptr<APVTS::SliderAttachment> at[NP];
  Editor(Nebula& p) : AudioProcessorEditor(p), n(p) {
    for (int i = 0; i < 21; ++i) box.addItem(presets[i].name, i + 1);
    box.onChange = [this] { n.setCurrentProgram(box.getSelectedId() - 1); };
    addAndMakeVisible(box);
    for (int i = 0; i < NP; ++i) {
      k[i].setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
      k[i].setTextBoxStyle(Slider::TextBoxBelow, false, 70, 18);
      k[i].setColour(Slider::rotarySliderFillColourId, Colour(0xff9b6bff));
      k[i].setColour(Slider::thumbColourId, Colour(0xff6be4ff));
      l[i].setText(info[i].name, dontSendNotification); l[i].setJustificationType(Justification::centred);
      addAndMakeVisible(k[i]); addAndMakeVisible(l[i]);
      at[i] = std::make_unique<APVTS::SliderAttachment>(n.s, info[i].id, k[i]); }
    setSize(660, 440); startTimerHz(10); timerCallback(); }
  void timerCallback() override { box.setSelectedId(n.current + 1, dontSendNotification); }
  void paint(Graphics& g) override {
    g.setGradientFill(ColourGradient(Colour(0xff1b1040), 0, 0, Colour(0xff05050f), 0, 440, false)); g.fillAll();
    g.setColour(Colours::white); g.setFont(28.0f); g.drawText("NEBULA", 20, 12, 200, 36, Justification::left); }
  void resized() override {
    box.setBounds(360, 16, 280, 30);
    for (int i = 0; i < NP; ++i) { int x = (i % 6) * 110, y = 65 + (i / 6) * 122;
      l[i].setBounds(x, y, 110, 20); k[i].setBounds(x + 10, y + 20, 90, 95); } }
};
AudioProcessorEditor* Nebula::createEditor() { return new Editor(*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Nebula(); }
