// SPDX-License-Identifier: MIT
// Copyright (c) 2026 otitbridge
// macOS reader for the experimental gamepad interface only. No HID writes.
#include <CoreFoundation/CoreFoundation.h>
#include <IOKit/hid/IOHIDManager.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static volatile sig_atomic_t stopping;
static unsigned long samples, invalid;
static double started;
static double seconds(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}
static void stop_reader(int number) { (void)number; stopping = 1; }

static void input_report(void* context, IOReturn result, void* sender,
                         IOHIDReportType type, uint32_t report_id,
                         uint8_t* report, CFIndex length) {
    (void)context; (void)sender;
#ifdef UIAP_N64_POWERA_REPORT
    if (result || type != kIOHIDReportTypeInput || report_id || length != 8 ||
        report[2] > 8 || report[7]) {
        ++invalid;
        stopping = 1;
        return;
    }
    ++samples;
    printf("%.6f buttons=%04x hat=%u lx=%u ly=%u rx=%u ry=%u\n",
           seconds() - started, report[0] | (report[1] << 8), report[2],
           report[3], report[4], report[5], report[6]);
#else
    if (result != kIOReturnSuccess || type != kIOHIDReportTypeInput ||
        report_id != 0 || length != 3 ||
#ifdef UIAP_DPAD_REPORT
        (report[0] & 0xf0) || (report[1] & 0xfe))
#else
        report[0] == 0x80 || report[1] == 0x80)
#endif
    {
        ++invalid; stopping = 1;
        fprintf(stderr, "Invalid gamepad report: result=0x%08x id=%u length=%ld\n",
                (unsigned)result, (unsigned)report_id, (long)length);
        return;
    }
    ++samples;
#ifdef UIAP_DPAD_REPORT
    printf("{\"event\":\"sample\",\"seconds\":%.6f,\"dpad\":%d,\"home\":%d,\"buttons\":%u}\n",
#else
    printf("{\"event\":\"sample\",\"seconds\":%.6f,\"x\":%d,\"y\":%d,\"buttons\":%u}\n",
#endif
           seconds() - started, (int)(int8_t)report[0], (int)(int8_t)report[1],
           (unsigned)report[2]);
#endif
}

static void match_number(CFMutableDictionaryRef matching, CFStringRef key, int value) {
    CFNumberRef number = CFNumberCreate(NULL, kCFNumberIntType, &value);
    CFDictionarySetValue(matching, key, number);
    CFRelease(number);
}

int main(int argc, char** argv) {
    char* end = NULL;
    long duration = argc == 2 ? strtol(argv[1], &end, 10) : 0;
    if (argc != 2 || !end || *end || duration < 1 || duration > 600) {
        fprintf(stderr, "Usage: %s <seconds: 1..600>\n", argv[0]);
        return 2;
    }
    setvbuf(stdout, NULL, _IOLBF, 0);
    IOHIDManagerRef manager = IOHIDManagerCreate(NULL, kIOHIDOptionsTypeNone);
    CFMutableDictionaryRef matching = CFDictionaryCreateMutable(
        NULL, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
#ifdef UIAP_N64_POWERA_REPORT
    match_number(matching, CFSTR(kIOHIDVendorIDKey), 0x20d6);
    match_number(matching, CFSTR(kIOHIDProductIDKey), 0xa711);
    CFDictionarySetValue(matching, CFSTR(kIOHIDProductKey), CFSTR("N64 Switch Wired"));
#else
    match_number(matching, CFSTR(kIOHIDVendorIDKey), 0x1209);
    match_number(matching, CFSTR(kIOHIDProductIDKey), 0xD004);
#endif
    match_number(matching, CFSTR(kIOHIDPrimaryUsagePageKey), 1);
    match_number(matching, CFSTR(kIOHIDPrimaryUsageKey), 5);
    IOHIDManagerSetDeviceMatching(manager, matching);
    CFRelease(matching);
    CFSetRef devices = IOHIDManagerCopyDevices(manager);
    CFIndex count = devices ? CFSetGetCount(devices) : 0;
    if (devices) CFRelease(devices);
    if (count != 1) {
        fprintf(stderr, "Expected one UIAPduino Game Pad interface; found %ld\n", (long)count);
        CFRelease(manager);
        return 3;
    }
    IOReturn result = IOHIDManagerOpen(manager, kIOHIDOptionsTypeNone);
    if (result != kIOReturnSuccess) {
        fprintf(stderr, "IOHIDManagerOpen failed: 0x%08x\n", (unsigned)result);
        IOHIDManagerClose(manager, kIOHIDOptionsTypeNone);
        CFRelease(manager);
        return 4;
    }
    signal(SIGINT, stop_reader); signal(SIGTERM, stop_reader);
    started = seconds();
    IOHIDManagerRegisterInputReportCallback(manager, input_report, NULL);
    IOHIDManagerScheduleWithRunLoop(manager, CFRunLoopGetCurrent(), kCFRunLoopDefaultMode);
#ifdef UIAP_N64_POWERA_REPORT
    // EP1 can be idle indefinitely; read one snapshot before waiting for changes.
    CFSetRef opened = IOHIDManagerCopyDevices(manager);
    if (!opened || CFSetGetCount(opened) != 1) return 3;
    const void *device;
    CFSetGetValues(opened, &device);
    uint8_t raw[8];
    CFIndex length = sizeof(raw);
    IOReturn snapshot = IOHIDDeviceGetReport((IOHIDDeviceRef)device,
        kIOHIDReportTypeInput, 0, raw, &length);
    CFRelease(opened);
    if (snapshot || length != 8) {
        fprintf(stderr, "GET_REPORT failed: %08x, length %ld\n", (unsigned)snapshot, (long)length);
        return 5;
    }
    printf("snapshot=");
    for (unsigned i = 0; i < 8; ++i) printf("%02x", raw[i]);
    puts("\nready");
#else
    puts("{\"event\":\"ready\",\"vid\":4617,\"pid\":53252,\"usage_page\":1,\"usage\":5}");
#endif
    while (!stopping && seconds() - started < (double)duration)
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, 0.25, false);
    IOHIDManagerUnscheduleFromRunLoop(manager, CFRunLoopGetCurrent(), kCFRunLoopDefaultMode);
    IOHIDManagerClose(manager, kIOHIDOptionsTypeNone);
    CFRelease(manager);
    printf("{\"event\":\"finished\",\"samples\":%lu,\"invalid\":%lu}\n", samples, invalid);
    return samples && !invalid ? 0 : 5;
}
