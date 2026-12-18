#import <Cocoa/Cocoa.h>
#include "bouquet.hpp"
#include <chrono>

using Clock=std::chrono::steady_clock;

@interface FlowerView : NSView
- (void)restart;
@end

@implementation FlowerView {
    fro::Bouquet bouquet;
    Clock::time_point start;
}
- (BOOL)acceptsFirstResponder { return YES; }
- (BOOL)isOpaque { return YES; }
- (BOOL)acceptsFirstMouse:(NSEvent *)event { return YES; }
- (void)restart {
    start=Clock::now();
    [self setNeedsDisplay:YES];
}
- (void)mouseDown:(NSEvent *)event { [self restart]; }
- (void)keyDown:(NSEvent *)event {
    if (event.isARepeat) return;
    if (event.keyCode==53) [NSApp terminate:nil];
    else if (event.keyCode==49) [self restart];
    else [super keyDown:event];
}
- (void)drawRect:(NSRect)dirtyRect {
    const double seconds=std::chrono::duration<double>(Clock::now()-start).count();
    const auto* data=bouquet.draw(seconds);
    auto provider=CGDataProviderCreateWithData(nullptr,data,fro::width*fro::height*4,nullptr);
    auto space=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    auto format=CGBitmapInfo(kCGBitmapByteOrder32Little)|CGBitmapInfo(kCGImageAlphaNoneSkipFirst);
    auto image=CGImageCreate(fro::width,fro::height,8,32,4*fro::width,space,format,
                             provider,nullptr,true,kCGRenderingIntentDefault);
    CGContextRef cg=NSGraphicsContext.currentContext.CGContext;
    NSRect bounds=self.bounds;
    CGFloat scale=MIN(bounds.size.width/fro::width,bounds.size.height/fro::height);
    CGFloat w=fro::width*scale,h=fro::height*scale;
    CGContextSetRGBFillColor(cg,6./255,5./255,10./255,1);
    CGContextFillRect(cg,bounds);
    CGContextSetInterpolationQuality(cg,kCGInterpolationHigh);
    CGContextDrawImage(cg,CGRectMake(NSMidX(bounds)-w/2,NSMidY(bounds)-h/2,w,h),image);
    CGImageRelease(image);
    CGColorSpaceRelease(space);
    CGDataProviderRelease(provider);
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
    window.title=@"Frozinha";
    window.releasedWhenClosed=NO;
    window.contentAspectRatio=NSMakeSize(fro::width,fro::height);
    window.backgroundColor=NSColor.blackColor;
    window.appearance=[NSAppearance appearanceNamed:NSAppearanceNameDarkAqua];
    FlowerView* view=[[FlowerView alloc] initWithFrame:frame];
    window.contentView=view;
    [window center];
    [view restart];
    [window makeKeyAndOrderFront:nil];
    [window makeFirstResponder:view];
    [NSApp activateIgnoringOtherApps:YES];
    timer=[NSTimer timerWithTimeInterval:1./60 repeats:YES block:^(NSTimer* __unused tick) {
        if (view.window.occlusionState & NSWindowOcclusionStateVisible)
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
