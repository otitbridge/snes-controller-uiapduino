// Read-only macOS discovery diagnostic. No HID writes or input capture.
#import <AppKit/AppKit.h>
#import <GameController/GameController.h>
#import <IOKit/hid/IOHIDManager.h>

static void snapshot(NSString *event, IOHIDManagerRef manager) {
    CFSetRef devices = IOHIDManagerCopyDevices(manager);
    NSMutableArray *controllers = [NSMutableArray array];
    for (GCController *controller in GCController.controllers) {
        [controllers addObject:@{
            @"vendor_name": controller.vendorName ?: @"",
            @"product_category": controller.productCategory,
            @"extended_profile": @(controller.extendedGamepad != nil),
            @"micro_profile": @(controller.microGamepad != nil),
            @"buttons": [controller.physicalInputProfile.buttons.allKeys sortedArrayUsingSelector:@selector(compare:)],
            @"axes": [controller.physicalInputProfile.axes.allKeys sortedArrayUsingSelector:@selector(compare:)],
            @"dpads": [controller.physicalInputProfile.dpads.allKeys sortedArrayUsingSelector:@selector(compare:)]
        }];
    }
    NSDictionary *record = @{
        @"event": event,
        @"application_active": @(NSApp.active),
        @"target_iohid_count": @(devices ? CFSetGetCount(devices) : 0),
        @"gc_controllers": controllers
    };
    NSData *json = [NSJSONSerialization dataWithJSONObject:record options:NSJSONWritingSortedKeys error:NULL];
    puts([[NSString alloc] initWithData:json encoding:NSUTF8StringEncoding].UTF8String);
    fflush(stdout);
    if (devices) CFRelease(devices);
}

int main(void) {
    @autoreleasepool {
        [NSApplication sharedApplication];
        [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
        IOHIDManagerRef manager = IOHIDManagerCreate(kCFAllocatorDefault, kIOHIDOptionsTypeNone);
        IOHIDManagerSetDeviceMatching(manager, (__bridge CFDictionaryRef)@{
            @kIOHIDVendorIDKey: @0x1209, @kIOHIDProductIDKey: @0xD004,
            @kIOHIDPrimaryUsagePageKey: @1, @kIOHIDPrimaryUsageKey: @5
        });
        // Enumeration only: intentionally do not open/seize the HID device.
        IOHIDManagerScheduleWithRunLoop(manager, CFRunLoopGetMain(), kCFRunLoopDefaultMode);
        NSWindow *window = [[NSWindow alloc] initWithContentRect:NSMakeRect(0, 0, 480, 100)
            styleMask:NSWindowStyleMaskTitled backing:NSBackingStoreBuffered defer:NO];
        window.title = @"UIAPduino GameController discovery (10 seconds)";
        [window center];
        [window makeKeyAndOrderFront:nil];
        [NSApp activate];
        NSMutableArray *observers = [NSMutableArray array];
        for (NSNotificationName name in @[GCControllerDidConnectNotification, GCControllerDidDisconnectNotification]) {
            id token = [NSNotificationCenter.defaultCenter addObserverForName:name object:nil queue:NSOperationQueue.mainQueue
                usingBlock:^(NSNotification *note) { snapshot(note.name, manager); }];
            [observers addObject:token];
        }
        // Poll in the main application event loop to allow asynchronous discovery.
        __block int elapsed = 0;
        [NSTimer scheduledTimerWithTimeInterval:1 repeats:YES block:^(NSTimer *timer) {
            snapshot(@"poll", manager);
            if (++elapsed == 10) {
                [timer invalidate];
                [NSApp stop:nil];
                [NSApp postEvent:[NSEvent otherEventWithType:NSEventTypeApplicationDefined
                    location:NSZeroPoint modifierFlags:0 timestamp:0 windowNumber:0 context:nil
                    subtype:0 data1:0 data2:0] atStart:YES];
            }
        }];
        [NSApp run];
        for (id token in observers) [NSNotificationCenter.defaultCenter removeObserver:token];
        IOHIDManagerUnscheduleFromRunLoop(manager, CFRunLoopGetMain(), kCFRunLoopDefaultMode);
        CFRelease(manager);
    }
    return 0;
}
