// SPDX-License-Identifier: AGPL-3.0-only
#include "Editor.h"
#include <cstdio>
#include <cstdlib>

using namespace convect;
using namespace juce;
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"line %d: %s\n",__LINE__,#x); std::abort(); } } while(false)

int main() {
    ScopedJuceInitialiser_GUI gui;
    std::unique_ptr<AudioProcessor> processor(createPluginFilter());
    auto& model=dynamic_cast<convect::ui::Model&>(*processor);
    processor->prepareToPlay(48000,512);
    std::unique_ptr<AudioProcessorEditor> editor(processor->createEditorAndMakeActive());
    auto& panel=dynamic_cast<convect::ui::Panel&>(*editor->getChildComponent(0));
    CHECK(editor->getWidth()==1000 && editor->getHeight()==704);
    AudioBuffer<float> audio(4,512);
    MidiBuffer midi;
    int sample=0;
    auto run=[&](int blocks) {
        while (blocks-->0) {
            audio.clear();
            for (int i=0;i<512;++i,++sample)
                for (int ch=0;ch<2;++ch) audio.setSample(ch,i,.45f*std::sin(.03f*sample));
            processor->processBlock(audio,midi);
        }
    };
    auto button=[&](const char* id) {
        auto* b=dynamic_cast<TextButton*>(panel.findChildWithID(id));
        CHECK(b && b->isVisible() && b->isEnabled());
        b->onClick();
    };
    auto save=[&](const char* name) {
        auto image=editor->createComponentSnapshot(editor->getLocalBounds());
        CHECK(image.isValid());
        const auto dir=SystemStats::getEnvironmentVariable("CONVECT_SNAPSHOTS",{});
        if (dir.isEmpty()) return;
        File root(dir);
        CHECK(root.createDirectory().wasOk());
        MemoryOutputStream data;
        CHECK(PNGImageFormat().writeImageToStream(image,data));
        CHECK(root.getChildFile(String(name)+".png").replaceWithData(data.getData(),data.getDataSize()));
    };
    run(60);
    panel.refresh(true);
    save("init");
    auto* flow=panel.findChildWithID("flow");
    CHECK(flow);
    auto event=[&](float x,float y) {
        return MouseEvent(Desktop::getInstance().getMainMouseSource(),{x,y},ModifierKeys::leftButtonModifier,
                          1,0,0,0,0,flow,flow,Time::getCurrentTime(),{100,100},Time::getCurrentTime(),1,y!=100);
    };
    auto start=model.view().p;
    flow->mouseDown(event(100,100));
    flow->mouseDrag(event(200,70));
    flow->mouseUp(event(200,70));
    CHECK(model.get(Param::chorus_center)>start[Param::chorus_center]);
    CHECK(model.get(Param::depth)>start[Param::depth]);
    panel.refresh(false);
    model.set(Param::width,33);
    button("Undo");
    CHECK(std::abs(model.get(Param::width)-33)<.001f);
    CHECK(model.get(Param::depth)==start[Param::depth]);
    CHECK(model.get(Param::chorus_center)==start[Param::chorus_center]);
    CHECK(!model.view().canUndo);
    auto graphHash=[&] {
        auto image=flow->createComponentSnapshot(flow->getLocalBounds());
        uint64_t value=0;
        for (int y=0;y<210;y+=3)
            for (int x=0;x<950;x+=3) value=value*31+image.getPixelAt(x,y).getARGB();
        return value;
    };
    for (int i : {1,3,5}) {
        model.load(i);
        model.click(Param::duck,80);
        model.click(Param::duck_dry,15);
        run(65);
        panel.refresh(true);
        save(i==1 ? "chorus" : i==3 ? "flanger" : "phaser");
        if (std::getenv("CONVECT_UI_BENCH")) {
            for (float scale : {1.f,2.f}) {
                double elapsed=0;
                for (int j=0;j<20;++j) {
                    run(3);
                    panel.refresh(true);
                    const auto t=Time::getMillisecondCounterHiRes();
                    auto image=flow->createComponentSnapshot(flow->getLocalBounds(),true,scale);
                    elapsed+=Time::getMillisecondCounterHiRes()-t;
                    CHECK(image.isValid());
                }
                std::printf("preset %d, %.0fx graph mean %.2f ms\n",i,scale,elapsed/20);
            }
        }
        model.click(Param::hold,1);
        run(4);
        panel.refresh(true);
        const auto still=graphHash();
        run(5);
        panel.refresh(true);
        CHECK(still==graphHash());
        model.click(Param::drive,0);
        run(5);
        panel.refresh(true);
        const auto clean=graphHash();
        CHECK(clean!=still);
        model.click(Param::feedback,0);
        run(5);
        panel.refresh(true);
        CHECK(clean!=graphHash());
        model.load(i);
    }
    button("Classic");
    CHECK(processor->getCurrentProgram()==4);
    button("Undo");
    CHECK(processor->getCurrentProgram()==5);
    button("B");
    CHECK(processor->getCurrentProgram()==0);
    auto* bank=dynamic_cast<ComboBox*>(panel.findChildWithID("preset"));
    CHECK(bank && bank->getSelectedId()==1);
    button("Flanger");
    CHECK(bank->getSelectedId()==0 && bank->getText().startsWith("Flanger"));
    CHECK(processor->getCurrentProgram()==0);
    button("Undo");
    CHECK(bank->getSelectedId()==1 && bank->getText().startsWith("Chorus"));
    button("Flanger");
    button("Negative");
    CHECK(model.get(Param::feedback)<0);
    button("Sync");
    CHECK(panel.findChildWithID("division")->isVisible());
    button("Hold");
    run(4);
    MeterFrame held;
    model.meters.read(held,false);
    CHECK(held.valid && held.phase1>0);
    MemoryBlock state;
    processor->getStateInformation(state);
    button("A");
    CHECK(processor->getCurrentProgram()==5);
    run(10);
    processor->setStateInformation(state.getData(),int(state.getSize()));
    run(5);
    MeterFrame restored;
    model.meters.read(restored,false);
    CHECK(model.view().b && !model.view().canUndo);
    CHECK(std::abs(held.phase1-restored.phase1)<1e-5 && std::abs(held.phase2-restored.phase2)<1e-5);
    button("A");
    CHECK(model.get(Param::stages)==2 && processor->getCurrentProgram()==5);
    button("Bypass");
    CHECK(processor->getBypassParameter()->getValue()==1);
    editor->setSize(750,528);
    save("small");
    // A real auxiliary bus, including a key only on the right channel.
    auto layout=processor->getBusesLayout();
    for (auto channels : {AudioChannelSet::mono(),AudioChannelSet::stereo()}) {
        layout.inputBuses.set(1,channels);
        CHECK(processor->setBusesLayout(layout));
        processor->prepareToPlay(48000,512);
        model.load(1);
        model.click(Param::duck_source,1);
        model.click(Param::duck,100);
        run(3);
        model.meters.read(restored);
        run(2);
        model.meters.read(restored);
        CHECK(restored.reduction==0);
        for (int j=0;j<4;++j) {
            audio.clear();
            FloatVectorOperations::fill(audio.getWritePointer(1+channels.size()),-.8f,512);
            processor->processBlock(audio,midi);
        }
        model.meters.read(restored);
        CHECK(restored.reduction>23.9f);
    }
}
