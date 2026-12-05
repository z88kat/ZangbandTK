/* game/scroll
 *
 * A scroll of the wilderness window keeps its monsters (ZangbandTK, DEC-177).
 *
 * The surface is a window onto the world, 144 grids square, and it is rebuilt
 * whenever the player walks near its edge -- about every forty steps.  It used
 * to come back with a fresh population: every monster in sight was replaced at
 * once, so the wolf you were fighting vanished in mid-swing and something else
 * stood where it had been.  WLD-04b had ruled that ordinary monsters are
 * scenery whose re-rolling looks like wandering off, which is fair of the ones
 * left behind and plainly untrue of the one at your elbow.
 *
 * Now the monsters standing in country the old and new windows share are
 * lifted off the old surface and set down on the new one, on the same world
 * grid, as they were.  The tests here walk the player to the window's edge and
 * let the real path rebuild it, then look for each monster where it stood.
 *
 * As with game/carry, whose bookkeeping this borrows, every test also asks
 * cave_check_integrity(): a monster moved between chunks owns an index, a
 * group, a grid and its held objects' list slots, and a mistake in any of them
 * shows up levels later as something else.
 */

#include "unit-test.h"
#include "test-utils.h"

#include "cave.h"
#include "game-world.h"
#include "generate.h"
#include "init.h"
#include "mon-group.h"
#include "mon-make.h"
#include "mon-predicate.h"
#include "mon-timed.h"
#include "mon-util.h"
#include "monster.h"
#include "obj-make.h"
#include "obj-pile.h"
#include "obj-tval.h"
#include "obj-util.h"
#include "player-birth.h"
#include "player-calcs.h"
#include "player-util.h"
#include "project.h"
#include "target.h"
#include "wild.h"

static void println(const char *str) {
	printf("%s\n", str);
}

int setup_tests(void **state) {
	plog_aux = println;
	set_file_paths();
	if (!init_angband()) return 1;
	(void) test_seed_rng_reported(suite_name);
	if (!player_make_simple(NULL, "Warrior", "Tester")) return 1;

	/* Pets roll to leave at a level change (DEC-68); see game/carry */
	z_info->pet_leave_chance = 0;

	prepare_next_level(player);
	on_new_level();
	*state = NULL;
	return 0;
}

int teardown_tests(void *state) {
	if (cave) wipe_mon_list(cave, player);
	cleanup_angband();
	return 0;
}

/** Where in the world a grid of the live surface is. */
static struct loc world_of(struct loc grid) {
	return loc(grid.x + player->wild_offset.x, grid.y + player->wild_offset.y);
}

/** Where on the live surface a world grid is. */
static struct loc local_of(struct loc world) {
	return loc(world.x - player->wild_offset.x, world.y - player->wild_offset.y);
}

/** Whether a world grid lies inside a window's border ring. */
static bool inside(struct loc world, struct loc origin) {
	return world.x > origin.x && world.x < origin.x + cave->width - 1
		&& world.y > origin.y && world.y < origin.y + cave->height - 1;
}

/**
 * A grid a monster could be put on: unoccupied, harmless, walkable, and able
 * to hold a mimic's disguise.
 *
 * Not square_isempty(), which wants floor: the country is mostly grass and
 * trees, and a strip of it with no floor at all is common enough that a test
 * looking for one there failed about one run in thirty.
 */
static bool usable(struct loc grid) {
	return square_in_bounds_fully(cave, grid)
		&& !square_monster(cave, grid) && !square_isplayer(cave, grid)
		&& !square_object(cave, grid) && square_ispassable(cave, grid)
		&& square_isobjectholding(cave, grid)
		&& !square_isdamaging(cave, grid)
		&& square_is_monster_walkable(cave, grid);
}

/**
 * An open grid near `from` that the current window and the next one (starting
 * at `next`) both have inside them: country a scroll carries its monsters over.
 */
static bool shared_grid_near(struct loc from, struct loc next, struct loc *out) {
	int radius;

	for (radius = 1; radius <= 12; radius++) {
		int dx, dy;

		for (dy = -radius; dy <= radius; dy++)
			for (dx = -radius; dx <= radius; dx++) {
				struct loc grid = loc(from.x + dx, from.y + dy);

				if (ABS(dx) != radius && ABS(dy) != radius) continue;
				if (!usable(grid)) continue;
				if (!inside(world_of(grid), next)) continue;

				*out = grid;
				return true;
			}
	}

	return false;
}

