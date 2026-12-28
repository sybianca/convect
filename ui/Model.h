// SPDX-License-Identifier: AGPL-3.0-only
#pragma once
#include "Binding.h"
#include <bit>
#include <deque>
#include <bitset>

namespace convect::ui {

// Only host parameters and the phase mailbox are shared with processBlock.
// Slot and undo history belong to the editor and session serialization.
class Model : public Binding {
protected:
    struct State {
        Parameters values;
        int program = 1;
        float first{},second{};
    };
    std::array<juce::RangedAudioParameter*,specs.size()> controls{};
    std::atomic<int> program{1};
    static constexpr uint64_t empty = UINT64_MAX;
    static_assert(std::atomic<uint64_t>::is_always_lock_free);
    std::atomic<uint64_t> phaseRequest{empty};
    juce::CriticalSection session;
    State other{preset(0),0};
    bool slotB{};
    using Mask = std::bitset<specs.size()>;
    struct Change { State previous; Mask touched; };
    std::deque<Change> undoStack;
    Mask editing;
    int gestures{};
    State before;

    Parameters snapshot() const {
        Parameters result;
        for (size_t i=0;i<specs.size();++i)
            result.values[i] = get(static_cast<Param>(i));
        return result;
    }
    State capture() {
        State state{snapshot(),program.load()};
        if (state.values[Param::hold]) {
            const auto request = phaseRequest.load();
            if (request!=empty) {
                auto phases = std::bit_cast<std::array<float,2>>(request);
                state.first=phases[0];
                state.second=phases[1];
            } else {
                MeterFrame frame;
                meters.read(frame,false);
                state.first=float(frame.phase1);
                state.second=float(frame.phase2);
            }
        }
        return state;
    }
    void apply(const Parameters& p,bool gesture=false) {
        for (size_t i=0;i<controls.size();++i) {
            auto* control = controls[i];
            const auto v = control->convertTo0to1(p.values[i]);
            if (control->getValue()==v) continue;
            if (gesture) control->beginChangeGesture();
            control->setValueNotifyingHost(v);
            if (gesture) control->endChangeGesture();
        }
    }
    void recall(const State& state,bool gesture) {
        program = state.program;
        apply(state.values,gesture);
        phaseRequest.store(state.values[Param::hold] ?
            std::bit_cast<uint64_t>(std::array{state.first,state.second}) : empty);
    }
    void remember(const State& state, Mask touched) {
        if (undoStack.size()==64) undoStack.pop_front();
        undoStack.push_back({state,touched});
    }
    static void writeSlot(juce::XmlElement& xml,const State& state) {
        xml.setAttribute("program",state.program);
        xml.setAttribute("name",presetNames[state.program]);
        for (size_t i=0;i<specs.size();++i)
            xml.setAttribute(specs[i].id,double(state.values.values[i]));
        if (state.values[Param::hold]) {
            xml.setAttribute("phase1",double(state.first));
            xml.setAttribute("phase2",double(state.second));
        }
    }
    static State readSlot(const juce::XmlElement& xml) {
        State state;
        state.program = juce::jlimit(0,5,xml.getIntAttribute("program",1));
        for (size_t i=0;i<specs.size();++i)
            state.values.values[i]=sanitize(static_cast<Param>(i),float(xml.getDoubleAttribute(specs[i].id,specs[i].initial)));
        state.first=float(xml.getDoubleAttribute("phase1"));
        state.second=float(xml.getDoubleAttribute("phase2"));
        return state;
    }

public:
    Meters meters;
    float get(Param id) const override {
        auto* c=controls[paramIndex(id)];
        return c->convertFrom0to1(c->getValue());
    }
    void begin(Param id) override {
        if (!gestures++) {
            before=capture();
            editing.reset();
        }
        editing.set(paramIndex(id));
        controls[paramIndex(id)]->beginChangeGesture();
    }
    void set(Param id,float v) override {
        auto* c=controls[paramIndex(id)];
        c->setValueNotifyingHost(c->convertTo0to1(sanitize(id,v)));
    }
    void end(Param id) override {
        controls[paramIndex(id)]->endChangeGesture();
        if (--gestures==0 && before.values.values!=snapshot().values) {
            const juce::ScopedLock lock(session);
            remember(before,editing);
        }
    }
    void click(Param id,float v) { begin(id); set(id,v); end(id); }
    void select(bool b) {
        const juce::ScopedLock lock(session);
        if (slotB==b || gestures) return;
        auto previous = capture();
        recall(other,true);
        other = previous;
        slotB = b;
        undoStack.clear();
    }
    void load(int index) {
        const juce::ScopedLock lock(session);
        if (gestures || index<0 || index>=int(presetNames.size())) return;
        remember(capture(),Mask{}.set());
        recall({preset(index),index},true);
    }
    void undo() {
        const juce::ScopedLock lock(session);
        if (undoStack.empty() || gestures) return;
        auto change=undoStack.back();
        undoStack.pop_back();
        if (change.touched.all()) {
            recall(change.previous,true);
            return;
        }
        // Never undo unrelated automation that arrived after a UI gesture.
        for (size_t i=0;i<controls.size();++i) if (change.touched.test(i)) {
            controls[i]->beginChangeGesture();
            set(static_cast<Param>(i),change.previous.values.values[i]);
            controls[i]->endChangeGesture();
        }
        if (change.touched.test(paramIndex(Param::hold)) && change.previous.values[Param::hold])
            phaseRequest.store(std::bit_cast<uint64_t>(std::array{change.previous.first,change.previous.second}));
    }
    struct View { Parameters p; int index; bool b,canUndo; };
    View view() {
        const juce::ScopedLock lock(session);
        return {snapshot(),program.load(),slotB,!undoStack.empty()};
    }
};
}
