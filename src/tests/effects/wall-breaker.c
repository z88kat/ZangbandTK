/*
 * effects/wall-breaker
 *
 * Zangband's wall_breaker() and the three places that call it (DEC-172,
 * DEC-173).
 *
 * The breaker came in with the Ancient and Foul Curse's case 34 in 3.145.0.
 * Zangband calls it from two other places as well -- a Chaos spell that
 * fails and rolls 16 or 17, and the Tower drawn from Trump's deck -- and both
 * stood in for it with a KILL_WALL sphere of radius 1, which breaks every wall
 * next to you and nothing further away.  The breaker mostly fires a single
 * beam at a grid within four, so it breaks one wall of eight, and it reaches
 * past the grid beside you.
 *
 * The tests read that through two rooms.  A character sealed in a single
 * floor grid can see only the eight walls around them: one beam breaks
 * exactly one, the radius-1 earthquake says so, and 5d3 beams break several.
 * A character in a room of floor two grids deep can be reached by no sphere
 * of radius 1, and every beam ends in the room's walls.
 */

#include "unit-test.h"
#include "test-utils.h"

#include "cave.h"
#include "effects.h"
#include "game-event.h"
#include "game-world.h"
#include "generate.h"
#include "init.h"
#include "mon-make.h"
#include "mon-util.h"
#include "player.h"
#include "player-birth.h"
#include "player-calcs.h"
#include "player-spell.h"
#include "player-util.h"
#include "source.h"
#include "z-util.h"

static void println(const char *str) {
	printf("%s\n", str);
}

/* What was said since the last listen() */
#define HEARD_MAX 64
static char heard[HEARD_MAX][160];
static int heard_n;

static void hear(game_event_type type, game_event_data *data, void *user) {
	if (data->message.msg && heard_n < HEARD_MAX)
		my_strcpy(heard[heard_n++], data->message.msg, sizeof(heard[0]));
}

static void listen(void) {
	heard_n = 0;
}

static bool said(const char *text) {
	int i;

	for (i = 0; i < heard_n; i++)
		if (streq(heard[i], text)) return true;
	return false;
}

/* What the radius-1 earthquake says below the town */
static const char *quake = "The ground shakes! The ceiling caves in!";

int setup_tests(void **state) {
	plog_aux = println;
	set_file_paths();
	if (!init_angband()) return 1;
#ifdef UNIX
	create_needed_dirs();
#endif
	if (!player_make_simple(NULL, "Warrior", "Tester")) {
		cleanup_angband();
		return 1;
	}
	prepare_next_level(player);
	on_new_level();
	event_add_handler(EVENT_MESSAGE, hear, NULL);
	(void) test_seed_rng_reported(suite_name);
	return 0;
}

int teardown_tests(void *state) {
	event_remove_handler(EVENT_MESSAGE, hear, NULL);
	if (cave) wipe_mon_list(cave, player);
	cleanup_angband();
	return 0;
}

#define SIDE 15
#define MID 7

/**
 * A 15 by 15 level at depth 10, permanent at the edge and granite inside,
 * with floor out to `room` grids from the middle in every direction and the
 * character in the middle.  Built once a test; refill() puts the walls back.
 */
static int room_size;

static void refill(void) {
	struct loc grid;

	for (grid.y = 0; grid.y < SIDE; grid.y++) {
		for (grid.x = 0; grid.x < SIDE; grid.x++) {
			int dy = ABS(grid.y - MID), dx = ABS(grid.x - MID);
			bool edge = (grid.y == 0 || grid.x == 0 || grid.y == SIDE - 1
				|| grid.x == SIDE - 1);

			if (edge) {
				square_set_feat(cave, grid, FEAT_PERM);
			} else if (MAX(dy, dx) <= room_size) {
				square_set_feat(cave, grid, FEAT_FLOOR);
			} else {
				square_set_feat(cave, grid, FEAT_GRANITE);
			}
		}
	}
	listen();
}

static void a_room(int room, int lev) {
	if (cave) wipe_mon_list(cave, player);
	character_dungeon = false;
	cave_free(cave);
	if (player->cave) cave_free(player->cave);
	cave = cave_new(SIDE, SIDE);
	room_size = room;
	refill();
	player->depth = 10;
	cave->depth = 10;
	player->cave = cave_new(cave->height, cave->width);
	player->cave->depth = 10;
	player_place(cave, player, loc(MID, MID));
	player->lev = player->max_lev = lev;
	player->mhp = player->chp = 30000;
}

/** How many grids `room_size + 1` from the middle are no longer walls. */
static int broken_at_the_wall(void) {
	struct loc grid;
	int n = 0;

	for (grid.y = 1; grid.y < SIDE - 1; grid.y++) {
		for (grid.x = 1; grid.x < SIDE - 1; grid.x++) {
			int dy = ABS(grid.y - MID), dx = ABS(grid.x - MID);

			if (MAX(dy, dx) == room_size + 1 && square_isfloor(cave, grid))
				n++;
		}
	}
	return n;
}

/** What one go did to a character sealed in, read off the eight walls. */
enum outcome { NOTHING, ONE_BEAM, QUAKE, BEAMS };

static enum outcome what_happened(void) {
	int broken = broken_at_the_wall();

	if (said(quake)) return QUAKE;
	if (broken == 0) return NOTHING;
	return broken == 1 ? ONE_BEAM : BEAMS;
}

/**
 * The breaker is a single beam when 1d(80 + level) comes up under 70: at
 * level 1 that is 69 times in 81.  The rest of the time it is the earthquake
 * seven times in ten and 5d3 beams the other three.  Six hundred goes put one
 * beam at 511 (sd 8.7), the earthquake at 62 (sd 7.6) and the beams at 27
 * (sd 5.1), and the bounds are five standard deviations out.
 */
