// SPDX-License-Identifier: AGPL-3.0-only
// This executable isolates replacement new/delete from the other test runners.
#include "Engine.h"
#include <cstdlib>
#include <new>
#include <cstdio>

static thread_local bool processing;
static thread_local unsigned memoryCalls;

void* operator new(std::size_t n) {
    if (processing) ++memoryCalls;
    if (auto* ptr = std::malloc(n ? n : 1)) return ptr;
    throw std::bad_alloc();
}
void* operator new[](std::size_t n) { return ::operator new(n); }
void operator delete(void* ptr) noexcept {
    if (processing) ++memoryCalls;
    std::free(ptr);
}
void operator delete[](void* ptr) noexcept { ::operator delete(ptr); }
void operator delete(void* ptr,std::size_t) noexcept { ::operator delete(ptr); }
void operator delete[](void* ptr,std::size_t) noexcept { ::operator delete(ptr); }

int main() {
    using namespace convect;
    // The same automation events must sound the same across host block splits.
    for (int factor : {1,2,4}) {
        Engine full, split;
        Meters meters;
        MeterFrame frame;
        for (int fs : {44100,48000,88200,96000,192000}) {
            full.prepare(fs,Placement::Sum,factor);
            split.prepare(fs,Placement::Sum,factor);
            std::array<float,2048> l{},r{},a{},b{},key{};
            for (int k=0;k<32;++k) {
                auto p = preset((k*5)%6);
                p[Param::feedback] = k%2 ? 100 : -100;
                p[Param::duck_source] = 1;
                p[Param::duck] = 70;
                p[Param::duck_dry] = 20;
                p[Param::bypass] = k%7==3;
                p[Param::hold] = k%4==1;
                p[Param::sync] = k%4==2;
                for (int j=0;j<2048;++j) {
                    l[j] = a[j] = .4f*std::sin(.03f*j);
                    r[j] = b[j] = .2f*std::cos(.07f*j);
                    key[j] = j==10 ? 1.f : 0.f;
                }
                processing = true;
                full.process(l.data(),r.data(),key.data(),nullptr,2048,p,120,4,4,&frame);
                meters.publish(frame);
                for (int pos=0;pos<2048;) {
                    int n = std::min(2048-pos,1+(pos*7)%127);
                    split.process(a.data()+pos,b.data()+pos,key.data()+pos,nullptr,n,p);
                    pos += n;
                }
                processing = false;
                if (memoryCalls) return 1;
                for (int j=0;j<2048;++j) {
                    if (!(std::abs(l[j])<4 && std::abs(r[j])<4 &&
                          std::abs(l[j]-a[j])<1e-5f && std::abs(r[j]-b[j])<1e-5f)) {
                        std::fprintf(stderr,"%dx %d Hz block %d sample %d: %g %g vs %g %g\n",
                                     factor,fs,k,j,l[j],r[j],a[j],b[j]);
                        return 2;
                    }
                }
            }
        }
    }
}
