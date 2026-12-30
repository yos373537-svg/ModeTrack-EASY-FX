#pragma once
#include "DSP.h"
#include "Presets.h"
struct FxProcessor : juce::AudioProcessor {
  static constexpr int steps = 64, bins = 512;
  juce::AudioProcessorValueTreeState apvts{*this, nullptr, "STATE", makeLayout()};
  std::array<std::atomic<int>, steps> regions{};
  std::array<std::atomic<float>, bins> peaks{};
  std::atomic<int> selStart{0}, selEnd{16}, playBin{0};
  std::atomic<bool> loop{false};
  Channel ch[2]; juce::AudioBuffer<float> capture;
  std::array<std::atomic<float>*, numParams> raw{}; std::array<std::atomic<float>*, numFx> on{};
  float p[numParams]{}, gate[numFx]{}, loopMix = 0; double sr = 44100; juce::int64 freePos = 0; int lastBin = -1;

  FxProcessor() : AudioProcessor(BusesProperties().withInput("In", juce::AudioChannelSet::stereo())
                                                  .withOutput("Out", juce::AudioChannelSet::stereo())) {
    for (int i = 0; i < numParams; ++i) raw[(size_t)i] = apvts.getRawParameterValue(defs[i].id);
    for (int i = 0; i < numFx; ++i) on[(size_t)i] = apvts.getRawParameterValue("on"+juce::String(i)); }
  void prepareToPlay(double s, int) override {
    sr = s; capture.setSize(2, (int)(s*25)); capture.clear(); freePos = 0;
    for (auto& c : ch) { c.rev.prepare(s); c.stut.prepare(s); c.demon.prepare(); c.phone.prepare(); c.tape.prepare(s); c.dbl.prepare(s); c.thr.prepare(s); }
    for (int i = 0; i < numParams; ++i) p[i] = raw[(size_t)i]->load(); }
  void releaseResources() override {}
  bool isBusesLayoutSupported(const BusesLayout& l) const override {
    auto o = l.getMainOutputChannelSet(); return o == l.getMainInputChannelSet()
      && (o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo()); }
  void processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer&) override {
    juce::ScopedNoDenormals nd;
    double bpm = 120; juce::int64 pos = freePos;
    if (auto* h = getPlayHead()) if (auto i = h->getPosition()) {
      if (auto b = i->getBpm()) bpm = *b;
      if (i->getIsPlaying()) if (auto q = i->getPpqPosition()) pos = (juce::int64)(juce::jmax(0.0, *q)*sr*60.0/juce::jlimit(40.0,300.0,bpm)); }
    const double beat = sr*60.0/juce::jlimit(40.0, 300.0, bpm);
    const int capLen = juce::jmin(capture.getNumSamples(), (int)(beat*16)), nc = juce::jmin(2, buf.getNumChannels());
    const float k = 1.f - std::exp(-1.f/(float)(.01*sr));
    const double times[] = {2,1,.75,.5,.25}, sizes[] = {2,1,.5,.25}, divs[] = {1,.5,.25,.125};
    const bool looping = loop.load(); const int a = selStart.load(), b = juce::jmax(a+1, selEnd.load());
    for (int n = 0; n < buf.getNumSamples(); ++n, ++pos) {
      const int cp = (int)(pos % capLen), mask = regions[(size_t)((juce::int64)cp*steps/capLen)].load();
      for (int i = 0; i < numParams; ++i) p[i] = defs[i].choices ? raw[(size_t)i]->load() : p[i] + k*(raw[(size_t)i]->load() - p[i]);
      for (int f = 0; f < numFx; ++f) gate[f] += k*((on[(size_t)f]->load() > .5f || (mask >> f & 1) ? 1.f : 0.f) - gate[f]);
      loopMix += k*((looping ? 1.f : 0.f) - loopMix);
      const int s0 = (int)((juce::int64)a*capLen/steps), len = juce::jmax(1, (int)((juce::int64)(b-a)*capLen/steps));
      const int lp = (int)(pos % len); const float fade = juce::jmin(1.f, juce::jmin(lp, len-lp)/128.f);
      const int bin = (int)((juce::int64)cp*bins/capLen); playBin.store(bin, std::memory_order_relaxed);
      const int rl = (int)(beat*sizes[(int)p[rSize]]), sl = (int)(beat*divs[(int)p[sDiv]]);
      for (int c = 0; c < nc; ++c) {
        float x = buf.getSample(c, n);
        if (!looping) { capture.setSample(c, cp, x);
          if (c == 0) { float v = std::abs(x); if (bin == lastBin) v = juce::jmax(v, peaks[(size_t)bin].load()); peaks[(size_t)bin].store(v); lastBin = bin; } }
        x += loopMix*(capture.getSample(c, juce::jmin(capLen-1, s0+lp))*fade - x);
        auto& m = ch[c];
        x = m.rev.run(x, gate[1], rl, p[rMix]);
        x = m.stut.run(x, gate[2], pos, sl, juce::jmax((int)beat, 2*sl), p[sSpeed], p[sMix]);
        x = m.demon.run(x, gate[4], p[dAmt], p[dTone], sr);
        x = m.phone.run(x, gate[6], p[pHp], p[pLp], p[pDirt], p[pMix], sr);
        x = m.tape.run(x, gate[3], p[aDrive], p[aTone], p[aWow], p[aFlut]);
        x = m.dbl.run(x, gate[5], c == 1, p[wCents], p[wTime], p[wWidth], p[wMix]);
        x = m.thr.run(x, gate[0], beat*times[(int)p[tTime]], p[tFb], p[tMix], p[tLo], p[tHi]);
        buf.setSample(c, n, x*p[outGain]); } }
    freePos = pos; }
  void getStateInformation(juce::MemoryBlock& mb) override {
    auto t = apvts.copyState(); juce::StringArray s; for (auto& r : regions) s.add(juce::String(r.load()));
    t.setProperty("regions", s.joinIntoString(","), nullptr); t.setProperty("a", selStart.load(), nullptr);
    t.setProperty("b", selEnd.load(), nullptr); t.setProperty("loop", loop.load(), nullptr);
    if (auto xml = t.createXml()) copyXmlToBinary(*xml, mb); }
  void setStateInformation(const void* d, int size) override {
    if (auto xml = getXmlFromBinary(d, size)) { auto t = juce::ValueTree::fromXml(*xml);
      auto s = juce::StringArray::fromTokens(t["regions"].toString(), ",", "");
      for (int i = 0; i < steps; ++i) regions[(size_t)i] = s[i].getIntValue();
      selStart = (int)t.getProperty("a", 0); selEnd = (int)t.getProperty("b", 16); loop = (bool)t.getProperty("loop", false);
      apvts.replaceState(t); } }
  juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; }
  const juce::String getName() const override { return "ModeTrack Easy FX"; }
  bool acceptsMidi() const override { return false; } bool producesMidi() const override { return false; }
  double getTailLengthSeconds() const override { return 8; }
  int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; }
  void setCurrentProgram(int) override {} const juce::String getProgramName(int) override { return {}; }
  void changeProgramName(int, const juce::String&) override {}
};
