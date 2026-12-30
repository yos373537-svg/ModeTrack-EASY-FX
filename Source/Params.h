#pragma once
#include <JuceHeader.h>
enum { tTime,tFb,tMix,tLo,tHi, rSize,rMix, sDiv,sSpeed,sMix, aDrive,aTone,aWow,aFlut,
       dAmt,dTone, wCents,wTime,wWidth,wMix, pHp,pLp,pDirt,pMix, outGain, numParams };
constexpr int numFx = 7;
inline const char* fxNames[numFx] = {"Throw","Reverse","Stutter","Tape","Demon","Doubler","Phone"};
struct Def { const char* id; const char* name; int fx; float lo, hi, def; const char* choices; };
inline const Def defs[numParams] = {
 {"ttime","Tiempo",0,0,4,2,"1/2,1/4,1/8.,1/8,1/16"},{"tfb","Feedback",0,0,.9f,.4f,nullptr},
 {"tmix","Mix",0,0,1,.35f,nullptr},{"tlo","Low cut",0,20,1000,200,nullptr},{"thi","High cut",0,1000,18000,6000,nullptr},
 {"rsize","Tamaño",1,0,3,1,"1/2,1/4,1/8,1/16"},{"rmix","Mix",1,0,1,1,nullptr},
 {"sdiv","División",2,0,3,1,"1/4,1/8,1/16,1/32"},{"sspeed","Velocidad",2,.5f,2,1,nullptr},{"smix","Mix",2,0,1,1,nullptr},
 {"drive","Drive",3,0,1,.3f,nullptr},{"tone","Tone",3,1000,18000,12000,nullptr},
 {"wow","Wow",3,0,1,.15f,nullptr},{"flut","Flutter",3,0,1,.1f,nullptr},
 {"damt","Intensidad",4,0,1,.5f,nullptr},{"dtone","Filtro",4,500,12000,3500,nullptr},
 {"cents","Detune",5,0,30,9,nullptr},{"wtime","Retardo ms",5,5,40,18,nullptr},
 {"width","Anchura",5,0,1,.8f,nullptr},{"wmix","Mix",5,0,1,.4f,nullptr},
 {"php","Paso alto",6,100,1500,400,nullptr},{"plp","Paso bajo",6,1500,8000,3200,nullptr},
 {"dirt","Suciedad",6,0,1,.3f,nullptr},{"pmix","Mix",6,0,1,1,nullptr},
 {"out","Salida",-1,0,1.5f,1,nullptr}};
inline juce::AudioProcessorValueTreeState::ParameterLayout makeLayout() {
  juce::AudioProcessorValueTreeState::ParameterLayout l;
  for (int i = 0; i < numFx; ++i)
    l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"on"+juce::String(i),1}, fxNames[i], false));
  for (auto& d : defs) {
    juce::ParameterID id{d.id,1};
      juce::String name = (d.fx < 0 ? juce::String() : juce::String(fxNames[d.fx])+" ") + juce::String(juce::CharPointer_UTF8(d.name));
    if (d.choices) l.add(std::make_unique<juce::AudioParameterChoice>(id, name, juce::StringArray::fromTokens(d.choices, ",", ""), (int)d.def));
    else l.add(std::make_unique<juce::AudioParameterFloat>(id, name, juce::NormalisableRange<float>(d.lo,d.hi,0.001f*(d.hi-d.lo)), d.def));
  }
  return l;
}
