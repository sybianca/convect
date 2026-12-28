// SPDX-License-Identifier: AGPL-3.0-only
// macOS smoke host. Load one local bundle per process without installing it.
#include <AudioToolbox/AudioToolbox.h>
#include <clap/clap.h>
#include <pluginterfaces/vst/ivstaudioprocessor.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#define REQUIRE(x) do { if (!(x)) { std::fprintf(stderr,"line %d: %s\n",__LINE__,#x); std::exit(2); } } while(false)

static int vst(CFBundleRef bundle) {
    using namespace Steinberg;
    using namespace Steinberg::Vst;
    auto enter = (bool(*)(CFBundleRef))CFBundleGetFunctionPointerForName(bundle,CFSTR("bundleEntry"));
    auto leave = (bool(*)())CFBundleGetFunctionPointerForName(bundle,CFSTR("bundleExit"));
    auto factory = (IPluginFactory*(*)())CFBundleGetFunctionPointerForName(bundle,CFSTR("GetPluginFactory"));
    REQUIRE(enter && leave && factory && enter(bundle));
    auto* f = factory();
    PClassInfo info{};
    REQUIRE(f && f->getClassInfo(0,&info)==kResultOk);
    IComponent* c = nullptr;
    REQUIRE(f->createInstance(info.cid,INLINE_UID_OF(IComponent),(void**)&c)==kResultOk);
    REQUIRE(c->initialize(nullptr)==kResultOk);
    IAudioProcessor* processor = nullptr;
    REQUIRE(c->queryInterface(INLINE_UID_OF(IAudioProcessor),(void**)&processor)==kResultOk);
    std::printf("VST3 before setup: %u samples\n",processor->getLatencySamples());
    ProcessSetup setup{kRealtime,kSample32,128,48000};
    REQUIRE(processor->setupProcessing(setup)==kResultOk);
    REQUIRE(c->setActive(true)==kResultOk);
    const int latency = int(processor->getLatencySamples());
    c->setActive(false);
    processor->release();
    c->terminate();
    c->release();
    f->release();
    leave();
    return latency;
}

static int clapLatency(CFBundleRef bundle,const char* path) {
    auto entry = (const clap_plugin_entry_t*)CFBundleGetDataPointerForName(bundle,CFSTR("clap_entry"));
    REQUIRE(entry && entry->init(path));
    auto factory = (const clap_plugin_factory_t*)entry->get_factory(CLAP_PLUGIN_FACTORY_ID);
    REQUIRE(factory);
    const auto noop = [](const clap_host_t*){};
    clap_host_t host{CLAP_VERSION,nullptr,"Latency probe","Convect","","1",
        [](const clap_host_t*,const char*) -> const void* {return nullptr;},noop,noop,noop};
    auto plugin = factory->create_plugin(factory,&host,"org.convect.audio.modulation");
    REQUIRE(plugin && plugin->init(plugin));
    // A merged CLAP bypass lets REAPER discard the saved internal value.
    auto params = (const clap_plugin_params_t*)plugin->get_extension(plugin,CLAP_EXT_PARAMS);
    REQUIRE(params);
    int bypassCount = 0;
    for (uint32_t i = 0; i < params->count(plugin); ++i) {
        clap_param_info_t info{};
        REQUIRE(params->get_info(plugin,i,&info));
        REQUIRE(!(info.flags & CLAP_PARAM_IS_BYPASS));
        if (std::strcmp(info.name,"Bypass") == 0) {
            REQUIRE(info.flags & CLAP_PARAM_IS_AUTOMATABLE);
            REQUIRE(info.flags & CLAP_PARAM_IS_STEPPED);
            REQUIRE(info.min_value == 0 && info.max_value == 1);
            ++bypassCount;
        }
    }
    REQUIRE(bypassCount == 1);
    REQUIRE(plugin->activate(plugin,48000,1,128));
    auto ext = (const clap_plugin_latency_t*)plugin->get_extension(plugin,CLAP_EXT_LATENCY);
    REQUIRE(ext);
    const int latency = int(ext->get(plugin));
    plugin->deactivate(plugin);
    plugin->destroy(plugin);
    entry->deinit();
    return latency;
}

static int au(CFBundleRef bundle) {
    auto factory = (AudioComponentFactoryFunction)CFBundleGetFunctionPointerForName(bundle,CFSTR("ConvectAUFactory"));
    REQUIRE(factory);
    AudioComponentDescription desc{kAudioUnitType_Effect,'Cvct','Cnfp',0,0};
    auto component = AudioComponentRegister(&desc,CFSTR("Convect: Probe"),256,factory);
    AudioUnit unit{};
    REQUIRE(component && !AudioComponentInstanceNew(component,&unit));
    double rate = 48000;
    REQUIRE(!AudioUnitSetProperty(unit,kAudioUnitProperty_SampleRate,kAudioUnitScope_Input,0,&rate,sizeof(rate)));
    REQUIRE(!AudioUnitSetProperty(unit,kAudioUnitProperty_SampleRate,kAudioUnitScope_Output,0,&rate,sizeof(rate)));
    REQUIRE(!AudioUnitInitialize(unit));
    double seconds{};
    UInt32 size = sizeof(seconds);
    REQUIRE(!AudioUnitGetProperty(unit,kAudioUnitProperty_Latency,kAudioUnitScope_Global,0,&seconds,&size));
    AudioUnitUninitialize(unit);
    AudioComponentInstanceDispose(unit);
    return int(std::lround(seconds*rate));
}

int main(int argc,char** argv) {
    REQUIRE(argc==4);
    auto url = CFURLCreateFromFileSystemRepresentation(nullptr,(const UInt8*)argv[2],std::strlen(argv[2]),true);
    auto bundle = CFBundleCreate(nullptr,url);
    REQUIRE(bundle && CFBundleLoadExecutable(bundle));
    const std::string format(argv[1]);
    const int n = format=="AU" ? au(bundle) : format=="VST3" ? vst(bundle) : clapLatency(bundle,argv[2]);
    std::printf("%s active at 48000 Hz: %d samples\n",argv[1],n);
    CFRelease(bundle);
    CFRelease(url);
    return n==std::stoi(argv[3]) ? 0 : 1;
}
