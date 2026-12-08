#include <catch2/catch_test_macros.hpp>

#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "timbrelab/core/Macros.h"
#include "timbrelab/core/Preset.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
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

    template <typename T>
    T* findComponent (juce::Component& c, const juce::String& id)
    {
        if (auto* typed = dynamic_cast<T*> (&c); typed != nullptr && c.getComponentID() == id)
            return typed;
        for (auto* child : c.getChildren())
            if (auto* found = findComponent<T> (*child, id))
                return found;
        return nullptr;
    }

    juce::String seedText (std::uint64_t seed)
    {
        return juce::String::toHexString (static_cast<juce::int64> (seed)).toUpperCase().paddedLeft ('0', 16);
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

TEST_CASE ("editor tem seletor de modo, campo de seed e botão Gerar ligados ao estado")
{
    juce::ScopedJuceInitialiser_GUI juce;
    TimbreLabProcessor processor;
    TimbreLabEditor editor (processor);

    auto* mode = findComponent<juce::ComboBox> (editor, "mode");
    auto* seed = findComponent<juce::TextEditor> (editor, "seed");
    auto* generate = findComponent<juce::Button> (editor, "generate");
    REQUIRE (mode != nullptr);
    REQUIRE (seed != nullptr);
    REQUIRE (generate != nullptr);

    CHECK (seed->getText() == "0000000000000000");
    CHECK (mode->getText() == "Free");

    mode->setText ("Guided", juce::sendNotificationSync);
    REQUIRE (generate->onClick);
    generate->onClick();

    const auto& state = processor.currentState();
    CHECK (state.seed != 0);
    CHECK (state.mode == core::GenerationMode::guided);
    CHECK (seed->getText() == seedText (state.seed));
}

TEST_CASE ("seed digitada válida gera com ela e inválida é ignorada")
{
    juce::ScopedJuceInitialiser_GUI juce;
    TimbreLabProcessor processor;
    TimbreLabEditor editor (processor);

    auto* seed = findComponent<juce::TextEditor> (editor, "seed");
    REQUIRE (seed != nullptr);
    REQUIRE (seed->onReturnKey);

    struct Valid
    {
        const char* text;
        std::uint64_t value;
    };
    for (const auto& v : { Valid { "0x1f", 0x1f }, Valid { "1F", 0x1f }, Valid { "00000000000004D2", 0x4d2 }, Valid { "ffffffffffffffff", 0xffffffffffffffffull } })
    {
        INFO (v.text);
        processor.generate (7, core::GenerationMode::free);
        seed->setText (v.text, juce::dontSendNotification);
        seed->onReturnKey();
        CHECK (processor.currentState().seed == v.value);
        CHECK (seed->getText() == seedText (v.value));
    }

    for (const auto* text : { "xyz", "12345678901234567", "" })
    {
        INFO ("inválida: '" << text << "'");
        processor.generate (99, core::GenerationMode::free);
        const auto before = processor.currentState();
        seed->setText (text, juce::dontSendNotification);
        seed->onReturnKey();
        CHECK (processor.currentState() == before);
        CHECK (seed->getText() == seedText (99));
    }
}

TEST_CASE ("editor tem um botão de lock por dimensão, em ordem, ligado ao estado")
{
    juce::ScopedJuceInitialiser_GUI juce;

    TimbreLabProcessor processor;
    {
        TimbreLabEditor editor (processor);
        int previousX = -1;
        for (std::size_t d = 0; d < core::kNumDimensions; ++d)
        {
            const auto dim = static_cast<core::Dimension> (d);
            const auto id = "lock." + juce::String (std::string (core::dimensionId (dim)));
            INFO (id);
            auto* button = findComponent<juce::Button> (editor, id);
            REQUIRE (button != nullptr);

            const int x = editor.getLocalArea (button, button->getLocalBounds()).getX();
            CHECK (x > previousX);
            previousX = x;

            button->setToggleState (true, juce::sendNotificationSync);
            CHECK (processor.currentState().locks.contains (dim));
            button->setToggleState (false, juce::sendNotificationSync);
            CHECK_FALSE (processor.currentState().locks.contains (dim));
        }
        findComponent<juce::Button> (editor, "lock.transient")->setToggleState (true, juce::sendNotificationSync);
    }

    juce::MemoryBlock saved;
    processor.getStateInformation (saved);
    TimbreLabProcessor restored;
    restored.setStateInformation (saved.getData(), static_cast<int> (saved.getSize()));
    TimbreLabEditor editor (restored);
    CHECK (findComponent<juce::Button> (editor, "lock.transient")->getToggleState());
    CHECK_FALSE (findComponent<juce::Button> (editor, "lock.harmonic")->getToggleState());
}

TEST_CASE ("depois de Gerar o painel técnico mostra o grafo novo e as características ficam iguais")
{
    juce::ScopedJuceInitialiser_GUI juce;
    TimbreLabProcessor processor;
    TimbreLabEditor editor (processor);
    setHost (processor, "brightness", 0.7f);

    std::vector<double> characteristics;
    const auto macros = core::macroCatalog();
    for (std::size_t i = 0; i < core::kNumCharacteristics; ++i)
        characteristics.push_back (findSlider (editor, juce::String (std::string (macros[i].id)))->getValue());

    auto* generate = findComponent<juce::Button> (editor, "generate");
    REQUIRE (generate != nullptr);
    REQUIRE (generate->onClick);
    generate->onClick();

    const auto& graph = processor.currentState().graph;
    for (const auto& c : editor.parameterControls())
    {
        INFO (c.node << "." << c.param);
        CHECK (std::abs (c.slider->getValue() - graphParam (graph, c.node, c.param)) < 1e-3 * std::max (1.0, std::abs (c.slider->getValue())));
    }
    for (std::size_t i = 0; i < core::kNumCharacteristics; ++i)
        CHECK (findSlider (editor, juce::String (std::string (macros[i].id)))->getValue() == characteristics[i]);
}

TEST_CASE ("seletor de família põe o modo em Guided e Free limpa a família, sem gerar")
{
    juce::ScopedJuceInitialiser_GUI juce;
    TimbreLabProcessor processor;
    TimbreLabEditor editor (processor);

    auto* family = findComponent<juce::ComboBox> (editor, "family");
    auto* mode = findComponent<juce::ComboBox> (editor, "mode");
    REQUIRE (family != nullptr);
    REQUIRE (mode != nullptr);

    juce::StringArray items;
    for (int i = 0; i < family->getNumItems(); ++i)
        items.add (family->getItemText (i));
    CHECK (items == juce::StringArray { juce::String::fromUTF8 ("—"), "Pad", "Lead", "Bass", "Textures" });
    CHECK (family->getText() == "—");

    const auto before = processor.currentState();
    family->setText ("Bass", juce::sendNotificationSync);
    CHECK (mode->getText() == "Guided");
    mode->setText ("Free", juce::sendNotificationSync);
    CHECK (family->getText() == "—");
    CHECK (processor.currentState() == before);
}

TEST_CASE ("gerar usa a família selecionada e o editor mostra a família do estado restaurado")
{
    juce::ScopedJuceInitialiser_GUI juce;
    TimbreLabProcessor processor;
    {
        TimbreLabEditor editor (processor);
        auto* family = findComponent<juce::ComboBox> (editor, "family");
        auto* generate = findComponent<juce::Button> (editor, "generate");
        REQUIRE (family != nullptr);
        REQUIRE (generate != nullptr);

        family->setText ("Pad", juce::sendNotificationSync);
        generate->onClick();
        CHECK (processor.currentState().family == core::Family::pad);
        CHECK (processor.currentState().mode == core::GenerationMode::guided);
    }

    juce::MemoryBlock saved;
    processor.getStateInformation (saved);
    TimbreLabProcessor restored;
    restored.setStateInformation (saved.getData(), static_cast<int> (saved.getSize()));
    TimbreLabEditor editor (restored);
    CHECK (findComponent<juce::ComboBox> (editor, "family")->getText() == "Pad");
    CHECK (findComponent<juce::ComboBox> (editor, "mode")->getText() == "Guided");
}
