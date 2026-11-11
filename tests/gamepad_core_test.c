// SPDX-License-Identifier: MIT
// Copyright (c) 2026 otitbridge
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define INSTANCE_DESCRIPTORS
#include "tested_usb_config.h"

struct usb_endpoint { unsigned max_len; uint8_t *opaque; };
struct rv003usb_internal { int unused; };
static uint8_t sent[3], old_state[3], new_state[3];
static unsigned sends, empties, interruptions;
static int interrupt_enabled;
static void check(int ok, const char *message) {
    if (!ok) { fprintf(stderr, "FAIL: %s\n", message); exit(1); }
}
static void usb_send_data(const void *data, uint32_t length, uint32_t poly, uint32_t token) {
    check(length == 3 && poly == 0 && token == 0x4b, "three-byte input packet");
    memcpy(sent, data, 3);
    ++sends;
}
static void usb_send_empty(uint32_t token) { check(token == 0x4b, "empty token"); ++empties; }
static void test_interrupt(void);
#include "tested_gamepad.h"

static void read_in(void) { usb_handle_user_in_request(NULL, NULL, 1, 0x4b, NULL); }
static void test_interrupt(void) {
    if (!interrupt_enabled) return;
    read_in();
    check(memcmp(sent, old_state, 3) == 0 || memcmp(sent, new_state, 3) == 0,
          "ISR must never observe a mixed report");
    struct usb_endpoint e = {0};
    dispatch_report(&e, 0x01a1, 3, 0x0100);
    check(e.max_len == 3 && (memcmp(e.opaque, old_state, 3) == 0 ||
          memcmp(e.opaque, new_state, 3) == 0), "control must never observe a mixed report");
    ++interruptions;
}
static void publish(int x, int y, unsigned buttons) {
    read_in(); memcpy(old_state, sent, 3);
    new_state[0] = (uint8_t)(x == -128 ? -127 : x);
    new_state[1] = (uint8_t)(y == -128 ? -127 : y);
    new_state[2] = (uint8_t)buttons;
    interrupt_enabled = 1;
    uiapgamepad_set((int8_t)x, (int8_t)y, (uint8_t)buttons);
    interrupt_enabled = 0;
    read_in(); check(memcmp(sent, new_state, 3) == 0, "published state / clamped axis");
    const unsigned before = sends;
    for (unsigned i = 0; i < 8; ++i) {
        read_in(); check(memcmp(sent, new_state, 3) == 0, "held report persists across polls");
    }
    check(sends == before + 8, "every poll answered");
}

