#import <Cocoa/Cocoa.h>
#include "desktop.hpp"

namespace {
NSColor* color(unsigned rgb) {
    return [NSColor colorWithSRGBRed:((rgb>>16)&255)/255. green:((rgb>>8)&255)/255.
                               blue:(rgb&255)/255. alpha:1];
}
struct Painter {
    CGFloat height;
    NSRect rect(fro::Rect r) const { return NSMakeRect(r.x,height-r.y-r.h,r.w,r.h); }
    void panel(fro::Rect r,double radius,unsigned fill,unsigned stroke) {
        NSBezierPath* path=[NSBezierPath bezierPathWithRoundedRect:rect(r)
                                                         xRadius:radius yRadius:radius];
        [color(fill) setFill];
        [path fill];
        [color(stroke) setStroke];
        [path stroke];
    }
    void text(fro::Rect r,const char* label,double size,unsigned ink,bool serif) {
        NSString* string=[NSString stringWithUTF8String:label];
        NSFont* font=serif?[NSFont fontWithName:@"Georgia" size:size]:nil;
        NSDictionary* style=@{NSFontAttributeName:font ? font : [NSFont systemFontOfSize:size],
                               NSForegroundColorAttributeName:color(ink)};
        NSSize extent=[string sizeWithAttributes:style];
        NSRect box=rect(r);
        [string drawAtPoint:NSMakePoint(NSMidX(box)-extent.width/2,NSMidY(box)-extent.height/2)
             withAttributes:style];
    }
    void flower(fro::Rect r,int index) {
        NSImage* image=[NSImage imageNamed:index?@"rose":@"lily"];
        [image drawInRect:rect(r)];
    }
    void arrow(fro::Rect r) { text(r,u8"←",23,0xffe8ed,false); }
};
}

@interface FlowerView : NSView
- (BOOL)playing;
@end

@implementation FlowerView {
    fro::Desktop player;
}
- (BOOL)playing { return player.playing(); }
- (BOOL)acceptsFirstResponder { return YES; }
- (BOOL)isOpaque { return YES; }
- (BOOL)acceptsFirstMouse:(NSEvent *)event { return YES; }
- (void)mouseDown:(NSEvent *)event {
    NSPoint p=[self convertPoint:event.locationInWindow fromView:nil];
    NSSize s=self.bounds.size;
    player.click({s.width,s.height},p.x,s.height-p.y);
    [self setNeedsDisplay:YES];
}
- (void)keyDown:(NSEvent *)event {
    if (event.isARepeat) return;
    switch(event.keyCode) {
        case 53: [NSApp terminate:nil]; return;
        case 36: case 49: case 76: player.activate(); break;
        case 51: player.back(); break;
        case 48: case 123: case 124:
            if(!player.playing()) player.selected=1-player.selected;
            break;
        default: [super keyDown:event]; return;
    }
    [self setNeedsDisplay:YES];
}
- (void)drawRect:(NSRect)dirtyRect {
    CGContextRef cg=NSGraphicsContext.currentContext.CGContext;
    NSRect bounds=self.bounds;
    NSSize s=bounds.size;
    CGContextSetRGBFillColor(cg,6./255,5./255,10./255,1);
    CGContextFillRect(cg,bounds);
    CGContextSetInterpolationQuality(cg,kCGInterpolationHigh);
    if(player.playing()) {
        auto provider=CGDataProviderCreateWithData(nullptr,player.frame(),fro::width*fro::height*4,nullptr);
        auto space=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
        auto format=CGBitmapInfo(kCGBitmapByteOrder32Little)|CGBitmapInfo(kCGImageAlphaNoneSkipFirst);
        auto image=CGImageCreate(fro::width,fro::height,8,32,4*fro::width,space,format,
                                 provider,nullptr,true,kCGRenderingIntentDefault);
        CGFloat scale=MIN(s.width/fro::width,s.height/fro::height);
        CGFloat w=fro::width*scale,h=fro::height*scale;
        CGContextDrawImage(cg,CGRectMake(NSMidX(bounds)-w/2,NSMidY(bounds)-h/2,w,h),image);
        CGImageRelease(image);
        CGColorSpaceRelease(space);
        CGDataProviderRelease(provider);
    }
    Painter painter{s.height};
    player.controls(painter,{s.width,s.height});
}
@end

@interface FlowerApp : NSObject <NSApplicationDelegate>
@end

@implementation FlowerApp {
    NSWindow* window;
    NSTimer* timer;
}
- (void)applicationDidFinishLaunching:(NSNotification *)notification {
    NSRect screen=NSScreen.mainScreen.visibleFrame;
    CGFloat scale=.86*MIN(screen.size.width/fro::width,screen.size.height/fro::height);
    NSRect frame=NSMakeRect(0,0,round(fro::width*scale),round(fro::height*scale));
    NSWindowStyleMask style=NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|
                            NSWindowStyleMaskMiniaturizable|NSWindowStyleMaskResizable;
    window=[[NSWindow alloc] initWithContentRect:frame styleMask:style
                                          backing:NSBackingStoreBuffered defer:NO];
    window.contentMinSize=NSMakeSize(300,300.*fro::height/fro::width);
    window.title=@"Frozinha";
    window.releasedWhenClosed=NO;
    window.contentAspectRatio=NSMakeSize(fro::width,fro::height);
    window.backgroundColor=NSColor.blackColor;
    window.appearance=[NSAppearance appearanceNamed:NSAppearanceNameDarkAqua];
    FlowerView* view=[[FlowerView alloc] initWithFrame:frame];
    window.contentView=view;
    [window center];
    [window makeKeyAndOrderFront:nil];
    [window makeFirstResponder:view];
    [NSApp activateIgnoringOtherApps:YES];
    timer=[NSTimer timerWithTimeInterval:1./60 repeats:YES block:^(NSTimer* __unused tick) {
        if (view.playing && (view.window.occlusionState & NSWindowOcclusionStateVisible))
            [view setNeedsDisplay:YES];
    }];
    [NSRunLoop.mainRunLoop addTimer:timer forMode:NSRunLoopCommonModes];
}
- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication *)sender {
    [timer invalidate];
    return YES;
}
@end

int main() {
    @autoreleasepool {
        NSApplication *app=[NSApplication sharedApplication];
        [app setActivationPolicy:NSApplicationActivationPolicyRegular];
        __attribute__((objc_precise_lifetime)) FlowerApp* delegate=[FlowerApp new];
        app.delegate=delegate;
        [app run];
    }
    return 0;
}
