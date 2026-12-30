#pragma once
#include "Params.h"
struct Preset { const char* cat; const char* name; const char* values; };
inline const Preset presets[] = {
 {"Vocals","Clean Vocal","on3=1;drive=.08;wow=0;flut=0;tone=17000"},
 {"Vocals","Modern Vocal","on3=1;drive=.25;wow=0;on5=1;wmix=.15"},
 {"Vocals","Wide Vocal","on5=1;cents=11;width=1;wmix=.45"},
 {"Vocals","Vocal Presence","on3=1;drive=.45;tone=18000;wow=0;flut=0;out=.9"},
 {"Vocals","Studio Lead","on3=1;drive=.2;on5=1;wmix=.2;on0=1;tmix=.15;tfb=.25"},
 {"Trap","Trap Lead","on0=1;ttime=2;tmix=.25;on3=1;drive=.35;on5=1;wmix=.2"},
 {"Trap","Dark Trap","on4=1;damt=.25;dtone=2500;on0=1;thi=2500;tfb=.55"},
 {"Trap","Vocal Stutter","on2=1;sdiv=2"},
 {"Trap","Trap Throw","on0=1;ttime=1;tfb=.6;tmix=.5;tlo=350"},
 {"Trap","Demon Voice","on4=1;damt=.85;dtone=3000;out=.8"},
 {"Drill","Drill Dark","on4=1;damt=.35;dtone=2200;on3=1;tone=7000"},
 {"Drill","UK Drill Vocal","on3=1;drive=.4;on0=1;ttime=3;tmix=.2;on5=1;wmix=.15"},
 {"Drill","Aggressive Drill","on4=1;damt=.6;dtone=6000;on3=1;drive=.6;out=.8"},
 {"Drill","Reverse Drill","on1=1;rsize=2;rmix=.6;on4=1;damt=.2"},
 {"Reggaeton","Reggaeton Lead","on0=1;ttime=2;tmix=.22;on5=1;wmix=.3;on3=1"},
 {"Reggaeton","Dembow Vocal","on0=1;ttime=2;tfb=.5;tmix=.35;on3=1;drive=.45"},
 {"Reggaeton","Latin Doubler","on5=1;cents=14;wtime=26;width=1;wmix=.55"},
 {"Reggaeton","Radio Adlib","on6=1;php=500;plp=4500;dirt=.45;on0=1;tmix=.2"},
 {"Adlibs","Wide Adlib","on5=1;cents=18;wtime=30;width=1;wmix=.65"},
 {"Adlibs","Telephone Adlib","on6=1;php=700;plp=2800;dirt=.5"},
 {"Adlibs","Reverse Adlib","on1=1;rsize=1;rmix=1;on0=1;tmix=.25"},
 {"Adlibs","Echo Adlib","on0=1;ttime=3;tfb=.7;tmix=.5"},
 {"Adlibs","Demon Adlib","on4=1;damt=.9;dtone=2000;on5=1;wmix=.5;out=.75"}};
inline void applyPreset(juce::AudioProcessorValueTreeState& s, int index) {
  auto set = [&](const juce::String& id, float v) {
    if (auto* p = s.getParameter(id)) { p->beginChangeGesture(); p->setValueNotifyingHost(p->convertTo0to1(v)); p->endChangeGesture(); } };
  for (int i = 0; i < numFx; ++i) set("on"+juce::String(i), 0);
  for (auto& d : defs) set(d.id, d.def);
  for (auto& t : juce::StringArray::fromTokens(presets[index].values, ";", ""))
    set(t.upToFirstOccurrenceOf("=",false,false), t.fromFirstOccurrenceOf("=",false,false).getFloatValue());
}
