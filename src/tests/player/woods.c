/* player/woods.c - the Ranger's ways in the woods (DEC-171)
 *
 * Zangband's TR_WILD_WALK and TR_WILD_SHOT, built on trees, the one terrain
 * both games share. A step into trees takes a tenth more energy
 * ([cmd1.c:2388](../archive/zangband/src/cmd1.c#L2388)), and a monster
 * standing in them has `ac / 5 + 5` more armour against fired missiles
 * ([cmd2.c:2587](../archive/zangband/src/cmd2.c#L2587)). WILD_WALK takes the
 * first away and WILD_SHOT the second. A Ranger has WILD_SHOT from level 1
 * and WILD_WALK from level 10 ([files.c:1288](../archive/zangband/src/files.c#L1288));
 * boots of the Wild carry WILD_WALK and bows of Hunting WILD_SHOT.
 */
#include "unit-test.h"
#include "test-utils.h"
#include "cave.h"
#include "cmd-core.h"
#include "game-world.h"
#include "init.h"
#include "mon-make.h"
#include "mon-util.h"
#include "monster.h"
#include "obj-gear.h"
#include "obj-info.h"
#include "obj-knowledge.h"
#include "obj-make.h"
#include "obj-pile.h"
#include "obj-tval.h"
#include "obj-util.h"
#include "object.h"
#include "player.h"
#include "player-attack.h"
#include "player-birth.h"
#include "player-calcs.h"
#include "player-util.h"
#include "z-rand.h"
#include "z-textblock.h"

/* Where the player stands, and the grid east of it that a test walks into */
#define START loc(2, 5)
#define EAST loc(3, 5)

/* Where the target stands, three grids east of the player */
#define TARGET loc(5, 5)

static void leave_woods(void)
{
	if (player->cave) {
		cave_free(player->cave);
		player->cave = NULL;
	}
	if (cave) {
		wipe_mon_list(cave, player);
		cave_free(cave);
		cave = NULL;
	}
	character_dungeon = false;
}

/**
 * A new Human of this class at this level, standing lit in a small walled
 * arena of open floor.
 */
static bool enter_woods(const char *cls, int lev)
{
	leave_woods();
	if (!player_make_simple("Human", cls, "Tester")) return false;
	player->lev = lev;

	/* In the dungeon, where a step is only a step */
	player->depth = 1;
	cave = t_build_arena(11, 11);
	cave->depth = player->depth;
	player_place(cave, player, START);
	player->cave = cave_new(cave->height, cave->width);
	player->cave->depth = cave->depth;
	player->cave->objects = mem_zalloc((cave->obj_max + 1)
		* sizeof(struct object*));
	player->cave->obj_max = cave->obj_max;
	cave_illuminate(cave, true, true);
	character_dungeon = true;
	on_new_level();

	player->upkeep->update |= (PU_BONUS);
	update_stuff(player);
	return true;
}

/**
 * Make one of this kind, with this ego if one is named, carry it and wear it.
 */
static struct object *wear(int tval, const char *sval_name,
		const char *ego_name)
{
	struct object_kind *kind = lookup_kind(tval, lookup_sval(tval, sval_name));
	struct object *obj;

	if (!kind) return NULL;
	obj = object_new();
	object_prep(obj, kind, 0, MINIMISE);
	if (ego_name) {
		obj->ego = lookup_ego_item(ego_name, tval, kind->sval);
		if (!obj->ego) {
			object_free(obj);
			return NULL;
		}
		ego_apply_magic(obj, 0);
	}
	obj->known = object_new();
	object_set_base_known(player, obj);
	object_touch(player, obj);
	inven_carry(player, obj, true, false);
	inven_wield(obj, wield_slot(obj));

	player->upkeep->update |= (PU_BONUS);
	update_stuff(player);
	return obj;
}

/**
 * Walk one grid east onto `feat`, as the walk command does, and say what the
 * step cost. -1 if the player did not move.
 *
 * Only the walk is popped before the cost is read. The step queues an
 * auto-pickup behind it, which sets its own energy; in play the walk's is
 * spent before that runs, so here it is read first and the rest run after.
 */
static int step_east_onto(int feat)
{
	int cost;

	square_set_feat(cave, EAST, feat);
	cmdq_push(CMD_WALK);
	cmd_set_arg_direction(cmdq_peek(), "direction", 6);
	player->upkeep->energy_use = 0;
	(void) cmdq_pop(CTX_GAME);
	cost = player->upkeep->energy_use;
	cmdq_execute(CTX_GAME);
	return loc_eq(player->grid, EAST) ? cost : -1;
}