static int test_the_breaker_is_mostly_one_beam(void *state) {
	int count[4] = { 0 }, i;

	a_room(0, 1);
	for (i = 0; i < 600; i++) {
		refill();
		wall_breaker(player);
		count[what_happened()]++;
	}
	if (count[ONE_BEAM] < 468 || count[ONE_BEAM] > 554)
		printf("one %d quake %d beams %d nothing %d\n", count[ONE_BEAM],
			   count[QUAKE], count[BEAMS], count[NOTHING]);
	require(count[NOTHING] == 0);
	require(count[ONE_BEAM] >= 468 && count[ONE_BEAM] <= 554);
	require(count[QUAKE] >= 24 && count[QUAKE] <= 100);
	require(count[BEAMS] >= 2 && count[BEAMS] <= 53);
	ok;
}

/**
 * At level 50 the single beam is 69 times in 130, so the earthquake and the
 * many beams share nearly half the goes between them.  Six hundred goes put
 * one beam at 318 (sd 12.2), the earthquake at 197 (sd 11.4) and the beams at
 * 85 (sd 8.5).
 */
static int test_the_higher_the_level_the_less_it_is_one_beam(void *state) {
	int count[4] = { 0 }, i;

	a_room(0, 50);
	for (i = 0; i < 600; i++) {
		refill();
		wall_breaker(player);
		count[what_happened()]++;
	}
	if (count[ONE_BEAM] < 257 || count[ONE_BEAM] > 380)
		printf("one %d quake %d beams %d nothing %d\n", count[ONE_BEAM],
			   count[QUAKE], count[BEAMS], count[NOTHING]);
	require(count[NOTHING] == 0);
	require(count[ONE_BEAM] >= 257 && count[ONE_BEAM] <= 380);
	require(count[QUAKE] >= 140 && count[QUAKE] <= 254);
	require(count[BEAMS] >= 42 && count[BEAMS] <= 127);
	ok;
}

/**
 * Standing in a room of floor two grids deep, a beam runs on past its target
 * to the room's walls and breaks one.  A sphere of radius 1 never could.  At
 * level 1 the beams are 89.6 times in a hundred, so 200 goes put the walls
 * broken at 179 (sd 4.3).
 */
static int test_a_beam_reaches_the_walls_of_the_room(void *state) {
	int reached = 0, i;

	a_room(2, 1);
	for (i = 0; i < 200; i++) {
		refill();
		wall_breaker(player);
		if (broken_at_the_wall() > 0) reached++;
	}
	require(reached >= 150);
	ok;
}

/**
 * Shuffle draws the Tower on 52 to 59 (the card at 72 to 79 is the other
 * Tower, the earthquake of radius 5).  Zangband's first Tower is
 * wall_breaker(), so a character sealed in loses one wall of eight most of
 * the time, where the sphere took all eight every time.
 */
static int test_the_tower_is_the_wall_breaker(void *state) {
	int one = 0, eight = 0, die, i;

	a_room(0, 1);
	for (die = 50; die <= 61; die++) {
		bool tower = (die >= 52 && die <= 59);
		char card[8];

		refill();
		strnfmt(card, sizeof(card), "%d", die);
		require(effect_simple(EF_SHUFFLE, source_player(), card, 0, 0, 0, 0,
							  0, NULL));
		eq(said("It's the Tower."), tower);
		player_place(cave, player, loc(MID, MID));
	}

	for (i = 0; i < 200; i++) {
		refill();
		require(effect_simple(EF_SHUFFLE, source_player(), "55", 0, 0, 0, 0,
							  0, NULL));
		require(said("It's the Tower."));
		if (what_happened() == ONE_BEAM) one++;
		if (broken_at_the_wall() == 8) eight++;
	}
	require(one >= 140);
	require(eight < 20);
	ok;
}

/**
 * A Chaos spell that fails rolls into wild magic's table, and 16 and 17 are
 * Zangband's wall_breaker().  15 is the touch that destroys doors and 18 puts
 * what is next to you to sleep, so neither breaks a wall.
 */
static int test_a_miscast_of_16_or_17_is_the_wall_breaker(void *state) {
	int roll, i;

	a_room(0, 1);
	for (roll = 16; roll <= 17; roll++) {
		int one = 0, eight = 0;

		for (i = 0; i < 200; i++) {
			refill();
			wild_magic_band(player, 0, roll);
			if (what_happened() == ONE_BEAM) one++;
			if (broken_at_the_wall() == 8) eight++;
		}
		require(one >= 140);
		require(eight < 20);
	}

	for (i = 0; i < 50; i++) {
		refill();
		wild_magic_band(player, 0, 15);
		require(what_happened() == NOTHING);
		refill();
		wild_magic_band(player, 0, 18);
		require(what_happened() == NOTHING);
	}
	ok;
}

const char *suite_name = "effects/wall-breaker";
struct test tests[] = {
	{ "the-breaker-is-mostly-one-beam", test_the_breaker_is_mostly_one_beam },
	{ "the-higher-the-level-the-less-it-is-one-beam",
		test_the_higher_the_level_the_less_it_is_one_beam },
	{ "a-beam-reaches-the-walls-of-the-room",
		test_a_beam_reaches_the_walls_of_the_room },
	{ "the-tower-is-the-wall-breaker", test_the_tower_is_the_wall_breaker },
	{ "a-miscast-of-16-or-17-is-the-wall-breaker",
		test_a_miscast_of_16_or_17_is_the_wall_breaker },
	{ NULL, NULL }
};
