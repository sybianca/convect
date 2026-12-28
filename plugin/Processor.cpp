// SPDX-License-Identifier: AGPL-3.0-only
#include <juce_audio_utils/juce_audio_utils.h>
#include <clap-juce-extensions/clap-juce-extensions.h>
#include "Engine.h"
#include "Editor.h"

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

class Processor final : public AudioProcessor, public clap_juce_extensions::clap_properties, public ui::Model {
    Engine engine;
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
        MeterFrame previous;
        meters.read(previous);
        engine.prepare(fs,Placement::Sum,CONVECT_OVERSAMPLING);
        if (previous.valid && get(Param::hold)) engine.restorePhase(previous.phase1,previous.phase2);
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
        const auto request = phaseRequest.exchange(empty);
        if (request!=empty) {
            const auto phases = std::bit_cast<std::array<float,2>>(request);
            engine.restorePhase(phases[0],phases[1]);
        }
        MeterFrame frame;
        engine.process(main.getWritePointer(0), main.getNumChannels()>1 ? main.getWritePointer(1) : nullptr,
            aux.getNumChannels()>0 ? aux.getReadPointer(0) : nullptr,
            aux.getNumChannels()>1 ? aux.getReadPointer(1) : nullptr,
            buffer.getNumSamples(), snapshot(), bpm, num, den, &frame);
        if (frame.valid) meters.publish(frame);
    }

    AudioProcessorParameter* getBypassParameter() const override {
        // REAPER overwrites CLAP_PARAM_IS_BYPASS with its FX switch on project load.
        // Keep our automatable, latency-compensated bypass independent in CLAP.
        return is_clap ? nullptr : controls[paramIndex(Param::bypass)];
    }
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
    AudioProcessorEditor* createEditor() override { return new ui::Editor(*this,*this); }

    void getStateInformation(MemoryBlock& data) override {
        XmlElement root("ConvectState");
        root.setAttribute("version",1);
        const ScopedLock lock(session);
        root.setAttribute("slotB",slotB);
        writeSlot(root,capture());
        writeSlot(*root.createNewChildElement("Alternate"),other);
        copyXmlToBinary(root,data);
    }
    void setStateInformation(const void* data,int size) override {
        auto root = getXmlFromBinary(data,size);
        if (!root || !root->hasTagName("ConvectState") || root->getIntAttribute("version") != 1) return;
        const ScopedLock lock(session);
        slotB=root->getBoolAttribute("slotB");
        const auto* alternate=root->getChildByName("Alternate");
        other=alternate ? readSlot(*alternate) : State{preset(0),0};
        undoStack.clear();
        recall(readSlot(*root),false);
    }
};
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new convect::Processor(); }
