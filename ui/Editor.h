// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include "Model.h"
#include "Flow.h"
#include "Ducking.h"

namespace convect::ui {

struct Theme final : juce::LookAndFeel_V4 {
    Theme() {
        setColour(juce::ComboBox::backgroundColourId,juce::Colour(0xff222527));
        setColour(juce::ComboBox::outlineColourId,juce::Colour(0xff50565a));
        setColour(juce::PopupMenu::backgroundColourId,juce::Colour(0xff222527));
        setColour(juce::PopupMenu::highlightedBackgroundColourId,juce::Colour(0xff365671));
    }
    juce::Font getTextButtonFont(juce::TextButton& b,int) override { return font(13,b.getToggleState()); }
    juce::Font getComboBoxFont(juce::ComboBox&) override { return font(13); }
    juce::Font getPopupMenuFont() override { return font(14); }
    void drawButtonBackground(juce::Graphics& g,juce::Button& b,const juce::Colour&,bool over,bool down) override {
        const auto bounds=b.getLocalBounds().toFloat().reduced(.5f);
        g.setColour(juce::Colour(down ? 0xff619bc8 : b.getToggleState() ? 0xffe4e9ec : 0xff222527));
        g.fillRoundedRectangle(bounds,4);
        g.setColour(juce::Colour(over || b.hasKeyboardFocus(false) ? 0xff9fcfff : 0xff50565a));
        g.drawRoundedRectangle(bounds,4,1);
    }
};

class Panel final : public juce::Component {
    using P = Param;
    Theme theme;
    Model& model;
    Flow flow;
    Ducking duck;
    LevelMeter input{"In"}, output{"Out"};
    juce::ComboBox bank;
    juce::OwnedArray<Knob> knobs;
    juce::OwnedArray<juce::TextButton> buttons;
    std::array<Knob*,specs.size()> dials{};
    juce::TextButton *a{}, *b{}, *undo{}, *bypass{}, *hold{}, *sync{};
    std::array<juce::TextButton*,3> modes{};
    std::array<std::array<juce::TextButton*,3>,3> variants{};
    MeterFrame frame;
    float reduction{};
    unsigned lastSequence{};
    int stale{};
    static constexpr const char* names[] = {"Chorus","Flanger","Phaser"};

    juce::TextButton* button(juce::String label,int x,int y,int w,std::function<void()> action) {
        auto* btn=buttons.add(new juce::TextButton(label));
        btn->setComponentID(label);
        btn->setColour(juce::TextButton::textColourOffId,juce::Colour(0xffecedea));
        btn->setColour(juce::TextButton::textColourOnId,juce::Colour(0xff172126));
        btn->setBounds(x,y,w,29);
        btn->onClick=[this,fn=std::move(action)] { fn(); refresh(false); };
        addAndMakeVisible(btn);
        return btn;
    }
    void dial(P id,const char* label,int x,bool large) {
        auto* knob=knobs.add(new Knob(model,id,label,large));
        dials[paramIndex(id)]=knob;
        knob->setComponentID(specs[paramIndex(id)].id);
        knob->setBounds(x-(large ? 65 : 49),large ? 354 : 492,large ? 130 : 98,large ? 112 : 88);
        addAndMakeVisible(knob);
    }

public:
    explicit Panel(Model& m) : model(m),flow(m),duck(m) {
        setLookAndFeel(&theme);
        setOpaque(true);
        setSize(1000,704);
        addAndMakeVisible(flow);
        flow.setComponentID("flow");
        flow.setBounds(25,100,950,248);
        addAndMakeVisible(duck);
        duck.setBounds(25,606,950,92);
        addAndMakeVisible(input);
        addAndMakeVisible(output);
        input.setBounds(24,507,86,84);
        output.setBounds(890,507,86,84);
        addAndMakeVisible(bank);
        bank.setBounds(392,9,205,30);
        bank.setName("Preset");
        bank.setComponentID("preset");
        for (int i=0;i<6;++i)
            bank.addItem(juce::String(names[i/2])+juce::String::fromUTF8(" · ")+presetNames[i],i+1);
        bank.onChange=[this] { if (bank.getSelectedId()) model.load(bank.getSelectedItemIndex()); refresh(false); };
        button(juce::String::fromUTF8("‹"),356,10,30,[this] { model.load((model.view().index+5)%6); });
        button(juce::String::fromUTF8("›"),603,10,30,[this] { model.load((model.view().index+1)%6); });
        a=button("A",764,10,35,[this]{model.select(false);});
        b=button("B",805,10,35,[this]{model.select(true);});
        undo=button("Undo",846,10,56,[this]{model.undo();});
        auto toggle=[this](P id){return [this,id]{model.click(id,1-model.get(id));};};
        bypass=button("Bypass",908,10,68,toggle(P::bypass));
        sync=button("Sync",24,378,54,toggle(P::sync));
        hold=button("Hold",24,412,54,toggle(P::hold));
        for (int i=0;i<3;++i) {
            modes[i]=button(names[i],24+75*i,60,69,[this,i]{model.click(P::mode,float(i));});
            variants[0][i]=button(std::array{"I","II","I+II"}[i],443+41*i,60,36,
                                  [this,i]{model.click(P::chorus_style,float(i));});
            variants[2][i]=button(juce::String(4+2*i)+" stages",382+80*i,60,75,
                                  [this,i]{model.click(P::stages,float(i));});
            if (i<2) variants[1][i]=button(i ? "Negative" : "Positive",417+i*86,60,80,[this,i] {
                model.click(P::feedback,(i ? -1.f : 1.f)*std::abs(model.get(P::feedback)));
            });
        }
        button("Classic",828,60,67,[this]{model.load(int(model.get(P::mode))*2);});
        button("Extreme",901,60,75,[this]{model.load(int(model.get(P::mode))*2+1);});
        dial(P::rate,"Rate",159,true);
        dial(P::division,"Division",159,true);
        dial(P::depth,"Depth",309,true);
        for (auto id : {P::chorus_center,P::flanger_center,P::phaser_center}) dial(id,"Center",459,true);
        dial(P::feedback,"Feedback",609,true);
        dial(P::drive,"Drive",759,true);
        dial(P::tone,"Tone",909,true);
        dial(P::input,"Input",209,false);
        dial(P::offset,"Offset",354,false);
        dial(P::width,"Width",500,false);
        dial(P::mix,"Mix",645,false);
        dial(P::output,"Output",790,false);
        refresh(true);
    }
    ~Panel() override { setLookAndFeel(nullptr); }