static bool knows_flag(int flag)
{
	return of_has(player->obj_k->flags, flag);
}

/** Does what you see when you look at the object say this? */
static bool info_says(const struct object *obj, const wchar_t *want)
{
	textblock *tb = object_info(obj, OINFO_NONE);
	bool found = wcsstr(textblock_text(tb), want) != NULL;

	textblock_free(tb);
	return found;
}

int setup_tests(void **state) {
	set_file_paths();
	init_angband();
#ifdef UNIX
	create_needed_dirs();
#endif
	(void) test_seed_rng_reported(suite_name);
	if (!player_make_simple(NULL, NULL, "Tester")) return 1;
	*state = NULL;
	return 0;
}

int teardown_tests(void *state) {
	rand_unfix();
	leave_woods();
	cleanup_angband();
	return 0;
}

/* A step onto open floor costs a move, and a step into trees a tenth more. */
static int test_trees_slow_a_step(void *state) {
	int cost;

	require(enter_woods("Warrior", 1));
	require(!player_of_has(player, OF_WILD_WALK));
	cost = step_east_onto(FEAT_FLOOR);
	eq(cost, energy_per_move(player));

	require(enter_woods("Warrior", 1));
	cost = step_east_onto(FEAT_TREE);
	eq(cost, energy_per_move(player) + z_info->move_energy / 10);
	ok;
}

/*
 * Boots of the Wild walk through trees at full pace, and the first step in
 * teaches what the boots do.
 */
static int test_boots_of_the_wild_walk_through_trees(void *state) {
	struct object *boots;
	int cost;

	require(enter_woods("Warrior", 1));
	boots = wear(TV_BOOTS, "Pair of Leather Boots", "of the Wild");
	notnull(boots);
	require(of_has(boots->flags, OF_WILD_WALK));
	require(player_of_has(player, OF_WILD_WALK));
	require(!knows_flag(OF_WILD_WALK));
	require(!info_says(boots, L"walk through trees"));

	/* Open floor teaches nothing */
	cost = step_east_onto(FEAT_FLOOR);
	eq(cost, energy_per_move(player));
	require(!knows_flag(OF_WILD_WALK));

	/* Trees, at the same pace, and now you know */
	monster_swap(player->grid, START);
	cost = step_east_onto(FEAT_TREE);
	eq(cost, energy_per_move(player));
	require(knows_flag(OF_WILD_WALK));
	require(info_says(boots, L"Lets you walk through trees without slowing."));
	ok;
}

/* A Ranger shoots past trees from the start and walks through them at 10. */
static int test_a_ranger_learns_the_woods(void *state) {
	int cost;

	require(enter_woods("Ranger", 1));
	require(player_of_has(player, OF_WILD_SHOT));
	require(!player_of_has(player, OF_WILD_WALK));
	cost = step_east_onto(FEAT_TREE);
	eq(cost, energy_per_move(player) + z_info->move_energy / 10);

	require(enter_woods("Ranger", 9));
	require(!player_of_has(player, OF_WILD_WALK));

	require(enter_woods("Ranger", 10));
	require(player_of_has(player, OF_WILD_SHOT));
	require(player_of_has(player, OF_WILD_WALK));
	cost = step_east_onto(FEAT_TREE);
	eq(cost, energy_per_move(player));

	/* No other class has either */
	require(enter_woods("Warrior", 50));
	require(!player_of_has(player, OF_WILD_SHOT));
	require(!player_of_has(player, OF_WILD_WALK));
	ok;
}

/* The cover itself: a fifth of the monster's armour and five, in trees only. */
static int test_trees_give_cover(void *state) {
	struct monster *mon;

	require(enter_woods("Warrior", 1));
	mon = t_add_monster(cave, TARGET, "wolf");
	eq(missile_cover(player, mon), 0);

	square_set_feat(cave, TARGET, FEAT_TREE);
	eq(missile_cover(player, mon), mon->race->ac / 5 + 5);

	require(enter_woods("Ranger", 1));
	mon = t_add_monster(cave, TARGET, "wolf");
	square_set_feat(cave, TARGET, FEAT_TREE);
	eq(missile_cover(player, mon), 0);
	ok;
}

