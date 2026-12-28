// SPDX-License-Identifier: AGPL-3.0-only
// Offline measurement bridge. Native float32 mono input, interleaved stereo output.
#include "Engine.h"
#include "Stimulus.h"
#include <chrono>
#include <fstream>
#include <iostream>
#include <string>

int main(int argc, char** argv) try {
    using namespace convect;
    if (argc == 4 && std::string(argv[1]) == "source") {
        const int scene = std::stoi(argv[2]);
        if (scene < 0 || scene > 2) return 2;
        std::ofstream out(argv[3],std::ios::binary);
        for (int i=0; i<48000*8; ++i) {
            const float sample = stimulus(scene,i/48000.);
            out.write(reinterpret_cast<const char*>(&sample),sizeof(sample));
        }
        return out.flush() ? 0 : 1;
    }
    if (argc < 6) {
        std::cerr << "source SCENE OUT | IN OUT RATE PRESET sum|return|output [os=1|2|4] [key=MONO] [id=value ...]\n";
        return 2;
    }
    const int rate = std::stoi(argv[3]), index = std::stoi(argv[4]);
    const std::string route(argv[5]);
    if ((rate!=48000 && rate!=96000 && rate!=192000) || index<0 || index>=6 ||
        (route!="sum" && route!="return" && route!="output")) return 2;
    auto p = preset(index);
    int factor = 1;
    std::string keyPath;
    for (int i=6; i<argc; ++i) {
        const std::string arg(argv[i]);
        if (arg.starts_with("key=")) {
            keyPath=arg.substr(4);
            continue;
        }
        if (arg == "os=1" || arg == "os=2" || arg == "os=4") {
            factor = arg.back()-'0';
            continue;
        }
        const auto sep = arg.find('=');
        const auto it = std::find_if(specs.begin(),specs.end(),[&](auto& s){return arg.substr(0,sep)==s.id;});
        if (sep==std::string::npos || it==specs.end()) return 2;
        auto id = static_cast<Param>(it-specs.begin());
        const float v = std::stof(arg.substr(sep+1));
        if (v!=sanitize(id,v)) return 2;
        p[id] = v;
    }
    std::ifstream in(argv[1],std::ios::binary|std::ios::ate);
    const auto bytes = static_cast<std::streamoff>(in.tellg());
    if (bytes<=0 || bytes%sizeof(float) || bytes>rate*60*4) return 2;
    std::vector<float> l(bytes/sizeof(float));
    in.seekg(0);
    if (!in.read(reinterpret_cast<char*>(l.data()),bytes)) return 1;
    auto r = l;
    Engine engine;
    engine.prepare(rate,route=="sum" ? Placement::Sum :
                       route=="return" ? Placement::Return : Placement::Output,factor);
    // Flush the actual causal converters, then trim only the declared latency.
    const size_t latency = engine.latencySamples();
    l.resize(l.size()+latency);
    r.resize(r.size()+latency);
    std::vector<float> key;
    if (!keyPath.empty()) {
        std::ifstream side(keyPath,std::ios::binary|std::ios::ate);
        if (side.tellg()!=bytes) return 2;
        key.resize(l.size());
        side.seekg(0);
        if (!side.read(reinterpret_cast<char*>(key.data()),bytes)) return 1;
    }
    const auto start = std::chrono::steady_clock::now();
    for (size_t i=0; i<l.size(); i+=128)
        engine.process(l.data()+i,r.data()+i,key.empty() ? nullptr : key.data()+i,nullptr,int(std::min<size_t>(128,l.size()-i)),p);
    std::cout << std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count() << '\n';
    std::ofstream out(argv[2],std::ios::binary);
    for (size_t i=latency; i<l.size(); ++i) {
        if (!std::isfinite(l[i]) || !std::isfinite(r[i])) return 1;
        const float frame[]{l[i],r[i]};
        out.write(reinterpret_cast<const char*>(frame),sizeof(frame));
    }
    return out.flush() ? 0 : 1;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 2;
}
