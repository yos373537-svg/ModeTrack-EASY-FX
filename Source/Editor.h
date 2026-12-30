#pragma once
#include "Processor.h"
const juce::Colour coal{0xff121316}, metal{0xff24272d}, amber{0xffffa62b}, blue{0xff3aa8ff};
struct Look : juce::LookAndFeel_V4 {
  Look() { setColour(juce::TextButton::buttonColourId, metal); setColour(juce::TextButton::buttonOnColourId, amber);
    setColour(juce::TextButton::textColourOnId, coal); setColour(juce::ComboBox::backgroundColourId, metal); }
  void drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float v, float a0, float a1, juce::Slider&) override {
    auto r = juce::Rectangle<float>((float)x,(float)y,(float)w,(float)h); auto c = r.getCentre(); float rad = juce::jmin(r.getWidth(), r.getHeight())*.5f - 3;
    float a = a0 + v*(a1-a0); juce::Path arc; arc.addCentredArc(c.x,c.y,rad+1,rad+1,0,a0,a,true);
    g.setColour(blue); g.strokePath(arc, juce::PathStrokeType(2.5f));
    juce::ColourGradient grad(juce::Colour(0xff555a63), c.x, c.y-rad, coal, c.x, c.y+rad, false);
    g.setGradientFill(grad); g.fillEllipse(c.x-rad+3, c.y-rad+3, 2*rad-6, 2*rad-6);
    g.setColour(amber); g.drawLine({c.getPointOnCircumference(rad*.3f, a), c.getPointOnCircumference(rad-5, a)}, 2.5f); }
};
struct Wave : juce::Component, juce::Timer {
  FxProcessor& pr; int brush = 0, anchor = 0; float zoom = 1, start = 0;
  Wave(FxProcessor& p) : pr(p) { startTimerHz(30); }
  void timerCallback() override { repaint(); }
  int step(float x) const { return juce::jlimit(0, 63, (int)((start + x/(float)getWidth()/zoom)*64)); }
  float xAt(float t) const { return (t-start)*zoom*(float)getWidth(); }
  void paint(juce::Graphics& g) override {
    g.fillAll(juce::Colours::black); float h = (float)getHeight(), sw = xAt(start + 1/64.f);
    for (int s = 0; s < 64; ++s) { float x = xAt(s/64.f); int m = pr.regions[(size_t)s];
      for (int f = 0; f < numFx; ++f) if (m >> f & 1) { g.setColour(juce::Colour::fromHSV(f/7.f,.7f,.9f,.6f)); g.fillRect(x, h - 8*(f+1), sw, 7.f); }
      g.setColour(juce::Colours::white.withAlpha(s % 16 == 0 ? .35f : .08f)); g.drawVerticalLine((int)x, 0, h); }
    g.setColour(amber);
    for (int i = 0; i < FxProcessor::bins; ++i) { float v = juce::jmin(1.f, pr.peaks[(size_t)i].load())*h*.45f;
      g.fillRect(xAt(i/(float)FxProcessor::bins), h*.5f - v, juce::jmax(1.f, sw/10), 2*v + 1); }
    g.setColour(blue.withAlpha(.2f)); g.fillRect(xAt(pr.selStart/64.f), 0.f, xAt(pr.selEnd/64.f) - xAt(pr.selStart/64.f), h);
    g.setColour(juce::Colours::white); g.fillRect(xAt(pr.playBin/(float)FxProcessor::bins), 0.f, 2.f, h); }
  void mouseDown(const juce::MouseEvent& e) override { anchor = step(e.position.x); mouseDrag(e); }
  void mouseDrag(const juce::MouseEvent& e) override {
    int s = step(e.position.x), a = juce::jmin(s,anchor), b = juce::jmax(s,anchor);
    if (e.mods.isShiftDown()) { pr.selStart = a; pr.selEnd = b+1; return; }
    for (int i = a; i <= b; ++i) { if (e.mods.isRightButtonDown()) pr.regions[(size_t)i] = 0; else pr.regions[(size_t)i].fetch_or(1 << brush); } }
  void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override {
    float at = start + e.position.x/(float)getWidth()/zoom; zoom = juce::jlimit(1.f, 8.f, zoom*(1 + w.deltaY));
    start = juce::jlimit(0.f, 1 - 1/zoom, at - e.position.x/(float)getWidth()/zoom); }
};
struct Panel : juce::Component {
  using SA = juce::AudioProcessorValueTreeState::SliderAttachment; using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
  Wave wave; juce::ComboBox preset, brush; juce::TextButton loop{"Loop"}, clear{"Borrar regiones"}, power[numFx];
  juce::Slider knob[numParams]; juce::Label label[numParams];
  std::vector<std::unique_ptr<SA>> sa; std::vector<std::unique_ptr<BA>> ba;
  Panel(FxProcessor& p) : wave(p) {
    for (auto* c : std::initializer_list<juce::Component*>{&wave,&preset,&brush,&loop,&clear}) addAndMakeVisible(c);
    juce::String cat; int id = 1;
    for (auto& pr : presets) { if (cat != pr.cat) preset.addSectionHeading(cat = pr.cat); preset.addItem(pr.name, id++); }
    preset.setTextWhenNothingSelected("Presets"); preset.onChange = [this,&p] { if (preset.getSelectedId() > 0) applyPreset(p.apvts, preset.getSelectedId()-1); };
    for (int i = 0; i < numFx; ++i) brush.addItem("Pincel: " + juce::String(fxNames[i]), i+1);
    brush.setSelectedId(1); brush.onChange = [this] { wave.brush = brush.getSelectedId()-1; };
    loop.setClickingTogglesState(true); loop.setToggleState(p.loop, juce::dontSendNotification);
    loop.onClick = [this,&p] { p.loop = loop.getToggleState(); };
    clear.onClick = [&p] { for (auto& r : p.regions) r = 0; };
    wave.setBounds(10,55,980,200); preset.setBounds(330,12,260,30); brush.setBounds(610,12,170,30);
    loop.setBounds(790,12,60,30); clear.setBounds(860,12,130,30);
    int row[numFx]{};
    for (int i = 0; i < numFx; ++i) { power[i].setButtonText(fxNames[i]); power[i].setClickingTogglesState(true); addAndMakeVisible(power[i]);
      power[i].setBounds(16+i*140, 270, 128, 28); ba.push_back(std::make_unique<BA>(p.apvts, "on"+juce::String(i), power[i])); }
    for (int i = 0; i < numParams; ++i) { auto& d = defs[i]; auto& k = knob[i];
      k.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag); k.setTextBoxStyle(juce::Slider::TextBoxRight, false, 52, 16);
      addAndMakeVisible(k); addAndMakeVisible(label[i]); label[i].setText(juce::CharPointer_UTF8(d.name), juce::dontSendNotification);
      label[i].setJustificationType(juce::Justification::centred);
      int x = d.fx < 0 ? 140 : 12 + d.fx*140, y = d.fx < 0 ? 0 : 305 + 66*row[d.fx]++;
      if (d.fx < 0) { label[i].setBounds(x+120,18,50,18); k.setBounds(x,4,120,46); }
      else { label[i].setBounds(x,y,136,16); k.setBounds(x+8,y+16,120,48); }
      sa.push_back(std::make_unique<SA>(p.apvts, d.id, k)); } }
  void paint(juce::Graphics& g) override {
    g.fillAll(coal); g.setColour(amber); g.setFont(juce::FontOptions(22.f, juce::Font::bold)); g.drawText("ModeTrack", 14, 10, 130, 34, juce::Justification::left);
    for (int i = 0; i < numFx; ++i) { g.setColour(metal); g.fillRoundedRectangle(12.f+i*140, 264, 136, 376, 6); } }
};
struct FxEditor : juce::AudioProcessorEditor {
  Look look; Panel panel;
  FxEditor(FxProcessor& p) : AudioProcessorEditor(p), panel(p) {
    setLookAndFeel(&look); addAndMakeVisible(panel); panel.setSize(1000, 650);
    setResizable(true, true); getConstrainer()->setFixedAspectRatio(1000.0/650.0); setResizeLimits(700, 455, 1600, 1040);
    int w = p.apvts.state.getProperty("uiw", 1000); setSize(w, w*650/1000); }
  ~FxEditor() override { setLookAndFeel(nullptr); }
  void resized() override { panel.setTransform(juce::AffineTransform::scale(getWidth()/1000.f));
    static_cast<FxProcessor&>(processor).apvts.state.setProperty("uiw", getWidth(), nullptr); }
};