/**
 * A shared grid the player can target, standing somewhere the window will
 * still scroll from.
 *
 * Next to them is not enough in the country: the player can be standing in a
 * gap with walls all round and the open ground beyond them, and then
 * target_set_monster() refuses everything.  That was one run in thirty.  So the
 * player may take a few steps first, to somewhere with a clear line.
 */
static bool targetable_grid_near(struct loc *next, struct loc *out) {
	struct loc from = player->grid;
	int radius;

	for (radius = 0; radius <= 4; radius++) {
		int dx, dy;

		for (dy = -radius; dy <= radius; dy++)
			for (dx = -radius; dx <= radius; dx++) {
				struct loc stand = loc(from.x + dx, from.y + dy);
				struct loc grid;

				if (ABS(dx) != radius && ABS(dy) != radius) continue;
				if (radius && (!usable(stand) || !square_isempty(cave, stand)))
					continue;
				if (!loc_eq(wild_window_for(wild, world_of(stand)), *next))
					continue;

				for (grid.y = stand.y - 6; grid.y <= stand.y + 6; grid.y++)
					for (grid.x = stand.x - 6; grid.x <= stand.x + 6;
						 grid.x++) {
						if (loc_eq(grid, stand)) continue;
						if (!usable(grid)) continue;
						if (!inside(world_of(grid), *next)) continue;
						if (!projectable(cave, stand, grid, PROJECT_NONE))
							continue;

						if (radius) {
							monster_swap(player->grid, stand);
							player_handle_post_move(player, false, true);
						}
						*out = grid;
						return true;
					}
			}
	}

	return false;
}

/** An open grid on the current window that the next one will not have. */
static bool dropped_grid(struct loc next, struct loc *out) {
	struct loc grid;

	for (grid.y = 1; grid.y < cave->height - 1; grid.y++)
		for (grid.x = 1; grid.x < cave->width - 1; grid.x++) {
			struct loc world = world_of(grid);

			if (!usable(grid)) continue;
			if (world.x >= next.x && world.x < next.x + cave->width &&
					world.y >= next.y && world.y < next.y + cave->height)
				continue;

			*out = grid;
			return true;
		}

	return false;
}

/**
 * Walk the player to somewhere the window will scroll from, and say where the
 * new window will start.
 *
 * Tries each edge in turn, because the player keeps moving as the suite runs
 * and may be up against the edge of the world, where the window cannot follow.
 * The player is put there with monster_swap() and player_handle_post_move(),
 * the way a step puts them anywhere, so the world position is the game's own.
 */
static bool arrange_a_scroll(struct loc *next) {
	struct loc aims[4];
	int i;

	aims[0] = loc(cave->width - 24, player->grid.y);
	aims[1] = loc(23, player->grid.y);
	aims[2] = loc(player->grid.x, cave->height - 24);
	aims[3] = loc(player->grid.x, 23);

	for (i = 0; i < 4; i++) {
		int radius;

		for (radius = 0; radius <= 8; radius++) {
			int dx, dy;

			for (dy = -radius; dy <= radius; dy++)
				for (dx = -radius; dx <= radius; dx++) {
					struct loc grid = loc(aims[i].x + dx, aims[i].y + dy);
					struct loc there;

					/*
					 * Floor for the player: a pet that has to catch up is
					 * put down on empty floor near them (place_carried_pets()),
					 * and in the middle of a wood there may be none.
					 */
					if (ABS(dx) != radius && ABS(dy) != radius) continue;
					if (!usable(grid) || !square_isempty(cave, grid)) continue;

					there = wild_window_for(wild, world_of(grid));
					if (loc_eq(there, player->wild_offset)) continue;

					monster_swap(player->grid, grid);
					player_handle_post_move(player, false, true);
					*next = wild_window_for(wild, player->wild_grid);
					return !loc_eq(*next, player->wild_offset);
				}
		}
	}

	return false;
}

/**
 * Rebuild the window the way the game does when the player nears its edge
 * (player_handle_post_move() asks for it, run_game_loop() does it).
 */
