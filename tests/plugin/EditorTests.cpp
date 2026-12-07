#include <catch2/catch_test_macros.hpp>

#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "timbrelab/core/Macros.h"

#include <algorithm>
#include <cmath>
#include <set>
#include <string>

using namespace timbrelab;

namespace
{
    juce::Slider* findSlider (juce::Component& c, const juce::String& id)
    {
        if (auto* slider = dynamic_cast<juce::Slider*> (&c); slider != nullptr && slider->getComponentID() == id)
            return slider;
        for (auto* child : c.getChildren())
            if (auto* found = findSlider (*child, id))
                return found;
        return nullptr;
    }

    void setHost (TimbreLabProcessor& p, const juce::String& id, float value)
    {
        auto* param = p.parameterState().getParameter (id);
        REQUIRE (param != nullptr);
        param->setValueNotifyingHost (param->convertTo0to1 (value));
    }

    float graphParam (const core::InstrumentGraph& g, const std::string& node, const std::string& name)
    {
        for (const auto& n : g.nodes)
            if (n.id == node)
                return n.params.at (name);
        FAIL ("node ausente: " << node);
        return 0.0f;
    }

    juce::Slider* controlSlider (TimbreLabEditor& editor, const std::string& node, const std::string& param)
    {
        for (const auto& c : editor.parameterControls())
            if (c.node == node && c.param == param)
                return c.slider;
        FAIL ("controle ausente: " << node << "." << param);
        return nullptr;
    }

    bool isGold (juce::Colour c)
    {
        const float hueDegrees = c.getHue() * 360.0f;
        return hueDegrees >= 35.0f && hueDegrees <= 55.0f && c.getSaturation() >= 0.4f && c.getBrightness() >= 0.5f;
    }
}

TEST_CASE ("editor tem teclado na tela e um controle por parâmetro de node")
{
    juce::ScopedJuceInitialiser_GUI juce;
    TimbreLabProcessor processor;
    TimbreLabEditor editor (processor);

    CHECK (editor.isParentOf (&editor.keyboard()));

    std::set<std::pair<std::string, std::string>> expected;
    for (const auto& node : processor.currentState().graph.nodes)
        for (const auto& spec : core::mvpNodeCatalog().find (node.type)->params)
            expected.emplace (node.id, spec.name);

    const auto controls = editor.parameterControls();
    std::set<std::pair<std::string, std::string>> actual;
    for (const auto& c : controls)
        actual.emplace (c.node, c.param);
    CHECK (actual == expected);
    CHECK (controls.size() == expected.size());

    // Mover um controle grava o override.
    const auto oscLevel = std::find_if (controls.begin(), controls.end(),
                                        [] (const auto& c) { return c.node == "oscA" && c.param == "level"; });
    REQUIRE (oscLevel != controls.end());
    oscLevel->slider->setValue (0.25, juce::sendNotificationSync);
    const auto& overrides = processor.currentState().overrides;
    CHECK (std::any_of (overrides.begin(), overrides.end(), [] (const auto& o) {
        return o.node == "oscA" && o.param == "level" && o.value == 0.25f;
    }));
}

TEST_CASE ("editor usa fundo preto e destaque dourado")
{
    juce::ScopedJuceInitialiser_GUI juce;
    TimbreLabProcessor processor;
    TimbreLabEditor editor (processor);

    auto& lnf = editor.getLookAndFeel();
    const auto background = lnf.findColour (juce::ResizableWindow::backgroundColourId);

    CHECK (background.getBrightness() <= 0.05f);
    CHECK (isGold (lnf.findColour (juce::Slider::thumbColourId)));
    CHECK (isGold (lnf.findColour (juce::Label::textColourId)));
}

TEST_CASE ("editor mostra as 8 características em ordem, ligadas aos parâmetros do host")
{
    juce::ScopedJuceInitialiser_GUI juce;
    TimbreLabProcessor processor;
    TimbreLabEditor editor (processor);

    const auto macros = core::macroCatalog();
    int previousX = -1;
    for (std::size_t i = 0; i < core::kNumCharacteristics; ++i)
    {
        const auto id = juce::String (std::string (macros[i].id));
        INFO (id);
        auto* knob = findSlider (editor, id);
        REQUIRE (knob != nullptr);

        const int x = editor.getLocalArea (knob, knob->getLocalBounds()).getX();
        CHECK (x > previousX);
        previousX = x;

        knob->setValue (0.8, juce::sendNotificationSync);
        CHECK (std::abs (processor.parameterState().getRawParameterValue (id)->load() - 0.8f) < 1e-6f);

        setHost (processor, id, 0.3f);
        CHECK (std::abs (knob->getValue() - 0.3) < 1e-6);
    }
}

TEST_CASE ("painel técnico acompanha o grafo recalculado pelas características, exceto com override")
{
    juce::ScopedJuceInitialiser_GUI juce;
    TimbreLabProcessor processor;
    TimbreLabEditor editor (processor);

    setHost (processor, "brightness", 0.9f);
    processor.applyMacroChanges();
    editor.syncWithProcessor();

    auto* cutoff = controlSlider (editor, "filter", "cutoff");
    REQUIRE (cutoff != nullptr);
    CHECK (std::abs (cutoff->getValue() - graphParam (processor.currentState().graph, "filter", "cutoff")) < 1e-2);

    REQUIRE (processor.setParameterOverride ("filter", "cutoff", 700.0f));
    setHost (processor, "brightness", 0.2f);
    processor.applyMacroChanges();
    editor.syncWithProcessor();
    CHECK (std::abs (controlSlider (editor, "filter", "cutoff")->getValue() - 700.0) < 1e-2);
}
