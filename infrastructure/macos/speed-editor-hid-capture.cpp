// SPDX-License-Identifier: MIT
#include "../../src/core/speededitorhidreports.h"
#include <CoreFoundation/CoreFoundation.h>
#include <IOKit/IOKitLib.h>
#include <IOKit/hid/IOHIDManager.h>
#include <IOKit/hid/IOHIDKeys.h>
#include <mach/mach_time.h>
#include <sys/stat.h>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <string>

namespace {
using namespace Unbound::SpeedEditorHidReports;
volatile std::sig_atomic_t interrupted=0;
struct Capture;
struct Device {
    Capture *capture=nullptr;IOHIDDeviceRef handle=nullptr;std::uint64_t registry=0;
    std::array<unsigned char,4096> buffer{};PressedSet pressed;
};
struct Capture {
    FILE *output=nullptr;CFRunLoopRef loop=nullptr;std::map<IOHIDDeviceRef,std::unique_ptr<Device>> devices;
    std::uint64_t start=0,reports=0,buttons=0,dials=0,other=0,droppedDials=0,errors=0,matched=0,opened=0;
    std::uint64_t maxDialReports=1000000;bool writeFailed=false,managerOpened=false;
    std::string stopFile;
};
void keys(FILE *out,const std::vector<std::uint16_t> &values) {
    std::fputc('[',out);for(std::size_t i=0;i<values.size();++i)std::fprintf(out,"%s%u",i?",":"",unsigned(values[i]));std::fputc(']',out);
}
void error(Capture &c,const char *name,IOReturn result,std::uint64_t device=0) {
    ++c.errors;std::fprintf(c.output,"{\"event\":\"error\",\"operation\":\"%s\",\"result\":%d,\"device\":%llu,\"ticks\":%llu}\n",name,int(result),device,mach_absolute_time());
    std::fprintf(stderr,"%s failed: 0x%08x (device %llu)\n",name,unsigned(result),device);
}
void report(void *context,IOReturn result,void *,IOHIDReportType type,std::uint32_t id,unsigned char *bytes,CFIndex length) {
    auto &device=*static_cast<Device *>(context);auto &c=*device.capture;
    if(result!=kIOReturnSuccess) {error(c,"input-report",result,device.registry);return;}
    if(length<0 || std::size_t(length)>device.buffer.size()) {error(c,"input-report-length",kIOReturnOverrun,device.registry);return;}
    const auto ticks=mach_absolute_time();const auto decoded=decode(bytes,std::size_t(length));
    const bool onlyDial=!decoded.empty() && std::all_of(decoded.begin(),decoded.end(),[](const auto &r){return r.kind==Report::Kind::Dial;});
    if(onlyDial && c.dials>=c.maxDialReports) {++c.droppedDials;return;}
    ++c.reports;
    std::fprintf(c.output,"{\"event\":\"report\",\"ticks\":%llu,\"device\":%llu,\"report_id\":%u,\"report_type\":%d,\"length\":%ld,\"raw\":\"",ticks,device.registry,id,int(type),long(length));
    for(CFIndex i=0;i<length;++i)std::fprintf(c.output,"%02x",bytes[i]);
    std::fprintf(c.output,"\",\"decoded\":[");
    bool first=true;
    for(const auto &r:decoded) {
        std::fprintf(c.output,"%s{\"id\":%u,\"offset\":%zu",first?"":",",r.id,r.offset);first=false;
        if(r.kind==Report::Kind::Buttons) {
            ++c.buttons;const auto edge=device.pressed.update(r.keys);
            std::fprintf(c.output,",\"kind\":\"buttons\",\"baseline\":%s,\"pressed\":",edge.baseline?"true":"false");keys(c.output,r.keys);
            std::fprintf(c.output,",\"down\":");keys(c.output,edge.down);std::fprintf(c.output,",\"up\":");keys(c.output,edge.up);
        } else if(r.kind==Report::Kind::Dial) {
            ++c.dials;std::fprintf(c.output,",\"kind\":\"dial\",\"flags\":%u,\"units\":%d,\"movement\":%.9g,\"counter\":%u",r.flags,r.dialUnits,double(r.dialUnits)/4096.0,r.counter);
        } else {
            ++c.other;std::fprintf(c.output,",\"kind\":\"%s\"",r.kind==Report::Kind::Auxiliary?"auxiliary":r.kind==Report::Kind::Truncated?"truncated":"unknown");
        }
        std::fputc('}',c.output);
    }
    std::fprintf(c.output,"]}\n");
    if(std::ferror(c.output)) {c.writeFailed=true;CFRunLoopStop(c.loop);}
}
void added(void *context,IOReturn result,void *,IOHIDDeviceRef handle) {
    auto &c=*static_cast<Capture *>(context);
    if(result!=kIOReturnSuccess) {error(c,"device-discovery",result);return;}
    if(c.devices.count(handle))return;
    ++c.matched;
    auto device=std::make_unique<Device>();device->capture=&c;device->handle=handle;
    const auto service=IOHIDDeviceGetService(handle);if(service)IORegistryEntryGetRegistryEntryID(service,&device->registry);
    const auto opened=IOHIDDeviceOpen(handle,kIOHIDOptionsTypeNone);
    if(opened!=kIOReturnSuccess) {error(c,"nonexclusive-device-open",opened,device->registry);return;}
    ++c.opened;CFRetain(handle);
    IOHIDDeviceRegisterInputReportCallback(handle,device->buffer.data(),device->buffer.size(),&report,device.get());
    IOHIDDeviceScheduleWithRunLoop(handle,c.loop,kCFRunLoopDefaultMode);
    std::fprintf(c.output,"{\"event\":\"device-added\",\"ticks\":%llu,\"device\":%llu,\"vendor\":7899,\"product\":55822,\"exclusive\":false}\n",mach_absolute_time(),device->registry);
    c.devices.emplace(handle,std::move(device));std::fflush(c.output);
    std::printf("ready devices=%zu output=recording nonexclusive=true\n",c.devices.size());std::fflush(stdout);
}
void closeDevice(Capture &c,IOHIDDeviceRef handle,const char *event) {
    const auto found=c.devices.find(handle);if(found==c.devices.end())return;
    const auto &device=*found->second;
    std::fprintf(c.output,"{\"event\":\"%s\",\"ticks\":%llu,\"device\":%llu,\"held_at_disconnect\":",event,mach_absolute_time(),device.registry);keys(c.output,device.pressed.held());std::fprintf(c.output,"}\n");
    IOHIDDeviceUnscheduleFromRunLoop(handle,c.loop,kCFRunLoopDefaultMode);
    IOHIDDeviceRegisterInputReportCallback(handle,found->second->buffer.data(),found->second->buffer.size(),nullptr,nullptr);
    const auto closed=IOHIDDeviceClose(handle,kIOHIDOptionsTypeNone);
    if(closed!=kIOReturnSuccess)error(c,"device-close",closed,device.registry);
    CFRelease(handle);c.devices.erase(found);
    if(std::strcmp(event,"device-removed")==0) {std::printf("device-removed devices=%zu\n",c.devices.size());std::fflush(stdout);}
}
void removed(void *context,IOReturn,void *,IOHIDDeviceRef handle) {closeDevice(*static_cast<Capture *>(context),handle,"device-removed");}
void timer(CFRunLoopTimerRef,void *context) {
    auto &c=*static_cast<Capture *>(context);std::fflush(c.output);
    struct stat info{};
    if(std::ferror(c.output))c.writeFailed=true;
    if(interrupted || (!c.stopFile.empty() && stat(c.stopFile.c_str(),&info)==0) || c.writeFailed)CFRunLoopStop(c.loop);
}
void signalHandler(int) {interrupted=1;}
}
int main(int argc,char **argv) {
    unsigned seconds=900;std::string output,stopFile;
    for(int i=1;i<argc;++i) {
        if(i+1>=argc) {std::fprintf(stderr,"usage: %s --output FILE [--seconds 1..900] [--stop-file FILE]\n",argv[0]);return 2;}
        const std::string option=argv[i++];
        if(option=="--output")output=argv[i];else if(option=="--stop-file")stopFile=argv[i];
        else if(option=="--seconds") {char *end=nullptr;const auto value=std::strtoul(argv[i],&end,10);if(!end || *end || value<1 || value>900)return 2;seconds=unsigned(value);}
        else {std::fprintf(stderr,"unknown option: %s\n",option.c_str());return 2;}
    }
    if(output.empty()) {std::fprintf(stderr,"--output is required\n");return 2;}
    Capture c;c.output=std::fopen(output.c_str(),"wx");if(!c.output) {std::perror("capture output");return 2;}
    c.loop=CFRunLoopGetCurrent();c.start=mach_absolute_time();c.stopFile=stopFile;
    mach_timebase_info_data_t timebase{};mach_timebase_info(&timebase);
    std::fprintf(c.output,"{\"event\":\"capture-start\",\"ticks\":%llu,\"seconds\":%u,\"timebase_numer\":%u,\"timebase_denom\":%u,\"exclusive\":false,\"device_writes\":false,\"dial_budget\":%llu}\n",c.start,seconds,timebase.numer,timebase.denom,c.maxDialReports);
    const auto manager=IOHIDManagerCreate(kCFAllocatorDefault,kIOHIDManagerOptionIndependentDevices);
    if(!manager) {std::fprintf(stderr,"HID manager creation failed\n");std::fclose(c.output);return 3;}
    const auto match=CFDictionaryCreateMutable(kCFAllocatorDefault,0,&kCFTypeDictionaryKeyCallBacks,&kCFTypeDictionaryValueCallBacks);
    int vendor=0x1edb,product=0xda0e;
    const auto vid=CFNumberCreate(kCFAllocatorDefault,kCFNumberIntType,&vendor),pid=CFNumberCreate(kCFAllocatorDefault,kCFNumberIntType,&product);
    CFDictionarySetValue(match,CFSTR(kIOHIDVendorIDKey),vid);CFDictionarySetValue(match,CFSTR(kIOHIDProductIDKey),pid);
    IOHIDManagerSetDeviceMatching(manager,match);CFRelease(vid);CFRelease(pid);CFRelease(match);
    IOHIDManagerRegisterDeviceMatchingCallback(manager,&added,&c);IOHIDManagerRegisterDeviceRemovalCallback(manager,&removed,&c);
    IOHIDManagerScheduleWithRunLoop(manager,c.loop,kCFRunLoopDefaultMode);
    const auto opened=IOHIDManagerOpen(manager,kIOHIDOptionsTypeNone);c.managerOpened=opened==kIOReturnSuccess;
    if(!c.managerOpened)error(c,"nonexclusive-manager-open",opened);
    std::signal(SIGINT,&signalHandler);std::signal(SIGTERM,&signalHandler);
    CFRunLoopTimerContext context{};context.info=&c;
    const auto ticker=CFRunLoopTimerCreate(kCFAllocatorDefault,CFAbsoluteTimeGetCurrent()+0.25,0.25,0,0,&timer,&context);
    CFRunLoopAddTimer(c.loop,ticker,kCFRunLoopDefaultMode);
    if(c.managerOpened)std::printf("waiting-for-device vendor=1edb product=da0e seconds=%u\n",seconds);
    else std::printf("unavailable manager-open-failed\n");
    std::fflush(stdout);
    if(c.managerOpened)CFRunLoopRunInMode(kCFRunLoopDefaultMode,seconds,false);
    CFRunLoopTimerInvalidate(ticker);CFRelease(ticker);
    while(!c.devices.empty())closeDevice(c,c.devices.begin()->first,"device-closed");
    IOHIDManagerUnscheduleFromRunLoop(manager,c.loop,kCFRunLoopDefaultMode);
    if(c.managerOpened)IOHIDManagerClose(manager,kIOHIDOptionsTypeNone);CFRelease(manager);
    std::fprintf(c.output,"{\"event\":\"capture-stop\",\"ticks\":%llu,\"reports\":%llu,\"button_reports\":%llu,\"dial_reports\":%llu,\"other_reports\":%llu,\"dropped_dial_reports\":%llu,\"errors\":%llu,\"write_failed\":%s}\n",mach_absolute_time(),c.reports,c.buttons,c.dials,c.other,c.droppedDials,c.errors,c.writeFailed?"true":"false");
    const bool written=std::fclose(c.output)==0;
    std::printf("stopped reports=%llu buttons=%llu dials=%llu errors=%llu dropped_dials=%llu\n",c.reports,c.buttons,c.dials,c.errors,c.droppedDials);
    if(!c.reports)std::fprintf(stderr,"%s This is not a successful input-delivery test.\n",
        c.opened?"Device opened successfully, but no input reports were observed.":
        c.matched?"Speed Editor found, but no nonexclusive connection opened.":"No matching Speed Editor was found.");
    return !written || c.writeFailed || c.errors?3:!c.reports?4:0;
}