static void scroll(void) {
	player->upkeep->generate_level = true;
	player->upkeep->scroll_world = true;
	prepare_next_level(player);
	on_new_level();
	player->upkeep->generate_level = false;
	player->upkeep->scroll_world = false;
}

/** Put one monster of that race on that grid, on its own. */
static struct monster *put(const char *name, struct loc grid, uint8_t origin) {
	struct monster_group_info info = { 0, 0 };
	struct monster_race *race = lookup_monster(name);

	if (!race) return NULL;
	if (!place_new_monster(cave, grid, race, false, false, info, origin))
		return NULL;
	return square_monster(cave, grid);
}

/** Give `mon` an apple, listed the way monster_carry() lists one. */
static struct object *hand_it_an_apple(struct monster *mon) {
	int tval = tval_find_idx("food");
	struct object *obj = object_new();

	object_prep(obj, lookup_kind(tval, lookup_sval(tval, "Apple")), 0,
				MINIMISE);
	obj->number = 1;
	obj->grid = loc(0, 0);
	obj->held_m_idx = mon->midx;
	list_object(cave, obj);
	if (obj->known) {
		obj->known->oidx = obj->oidx;
		player->cave->objects[obj->oidx] = obj->known;
	}
	pile_insert(&mon->held_obj, obj);

	return obj;
}

/** How many monsters stand on the surface. */
static int count_monsters(void) {
	int i, n = 0;

	for (i = 1; i < cave_monster_max(cave); i++)
		if (cave_monster(cave, i)->race) n++;

	return n;
}

/**
 * A monster you hurt is still there, still hurt, after a scroll.
 *
 * The defect as reported: the rebuilt window brought a fresh population, so
 * the monster you were fighting was simply replaced.  Its hit points and its
 * fear are asserted as well as its race, because a re-rolled monster of the
 * same race on the same grid would otherwise pass.
 */
static int test_a_hurt_monster_stays_where_it_stood(void *state) {
	char why[120];
	struct loc next, grid, world;
	struct monster *mon;

	require(arrange_a_scroll(&next));
	require(shared_grid_near(player->grid, next, &grid));
	mon = put("rock lizard", grid, 0);
	require(mon);
	mon->maxhp = 30;
	mon->hp = 11;
	mon->m_timed[MON_TMD_FEAR] = 7;
	world = world_of(grid);

	scroll();

	/* The window did move, and the monster's ground is in both */
	eq(player->wild_offset.x, next.x);
	eq(player->wild_offset.y, next.y);

	mon = square_monster(cave, local_of(world));
	require(mon);
	ptreq(mon->race, lookup_monster("rock lizard"));
	eq(mon->hp, 11);
	eq(mon->maxhp, 30);
	eq(mon->m_timed[MON_TMD_FEAR], 7);
	eq(cave_check_integrity(cave, player->cave, why, sizeof(why)), 0);

	ok;
}

/**
 * A group comes back as the same group, led by the same monster.
 *
 * The members are asserted in their old role as well as their old group:
 * the zero role is MON_GROUP_LEADER, so a carry that wiped the group
 * information and only put the index back would turn a pack into four leaders.
 */
static int test_a_group_lands_as_a_group(void *state) {
	char why[120];
	struct loc next, grid, world[4];
	struct monster *leader, *mon;
	struct monster_group *group;
	struct mon_group_list_entry *entry;
	struct monster_group_info info;
	int i, members = 0, index;

	require(arrange_a_scroll(&next));
	require(shared_grid_near(player->grid, next, &grid));
	leader = put("wild dog", grid, 0);
	require(leader);
	world[0] = world_of(grid);

	info.index = leader->group_info[PRIMARY_GROUP].index;
	info.role = MON_GROUP_MEMBER;
	for (i = 1; i < 4; i++) {
		require(shared_grid_near(grid, next, &grid));
		require(place_new_monster(cave, grid, lookup_monster("wild dog"),
								  false, false, info, 0));
		world[i] = world_of(grid);
	}

	scroll();

	leader = square_monster(cave, local_of(world[0]));
	require(leader);
	eq(leader->group_info[PRIMARY_GROUP].role, MON_GROUP_LEADER);
	index = leader->group_info[PRIMARY_GROUP].index;
	group = monster_group_by_index(cave, index);
	require(group);
	eq(group->leader, leader->midx);

	for (i = 1; i < 4; i++) {
		mon = square_monster(cave, local_of(world[i]));
		require(mon);
		ptreq(mon->race, lookup_monster("wild dog"));
		eq(mon->group_info[PRIMARY_GROUP].index, index);
		eq(mon->group_info[PRIMARY_GROUP].role, MON_GROUP_MEMBER);
	}

	for (entry = group->member_list; entry; entry = entry->next) members++;
	eq(members, 4);
	eq(cave_check_integrity(cave, player->cave, why, sizeof(why)), 0);

	ok;
}