    void refresh(bool tick) {
        const auto state=model.view();
        const auto& p=state.p;
        const int mode=int(p[P::mode]);
        const int choice=mode==0 ? int(p[P::chorus_style]) : mode==2 ? int(p[P::stages]) :
                         p[P::feedback]==0 ? -1 : int(p[P::feedback]<0);
        const auto on=[](juce::TextButton* btn,bool v){btn->setToggleState(v,juce::dontSendNotification);};
        // Mode changes preserve the last factory program for navigation and Undo.
        if (state.index/2 == mode)
            bank.setSelectedId(state.index+1,juce::dontSendNotification);
        else
            bank.setText(juce::String(names[mode])+juce::String::fromUTF8(" · Edited"),
                         juce::dontSendNotification);
        on(a,!state.b); on(b,state.b); on(sync,p[P::sync]); on(hold,p[P::hold]); on(bypass,p[P::bypass]);
        undo->setEnabled(state.canUndo);
        for (int i=0;i<3;++i) {
            on(modes[i],mode==i);
            for (int j=0;j<3;++j) if (auto* btn=variants[i][j]) {
                btn->setVisible(i==mode);
                on(btn,j==choice);
            }
            dials[paramIndex(P::chorus_center)+i]->setVisible(mode==i);
        }
        dials[paramIndex(P::rate)]->setVisible(!p[P::sync]);
        dials[paramIndex(P::division)]->setVisible(p[P::sync]);
        for (auto* k : knobs) if (k->isVisible()) k->refresh();
        if (tick) {
            model.meters.read(frame);
            input.refresh(frame.input);
            output.refresh(frame.output);
            reduction=p[P::bypass] ? 0.f : std::max(frame.reduction,reduction*.82f);
            if (reduction<.01f) reduction=0;
            const auto serial=model.meters.serial();
            stale=serial==lastSequence ? std::min(stale+1,5) : 0;
            lastSequence=serial;
        }
        if (p[P::bypass] || (p[P::duck]==0 && p[P::duck_dry]==0)) reduction=0;
        duck.refresh(reduction);
        auto shown=frame;
        if (stale>=3 || !tick || int(frame.controls[P::mode])!=mode) shown.controls=p;
        flow.update(p,shown);
    }

    void paint(juce::Graphics& g) override {
        g.fillAll(juce::Colour(0xff2a2d2f));
        g.setFont(font(18,true)); g.setColour(juce::Colour(0xffecedea));
        g.drawText("Convect",24,0,90,48,juce::Justification::centredLeft);
        g.setFont(font(12)); g.setColour(juce::Colour(0xffb4b9bb));
        g.drawText("Creative Modulation",117,0,205,48,juce::Justification::centredLeft);
        g.drawText("Recall",770,60,52,29,juce::Justification::centredRight);
        g.setFont(font(13,true));
        g.drawText("Image & levels",24,465,110,26,juce::Justification::centredLeft);
        g.drawText("Ducking",24,582,80,26,juce::Justification::centredLeft);
        g.setColour(juce::Colour(0xff464b4e));
        g.drawHorizontalLine(48,24,976);
        g.drawHorizontalLine(478,124,976);
        g.drawHorizontalLine(595,84,976);
    }
};

class Editor final : public juce::AudioProcessorEditor, private juce::Timer {
    Panel panel;
    void timerCallback() override { panel.refresh(true); }
public:
    Editor(juce::AudioProcessor& owner,Model& m) : AudioProcessorEditor(owner),panel(m) {
        addAndMakeVisible(panel);
        setResizable(true,false);
        setResizeLimits(750,528,1500,1056);
        getConstrainer()->setFixedAspectRatio(1000./704.);
        setSize(1000,704);
        startTimerHz(30);
    }
    ~Editor() override { stopTimer(); }
    void resized() override {
        auto scale=std::min(getWidth()/1000.f,getHeight()/704.f);
        panel.setTransform(juce::AffineTransform::scale(scale));
    }
};
}
