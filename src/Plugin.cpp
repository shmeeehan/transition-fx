// Connects the engine to Ableton Live: parameters, saving, and the window.
#include <juce_audio_processors/juce_audio_processors.h>
#include "TransitionEngine.h"

namespace
{
const juce::Colour background { 0xff17181c }, track { 0xff34363e }, accent { 0xffff8a3d }, text { 0xfff2f0ec };
}

class TransitionProcessor final : public juce::AudioProcessor
{
public:
    TransitionProcessor()
        : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                           .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
          state (*this, nullptr, "TransitionFX", createParameters()),
          transition (state.getRawParameterValue ("transition")),
          keepSub (state.getRawParameterValue ("keepSub"))
    {
    }

    void prepareToPlay (double sampleRate, int) override
    {
        engine.setTargets (*transition * 0.01, *keepSub > 0.5f);
        engine.prepare (sampleRate);
    }

    void releaseResources() override {}
    void reset() override { engine.reset(); }

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override
    {
        const auto out = layouts.getMainOutputChannelSet();
        return out == layouts.getMainInputChannelSet()
            && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
    }

    using AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override
    {
        const juce::ScopedNoDenormals noDenormals;
        if (buffer.getNumChannels() == 0)
            return;

        engine.setTargets (*transition * 0.01, *keepSub > 0.5f);
        engine.process (buffer.getWritePointer (0),
                        buffer.getWritePointer (buffer.getNumChannels() > 1 ? 1 : 0),
                        buffer.getNumSamples());
    }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override                             { return true; }
    const juce::String getName() const override                 { return "Transition FX"; }
    bool acceptsMidi() const override                           { return false; }
    bool producesMidi() const override                          { return false; }
    double getTailLengthSeconds() const override                { return tfx::reverbSeconds; }
    int getNumPrograms() override                               { return 1; }
    int getCurrentProgram() override                            { return 0; }
    void setCurrentProgram (int) override                       {}
    const juce::String getProgramName (int) override            { return {}; }
    void changeProgramName (int, const juce::String&) override  {}

    void getStateInformation (juce::MemoryBlock& destination) override
    {
        if (const auto xml = state.copyState().createXml())
            copyXmlToBinary (*xml, destination);
    }

    void setStateInformation (const void* data, int size) override
    {
        if (const auto xml = getXmlFromBinary (data, size))
            if (xml->hasTagName (state.state.getType()))
                state.replaceState (juce::ValueTree::fromXml (*xml));
    }

    juce::AudioProcessorValueTreeState state;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameters()
    {
        return { std::make_unique<juce::AudioParameterFloat> (
                     juce::ParameterID { "transition", 1 }, "Transition",
                     juce::NormalisableRange<float> (0.0f, 100.0f), 0.0f,
                     juce::AudioParameterFloatAttributes().withLabel ("%")
                         .withStringFromValueFunction ([] (float v, int) { return juce::String (v, 1); })),
                 std::make_unique<juce::AudioParameterBool> (
                     juce::ParameterID { "keepSub", 1 }, "Keep Sub", true) };
    }

    std::atomic<float>* transition;
    std::atomic<float>* keepSub;
    tfx::Engine engine;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TransitionProcessor)
};

class TransitionEditor final : public juce::AudioProcessorEditor
{
public:
    explicit TransitionEditor (TransitionProcessor& p)
        : AudioProcessorEditor (p),
          knobLink (p.state, "transition", knob),
          subLink (p.state, "keepSub", sub)
    {
        knob.setColour (juce::Slider::rotarySliderFillColourId, accent);
        knob.setColour (juce::Slider::rotarySliderOutlineColourId, track);
        knob.setColour (juce::Slider::thumbColourId, text);
        knob.setColour (juce::Slider::textBoxTextColourId, text);
        knob.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        knob.setTextValueSuffix (" %");
        knob.setDoubleClickReturnValue (true, 0.0);
        knob.setTitle ("Transition");
        addAndMakeVisible (knob);

        sub.setColour (juce::ToggleButton::textColourId, text);
        sub.setColour (juce::ToggleButton::tickColourId, accent);
        sub.setColour (juce::ToggleButton::tickDisabledColourId, text.withAlpha (0.5f));
        addAndMakeVisible (sub);

        setSize (260, 310);
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (background);
        g.setColour (text);
        g.setFont (juce::FontOptions (18.0f, juce::Font::bold));
        g.drawText ("Transition", 0, 16, getWidth(), 24, juce::Justification::centred);
    }

    void resized() override
    {
        knob.setBounds (35, 48, 190, 200);
        sub.setBounds (80, 262, 110, 28);
    }

private:
    juce::Slider knob { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
    juce::ToggleButton sub { "Keep Sub" };
    juce::AudioProcessorValueTreeState::SliderAttachment knobLink;
    juce::AudioProcessorValueTreeState::ButtonAttachment subLink;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TransitionEditor)
};

juce::AudioProcessorEditor* TransitionProcessor::createEditor() { return new TransitionEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()        { return new TransitionProcessor(); }
