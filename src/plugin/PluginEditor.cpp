#include "PluginEditor.h"

namespace timbrelab
{
    TimbreLabEditor::TimbreLabEditor (TimbreLabProcessor& p)
        : AudioProcessorEditor (p)
    {
        throw std::logic_error ("não implementado");
    }

    TimbreLabEditor::~TimbreLabEditor() = default;

    juce::MidiKeyboardComponent& TimbreLabEditor::keyboard() { throw std::logic_error ("não implementado"); }
    std::vector<TimbreLabEditor::ParameterControl> TimbreLabEditor::parameterControls() { throw std::logic_error ("não implementado"); }

    void TimbreLabEditor::paint (juce::Graphics&) {}
    void TimbreLabEditor::resized() {}
}
