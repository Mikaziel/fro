#pragma once
#include "bouquet.hpp"
#include <algorithm>
#include <chrono>

namespace fro {
struct Rect {
    double x,y,w,h;
    bool contains(double px,double py) const {
        return px>=x && px<x+w && py>=y && py<y+h;
    }
};

// Identical drawing and hit regions for the Cocoa and Win32 windows.
struct Layout {
    double scale,left,top;
    Layout(double w,double h) : scale(std::min(w/520.,h/465.)),
        left((w-520*scale)/2), top((h-465*scale)/2) {}
    Rect rect(double x,double y,double w,double h) const {
        return {left+x*scale,top+y*scale,w*scale,h*scale};
    }
    Rect card(int index) const { return rect(24+244*index,126,228,302); }
    Rect back() const { return {10,10,42,42}; }
};

class Desktop {
    using Clock=std::chrono::steady_clock;
    Clock::time_point start;
    std::unique_ptr<Bouquet> scene;
public:
    int selected=0;
    bool playing() const { return bool(scene); }
    void choose(int index) {
        selected=index;
        scene=std::make_unique<Bouquet>(index==0?Arrangement::Lilies:Arrangement::Roses);
        start=Clock::now();
    }
    void back() { scene.reset(); }
    void activate() {
        if(playing()) start=Clock::now();
        else choose(selected);
    }
    void click(Layout layout,double x,double y) {
        if(playing()) {
            if(layout.back().contains(x,y)) back();
            else activate();
            return;
        }
        for(int i:{0,1})
            if(layout.card(i).contains(x,y)) { choose(i); return; }
    }
    const std::uint32_t* frame() {
        return scene->draw(std::chrono::duration<double>(Clock::now()-start).count());
    }

    template<class Painter>
    void controls(Painter& p,Layout layout) const {
        if(playing()) {
            p.panel(layout.back(),21,0x150f19,0x604254);
            p.arrow(layout.back());
            return;
        }
        const double s=layout.scale;
        p.text(layout.rect(0,10,520,30),u8"✦",18*s,0xf1b39f,false);
        p.text(layout.rect(0,44,520,58),u8"Escolha seu buquê",43*s,0xffe9ed,true);
        for(int i:{0,1}) {
            const double x=24+244*i;
            p.panel(layout.card(i),20*s,i?0x200f19:0x1e1120,
                    selected==i?0xffccbb:0xa4576e);
            p.flower(layout.rect(x+17,136,194,194),i);
            p.text(layout.rect(x,336,228,37),i?u8"Rosas vermelhas":u8"Lírios rosa",
                   23*s,0xffeeef,true);
            p.text(layout.rect(x,379,228,26),u8"Abrir  →",14*s,0xffb6c4,false);
        }
    }
};
} // namespace fro
