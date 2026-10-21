// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <chrono>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>

namespace QuestPointer {
// GeneralsX @feature Codex 21/10/2026 Opt-in, bounded local pointer evidence; no accounts, game files or automatic upload.
class Diagnostics {
    std::string path;
    std::FILE *file=nullptr;
    std::size_t bytes=0;
    bool initialized=false;
    bool enabled=false;
    std::chrono::steady_clock::time_point next{};
public:
    static constexpr std::size_t limit=256*1024;
    Diagnostics()=default;
    Diagnostics(const Diagnostics&)=delete;
    Diagnostics& operator=(const Diagnostics&)=delete;
    ~Diagnostics() { close(); }
    bool initialize(const char *directory) {
        if (initialized) return enabled;
        initialized=true;
        if (!directory) return false;
        const std::string root(directory);
        auto *off=std::fopen((root+"/logging_off").c_str(),"rb");
        if (off) { std::fclose(off); return false; }
        auto *marker=std::fopen((root+"/quest_pointer_diagnostics.enabled").c_str(),"rb");
        if (!marker) return false;
        std::fclose(marker);
        path=root+"/quest-pointer.log";
        std::remove((path+".prev").c_str());
        auto *previous=std::fopen(path.c_str(),"rb");
        if (previous) {
            std::fclose(previous);
            if (std::rename(path.c_str(),(path+".prev").c_str())!=0) return false;
        }
        file=std::fopen(path.c_str(),"wb");
        enabled=file!=nullptr;
        if (enabled) write("Quest pointer diagnostics v2; world-space XYZ/diffuse; Test 24; API acceptance is not proof of visible pixels");
        return enabled;
    }
    bool due() {
        if (!enabled) return false;
        const auto now=std::chrono::steady_clock::now();
        if (now<next) return false;
        next=now+std::chrono::seconds(1);
        return true;
    }
    bool active() const { return enabled; }
    void write(const char *line) {
        if (!enabled||!file) return;
        const auto length=std::min(std::strlen(line),limit-1);
        if (bytes+length+1>limit) {
            std::fclose(file); file=nullptr;
            std::remove((path+".prev").c_str());
            if (std::rename(path.c_str(),(path+".prev").c_str())!=0) { enabled=false; return; }
            file=std::fopen(path.c_str(),"wb"); bytes=0;
            if (!file) { enabled=false; return; }
        }
        if (std::fwrite(line,1,length,file)!=length||std::fputc('\n',file)==EOF||std::fflush(file)!=0) {
            std::fclose(file); file=nullptr; enabled=false; return;
        }
        bytes+=length+1;
    }
    void close() {
        if (file) std::fclose(file);
        file=nullptr; enabled=false; initialized=false; bytes=0; next={};
    }
};
}
