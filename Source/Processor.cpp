#include "Editor.h"
juce::AudioProcessorEditor* FxProcessor::createEditor() { return new FxEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new FxProcessor(); }
