/*
 * effects/earthquake
 * Test aspects of the earthquake effect.
 */

#include "unit-test.h"
#include "test-utils.h"
#include "cave.h"
#include "effects.h"
#include "game-world.h"
#include "init.h"
#include "mon-make.h"
#include "mon-util.h"
#include "obj-knowledge.h"
#include "obj-make.h"
#include "obj-pile.h"
#include "obj-util.h"
#include "player-birth.h"
#include "player-timed.h"
#include "player-util.h"

int setup_tests(void **state) {
	set_file_paths();
	if (!init_angband()) {
		return 1;
	}
#ifdef UNIX
	create_needed_dirs();
#endif

	if (!player_make_simple(NULL, NULL, "Tester")) {
		cleanup_angband();
		return 1;
	}

	return 0;
}

int teardown_tests(void *state) {
	cleanup_angband();
	return 0;
}

static struct chunk *create_empty_cave(int height, int width) {
	struct chunk *c = cave_new(height, width);
	struct loc grid;

	grid.y = 0;
	for (grid.x = 0; grid.x < width; ++grid.x) {
		square_set_feat(c, grid, FEAT_PERM);
	}
	for (grid.y = 1; grid.y < height - 1; ++grid.y) {
		grid.x = 0;
		square_set_feat(c, grid, FEAT_PERM);
		for (grid.x = 1; grid.x < width - 1; ++grid.x) {
			square_set_feat(c, grid, FEAT_FLOOR);
		}
		grid.x = width - 1;
		square_set_feat(c, grid, FEAT_PERM);
	}
	grid.y = height - 1;
	for (grid.x = 0; grid.x < width; ++grid.x) {
		square_set_feat(c, grid, FEAT_PERM);
	}
	return c;
}

static void setup_player_cave(struct chunk *c, struct player *p) {
	int i;

	p->cave = cave_new(c->height, c->width);
	p->cave->objects = mem_realloc(p->cave->objects, (c->obj_max + 1) *
		sizeof(struct object*));
	p->cave->obj_max = c->obj_max;
	for (i = 0; i <= p->cave->obj_max; ++i) {
		p->cave->objects[i] = NULL;
	}
	p->cave->depth = c->depth;
}

static struct object *setup_object(int tval, int sval, int num) {
	struct object_kind *kind = lookup_kind(tval, sval);
	struct object *obj = NULL;

	if (kind) {
		obj = object_new();
		object_prep(obj, kind, 0, RANDOMISE);
		obj->number = num;
		obj->known = object_new();
		object_set_base_known(player, obj);
		object_touch(player, obj);
	}
	return obj;
}

static void generate_piles(struct chunk *c, struct player *p) {
	const int allowed_tvals[] = { TV_BOOTS, TV_LIGHT, TV_SCROLL };
	struct loc grid;

	for (grid.y = 1; grid.y < c->height - 1; ++grid.y) {
		for (grid.x = 1; grid.x < c->width - 1; ++grid.x) {
			int n = randint1((int) N_ELEMENTS(allowed_tvals)), i;

			for (i = 0; i < n; ++i) {
				struct object *obj =
					setup_object(allowed_tvals[i], 1, 1);
				bool note = false;

				if (obj && !floor_carry(c, grid, obj, &note)) {
					if (obj->known) {
						object_delete(c, p->cave,
							&obj->known);
					}
					object_delete(c, p->cave, &obj);
				}
			}
		}
	}
}

static void orphan_piles(struct chunk *c) {
	struct loc grid;

	for (grid.y = 1; grid.y < c->height - 1; ++grid.y) {
		for (grid.x = 1; grid.x < c->width - 1; ++grid.x) {
			struct object *obj = square_object(c, grid);

			while (obj) {
				struct object *next_obj = obj->next;

				square_delete_object(c, grid, obj, false, false);
				obj = next_obj;
			}
		}
	}
}

static int test_obj_pile_simple(void *state) {
	character_dungeon = false;
	player->depth = 1;
	cave = create_empty_cave(11, 15);
	cave->depth = player->depth;
	setup_player_cave(cave, player);
	player_place(cave, player, loc(cave->width / 2, cave->height / 2));
	character_dungeon = true;
	on_new_level();
	generate_piles(cave, player);
	effect_simple(EF_EARTHQUAKE, source_player(), "0", 0,
		MAX(cave->width / 2, cave->height / 2), 0, 0, 0, NULL);
	/*
	 * This is a way to trigger use after free notices from the address
	 * sanitizer if there is dangling references to the known versions of
	 * objects (for instance, before
	 * https://github.com/angband/angband/issues/5723 was resolved).
	 */
	update_player_object_knowledge(player);
	/*
	 * This is a convenient way to trigger pile integrity checks on every
	 * grid.
	 */
	wiz_light(cave, player, true);
	cave_free(player->cave);
	player->cave = NULL;
	cave_free(cave);
	cave = NULL;
	ok;
}

