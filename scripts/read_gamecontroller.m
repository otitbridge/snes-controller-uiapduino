// SPDX-License-Identifier: MIT
// Read-only input recorder for the UIAPduino Gamepad Probe only.
#import <AppKit/AppKit.h>
#import <GameController/GameController.h>
#include <signal.h>
#include <unistd.h>
static volatile sig_atomic_t stopping;
static double started;
static void stop_recording(int signo) { (void)signo; stopping = 1; }
static NSDictionary *input_state(GCController *controller) {
    NSMutableDictionary *buttons = [NSMutableDictionary dictionary];
    NSMutableDictionary *axes = [NSMutableDictionary dictionary];
    GCPhysicalInputProfile *profile = controller.physicalInputProfile;
    for (NSString *key in profile.buttons) {
        GCControllerButtonInput *button = profile.buttons[key];
        buttons[key] = @{@"value": @(button.value), @"pressed": @(button.pressed)};
    }
    for (NSString *key in profile.axes) axes[key] = @(profile.axes[key].value);
    return @{@"buttons": buttons, @"axes": axes};
}
static void emit(NSString *event, GCController *controller) {
    NSDictionary *state = input_state(controller);
    NSDictionary *record = @{@"event": event,
        @"seconds": @(NSProcessInfo.processInfo.systemUptime - started),
        @"pid": @(getpid()), @"application_active": @(NSApp.active),
        @"background_monitoring": @(GCController.shouldMonitorBackgroundEvents),
        @"connected": @(controller != nil), @"buttons": state[@"buttons"], @"axes": state[@"axes"]};
    NSData *data = [NSJSONSerialization dataWithJSONObject:record options:NSJSONWritingSortedKeys error:NULL];
    puts([[NSString alloc] initWithData:data encoding:NSUTF8StringEncoding].UTF8String);
    fflush(stdout);
}
int main(void) {
    @autoreleasepool {
        signal(SIGTERM, stop_recording); signal(SIGINT, stop_recording);
        started = NSProcessInfo.processInfo.systemUptime;
        [NSApplication sharedApplication];
        [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
        // Process-local diagnostic setting, to retain events while the user replies.
        GCController.shouldMonitorBackgroundEvents = YES;
        NSWindow *window = [[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,520,100)
            styleMask:NSWindowStyleMaskTitled backing:NSBackingStoreBuffered defer:NO];
        window.title = @"UIAPduino input recording (up to 10 minutes)";
        [window center]; [window makeKeyAndOrderFront:nil]; [NSApp activate];
        __block GCController *target = nil;
        __block unsigned ticks = 0;
        __block NSDictionary *lastState = nil;
        emit(@"started", nil);
        [NSTimer scheduledTimerWithTimeInterval:0.1 repeats:YES block:^(NSTimer *timer) {
            NSMutableArray<GCController *> *matches = [NSMutableArray array];
            for (GCController *c in GCController.controllers)
                if ([c.vendorName isEqualToString:@"UIAPduino Gamepad Probe"]) [matches addObject:c];
            if (matches.count > 1) { emit(@"ambiguous_targets", nil); stopping=1; }
            GCController *found = matches.count == 1 ? matches[0] : nil;
            if (target != found) {
                target.physicalInputProfile.valueDidChangeHandler = nil;
                target = found;
                if (target) {
                    __weak GCController *weakTarget = target;
                    target.physicalInputProfile.valueDidChangeHandler = ^(GCPhysicalInputProfile *p, GCControllerElement *e) {
                        (void)p; (void)e;
                        dispatch_async(dispatch_get_main_queue(), ^{
                            GCController *c = weakTarget;
                            if (c) emit(@"change", c);
                        });
                    };
                }
                emit(target ? @"connected" : @"disconnected", target);
            }
            NSDictionary *currentState = input_state(target);
            if (target && ![currentState isEqual:lastState]) emit(@"sample_change", target);
            lastState = currentState;
            if (++ticks % 50 == 0) emit(@"heartbeat", target);
            if (stopping || NSProcessInfo.processInfo.systemUptime - started >= 600) {
                target.physicalInputProfile.valueDidChangeHandler = nil;
                emit(@"finished", target); [timer invalidate]; [NSApp stop:nil];
                [NSApp postEvent:[NSEvent otherEventWithType:NSEventTypeApplicationDefined
                    location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:0 context:nil
                    subtype:0 data1:0 data2:0] atStart:YES];
            }
        }];
        [NSApp run];
    }
    return 0;
}
