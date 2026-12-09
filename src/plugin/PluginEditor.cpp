#include "PluginEditor.h"

#include "timbrelab/core/Graph.h"
#include "timbrelab/core/Macros.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>

namespace timbrelab
{
    //==============================================================================
    const juce::Colour TimbreLabLookAndFeel::black { 0xff000000 };
    const juce::Colour TimbreLabLookAndFeel::gold { 0xffd4af37 };
    const juce::Colour TimbreLabLookAndFeel::goldDim { 0xff5c4c18 };
    const juce::Colour TimbreLabLookAndFeel::panel { 0xff0b0b0b };

    TimbreLabLookAndFeel::TimbreLabLookAndFeel()
    {
        setColour (juce::ResizableWindow::backgroundColourId, black);
        setColour (juce::Label::textColourId, gold);
        setColour (juce::Slider::thumbColourId, gold);
        setColour (juce::Slider::rotarySliderFillColourId, gold);
        setColour (juce::Slider::rotarySliderOutlineColourId, goldDim);
        setColour (juce::Slider::trackColourId, gold);
        setColour (juce::Slider::backgroundColourId, goldDim);
        setColour (juce::Slider::textBoxTextColourId, gold);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxHighlightColourId, goldDim);
        setColour (juce::TextEditor::textColourId, gold);
        setColour (juce::TextEditor::backgroundColourId, black);
        setColour (juce::TextEditor::highlightColourId, goldDim);
        setColour (juce::CaretComponent::caretColourId, gold);
        setColour (juce::ScrollBar::thumbColourId, goldDim);
        setColour (juce::TextEditor::outlineColourId, goldDim);
        setColour (juce::TextEditor::focusedOutlineColourId, gold);
        setColour (juce::ComboBox::backgroundColourId, black);
        setColour (juce::ComboBox::textColourId, gold);
        setColour (juce::ComboBox::outlineColourId, goldDim);
        setColour (juce::ComboBox::arrowColourId, gold);
        setColour (juce::PopupMenu::backgroundColourId, black);
        setColour (juce::PopupMenu::textColourId, gold);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, goldDim);
        setColour (juce::PopupMenu::highlightedTextColourId, gold);
        setColour (juce::TextButton::buttonColourId, black);
        setColour (juce::TextButton::buttonOnColourId, gold);
        setColour (juce::TextButton::textColourOffId, gold);
        setColour (juce::TextButton::textColourOnId, black);
        setColour (juce::ComboBox::focusedOutlineColourId, gold);

        setColour (juce::MidiKeyboardComponent::whiteNoteColourId, juce::Colour (0xff141414));
        setColour (juce::MidiKeyboardComponent::blackNoteColourId, black);
        setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, goldDim);
        setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, gold.withAlpha (0.25f));
        setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, gold.withAlpha (0.8f));
        setColour (juce::MidiKeyboardComponent::textLabelColourId, goldDim);
        setColour (juce::MidiKeyboardComponent::shadowColourId, juce::Colours::transparentBlack);
        setColour (juce::MidiKeyboardComponent::upDownButtonBackgroundColourId, black);
        setColour (juce::MidiKeyboardComponent::upDownButtonArrowColourId, gold);
    }

    void TimbreLabLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float pos,
                                                 float startAngle, float endAngle, juce::Slider& slider)
    {
        const auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (4.0f);
        const float radius = std::min (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const auto centre = bounds.getCentre();
        const float angle = startAngle + pos * (endAngle - startAngle);
        const float stroke = 2.0f;

        juce::Path track;
        track.addCentredArc (centre.x, centre.y, radius - stroke, radius - stroke, 0.0f, startAngle, endAngle, true);
        g.setColour (slider.findColour (juce::Slider::rotarySliderOutlineColourId));
        g.strokePath (track, juce::PathStrokeType (stroke, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path value;
        value.addCentredArc (centre.x, centre.y, radius - stroke, radius - stroke, 0.0f, startAngle, angle, true);
        g.setColour (slider.findColour (juce::Slider::rotarySliderFillColourId));
        g.strokePath (value, juce::PathStrokeType (stroke, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        const juce::Point<float> tip (centre.x + (radius - 6.0f) * std::sin (angle), centre.y - (radius - 6.0f) * std::cos (angle));
        g.drawLine (juce::Line<float> (centre, tip), 1.5f);
    }

    //==============================================================================
    /** Espectro medido: curva ao vivo (55%) e espectrograma (45%), na paleta espectral. */
    class TimbreLabEditor::SpectrumView final : public juce::Component
    {
    public:
        SpectrumView (const dsp::SpectrumSmoother& s, const dsp::SpectrogramHistory& h) : smoother (s), history (h)
        {
            setComponentID ("spectrum");
            setOpaque (true);
        }

        void paint (juce::Graphics& g) override
        {
            g.fillAll (TimbreLabLookAndFeel::black);
            auto area = getLocalBounds().reduced (12, 6).toFloat();
            if (area.isEmpty())
                return;

            const auto curveArea = area.removeFromTop (area.getHeight() * 0.55f);
            area.removeFromTop (6.0f);
            paintCurve (g, curveArea);
            paintSpectrogram (g, area);
        }

    private:
        static float xFor (double frequency, juce::Rectangle<float> r)
        {
            const double t = std::log (frequency / 20.0) / std::log (1000.0);
            return r.getX() + static_cast<float> (t) * r.getWidth();
        }

        static float yFor (float db, juce::Rectangle<float> r)
        {
            const float t = juce::jlimit (0.0f, 1.0f, (db - dsp::kFloorDb) / (0.0f - dsp::kFloorDb));
            return r.getBottom() - t * r.getHeight();
        }

        static juce::Colour colourFor (double frequency)
        {
            const auto c = dsp::spectralColour (frequency);
            return juce::Colour (c.r, c.g, c.b);
        }

        void paintCurve (juce::Graphics& g, juce::Rectangle<float> r)
        {
            // Grade e rótulos.
            g.setColour (TimbreLabLookAndFeel::goldDim);
            g.setFont (juce::FontOptions (10.0f));
            for (const auto& [hz, text] : { std::pair { 100.0, "100" }, std::pair { 1000.0, "1k" }, std::pair { 10000.0, "10k" } })
            {
                const float x = xFor (hz, r);
                g.drawVerticalLine (static_cast<int> (x), r.getY(), r.getBottom());
                g.drawText (text, juce::Rectangle<float> (x + 3.0f, r.getBottom() - 14.0f, 40.0f, 12.0f), juce::Justification::left);
            }
            for (const float db : { -30.0f, -60.0f })
            {
                const float y = yFor (db, r);
                g.drawHorizontalLine (static_cast<int> (y), r.getX(), r.getRight());
                g.drawText (juce::String (static_cast<int> (db)) + " dB", juce::Rectangle<float> (r.getX() + 3.0f, y - 13.0f, 60.0f, 12.0f),
                            juce::Justification::left);
            }

            const auto& levels = smoother.values();
            const auto f = dsp::displayFrequencies();

            // Preenchimento sob a curva, na cor de cada frequência.
            for (std::size_t i = 0; i + 1 < f.size(); ++i)
            {
                const float x0 = xFor (f[i], r), x1 = xFor (f[i + 1], r);
                const float y = yFor (std::max (levels[i], levels[i + 1]), r);
                g.setColour (colourFor (f[i]).withAlpha (0.35f));
                g.fillRect (juce::Rectangle<float> (x0, y, x1 - x0 + 0.5f, r.getBottom() - y));
            }
            // Curva.
            for (std::size_t i = 0; i + 1 < f.size(); ++i)
            {
                g.setColour (colourFor (f[i]));
                g.drawLine (xFor (f[i], r), yFor (levels[i], r), xFor (f[i + 1], r), yFor (levels[i + 1], r), 1.6f);
            }
        }

        void paintSpectrogram (juce::Graphics& g, juce::Rectangle<float> r)
        {
            constexpr int rows = dsp::kDisplayBins;
            constexpr int columns = dsp::SpectrogramHistory::kColumns;
            if (image.getWidth() != columns)
                image = juce::Image (juce::Image::RGB, columns, rows, true);

            const auto f = dsp::displayFrequencies();
            const int count = history.size();
            juce::Image::BitmapData pixels (image, juce::Image::BitmapData::writeOnly);
            for (int c = 0; c < columns; ++c)
            {
                // Coluna mais nova à direita.
                const int index = count - columns + c;
                for (int b = 0; b < rows; ++b)
                {
                    float level = 0.0f;
                    if (index >= 0)
                        level = juce::jlimit (0.0f, 1.0f, (history.column (index)[static_cast<std::size_t> (b)] - dsp::kFloorDb) / (0.0f - dsp::kFloorDb));
                    const auto colour = colourFor (f[static_cast<std::size_t> (b)]);
                    pixels.setPixelColour (c, rows - 1 - b, colour.withMultipliedBrightness (level));
                }
            }
            g.drawImage (image, r, juce::RectanglePlacement::stretchToFit);
            g.setColour (TimbreLabLookAndFeel::goldDim);
            g.drawRect (r, 1.0f);
        }

        const dsp::SpectrumSmoother& smoother;
        const dsp::SpectrogramHistory& history;
        juce::Image image;
    };

    //==============================================================================
    /** Knob de parâmetro: duplo clique remove o override. */
    class TimbreLabEditor::ParamSlider final : public juce::Slider
    {
    public:
        std::function<void()> onReset;

        void mouseDoubleClick (const juce::MouseEvent&) override
        {
            if (onReset)
                onReset();
        }
    };

    namespace
    {
        /** Seed em 16 dígitos hexadecimais maiúsculos, sem prefixo. */
        juce::String seedToText (std::uint64_t seed)
        {
            return juce::String::toHexString (static_cast<juce::int64> (seed)).toUpperCase().paddedLeft ('0', 16);
        }

        /** 1 a 16 dígitos hexadecimais, com ou sem "0x"; vazio se inválido. */
        std::optional<std::uint64_t> seedFromText (juce::String text)
        {
            text = text.trim();
            if (text.startsWithIgnoreCase ("0x"))
                text = text.substring (2);
            if (text.isEmpty() || text.length() > 16 || ! text.containsOnly ("0123456789abcdefABCDEF"))
                return std::nullopt;
            std::uint64_t value = 0;
            for (const auto c : text)
                value = (value << 4) | static_cast<std::uint64_t> (juce::CharacterFunctions::getHexDigitValue (c));
            return value;
        }

        constexpr std::array<const char*, core::kNumDimensions> kLockNames {
            "Harmonic", "Evolution", "Transient", "Amplitude", "Resonance", "Noise", "Modulation", "Ensemble"
        };

        juce::String valueText (const std::string& type, const std::string& param, double value)
        {
            const int index = static_cast<int> (std::lround (value));
            if (type == "oscillator" && param == "wave")
                return juce::StringArray { "Saw", "Square", "Tri", "Sine" }[std::clamp (index, 0, 3)];
            if (type == "filter" && param == "mode")
                return juce::StringArray { "LP", "BP", "HP" }[std::clamp (index, 0, 2)];
            if (type == "lfo" && param == "shape")
                return juce::StringArray { "Sine", "Tri", "Square", "Saw" }[std::clamp (index, 0, 3)];
            if (type == "oscillator" && param == "octave")
                return juce::String (index);
            if (std::abs (value) >= 100.0)
                return juce::String (value, 0);
            if (std::abs (value) >= 10.0)
                return juce::String (value, 1);
            return juce::String (value, 3);
        }

        bool isDiscrete (const std::string& type, const std::string& param)
        {
            return (type == "oscillator" && (param == "wave" || param == "octave"))
                || (type == "filter" && param == "mode")
                || (type == "lfo" && param == "shape");
        }
    }

    struct TimbreLabEditor::NodeCard
    {
        std::string node;
        std::unique_ptr<juce::Label> header;

        struct Control
        {
            std::string param;
            std::unique_ptr<ParamSlider> slider;
            std::unique_ptr<juce::Label> label;
        };
        std::vector<Control> controls;
    };

    /** Painel técnico: um cartão por node com parâmetros, um knob por parâmetro. */
    class TimbreLabEditor::TechnicalPanel final : public juce::Component
    {
    public:
        explicit TechnicalPanel (TimbreLabProcessor& p) : processor (p)
        {
            const auto played = processor.playedGraph();
            for (const auto& node : processor.currentState().graph.nodes)
            {
                const auto* spec = core::mvpNodeCatalog().find (node.type);
                if (spec == nullptr || spec->params.empty())
                    continue;

                NodeCard card;
                card.node = node.id;
                card.header = std::make_unique<juce::Label> (node.id, node.id);
                card.header->setFont (juce::FontOptions (13.0f, juce::Font::bold));
                addAndMakeVisible (*card.header);

                const auto* playedNode = findNode (played, node.id);

                for (const auto& ps : spec->params)
                {
                    NodeCard::Control control;
                    control.param = ps.name;
                    control.slider = std::make_unique<ParamSlider>();
                    auto& slider = *control.slider;
                    slider.setComponentID (node.id + "." + ps.name);
                    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
                    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 16);
                    slider.setRange (ps.minValue, ps.maxValue, isDiscrete (node.type, ps.name) ? 1.0 : 0.0);
                    if (node.type == "filter" && ps.name == "cutoff")
                        slider.setSkewFactorFromMidPoint (std::sqrt (ps.minValue * ps.maxValue));
                    if (node.type == "lfo" && ps.name == "rate")
                        slider.setSkewFactorFromMidPoint (1.0);

                    const auto type = node.type;
                    const auto param = ps.name;
                    slider.textFromValueFunction = [type, param] (double v) { return valueText (type, param, v); };

                    const float value = playedNode != nullptr && playedNode->params.contains (ps.name)
                                          ? playedNode->params.at (ps.name) : ps.defaultValue;
                    slider.setValue (value, juce::dontSendNotification);

                    const auto nodeId = node.id;
                    slider.onValueChange = [this, nodeId, param, &slider] {
                        processor.setParameterOverride (nodeId, param, static_cast<float> (slider.getValue()));
                        refreshMarks();
                    };
                    slider.onReset = [this, nodeId, param, &slider] {
                        processor.resetParameterOverride (nodeId, param);
                        if (const auto* n = findNode (processor.playedGraph(), nodeId); n != nullptr && n->params.contains (param))
                            slider.setValue (n->params.at (param), juce::dontSendNotification);
                        refreshMarks();
                    };
                    addAndMakeVisible (slider);

                    control.label = std::make_unique<juce::Label> (ps.name, ps.name);
                    control.label->setJustificationType (juce::Justification::centred);
                    control.label->setFont (juce::FontOptions (11.0f));
                    addAndMakeVisible (*control.label);

                    card.controls.push_back (std::move (control));
                }
                cards.push_back (std::move (card));
            }
            refreshMarks();
        }

        std::vector<ParameterControl> controls()
        {
            std::vector<ParameterControl> result;
            for (auto& card : cards)
                for (auto& c : card.controls)
                    result.push_back ({ card.node, c.param, c.slider.get() });
            return result;
        }

        /** Knobs passam a mostrar o valor do grafo tocado (grafo do estado ou override). */
        void syncValues()
        {
            const auto played = processor.playedGraph();
            for (auto& card : cards)
            {
                const auto* node = findNode (played, card.node);
                if (node == nullptr)
                    continue;
                for (auto& c : card.controls)
                    if (const auto it = node->params.find (c.param); it != node->params.end()
                        && std::abs (c.slider->getValue() - static_cast<double> (it->second)) > 1e-6)
                        c.slider->setValue (it->second, juce::dontSendNotification);
            }
            refreshMarks();
        }

        /** Altura necessária para a largura dada. */
        int layout (int width)
        {
            constexpr int knob = 64, labelHeight = 14, headerHeight = 20, gap = 12, perRow = 4;
            const int cardWidth = perRow * knob + 16;
            const int columns = std::max (1, (width - gap) / (cardWidth + gap));
            const int cardHeight = headerHeight + knob + 16 + labelHeight + 10;

            int i = 0;
            int bottom = 0;
            for (auto& card : cards)
            {
                const int col = i % columns, row = i / columns;
                const int cx = gap + col * (cardWidth + gap);
                const int cy = gap + row * (cardHeight + gap);
                card.header->setBounds (cx + 6, cy, cardWidth - 12, headerHeight);
                int k = 0;
                for (auto& c : card.controls)
                {
                    const int kx = cx + 8 + k * knob;
                    c.slider->setBounds (kx, cy + headerHeight, knob, knob + 16);
                    c.label->setBounds (kx, cy + headerHeight + knob + 16, knob, labelHeight);
                    ++k;
                }
                cardBounds.set (i, { cx, cy, cardWidth, cardHeight });
                bottom = cy + cardHeight;
                ++i;
            }
            return bottom + gap;
        }

        void paint (juce::Graphics& g) override
        {
            for (int i = 0; i < cardBounds.size(); ++i)
            {
                g.setColour (TimbreLabLookAndFeel::panel);
                g.fillRoundedRectangle (cardBounds[i].toFloat(), 6.0f);
                g.setColour (TimbreLabLookAndFeel::goldDim);
                g.drawRoundedRectangle (cardBounds[i].toFloat().reduced (0.5f), 6.0f, 1.0f);
            }
        }

    private:
        static const core::Node* findNode (const core::InstrumentGraph& graph, const std::string& id)
        {
            for (const auto& n : graph.nodes)
                if (n.id == id)
                    return &n;
            return nullptr;
        }

        /** Parâmetro com override: rótulo com marcador e knob em dourado pleno; demais, dourado discreto. */
        void refreshMarks()
        {
            const auto& overrides = processor.currentState().overrides;
            for (auto& card : cards)
                for (auto& c : card.controls)
                {
                    const bool overridden = std::any_of (overrides.begin(), overrides.end(), [&] (const auto& o) {
                        return o.node == card.node && o.param == c.param;
                    });
                    c.label->setText (overridden ? "• " + c.param : juce::String (c.param), juce::dontSendNotification);
                    c.slider->setColour (juce::Slider::rotarySliderFillColourId,
                                         overridden ? TimbreLabLookAndFeel::gold : TimbreLabLookAndFeel::gold.withAlpha (0.55f));
                }
        }

        TimbreLabProcessor& processor;
        std::vector<NodeCard> cards;
        juce::Array<juce::Rectangle<int>> cardBounds;
    };

    //==============================================================================
    TimbreLabEditor::TimbreLabEditor (TimbreLabProcessor& p)
        : AudioProcessorEditor (p),
          processor (p),
          keyboardComponent (p.keyboardState(), juce::MidiKeyboardComponent::horizontalKeyboard)
    {
        setLookAndFeel (&lookAndFeel);

        title.setText ("TIMBRE LAB", juce::dontSendNotification);
        title.setFont (juce::FontOptions (18.0f, juce::Font::bold));
        addAndMakeVisible (title);

        master.setComponentID ("master");
        master.setSliderStyle (juce::Slider::LinearHorizontal);
        master.setTextBoxStyle (juce::Slider::TextBoxRight, false, 64, 18);
        master.setTextValueSuffix (" dB");
        addAndMakeVisible (master);
        masterAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.parameterState(), "master", master);

        masterLabel.setText ("master", juce::dontSendNotification);
        masterLabel.setJustificationType (juce::Justification::centredRight);
        addAndMakeVisible (masterLabel);

        const auto macros = core::macroCatalog();
        for (std::size_t i = 0; i < core::kNumCharacteristics; ++i)
        {
            const auto id = juce::String::fromUTF8 (macros[i].id.data(), static_cast<int> (macros[i].id.size()));
            auto& knob = characteristicKnobs[i];
            knob.setComponentID (id);
            knob.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            knob.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
            knob.setColour (juce::Slider::rotarySliderFillColourId, TimbreLabLookAndFeel::gold);
            addAndMakeVisible (knob);
            characteristicAttachments[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.parameterState(), id, knob);

            auto& label = characteristicLabels[i];
            label.setText (juce::String::fromUTF8 (macros[i].name.data(), static_cast<int> (macros[i].name.size())), juce::dontSendNotification);
            label.setJustificationType (juce::Justification::centred);
            label.setFont (juce::FontOptions (12.0f));
            addAndMakeVisible (label);
        }

        modeSelector.setComponentID ("mode");
        modeSelector.addItem ("Free", 1);
        modeSelector.addItem ("Guided", 2);
        modeSelector.onChange = [this] {
            if (selectedMode() == core::GenerationMode::free)
                familySelector.setSelectedId (1, juce::dontSendNotification);
        };
        addAndMakeVisible (modeSelector);

        familySelector.setComponentID ("family");
        familySelector.addItem (juce::String::fromUTF8 ("\xe2\x80\x94"), 1);
        familySelector.addItem ("Pad", 2);
        familySelector.addItem ("Lead", 3);
        familySelector.addItem ("Bass", 4);
        familySelector.addItem ("Textures", 5);
        familySelector.onChange = [this] {
            if (selectedFamily().has_value())
                modeSelector.setSelectedId (2, juce::dontSendNotification);
        };
        addAndMakeVisible (familySelector);

        seedField.setComponentID ("seed");
        seedField.setJustification (juce::Justification::centred);
        seedField.setInputRestrictions (18);
        seedField.onReturnKey = [this] { commitSeedField(); };
        seedField.onFocusLost = [this] { commitSeedField(); };
        addAndMakeVisible (seedField);

        generateButton.setComponentID ("generate");
        generateButton.setButtonText ("Gerar");
        generateButton.onClick = [this] {
            processor.generateWithNewSeed (selectedMode(), selectedFamily());
            afterGeneration();
        };
        addAndMakeVisible (generateButton);

        for (std::size_t d = 0; d < core::kNumDimensions; ++d)
        {
            const auto dimension = static_cast<core::Dimension> (d);
            auto& button = lockButtons[d];
            const auto id = core::dimensionId (dimension);
            button.setComponentID ("lock." + juce::String::fromUTF8 (id.data(), static_cast<int> (id.size())));
            button.setButtonText (kLockNames[d]);
            button.setClickingTogglesState (true);
            button.onClick = [this, dimension, &button] { processor.setLock (dimension, button.getToggleState()); };
            addAndMakeVisible (button);
        }
        syncGeneration();

        technicalButton.setComponentID ("technical");
        technicalButton.setButtonText (juce::String::fromUTF8 ("Técnico"));
        technicalButton.setClickingTogglesState (true);
        technicalButton.onClick = [this] {
            const bool technical = technicalButton.getToggleState();
            viewport.setVisible (technical);
            spectrumView->setVisible (! technical);
        };
        addAndMakeVisible (technicalButton);

        spectrumView = std::make_unique<SpectrumView> (spectrumSmoother, spectrogramHistory);
        addAndMakeVisible (*spectrumView);

        panel = std::make_unique<TechnicalPanel> (p);
        viewport.setViewedComponent (panel.get(), false);
        viewport.setScrollBarsShown (true, false);
        addChildComponent (viewport);

        keyboardComponent.setVelocity (100.0f / 127.0f, true);
        keyboardComponent.setKeyPressBaseOctave (keyboardOctave);
        keyboardComponent.setLowestVisibleKey (36);
        addAndMakeVisible (keyboardComponent);

        setResizable (true, true);
        setResizeLimits (700, 450, 1800, 1200);
        setSize (900, 600);
        startTimerHz (30);
    }

    TimbreLabEditor::~TimbreLabEditor()
    {
        stopTimer();
        masterAttachment.reset();
        for (auto& a : characteristicAttachments)
            a.reset();
        setLookAndFeel (nullptr);
    }

    juce::MidiKeyboardComponent& TimbreLabEditor::keyboard()
    {
        return keyboardComponent;
    }

    std::vector<TimbreLabEditor::ParameterControl> TimbreLabEditor::parameterControls()
    {
        return panel->controls();
    }

    void TimbreLabEditor::refreshSpectrum()
    {
        spectrumAnalyzer.setSampleRate (processor.analysisSampleRate());

        int total = 0;
        for (int n; (n = processor.analysisSamples().pop (pulledSamples.data(), static_cast<int> (pulledSamples.size()))) > 0;)
        {
            spectrumAnalyzer.pushSamples (pulledSamples.data(), n);
            total += n;
        }

        dsp::SpectrumLevels levels;
        if (total > 0)
            levels = spectrumAnalyzer.analyze();
        else
            levels.fill (dsp::kFloorDb); // áudio parado: a curva cai pela suavização

        spectrumSmoother.update (levels, 1.0 / 30.0);
        spectrogramHistory.push (spectrumSmoother.values());
        if (spectrumView != nullptr)
            spectrumView->repaint();
    }

    const dsp::SpectrumLevels& TimbreLabEditor::spectrumLevels() const
    {
        return spectrumSmoother.values();
    }

    const dsp::SpectrogramHistory& TimbreLabEditor::spectrogram() const
    {
        return spectrogramHistory;
    }

    void TimbreLabEditor::syncWithProcessor()
    {
        panel->syncValues();
        syncGeneration();
    }

    core::GenerationMode TimbreLabEditor::selectedMode() const
    {
        return modeSelector.getSelectedId() == 2 ? core::GenerationMode::guided : core::GenerationMode::free;
    }

    std::optional<core::Family> TimbreLabEditor::selectedFamily() const
    {
        const int id = familySelector.getSelectedId();
        if (id < 2)
            return std::nullopt;
        return static_cast<core::Family> (id - 2);
    }

    void TimbreLabEditor::syncGeneration()
    {
        const auto& state = processor.currentState();
        if (! seedField.hasKeyboardFocus (true))
            seedField.setText (seedToText (state.seed), juce::dontSendNotification);
        if (shownSeed != state.seed || shownMode != state.mode)
        {
            modeSelector.setSelectedId (state.mode == core::GenerationMode::guided ? 2 : 1, juce::dontSendNotification);
            familySelector.setSelectedId (state.family.has_value() ? static_cast<int> (*state.family) + 2 : 1, juce::dontSendNotification);
            shownSeed = state.seed;
            shownMode = state.mode;
        }
        for (std::size_t d = 0; d < core::kNumDimensions; ++d)
            lockButtons[d].setToggleState (state.locks.contains (static_cast<core::Dimension> (d)), juce::dontSendNotification);
    }

    void TimbreLabEditor::commitSeedField()
    {
        const auto seed = seedFromText (seedField.getText());
        if (seed.has_value() && *seed != processor.currentState().seed)
        {
            processor.generate (*seed, selectedMode(), selectedFamily());
            afterGeneration();
        }
        seedField.setText (seedToText (processor.currentState().seed), juce::dontSendNotification);
    }

    void TimbreLabEditor::afterGeneration()
    {
        panel->syncValues();
        seedField.setText (seedToText (processor.currentState().seed), juce::dontSendNotification);
        shownSeed = processor.currentState().seed;
        shownMode = processor.currentState().mode;
        familySelector.setSelectedId (processor.currentState().family.has_value() ? static_cast<int> (*processor.currentState().family) + 2 : 1,
                                      juce::dontSendNotification);
    }

    void TimbreLabEditor::timerCallback()
    {
        refreshSpectrum();
        if (++timerTicks % 2 == 0) // painel e geração a 15 Hz
            syncWithProcessor();
    }

    void TimbreLabEditor::paint (juce::Graphics& g)
    {
        g.fillAll (TimbreLabLookAndFeel::black);
        g.setColour (TimbreLabLookAndFeel::goldDim);
        g.drawHorizontalLine (48, 0.0f, static_cast<float> (getWidth()));
        g.drawHorizontalLine (48 + 96 + 32, 0.0f, static_cast<float> (getWidth()));
    }

    void TimbreLabEditor::resized()
    {
        auto area = getLocalBounds();

        auto top = area.removeFromTop (48).reduced (16, 10);
        title.setBounds (top.removeFromLeft (100));
        modeSelector.setBounds (top.removeFromLeft (88));
        top.removeFromLeft (6);
        familySelector.setBounds (top.removeFromLeft (96));
        top.removeFromLeft (8);
        seedField.setBounds (top.removeFromLeft (140));
        top.removeFromLeft (8);
        generateButton.setBounds (top.removeFromLeft (70));
        top.removeFromLeft (8);
        master.setBounds (top.removeFromRight (std::min (240, std::max (120, top.getWidth() - 56))));
        masterLabel.setBounds (top.removeFromRight (56));

        keyboardComponent.setBounds (area.removeFromBottom (96).reduced (12, 8));

        auto row = area.removeFromTop (96).reduced (12, 6);
        const int cell = row.getWidth() / static_cast<int> (core::kNumCharacteristics);
        for (std::size_t i = 0; i < core::kNumCharacteristics; ++i)
        {
            auto slot = row.removeFromLeft (cell);
            characteristicLabels[i].setBounds (slot.removeFromBottom (18));
            characteristicKnobs[i].setBounds (slot.withSizeKeepingCentre (std::min (slot.getWidth(), slot.getHeight()), slot.getHeight()));
        }

        auto locks = area.removeFromTop (32).reduced (12, 4);
        technicalButton.setBounds (locks.removeFromRight (90).reduced (3, 0));
        locks.removeFromRight (8);
        const int lockWidth = locks.getWidth() / static_cast<int> (core::kNumDimensions);
        for (auto& button : lockButtons)
            button.setBounds (locks.removeFromLeft (lockWidth).reduced (3, 0));

        viewport.setBounds (area);
        spectrumView->setBounds (area);
        const int width = viewport.getWidth() - viewport.getScrollBarThickness();
        panel->setSize (width, panel->layout (width));
    }

    bool TimbreLabEditor::keyPressed (const juce::KeyPress& key)
    {
        const auto c = juce::CharacterFunctions::toLowerCase (key.getTextCharacter());
        if (c == 'z' || c == 'x')
        {
            keyboardOctave = std::clamp (keyboardOctave + (c == 'x' ? 1 : -1), 0, 9);
            keyboardComponent.setKeyPressBaseOctave (keyboardOctave);
            return true;
        }
        return false;
    }

    void TimbreLabEditor::visibilityChanged()
    {
        if (isShowing())
            keyboardComponent.grabKeyboardFocus();
    }
}