static void descriptors(void) {
    check(ENDPOINTS == 2 && RV003USB_HID_FEATURES == 1 &&
          RV003USB_USE_REBOOT_FEATURE_REPORT == 0, "gamepad-only stack configuration");
    check(sizeof(device_descriptor) == 18 && device_descriptor[4] == 0 &&
          device_descriptor[7] == 8, "device uses interface classes, EP0 eight bytes");
    check(sizeof(config_descriptor) == (unsigned)(config_descriptor[2] | config_descriptor[3] << 8),
          "configuration total length matches actual bytes");
    check(config_descriptor[4] == 1, "exactly one interface");
    unsigned interfaces = 0, endpoints = 0, hids = 0;
    for (unsigned pos = 0; pos < sizeof(config_descriptor);) {
        const uint8_t *d = config_descriptor + pos;
        check(d[0] >= 2 && pos + d[0] <= sizeof(config_descriptor), "descriptor bounds");
        if (d[1] == 4) {
            check(d[0] == 9 && d[2] == 0 && d[3] == 0 && d[4] == 1 &&
                  d[5] == 3 && d[6] == 0 && d[7] == 0, "HID non-boot interface 0");
            ++interfaces;
        } else if (d[1] == 0x21) {
            check(d[0] == 9 && d[5] == 1 && d[6] == 0x22 &&
                  (unsigned)(d[7] | d[8] << 8) == sizeof(gamepad_hid_desc), "HID report length");
            ++hids;
        } else if (d[1] == 5) {
            check(d[0] == 7 && d[2] == 0x81 && d[3] == 3 && d[4] == 3 && d[5] == 0 && d[6] == 10,
                  "low-speed interrupt IN endpoint matches three-byte report");
            ++endpoints;
        }
        pos += d[0];
    }
    check(interfaces == 1 && endpoints == 1 && hids == 1, "configuration descriptor counts");
    // Interpret HID short items rather than comparing a copy of the descriptor.
    unsigned page = 0, size = 0, count = 0, bits = 0, fields = 0, depth = 0;
    unsigned usages[2] = {0}, nusage = 0, minimum = 0, maximum = 0;
    int logical_min = 0, logical_max = 0;
    for (unsigned pos = 0; pos < sizeof(gamepad_hid_desc);) {
        const unsigned key = gamepad_hid_desc[pos++];
        const unsigned length = (key & 3) == 3 ? 4 : key & 3;
        check(key != 0xfe && pos + length <= sizeof(gamepad_hid_desc), "short item bounds");
        unsigned value = 0;
        for (unsigned i = 0; i < length; ++i) value |= (unsigned)gamepad_hid_desc[pos++] << (8 * i);
        switch (key & 0xfc) {
        case 0x04: page = value; break;
        case 0x08: check(nusage < 2, "local usages count"); usages[nusage++] = value; break;
        case 0x18: minimum = value; break;
        case 0x28: maximum = value; break;
        case 0x14: logical_min = (int8_t)value; break;
        case 0x24: logical_max = (int8_t)value; break;
        case 0x74: size = value; break;
        case 0x94: count = value; break;
        case 0xa0:
            check(depth == 0 && value == 1 && page == 1 && nusage == 1 && usages[0] == 5,
                  "top-level Game Pad Application collection");
            ++depth; nusage = 0; break;
        case 0xc0: check(depth == 1, "balanced collection"); --depth; break;
        case 0x80:
            check(depth == 1 && value == 2, "absolute variable data input");
            if (fields == 0)
                check(page == 1 && nusage == 2 && usages[0] == 0x30 && usages[1] == 0x31 &&
                      size == 8 && count == 2 && logical_min == -127 && logical_max == 127,
                      "signed X/Y axes");
            else
                check(fields == 1 && page == 9 && minimum == 1 && maximum == 8 &&
                      size == 1 && count == 8 && logical_min == 0 && logical_max == 1,
                      "eight independent buttons");
            bits += size * count; ++fields; nusage = 0; break;
        default: check(0, "unexpected HID item, report ID, Output or Feature");
        }
    }
    check(depth == 0 && fields == 2 && bits == 24, "three-byte report without ID");
    unsigned hid = 0, report = 0;
    for (unsigned i = 0; i < DESCRIPTOR_LIST_ENTRIES; ++i) {
        const struct descriptor_list_struct *d = descriptor_list + i;
        if (d->lIndexValue == 0x2100) { check(d->length == 9 && d->addr == config_descriptor + 18, "HID request lookup"); ++hid; }
        if (d->lIndexValue == 0x2200) { check(d->length == sizeof(gamepad_hid_desc) && d->addr == gamepad_hid_desc, "report request lookup"); ++report; }
    }
    check(hid == 1 && report == 1, "both interface descriptor requests available");
}

int main(void) {
    descriptors();
    read_in(); check(sent[0] == 0 && sent[1] == 0 && sent[2] == 0, "power-on neutral");
    for (int x = -128; x <= 127; ++x)
        for (int y = -128; y <= 127; ++y) publish(x, y, (unsigned)(x + y) & 255);
    for (unsigned b = 0; b < 256; ++b) publish(127, -127, b);
    publish(127, 0, 0xff); publish(127, 0, 0x7f); publish(127, 0, 0); publish(0, 0, 0);
    check(interruptions > 100000, "writer interruption coverage");
    publish(-127, 127, 0xa5);
    struct usb_endpoint e = {0};
    for (int len = 0; len <= 16; ++len) {
        dispatch_report(&e, 0x01a1, len, 0x0100);
        check(e.max_len == (unsigned)(len < 3 ? len : 3), "GET_REPORT length clamped");
        if (len) check(memcmp(e.opaque, new_state, e.max_len) == 0, "GET_REPORT bytes");
    }
    dispatch_report(&e, 0x01a1, 65535, 0x0100);
    check(e.max_len == 3, "large request bounded");
    uint8_t expected[3]; memcpy(expected, e.opaque, 3);
    uint8_t *snapshot = e.opaque;
    // No injected ISR here: test that two ordinary loop writes cannot alter EP0.
    uiapgamepad_set(0, 0, 0); uiapgamepad_set(1, 2, 3);
    check(memcmp(snapshot, expected, 3) == 0, "EP0 snapshot survives double-buffer reuse");
    const uint32_t unsupported[] = {0x0101, 0x0200, 0x0300, 0x10100, 0xffff0100};
    for (unsigned i = 0; i < sizeof(unsupported)/sizeof(unsupported[0]); ++i) {
        dispatch_report(&e, 0x01a1, 3, unsupported[i]);
        check(e.opaque == NULL && e.max_len == 0, "unsupported reports do not expose data");
    }
    dispatch_report(&e, 0x0921, 3, 0x0300); read_in();
    check(sent[0] == 1 && sent[1] == 2 && sent[2] == 3, "SET_REPORT leaves input unchanged");
    usb_handle_user_in_request(NULL, NULL, 2, 0x4b, NULL);
    check(empties == 1, "no keyboard/mouse endpoint payload");
    puts("PASS: gamepad descriptors, 65536 axis pairs, 256 button masks, atomic ISR snapshots, holds/releases and GET_REPORT routing");
}