/**
 * Fix every roll at each of 0 to 99 percent in turn and shoot once at the
 * wolf on open floor and once with it in trees; note which hit.
 */
static void shoot_at_every_roll(struct object *ammo, struct monster *mon,
		bool open[100], bool trees[100])
{
	int roll;

	for (roll = 0; roll < 100; roll++) {
		struct attack_result ar;

		rand_fix(roll);
		square_set_feat(cave, mon->grid, FEAT_FLOOR);
		ar = make_ranged_shot(player, ammo, mon->grid);
		mem_free(ar.hit_verb);
		open[roll] = ar.success;

		square_set_feat(cave, mon->grid, FEAT_TREE);
		ar = make_ranged_shot(player, ammo, mon->grid);
		mem_free(ar.hit_verb);
		trees[roll] = ar.success;
	}
	rand_unfix();
}

static struct object *an_arrow(void)
{
	struct object *ammo = object_new();

	object_prep(ammo, lookup_kind(TV_ARROW, lookup_sval(TV_ARROW, "Arrow")),
		0, MINIMISE);
	ammo->known = object_new();
	object_set_base_known(player, ammo);
	object_touch(player, ammo);
	return ammo;
}

static void free_arrow(struct object *ammo)
{
	object_free(ammo->known);
	object_free(ammo);
}

/*
 * A fired arrow misses a wolf in trees on rolls that hit it on open ground,
 * and never the other way round. A bow of Hunting hits it the same either
 * way, and the first shot into trees teaches why.
 */
static int test_trees_turn_arrows_unless_you_hunt(void *state) {
	bool open[100], trees[100];
	struct object *ammo, *bow;
	struct monster *mon;
	int roll, covered = 0;

	require(enter_woods("Warrior", 1));
	notnull(wear(TV_BOW, "Long Bow", NULL));
	mon = t_add_monster(cave, TARGET, "wolf");
	ammo = an_arrow();

	shoot_at_every_roll(ammo, mon, open, trees);
	for (roll = 0; roll < 100; roll++) {
		if (trees[roll] && !open[roll]) {
			printf("roll %d hit in trees and missed in the open\n", roll);
			free_arrow(ammo);
			require(false);
		}
		if (open[roll] && !trees[roll]) covered++;
	}
	if (!covered) {
		printf("the trees turned no arrow\n");
		free_arrow(ammo);
		require(false);
	}

	/* Now with a bow of Hunting */
	bow = wear(TV_BOW, "Long Bow", "of Hunting");
	notnull(bow);
	require(player_of_has(player, OF_WILD_SHOT));
	require(!knows_flag(OF_WILD_SHOT));
	require(!info_says(bow, L"cover of trees"));
	shoot_at_every_roll(ammo, mon, open, trees);
	free_arrow(ammo);
	for (roll = 0; roll < 100; roll++) {
		if (open[roll] != trees[roll]) {
			printf("roll %d: open %d, trees %d, with a bow of Hunting\n",
				roll, open[roll], trees[roll]);
			require(false);
		}
	}
	require(knows_flag(OF_WILD_SHOT));
	require(info_says(bow, L"Your missiles ignore the cover of trees."));
	ok;
}

/* The converter's two egos carry the flags. */
static int test_the_egos_carry_the_flags(void *state) {
	struct ego_item *wild = lookup_ego_item("of the Wild", TV_BOOTS,
		lookup_sval(TV_BOOTS, "Pair of Leather Boots"));
	struct ego_item *hunting = lookup_ego_item("of Hunting", TV_BOW,
		lookup_sval(TV_BOW, "Long Bow"));

	notnull(wild);
	notnull(hunting);
	require(of_has(wild->flags, OF_WILD_WALK));
	require(of_has(hunting->flags, OF_WILD_SHOT));
	ok;
}

const char *suite_name = "player/woods";
struct test tests[] = {
	{ "trees slow a step", test_trees_slow_a_step },
	{ "boots of the Wild walk through trees",
		test_boots_of_the_wild_walk_through_trees },
	{ "a Ranger learns the woods", test_a_ranger_learns_the_woods },
	{ "trees give cover", test_trees_give_cover },
	{ "trees turn arrows unless you hunt",
		test_trees_turn_arrows_unless_you_hunt },
	{ "the egos carry the flags", test_the_egos_carry_the_flags },
	{ NULL, NULL }
};
