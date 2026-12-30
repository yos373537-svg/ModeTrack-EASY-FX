#pragma once
#include <JuceHeader.h>
struct Ring {
  std::vector<float> d; int w = 0;
  void prepare(int n) { d.assign((size_t)n, 0.f); w = 0; }
  void push(float x) { d[(size_t)w] = x; if (++w == (int)d.size()) w = 0; }
  float read(double delay) const {
    const int n = (int)d.size(); double r = w - 1 - juce::jlimit(0.0, n - 2.0, delay); if (r < 0) r += n;
    int i = (int)r; float f = (float)(r - i); return d[(size_t)i] + f * (d[(size_t)((i+1)%n)] - d[(size_t)i]); }
};
struct Pole { float z = 0; float lp(float x, float hz, double sr) { z += (1.f - std::exp(-6.2832f*hz/(float)sr)) * (x - z); return z; }
              float hp(float x, float hz, double sr) { return x - lp(x,hz,sr); } };
struct Throw { Ring r; Pole l, h; double sr = 44100, t = 0;
  void prepare(double s) { sr = s; r.prepare((int)(s*4)); l = {}; h = {}; t = 0; }
  float run(float x, float send, double time, float fb, float mix, float lo, float hi) {
    t = t == 0 ? time : t + .0005*(time - t); float y = r.read(t);
    r.push(x*send + fb * l.hp(h.lp(y,hi,sr), lo, sr)); return x + y*mix; } };
struct Reverse { Ring r; int ph = 0;
  void prepare(double s) { r.prepare((int)(s*7)); ph = 0; }
  float run(float x, float g, int len, float mix) {
    r.push(x); if (++ph >= len) ph = 0;
    float fade = juce::jmin(1.f, (float)juce::jmin(ph, len-ph) / juce::jmin(256.f, len*.25f));
    return x + g*mix*(r.read(2.0*ph + 1)*fade - x); } };
struct Stutter { Ring r;
  void prepare(double s) { r.prepare((int)(s*4)); }
  float run(float x, float g, juce::int64 pos, int len, int cycle, float speed, float mix) {
    r.push(x); int c = (int)(pos % cycle); if (c < len) return x;
    double s = std::fmod(c*(double)speed, (double)len);
    float fade = juce::jmin(1.f, (float)juce::jmin(s, len - s)/128.f);
    return x + g*mix*(r.read(c - s)*fade - x); } };
struct Tape { Ring r; Pole tone; double sr = 44100, a = 0, b = 0;
  void prepare(double s) { sr = s; r.prepare((int)(s*.05)); tone = {}; }
  float run(float x, float g, float drive, float hz, float wow, float flut) {
    a = std::fmod(a + 6.2832*.6/sr, 6.2832); b = std::fmod(b + 6.2832*7.0/sr, 6.2832);
    r.push(x); float y = r.read(sr*(.004 + .0015*wow*std::sin(a) + .00012*flut*std::sin(b)));
    float k = 1.f + 5.f*drive; y = tone.lp(std::tanh(y*k)/std::sqrt(k), hz, sr); return x + g*(y - x); } };
struct Demon { Pole lp, dc; float sign = 1, last = 0;
  void prepare() { lp = {}; dc = {}; }
  float run(float x, float g, float amt, float hz, double sr) {
    if (last <= 0 && x > 0) sign = -sign;   // subarmónico (octava abajo)
    last = x; float k = 1.f + 14.f*amt;
    float y = std::tanh(k*(x + .6f*amt*sign*std::abs(x)) + .3f*amt) - std::tanh(.3f*amt);
    y = lp.lp(dc.hp(y, 40, sr), hz, sr) * (.7f - .3f*amt); return x + g*(y - x); } };
struct Doubler { Ring r; double ph = 0, sr = 44100;
  void prepare(double s) { sr = s; r.prepare((int)(s*.1)); ph = 0; }
  float run(float x, float g, bool right, float cents, float ms, float width, float mix) {
    r.push(x); ph = std::fmod(ph + 6.2832*.4/sr, 6.2832);
    double depth = (std::pow(2.0, cents/1200.0) - 1.0)/(6.2832*.4);
    auto voice = [&](bool v) { return r.read(sr*(ms*.001*(v ? 1.35 : 1.0) + depth*(1.0 + std::sin(ph + (v ? 3.1416 : 0))))); };
    float mono = .5f*(voice(false) + voice(true)), side = voice(right);
    return x + g*mix*(mono + width*(side - mono)); } };
struct Phone { Pole h1, h2, l1, l2;
  void prepare() { h1 = {}; h2 = {}; l1 = {}; l2 = {}; }
  float run(float x, float g, float hp, float lp, float dirt, float mix, double sr) {
    float y = h2.hp(h1.hp(x,hp,sr),hp,sr); float k = 1.f + 12.f*dirt;
    y = std::tanh(y*k)/std::sqrt(k)*1.4f; y = l2.lp(l1.lp(y,lp,sr),lp,sr); return x + g*mix*(y - x); } };
struct Channel { Reverse rev; Stutter stut; Demon demon; Phone phone; Tape tape; Doubler dbl; Throw thr; };
