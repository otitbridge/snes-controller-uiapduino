// SPDX-License-Identifier: MIT
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define INSTANCE_DESCRIPTORS
#include "tested_usb_config.h"
struct usb_endpoint { uint32_t count, toggle_in, toggle_out, custom, max_len; uint8_t *opaque; };
struct rv003usb_internal { uint32_t current_endpoint, my_address, setup_request; struct usb_endpoint eps[2]; };
struct usb_urb { uint16_t wRequestTypeLSBRequestMSB; uint32_t lValueLSBIndexMSB; uint16_t wLength; } __attribute__((packed));
static struct { uint32_t CNT; } clock_counter;
#define SysTick (&clock_counter)
static struct rv003usb_internal state;
static uint8_t sent[8], old_report[3], new_report[3];
static uint32_t sent_len, sent_token;
static unsigned sends, naks, stalls, interrupts;
static int inject;
static void check(int ok, const char *message) { if (!ok) { fprintf(stderr, "FAIL: %s\n", message); exit(1); } }
static void usb_send_data(const void *p, uint32_t n, uint32_t poly, uint32_t token) {
    sent_len = n; sent_token = token;
    check(n <= sizeof(sent), "bounded USB response");
    if (poly == 2) { check(n == 0, "handshake has no payload"); naks += token == 0x5a; stalls += token == 0x1e; }
    else { if (n) memcpy(sent, p, n); ++sends; }
}
static void usb_send_empty(uint32_t token) { usb_send_data(NULL, 0, 0, token); }
static void test_interrupt(void);
#include "tested_transport.h"
static void poll_ep(unsigned ep) { uint32_t scratch[4] = {0}; usb_pid_handle_in(0, (uint8_t *)scratch, ep, 0, &state); }
static void ack(void) {
    // Exact two effects of rv003usb.S usb_pid_handle_ack; no invented completion callback.
    struct usb_endpoint *e = &state.eps[state.current_endpoint];
    e->toggle_in ^= 1; ++e->count;
}
static void control(unsigned request, uint32_t value, unsigned length) {
    union { uint32_t align[2]; struct usb_urb urb; } setup = {.urb = {request, value, length}};
    state.current_endpoint = 0; state.setup_request = 1;
    state.eps[0].toggle_out = 0; state.eps[0].toggle_in = 1;
    usb_pid_handle_data(0, (uint8_t *)&setup, 0, 11, &state);
    check(sent_token == 0xd2, "actual C router ACKs SETUP data");
    poll_ep(0);
}
static void configured(void) { control(0x0900, 1, 0); check(sent_len == 0 && sent_token == 0x4b, "SET_CONFIGURATION status"); }
static void expect_data(int x, int y, unsigned b) {
    poll_ep(1); check(sent_len == 3 && sent[0] == (uint8_t)x && sent[1] == (uint8_t)y && sent[2] == b, "expected state");
}
static void expect_nak(void) { poll_ep(1); check(sent_len == 0 && sent_token == 0x5a, "unchanged state NAK"); }
static void test_interrupt(void) {
    if (!inject) return;
    poll_ep(1);
    if (sent_len == 3) {
        check(!memcmp(sent, old_report, 3) || !memcmp(sent, new_report, 3), "atomic published report during setter");
        ack();
    }
    ++interrupts;
}
int main(void) {
    expect_nak(); configured();
    expect_data(0,0,0); check(sent_token == 0xc3, "configuration starts DATA0");
    uiapgamepad_set(127,0,1);
    control(0x01a1,0x0100,3);
    check(sent_len==3 && sent[0]==127 && sent[2]==1, "GET_REPORT sees latest state during pending IN");
    expect_data(0,0,0); check(sent_token == 0xc3, "lost ACK retries original DATA0");
    ack(); expect_data(127,0,1); check(sent_token == 0x4b, "next state DATA1 after ACK"); ack(); expect_nak();
    for (unsigned i=0; i<4000; ++i) { clock_counter.CNT += 480000; expect_nak(); }
    uiapgamepad_set(127,0,0); expect_data(127,0,0); ack(); expect_nak();
    uiapgamepad_set(0,0,0); expect_data(0,0,0); ack(); expect_nak();
    control(0x02a1,0,1); check(sent_len==1 && sent[0]==0, "default idle infinity");
    // 20 ms idle repeats and a retry never consumes newer state.
    control(0x0a21,5u<<8,0);
    control(0x02a1,0,1); check(sent_len==1 && sent[0]==5, "GET_IDLE round trip");
    clock_counter.CNT += 19*48000; expect_nak();
    clock_counter.CNT += 48000; expect_data(0,0,0);
    clock_counter.CNT += 50*48000; expect_data(0,0,0); ack(); expect_nak();
    clock_counter.CNT += 19*48000; expect_nak();
    uiapgamepad_set(1,2,3); expect_data(1,2,3); ack(); expect_nak();
    // Within the last 4 ms, SET_IDLE(0) preserves the current expiry once.
    clock_counter.CNT += 18*48000; control(0x0a21,0,0); expect_nak();
    clock_counter.CNT += 2*48000; expect_data(1,2,3); ack();
    clock_counter.CNT += 100*48000; expect_nak();
    // Counter wrap and all nonzero idle rates, including maximum 1.020 s.
    for (unsigned rate=1; rate<=255; ++rate) {
        clock_counter.CNT = UINT32_MAX - 2*48000; configured();
        expect_data(1,2,3); ack(); expect_nak();
        control(0x0a21,rate<<8,0);
        clock_counter.CNT += rate*GAMEPAD_IDLE_TICKS - 1; expect_nak();
        clock_counter.CNT += 1; expect_data(1,2,3); ack(); expect_nak();
    }
    // Requests must not mutate state on invalid interface, report ID or length.
    const uint32_t invalid[]={1,0x10000,0xffff0000};
    for(unsigned i=0;i<3;++i) {
        control(0x0a21,invalid[i],0); check(sent_token==0x1e, "invalid SET_IDLE stalls");
        control(0x02a1,invalid[i],1); check(sent_token==0x1e, "invalid GET_IDLE stalls");
    }
    control(0x0a21,0,1); check(sent_token==0x1e, "SET_IDLE wrong length stalls");
    control(0x02a1,0,2); check(sent_token==0x1e, "GET_IDLE wrong length stalls");
    control(0x03a1,0,1); check(sent_token==0x1e, "non-boot GET_PROTOCOL stalls");
    control(0x0921,0x0200,0); check(sent_token==0x1e, "unsupported SET_REPORT stalls");
    control(0x01a1,0x0101,3); check(sent_token==0x1e, "invalid GET_REPORT stalls");
    for(unsigned n=1;n<=16;++n) { control(0x01a1,0x0100,n); check(sent_len==(n<3?n:3), "GET_REPORT bounded"); }
    control(0x01a1,0x0100,3); uint8_t copy[3]; memcpy(copy,state.eps[0].opaque,3);
    uiapgamepad_set(4,5,6); uiapgamepad_set(7,8,9);
    check(!memcmp(copy,state.eps[0].opaque,3), "EP0 independent snapshot");
    control(0x0900,0,0); expect_nak(); control(0x0880,0,1); check(sent[0]==0, "unconfigured");
    configured(); control(0x0880,0,1); check(sent[0]==1, "configured"); expect_data(7,8,9); ack(); expect_nak();
    // Sweep state values while injecting ISR reads/ACKs after each setter store.
    for (unsigned i=0;i<65536;++i) {
        memcpy(old_report,gamepad_tx,3);
        new_report[0]=(uint8_t)((int8_t)i==-128?-127:(int8_t)i);
        new_report[1]=(uint8_t)((int8_t)(i>>8)==-128?-127:(int8_t)(i>>8));
        new_report[2]=(uint8_t)(i^(i>>8));
        inject=1; uiapgamepad_set((int8_t)i,(int8_t)(i>>8),new_report[2]); inject=0;
        poll_ep(1); if(sent_len==3) ack(); expect_nak();
        check(!memcmp(gamepad_tx,new_report,3), "latest state delivered");
    }
    check(interrupts>100000 && naks>4000 && stalls>=10 && sends>100, "exercise coverage");
    puts("PASS: actual C routing, ACK retries, NAK hold/release, all 255 idle rates, wrap, control STALL, reconfiguration, 65536 atomic input states");
}
