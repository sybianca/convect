// SPDX-License-Identifier: AGPL-3.0-only
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"

namespace convect {
using namespace juce;

static StringArray labels(Param p) {
    switch (p) {
        case Param::mode: return {"Chorus","Flanger","Phaser"};
        case Param::chorus_style: return {"I","II","I+II"};
        case Param::stages: return {"4","6","8"};
        case Param::division: return {"4 bars","2 bars","1 bar","1/2","1/4","1/8","1/16"};
        case Param::duck_source: return {"Input","Sidechain"};
        default: return {};
    }
}

class Processor final : public AudioProcessor {
    Engine engine;
    std::array<RangedAudioParameter*, specs.size()> controls{};
    std::atomic<int> program{1};

    Parameters snapshot() const {
        Parameters result;
        for (size_t i=0; i<controls.size(); ++i)
            result.values[i] = controls[i]->convertFrom0to1(controls[i]->getValue());
        return result;
    }

    void apply(const Parameters& p) {
        for (size_t i=0; i<controls.size(); ++i)
            controls[i]->setValueNotifyingHost(controls[i]->convertTo0to1(p.values[i]));
    }

public:
    Processor() : AudioProcessor(BusesProperties()
        .withInput("Input", AudioChannelSet::stereo(), true)
        .withOutput("Output", AudioChannelSet::stereo(), true)
        .withInput("Sidechain", AudioChannelSet::stereo(), false)) {
        Oversampler converter;
        converter.prepare(CONVECT_OVERSAMPLING);
        setLatencySamples(converter.latencySamples());
        for (size_t i=0; i<specs.size(); ++i) {
            const auto& s = specs[i];
            const auto p = static_cast<Param>(i);
            const ParameterID id{s.id, 1};
            const auto choices = labels(p);
            if (!choices.isEmpty())
                controls[i] = new AudioParameterChoice(id, s.name, choices, int(s.initial));
            else if (isDiscrete(p))
                controls[i] = new AudioParameterBool(id, s.name, s.initial != 0);
            else {
                NormalisableRange<float> range(s.min, s.max,
                    [p](float,float,float v){ return denormalize(p,v); },
                    [p](float,float,float v){ return normalize(p,v); });
                controls[i] = new AudioParameterFloat(id, s.name, range, s.initial,
                    AudioParameterFloatAttributes().withLabel(String::fromUTF8(s.unit))
                    .withStringFromValueFunction([p](float v,int) {
                        if (p == Param::tone || p == Param::phaser_center) return String(roundToInt(v));
                        return String(v, p == Param::rate || p == Param::flanger_center ? 3 : 2);
                    }));
            }
            addParameter(controls[i]);
        }
    }

    bool isBusesLayoutSupported(const BusesLayout& b) const override {
        auto main = b.getMainInputChannelSet();
        return main == b.getMainOutputChannelSet() &&
            (main == AudioChannelSet::mono() || main == AudioChannelSet::stereo()) &&
            (b.inputBuses.size() < 2 || b.inputBuses[1].isDisabled() ||
             b.inputBuses[1] == AudioChannelSet::mono() || b.inputBuses[1] == AudioChannelSet::stereo());
    }
    void prepareToPlay(double fs, int) override {
        engine.prepare(fs,Placement::Sum,CONVECT_OVERSAMPLING);
        setLatencySamples(engine.latencySamples());
    }
    void releaseResources() override {}
    void processBlock(AudioBuffer<float>& buffer, MidiBuffer&) override {
        ScopedNoDenormals guard;
        auto main = getBusBuffer(buffer,true,0);
        auto aux = getBusBuffer(buffer,true,1);
        double bpm = 120;
        int num = 4, den = 4;
        if (auto* head = getPlayHead())
            if (auto pos = head->getPosition()) {
                if (auto tempo = pos->getBpm(); tempo && *tempo > 0) bpm = *tempo;
                if (auto sig = pos->getTimeSignature(); sig && sig->numerator > 0 && sig->denominator > 0) {
                    num = sig->numerator;
                    den = sig->denominator;
                }
            }
        engine.process(main.getWritePointer(0), main.getNumChannels()>1 ? main.getWritePointer(1) : nullptr,
            aux.getNumChannels()>0 ? aux.getReadPointer(0) : nullptr,
            aux.getNumChannels()>1 ? aux.getReadPointer(1) : nullptr,
            buffer.getNumSamples(), snapshot(), bpm, num, den);
    }

    AudioProcessorParameter* getBypassParameter() const override { return controls[paramIndex(Param::bypass)]; }
    const String getName() const override { return "Convect"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 30; }
    int getNumPrograms() override { return int(presetNames.size()); }
    int getCurrentProgram() override { return program.load(); }
    const String getProgramName(int i) override { return isPositiveAndBelow(i,getNumPrograms()) ? presetNames[i] : ""; }
    void changeProgramName(int,const String&) override {}
    void setCurrentProgram(int i) override {
        if (isPositiveAndBelow(i,getNumPrograms())) {
            program = i;
            apply(preset(i));
        }
    }
    bool hasEditor() const override { return true; }
    AudioProcessorEditor* createEditor() override { return new GenericAudioProcessorEditor(*this); }

    void getStateInformation(MemoryBlock& data) override {
        XmlElement root("ConvectState");
        root.setAttribute("version",1);
        root.setAttribute("program",program.load());
        const auto p = snapshot();
        for (size_t i=0; i<specs.size(); ++i)
            root.setAttribute(specs[i].id,double(p.values[i]));
        copyXmlToBinary(root,data);
    }
    void setStateInformation(const void* data,int size) override {
        auto root = getXmlFromBinary(data,size);
        if (!root || !root->hasTagName("ConvectState") || root->getIntAttribute("version") != 1) return;
        Parameters p;
        for (size_t i=0; i<specs.size(); ++i)
            p.values[i] = sanitize(static_cast<Param>(i),float(root->getDoubleAttribute(specs[i].id,specs[i].initial)));
        program = jlimit(0,getNumPrograms()-1,root->getIntAttribute("program",1));
        apply(p);
    }
};
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new convect::Processor(); }
