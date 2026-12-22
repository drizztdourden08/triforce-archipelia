/* Archipelia host logic test: the fixtures its parts share (a fake game, a fake clock) and each part's tests. */
#ifndef HOST_LOGIC_TEST_H
#define HOST_LOGIC_TEST_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "fake_gamedata.h"
#include "ap_names.h"
#include "ap_session.h"

#define S_NS 1000000000LL
#define CHECK(c) do { if (!(c)) { printf("FAIL line %s:%d: %s\n", __FILE__, __LINE__, #c); failed++; } } while (0)

#define KEY "0123456789ab"
#define REC "aaaaaaaaaaaa"
#define REC2 "bbbbbbbbbbbb"

extern int failed;
extern FakeGame game;
extern ApGameData gd;
extern ApSession ses;
extern int64_t now;
extern char up[65536];

const char *drain(void);   /* everything queued up since the last drain, as text */
int has(const char *text);
int count(const char *text);
void send_line(const char *line);
void tick(int64_t seconds_ms);
void begin(int seed_flag);

void test_state(void);
void test_locations(void);
void test_int_flag_location(void);
void test_goal(void);
void test_deliver(void);
void test_deliver_retry_and_aside(void);
void test_deliver_cut_off(void);
void test_deliver_waits_for_event(void);
void test_owed(void);
void test_deathlink(void);
void test_link_save(void);
void test_new_game_auto_link(void);
void test_roomfile(void);
void test_crashes(void);
void test_modswitch(void);

#endif
