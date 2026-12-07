#include <catch2/catch_test_macros.hpp>

#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "timbrelab/core/Macros.h"

#include <algorithm>
#include <set>
#include <string>

using namespace timbrelab;

namespace
{
    void collectSliderIds (juce::Component& c, std::set<std::string>& ids)
    {
        if (auto* slider = dynamic_cast<juce::Slider*> (&c))
            ids.insert (slider->getComponentID().toStdString());
        for (auto* child : c.getChildren())
            collectSliderIds (*child, ids);
    }

    bool isGold (juce::Colour c)
    {
        const float hueDegrees = c.getHue() * 360.0f;
        return hueDegrees >= 35.0f && hueDegrees <= 55.0f && c.getSaturation() >= 0.4f && c.getBrightness() >= 0.5f;
    }
}

TEST_CASE ("editor tem teclado na tela e um controle por parâmetro de node, sem as características")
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

    // Nenhum controle das 8 características.
    std::set<std::string> ids;
    collectSliderIds (editor, ids);
    const auto macros = core::macroCatalog();
    for (std::size_t i = 0; i < core::kNumCharacteristics; ++i)
        CHECK_FALSE (ids.contains (std::string (macros[i].id)));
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
