// SPDX-License-Identifier: GPL-2.0-only
// OneNX by MiSi
#pragma once
#include <cstddef>
#include <cstdint>
#ifdef __SWITCH__
#include <malloc.h>
extern "C" char* fake_heap_start;
extern "C" char* fake_heap_end;
#endif

namespace aio::budget {
constexpr size_t KiB=1024, MiB=1024*KiB;
constexpr size_t stack=96*KiB;
constexpr char low[]="Low memory - try again";
struct Profile {
    unsigned mb;
    size_t tx,rx,io,json,pcm,play;
};
// TCP maxima, streaming chunk, release response, audio cache, playback.
inline constexpr Profile profiles[]={
    { 4, 8*KiB,16*KiB, 4*KiB,32*KiB, 32*KiB, 64*KiB},
    { 6,16*KiB,32*KiB, 8*KiB,48*KiB, 96*KiB, 96*KiB},
    { 8,32*KiB,64*KiB,16*KiB,64*KiB,192*KiB,160*KiB},
    {10,64*KiB,128*KiB,24*KiB,96*KiB,256*KiB,192*KiB}
};
// The loader can reserve part of its configured space for the executable.
// Use the actual allocator bounds for admission, never just the SD setting.
constexpr size_t remaining(size_t total,size_t arena,size_t reusable) {
    return arena>total || reusable>arena ? 0 : total-arena+reusable;
}
#ifndef __SWITCH__
inline size_t testFree=10*MiB;
#endif
inline size_t available() {
#ifdef __SWITCH__
    const auto start=reinterpret_cast<uintptr_t>(fake_heap_start);
    const auto end=reinterpret_cast<uintptr_t>(fake_heap_end);
    const auto info=mallinfo();
    return remaining(end>start?end-start:0,info.arena,info.fordblks);
#else
    return testFree;
#endif
}
constexpr unsigned choose(uint64_t requested,size_t freeAtStartup) {
    for(unsigned i=3;i>0;--i) {
        const auto mb=profiles[i].mb;
        if(requested>=mb*MiB && requested<=10*MiB && requested%(2*MiB)==0 &&
           freeAtStartup>=(mb-2)*MiB) return i;
    }
    return 0;
}
inline unsigned display=0,task=0;
inline const Profile& ui(){return profiles[display];}
inline const Profile& work(){return profiles[task];}
constexpr size_t network(const Profile& p) {
    return (p.tx+p.rx+1024+4095)&~size_t(4095);
}
constexpr size_t required(const Profile& p) {
    // Includes allocator and UI headroom beyond the serial transfer itself.
    return stack+network(p)+p.json*3+320*KiB;
}
inline bool begin() {
    task=display;
    const auto bytes=available();
    while(task && bytes<required(work())) --task;
    return bytes>=required(work());
}
inline bool room(size_t bytes){return available()>=bytes;}
}