/**
 * The target, and the health bar, stay on the monster they were on.
 *
 * Both are kept as a monster index, and the index changes when the monster
 * moves to the new chunk; left alone they would name whatever took the slot.
 */
static int test_the_target_and_health_bar_follow_it(void *state) {
	char why[120];
	struct loc next, grid, world;
	struct monster *mon;

	require(arrange_a_scroll(&next));
	require(targetable_grid_near(&next, &grid));
	mon = put("rock lizard", grid, 0);
	require(mon);
	mflag_on(mon->mflag, MFLAG_VISIBLE);
	require(target_set_monster(mon));
	health_track(player->upkeep, mon);
	world = world_of(grid);

	scroll();

	mon = square_monster(cave, local_of(world));
	require(mon);
	ptreq(target_get_monster(), mon);
	ptreq(player->upkeep->health_who, mon);
	eq(cave_check_integrity(cave, player->cave, why, sizeof(why)), 0);

	target_set_monster(NULL);
	health_track(player->upkeep, NULL);

	ok;
}

/**
 * A scroll does not cost the player a pet.
 *
 * Two ways it used to.  A pet standing in the shared country was gathered up
 * with the rest and put down at the player's heels, which is not where it was;
 * and every pet got the one-in-twenty roll to leave (DEC-68) that belongs to a
 * level change, every forty steps.  The leave chance is turned all the way up
 * here, so that any roll at all loses the pet.
 */
static int test_a_scroll_costs_no_pets(void *state) {
	char why[120];
	struct loc next, near, far, world;
	struct monster *mon;
	uint16_t chance = z_info->pet_leave_chance;
	int i, pets = 0;

	require(arrange_a_scroll(&next));
	require(shared_grid_near(player->grid, next, &near));
	mon = put("wild dog", near, 0);
	require(mon);
	monster_set_allegiance(mon, MON_ALLEGIANCE_PET);
	world = world_of(near);

	require(dropped_grid(next, &far));
	mon = put("wild dog", far, 0);
	require(mon);
	monster_set_allegiance(mon, MON_ALLEGIANCE_PET);

	z_info->pet_leave_chance = 100;
	scroll();
	z_info->pet_leave_chance = chance;

	/* The near one where it stood */
	mon = square_monster(cave, local_of(world));
	require(mon);
	require(monster_is_pet(mon));

	/* The far one caught up, as a pet does */
	for (i = 1; i < cave_monster_max(cave); i++)
		if (cave_monster(cave, i)->race && monster_is_pet(cave_monster(cave, i)))
			pets++;
	eq(pets, 2);
	eq(cave_check_integrity(cave, player->cave, why, sizeof(why)), 0);

	/* They are not this suite's business beyond here */
	for (i = 1; i < cave_monster_max(cave); i++)
		if (cave_monster(cave, i)->race && monster_is_pet(cave_monster(cave, i)))
			delete_monster_idx(cave, i);

	ok;
}

/**
 * What a monster carries comes with it, listed in the new chunk.
 */
static int test_what_it_carries_comes_with_it(void *state) {
	char why[120];
	struct loc next, grid, world;
	struct monster *mon;
	struct object *obj;

	require(arrange_a_scroll(&next));
	require(shared_grid_near(player->grid, next, &grid));
	mon = put("rock lizard", grid, 0);
	require(mon);
	hand_it_an_apple(mon);
	world = world_of(grid);

	scroll();

	mon = square_monster(cave, local_of(world));
	require(mon);
	obj = mon->held_obj;
	require(obj);
	null(obj->next);
	ptreq(obj->kind, lookup_kind(tval_find_idx("food"),
								 lookup_sval(tval_find_idx("food"), "Apple")));
	eq(obj->held_m_idx, mon->midx);
	ptreq(cave->objects[obj->oidx], obj);
	eq(cave_check_integrity(cave, player->cave, why, sizeof(why)), 0);

	ok;
}