static int test_obj_pile_orphan(void *state) {
	character_dungeon = false;
	player->depth = 1;
	cave = create_empty_cave(11, 15);
	cave->depth = player->depth;
	setup_player_cave(cave, player);
	player_place(cave, player, loc(cave->width / 2, cave->height / 2));
	character_dungeon = true;
	on_new_level();
	generate_piles(cave, player);
	orphan_piles(cave);
	effect_simple(EF_EARTHQUAKE, source_player(), "0", 0,
		MAX(cave->width / 2, cave->height / 2), 0, 0, 0, NULL);
	/*
	 * This is a way to trigger use after free notices from the address
	 * sanitizer if there is dangling references to the known versions of
	 * objects (for instance, before
	 * https://github.com/angband/angband/issues/5723 was resolved).
	 */
	update_player_object_knowledge(player);
	/*
	 * This is a convenient way to trigger pile integrity checks on every
	 * grid.
	 */
	wiz_light(cave, player, true);
	cave_free(player->cave);
	player->cave = NULL;
	cave_free(cave);
	cave = NULL;
	ok;
}

/*
 * The edge of the quake.  The handler marks the grids it strikes on a map
 * centred on the epicentre, and caps the radius at 15.  Anyone standing on a
 * struck grid looks at the eight around them for somewhere to dodge to, so
 * someone 15 grids out looks at a grid 16 out, and the map has to reach that
 * far.  It used to stop at 15: the look read past the end of the map, which
 * the sanitizer build stops on and an ordinary build reads as whatever is
 * next on the stack.
 *
 * Every roll is fixed at its highest, so every grid within the radius is
 * struck (none passes the 85% skip), and of several safe grids the first
 * found is the one taken: straight on, 16 out, the nearest grid the quake
 * did not strike.
 */

/** The epicentre, with room for 16 grids and a wall in every direction. */
#define QUAKE_SIDE 41
#define QUAKE_MID 20

/** The first race that has to dodge a quake rather than shrug it off. */
static struct monster_race *a_dodger(void) {
	int i;

	for (i = 1; i < z_info->r_max; i++) {
		struct monster_race *race = &r_info[i];

		if (!race->name) continue;
		if (rf_has(race->flags, RF_UNIQUE)) continue;
		if (rf_has(race->flags, RF_NEVER_MOVE)) continue;
		if (rf_has(race->flags, RF_KILL_WALL)) continue;
		if (rf_has(race->flags, RF_PASS_WALL)) continue;
		if (monster_is_aquatic(race)) continue;
		return race;
	}
	return NULL;
}

/** A monster at the grid, with hit points enough to live through a quake. */
static struct monster *put_dodger(struct loc grid) {
	struct monster_group_info info = { 0, 0 };
	struct monster_race *race = a_dodger();
	struct monster *mon;

	if (!race) return NULL;
	if (!place_new_monster(cave, grid, race, false, false, info,
			ORIGIN_DROP_WIZARD)) return NULL;
	mon = square_monster(cave, grid);
	if (mon) mon->hp = mon->maxhp = 10000;
	return mon;
}

static void quake_level(struct loc player_grid) {
	character_dungeon = false;
	player->depth = 1;
	cave = create_empty_cave(QUAKE_SIDE, QUAKE_SIDE);
	cave->depth = player->depth;
	setup_player_cave(cave, player);
	player_place(cave, player, player_grid);
	character_dungeon = true;
	on_new_level();
}

static void unquake_level(void) {
	wipe_mon_list(cave, player);
	cave_free(player->cave);
	player->cave = NULL;
	cave_free(cave);
	cave = NULL;
}

static int test_monster_at_the_edge(void *state) {
	struct loc centre = loc(QUAKE_MID, QUAKE_MID);
	struct monster *mon;
	int midx;

	quake_level(centre);
	mon = put_dodger(loc(QUAKE_MID, QUAKE_MID + 15));
	notnull(mon);
	midx = mon->midx;

	rand_fix(100);
	effect_simple(EF_EARTHQUAKE, source_player(), "0", 0, 15, 0, 0, 0,
		NULL);
	rand_unfix();

	mon = cave_monster(cave, midx);
	require(mon && mon->race);
	require(loc_eq(mon->grid, loc(QUAKE_MID, QUAKE_MID + 16)));
	unquake_level();
	ok;
}

static int test_player_at_the_edge(void *state) {
	struct loc centre = loc(QUAKE_MID, QUAKE_MID);
	struct monster *mon;

	quake_level(loc(QUAKE_MID, QUAKE_MID + 15));
	player->mhp = player->chp = 10000;
	mon = put_dodger(centre);
	notnull(mon);

	rand_fix(100);
	effect_simple(EF_EARTHQUAKE, source_monster(mon->midx), "0", 0, 15, 0,
		0, 0, NULL);
	rand_unfix();

	require(loc_eq(player->grid, loc(QUAKE_MID, QUAKE_MID + 16)));
	player->timed[TMD_STUN] = 0;
	unquake_level();
	ok;
}

const char *suite_name = "effects/earthquake";
struct test tests[] = {
	{ "quake:  object pile simple", test_obj_pile_simple },
	{ "quake:  object pile orphan", test_obj_pile_orphan },
	{ "quake:  a monster at the edge dodges just past it",
		test_monster_at_the_edge },
	{ "quake:  the player at the edge dodges just past it",
		test_player_at_the_edge },
	{ NULL, NULL }
};
