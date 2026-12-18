#include "bouquet.hpp"
#include <chrono>
#include <cstdio>
#include <algorithm>
#include <fstream>
#include <stdexcept>
#include <string>

using namespace fro;

// This tool is deliberately separate from both GUI entry points.
static void saveFrame(const std::uint32_t* p,const std::string& path) {
    std::ofstream file(path,std::ios::binary);
    file<<"P6\n"<<width<<" "<<height<<"\n255\n";
    for(int i=0;i<width*height;i++) {
        char rgb[]={char(p[i]>>16),char(p[i]>>8),char(p[i])};
        file.write(rgb,3);
    }
    if(!file) throw std::runtime_error(path);
}

static int check(Arrangement kind) {
    Bouquet bouquet(kind);
    int scarlet=0;
    using Clock=std::chrono::steady_clock;
    unsigned long long first=0;
    constexpr int count=144;
    double elapsed=0,maxTime=0;
    for(int f=0;f<=count;f++) {
        auto start=Clock::now();
        auto pixels=bouquet.draw(f==count?0.:(intro+.4+revolution)*f/(count-1));
        double ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
        elapsed+=ms;
        maxTime=std::max(ms,maxTime);
        unsigned long long hash=0;
        int visible=0;
        for(int i=0;i<width*height;i+=7) {
            hash=hash*31+pixels[i];
            visible+=(pixels[i]&0x00ffffff)>0x0c0c0c;
            if(f==42 && ((pixels[i]>>16)&255)>100 && ((pixels[i]>>8)&255)<36
               && (pixels[i]&255)<75) ++scarlet;
        }
        if(!f) first=hash;
        if(visible<100 || (f==count && hash!=first)) return 1;
    }
    if((kind==Arrangement::Roses)!=(scarlet>4500)) return 2;
    std::printf("%s (%d red pixels) ",kind==Arrangement::Roses?"Roses":"Lilies",scarlet);
    std::printf("Replay OK. %d frames, %.2f ms mean, %.2f ms max.\n",count+1,elapsed/(count+1),maxTime);
    return 0;
}

int main(int argc,char** argv) {
    if(argc==1) return check(Arrangement::Lilies) || check(Arrangement::Roses);
    bool roses=std::string(argv[1])=="--roses";
    Bouquet bouquet(roses?Arrangement::Roses:Arrangement::Lilies);
    for(int j=roses?2:1;j<argc;j++)
        saveFrame(bouquet.draw(std::stod(argv[j])),
                  std::string(roses?"build/rose-":"build/frame-")+argv[j]+".ppm");
    return 0;
}