/**
 * A mimic comes back in the same disguise, and only one of it.
 *
 * The disguise is an object on the floor and belongs to the old chunk; the
 * mimic carries a copy and puts it down.  Asserted on the kind, so it is the
 * same potion, and on the pile, so the old one did not come too.
 */
static int test_a_mimic_keeps_its_disguise(void *state) {
	char why[120];
	struct loc next, grid, world;
	struct monster *mon;
	struct object *obj;
	const struct object_kind *kind;
	int n = 0;

	require(arrange_a_scroll(&next));
	require(shared_grid_near(player->grid, next, &grid));
	mon = put("potion mimic", grid, ORIGIN_DROP);
	require(mon);
	require(mon->mimicked_obj);
	require(monster_is_camouflaged(mon));
	kind = mon->mimicked_obj->kind;
	world = world_of(grid);

	scroll();

	grid = local_of(world);
	mon = square_monster(cave, grid);
	require(mon);
	require(monster_is_camouflaged(mon));
	require(mon->mimicked_obj);
	ptreq(mon->mimicked_obj->kind, kind);
	eq(mon->mimicked_obj->mimicking_m_idx, mon->midx);
	for (obj = square_object(cave, grid); obj; obj = obj->next) n++;
	eq(n, 1);
	ptreq(square_object(cave, grid), mon->mimicked_obj);
	eq(cave_check_integrity(cave, player->cave, why, sizeof(why)), 0);

	ok;
}

/**
 * A mimic the scroll leaves behind does not leave a free potion in the world.
 *
 * Everything lying on the old surface is taken into the world's memory
 * (WLD-04), and the disguise lies on the floor like anything else.  Taken, it
 * came back on the next visit as a real potion with nobody pretending to be
 * it: a free item for walking away from a monster you never saw.
 */
static int test_a_dropped_mimic_leaves_no_potion(void *state) {
	struct loc next, grid, world;
	struct monster *mon;
	struct wild_relic *relic;

	require(arrange_a_scroll(&next));
	require(dropped_grid(next, &grid));
	mon = put("potion mimic", grid, ORIGIN_DROP);
	require(mon);
	require(mon->mimicked_obj);
	world = world_of(grid);

	scroll();

	for (relic = wild->relics; relic; relic = relic->next)
		require(!loc_eq(relic->grid, world));

	ok;
}

/**
 * The country the old window already had is not stocked a second time.
 *
 * With every monster gone before the scroll, nothing may stand in the shared
 * country afterwards: what was there came across (here, nothing), and the
 * fresh population is rolled only for country new to the window.  Rolled over
 * everything, the shared country would fill up again behind the player's back
 * on every scroll, and walking would breed monsters.
 */
static int test_shared_country_is_not_restocked(void *state) {
	char why[120];
	struct loc next, old, grid;
	int i;

	require(arrange_a_scroll(&next));
	for (i = 1; i < cave_monster_max(cave); i++)
		if (cave_monster(cave, i)->race) delete_monster_idx(cave, i);
	old = player->wild_offset;

	scroll();

	for (i = 1; i < cave_monster_max(cave); i++) {
		struct monster *mon = cave_monster(cave, i);

		if (!mon->race) continue;
		grid = world_of(mon->grid);
		require(!inside(grid, old));
	}
	eq(cave_check_integrity(cave, player->cave, why, sizeof(why)), 0);

	ok;
}

/**
 * A rebuild that does not move the window changes nobody.
 *
 * The whole of the old window is shared, so every monster has to be where it
 * was and there must be no more of them than there were.
 */
static int test_a_rebuild_in_place_changes_nobody(void *state) {
	char why[120];
	struct loc *grids;
	struct monster_race **races;
	int16_t *hps;
	int i, n = 0, before;

	/* Settle somewhere the window would not move for */
	if (!loc_eq(wild_window_for(wild, player->wild_grid), player->wild_offset))
		scroll();
	require(loc_eq(wild_window_for(wild, player->wild_grid),
				   player->wild_offset));

	/* Some company, in case the tests before left the country empty */
	for (i = 0; i < 3; i++) {
		struct loc grid;

		require(shared_grid_near(player->grid, player->wild_offset, &grid));
		require(put("rock lizard", grid, 0));
	}

	before = count_monsters();
	require(before >= 3);
	grids = mem_zalloc(before * sizeof(*grids));
	races = mem_zalloc(before * sizeof(*races));
	hps = mem_zalloc(before * sizeof(*hps));
	for (i = 1; i < cave_monster_max(cave); i++) {
		struct monster *mon = cave_monster(cave, i);

		if (!mon->race) continue;
		grids[n] = world_of(mon->grid);
		races[n] = mon->race;
		hps[n] = mon->hp;
		n++;
	}

	scroll();

	eq(count_monsters(), before);
	for (i = 0; i < n; i++) {
		struct monster *mon = square_monster(cave, local_of(grids[i]));

		require(mon);
		ptreq(mon->race, races[i]);
		eq(mon->hp, hps[i]);
	}
	eq(cave_check_integrity(cave, player->cave, why, sizeof(why)), 0);

	mem_free(grids);
	mem_free(races);
	mem_free(hps);
	ok;
}

/**
 * A hurt unique is carried like anything else, not remembered and put back.
 *
 * Before this, a hurt unique was the one monster a scroll did not replace:
 * WLD-04b remembered it as left behind and wild_restore() put it down again --
 * near its grid rather than on it, and with whatever it had healed since.  Now
 * it comes across where it stood, as hurt as it was, and the world keeps no
 * record of it, since it has not been left.
 *
 * Lifting before wild_harvest() rather than after cannot be told apart here,
 * and the attempt is worth writing down: harvested first, the unique is both
 * carried and remembered, but wild_restore() frees a record for the window
 * whether or not it can place it, and with the carried one holding the race's
 * count it cannot.  The record goes either way.
 */
static int test_a_hurt_unique_stays_where_it_stood(void *state) {
	char why[120];
	struct loc next, grid, world;
	struct monster *mon;
	struct monster_race *race = lookup_monster("Grip, Farmer Maggot's Dog");
	struct wild_unique *seen;
	int i, hp;

	require(race);
	for (i = 1; i < cave_monster_max(cave); i++)
		if (cave_monster(cave, i)->race == race) delete_monster_idx(cave, i);
	eq(race->cur_num, 0);

	require(arrange_a_scroll(&next));
	require(shared_grid_near(player->grid, next, &grid));
	mon = put("Grip, Farmer Maggot's Dog", grid, 0);
	require(mon);
	mon->hp = mon->maxhp / 2;
	require(mon->hp < mon->maxhp);
	hp = mon->hp;
	world = world_of(grid);

	scroll();

	mon = square_monster(cave, local_of(world));
	require(mon);
	ptreq(mon->race, race);
	eq(mon->hp, hp);
	eq(race->cur_num, 1);
	for (seen = wild->uniques; seen; seen = seen->next)
		require(seen->race != race);
	eq(cave_check_integrity(cave, player->cave, why, sizeof(why)), 0);

	ok;
}

const char *suite_name = "game/scroll";
struct test tests[] = {
	{ "a-hurt-monster-stays-where-it-stood",
	  test_a_hurt_monster_stays_where_it_stood },
	{ "a-group-lands-as-a-group", test_a_group_lands_as_a_group },
	{ "the-target-and-health-bar-follow-it",
	  test_the_target_and_health_bar_follow_it },
	{ "a-scroll-costs-no-pets", test_a_scroll_costs_no_pets },
	{ "what-it-carries-comes-with-it", test_what_it_carries_comes_with_it },
	{ "a-mimic-keeps-its-disguise", test_a_mimic_keeps_its_disguise },
	{ "a-dropped-mimic-leaves-no-potion",
	  test_a_dropped_mimic_leaves_no_potion },
	{ "shared-country-is-not-restocked",
	  test_shared_country_is_not_restocked },
	{ "a-rebuild-in-place-changes-nobody",
	  test_a_rebuild_in_place_changes_nobody },
	{ "a-hurt-unique-stays-where-it-stood",
	  test_a_hurt_unique_stays_where_it_stood },
	{ NULL, NULL }
};
