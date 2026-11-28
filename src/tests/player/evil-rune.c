/* player/evil-rune - curses that reach your equipment (DEC-172)
 *
 * Zangband's other ways to the Curse of Topi Ylinen, and to cursed equipment.
 * The evil rune, a trap from dungeon level 20 that a saving throw less the
 * depth avoids ([fields.c:1557](../archive/zangband/src/fields.c#L1557)).
 * curse_equipment(), which picks a slot and curses what is in it
 * ([mspells1.c:435](../archive/zangband/src/mspells1.c#L435)).  The weapons of
 * Morgul, which all carried the curse, and the Terror Mask, which carried it
 * for anyone but a Warrior and made a Warrior a better helm
 * ([a_info.txt:639](../archive/zangband/lib/edit/a_info.txt#L639)).
 */
#include "unit-test.h"
#include "test-utils.h"
#include "cave.h"
#include "effects.h"
#include "game-event.h"
#include "game-world.h"
#include "init.h"
#include "mon-make.h"
#include "mon-util.h"
#include "monster.h"
#include "obj-curse.h"
#include "obj-gear.h"
#include "obj-knowledge.h"
#include "obj-make.h"
#include "obj-pile.h"
#include "obj-tval.h"
#include "obj-util.h"
#include "object.h"
#include "player.h"
#include "player-birth.h"
#include "player-calcs.h"
#include "player-util.h"
#include "trap.h"
#include "z-util.h"

/* What the game has said since the last listen() */
#define HEARD_MAX 512
static char heard[HEARD_MAX][160];
static int heard_n;

static void hear(game_event_type type, game_event_data *data, void *user)
{
	if (data->message.msg && heard_n < HEARD_MAX)
		my_strcpy(heard[heard_n++], data->message.msg, sizeof(heard[0]));
}

static void listen(void)
{
	heard_n = 0;
}

static bool was_heard(const char *message)
{
	int i;

	for (i = 0; i < heard_n; i++)
		if (streq(heard[i], message)) return true;
	return false;
}

static const char *flash = "There is a flash of shimmering light!";
static const char *aura = "There is a malignant black aura surrounding you...";
static const char *visitation =
	"You feel a malicious presence from beyond the world.";

static void leave_level(void)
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
 * A new Human of this class, standing lit in a walled arena at this depth,
 * with hit points enough to outlast anything the curse does to it.
 */
static bool enter(const char *cls, int depth)
{
	leave_level();
	if (!player_make_simple("Human", cls, "Tester")) return false;

	/* Level 30 by experience, or the first drain puts it back to 1 */
	player_exp_gain(player, player_exp[28] * player->expfact / 100);

	player->depth = depth;
	cave = t_build_arena(31, 31);
	cave->depth = depth;
	player_place(cave, player, loc(15, 15));
	player->cave = cave_new(cave->height, cave->width);
	player->cave->depth = cave->depth;
	player->cave->objects = mem_zalloc((cave->obj_max + 1)
		* sizeof(struct object*));
	player->cave->obj_max = cave->obj_max;
	cave_illuminate(cave, true, true);
	character_dungeon = true;
	on_new_level();

	player->upkeep->update |= (PU_BONUS | PU_HP);
	update_stuff(player);
	return player->lev == 30;
}

/** Hit points back to plenty, nothing summoned left, nothing said yet. */
static void refresh(void)
{
	int i;

	for (i = cave_monster_max(cave) - 1; i >= 1; i--) {
		struct monster *mon = cave_monster(cave, i);

		if (mon && mon->race) delete_monster_idx(cave, i);
	}
	compact_monsters(cave, 0);
	player->upkeep->update |= (PU_BONUS);
	update_stuff(player);
	player->mhp = player->chp = 30000;
	listen();
}

/** Carry and wear this object, knowing it as it is. */
static struct object *wear_object(struct object *obj)
{
	obj->known = object_new();
	object_set_base_known(player, obj);
	object_touch(player, obj);
	inven_carry(player, obj, true, false);
	inven_wield(obj, wield_slot(obj));
	player->upkeep->update |= (PU_BONUS);
	update_stuff(player);
	return obj;
}

static struct object *a_dagger(void)
{
	struct object *obj = object_new();

	object_prep(obj, lookup_kind(TV_SWORD, lookup_sval(TV_SWORD, "Dagger")),
				0, MINIMISE);
	return obj;
}

static struct object *an_artifact(const char *name)
{
	struct object *obj = object_new();

	if (!make_fake_artifact(obj, lookup_artifact_name(name))) {
		object_free(obj);
		return NULL;
	}
	return obj;
}

/** How many curses the object has, and the weakest and strongest. */
static int curses_on(const struct object *obj, int *weakest, int *strongest)
{
	int i, n = 0;

	*weakest = 1000;
	*strongest = 0;
	for (i = 0; obj->curses && i < z_info->curse_max; i++) {
		if (!obj->curses[i].power) continue;
		n++;
		*weakest = MIN(*weakest, obj->curses[i].power);
		*strongest = MAX(*strongest, obj->curses[i].power);
	}
	return n;
}

static int curse_power(const struct object *obj, const char *name)
{
	int idx = lookup_curse(name);

	return (obj->curses && idx > 0) ? obj->curses[idx].power : 0;
}

/** Curse the equipment, as Zangband's curse_equipment(chance, heavy). */
static void curse_equipment(int chance, int heavy)
{
	effect_simple(EF_CURSE_EQUIPMENT, source_player(), format("%d", chance),
				  0, 0, heavy, 0, 0, NULL);
}

/** Curse the equipment until this object is cursed: true if it was. */
static bool curse_until(const struct object *obj, int heavy)
{
	int tries = 5000, weakest, strongest;

	while (tries-- && !curses_on(obj, &weakest, &strongest))
		curse_equipment(100, heavy);
	return curses_on(obj, &weakest, &strongest) > 0;
}

int setup_tests(void **state)
{
	set_file_paths();
	init_angband();
#ifdef UNIX
	create_needed_dirs();
#endif
	(void) test_seed_rng_reported(suite_name);
	if (!player_make_simple(NULL, NULL, "Tester")) return 1;
	event_add_handler(EVENT_MESSAGE, hear, NULL);
	*state = NULL;
	return 0;
}

int teardown_tests(void *state)
{
	event_remove_handler(EVENT_MESSAGE, hear, NULL);
	leave_level();
	cleanup_angband();
	return 0;
}

/**
 * The rune is Zangband's FT_TRAP_CURSE: from dungeon level 20, gone once it
 * has gone off, and saved against by a saving throw less the depth.
 */
static int test_the_rune_is_zangbands(void *state)
{
	struct trap_kind *rune = lookup_trap("evil rune");

	require(rune);
	require(rune->min_depth == 20);
	require(trf_has(rune->flags, TRF_TRAP));
	require(trf_has(rune->flags, TRF_FLOOR));
	require(trf_has(rune->flags, TRF_MAGICAL));
	require(trf_has(rune->flags, TRF_ONETIME));
	require(trf_has(rune->flags, TRF_SAVE_DEPTH));
	require(!trf_has(rune->flags, TRF_SAVE_THROW));
	require(rune->effect && rune->effect->index == EF_EVIL_TRAP);
	require(rune->msg_bad && streq(rune->msg_bad, flash));
	ok;
}

/** Lay a rune under the player, unless one is there already. */
static struct loc rune_underfoot(void)
{
	struct trap_kind *rune = lookup_trap("evil rune");

	if (!square_trap_specific(cave, player->grid, rune->tidx))
		place_trap(cave, player->grid, rune->tidx, player->depth);
	return player->grid;
}

static bool rune_at(struct loc grid)
{
	return square_trap_specific(cave, grid, lookup_trap("evil rune")->tidx);
}

/**
 * A rune that was saved against stays where it is, seen; one that went off
 * is gone.
 *
 * Zangband's evil rune deletes itself only after it has fired.  4.2's
 * one-time traps went whatever happened, and no one-time trap had a save
 * until this one, so the difference never showed.
 */
static int test_a_saved_rune_stays_and_a_sprung_one_goes(void *state)
{
	struct loc grid;
	int i;

	require(enter("Warrior", 20));

	for (i = 0; i < 50; i++) {
		refresh();
		grid = rune_underfoot();
		player->state.skills[SKILL_SAVE] = 200;
		hit_trap(grid, 0);
		require(!was_heard(flash));
		require(rune_at(grid));
		require(trf_has(square_trap(cave, grid)->flags, TRF_VISIBLE));
	}

	for (i = 0; i < 50; i++) {
		refresh();
		grid = rune_underfoot();
		player->state.skills[SKILL_SAVE] = 0;
		hit_trap(grid, 0);
		require(was_heard(flash));
		require(!rune_at(grid));
	}

	ok;
}

/**
 * The deeper the rune, the worse the save: 60 saves six times in ten at the
 * surface, and never at dungeon level 60.  300 tries at the surface put the
 * saves at 180 (sd 8.5).
 */
static int test_the_deeper_the_rune_the_worse_the_save(void *state)
{
	int saved = 0, i;

	require(enter("Warrior", 0));
	for (i = 0; i < 300; i++) {
		struct loc grid;

		refresh();
		grid = rune_underfoot();
		player->state.skills[SKILL_SAVE] = 60;
		hit_trap(grid, 0);
		if (rune_at(grid)) saved++;
	}
	require(saved >= 137 && saved <= 223);

	require(enter("Warrior", 60));
	for (i = 0; i < 100; i++) {
		struct loc grid;

		refresh();
		grid = rune_underfoot();
		player->state.skills[SKILL_SAVE] = 60;
		hit_trap(grid, 0);
		require(was_heard(flash));
		require(!rune_at(grid));
	}

	ok;
}

/**
 * What the rune does is as bad as the dungeon is deep: nothing at all at the
 * surface, and at dungeon level 100 the Ancient and Foul Curse 99 times in
 * 100.
 */
static int test_the_rune_does_what_the_depth_says(void *state)
{
	struct object *dagger;
	int visited = 0, weakest, strongest, i;

	require(enter("Warrior", 0));
	dagger = wear_object(a_dagger());
	for (i = 0; i < 300; i++) {
		refresh();
		effect_simple(EF_EVIL_TRAP, source_player(), "0", 0, 0, 0, 0, 0,
					  NULL);
		require(heard_n == 0);
	}
	require(!curses_on(dagger, &weakest, &strongest));

	require(enter("Warrior", 100));
	for (i = 0; i < 100; i++) {
		refresh();
		effect_simple(EF_EVIL_TRAP, source_player(), "0", 0, 0, 0, 0, 0,
					  NULL);
		if (was_heard(visitation)) visited++;
	}
	require(visited >= 90);

	ok;
}

/**
 * curse_equipment() curses as often as it is told to, never at nought, and
 * what it puts on an ordinary item is an ordinary curse: zconv's 30, however
 * heavy it was asked to be.
 */
static int test_an_ordinary_item_takes_an_ordinary_curse(void *state)
{
	struct object *dagger;
	int weakest, strongest, i;

	require(enter("Warrior", 30));
	dagger = wear_object(a_dagger());

	for (i = 0; i < 2000; i++) curse_equipment(0, 100);
	require(!curses_on(dagger, &weakest, &strongest));

	listen();
	require(curse_until(dagger, 100));
	require(was_heard(aura));
	require(curses_on(dagger, &weakest, &strongest) == 1);
	require(weakest == 30 && strongest == 30);

	ok;
}

/**
 * An artifact takes the curse heavily as often as it is told to, and a heavy
 * curse on an artifact already cursed lifts the curse it has to the heavy
 * tier rather than adding another.
 */
static int test_an_artifact_takes_it_heavily(void *state)
{
	struct object *sting;
	int weakest, strongest, tries;

	require(enter("Warrior", 30));
	sting = an_artifact("'Sting'");
	require(sting);
	require(!curses_on(sting, &weakest, &strongest));
	wear_object(sting);
	require(curse_until(sting, 0));
	require(curses_on(sting, &weakest, &strongest) == 1);
	require(strongest == 30);

	for (tries = 5000; tries && strongest < 50; tries--) {
		curse_equipment(100, 100);
		require(curses_on(sting, &weakest, &strongest) == 1);
	}
	require(weakest == 50);

	require(enter("Warrior", 30));
	sting = an_artifact("'Sting'");
	require(sting);
	wear_object(sting);
	require(curse_until(sting, 100));
	require(curses_on(sting, &weakest, &strongest) == 1);
	require(weakest == 50);

	ok;
}

/** Every weapon of Morgul carries the Ancient and Foul Curse, heavily. */
static int test_morgul_carries_the_curse(void *state)
{
	struct object *obj = a_dagger();

	obj->ego = lookup_ego_item("of Morgul", obj->tval, obj->sval);
	require(obj->ego);
	ego_apply_magic(obj, 0);
	require(curse_power(obj, "ancient and foul") == 50);
	object_free(obj);
	ok;
}

/**
 * The Terror Mask knows who it was made for.
 *
 * Made for a Warrior it gains one of Zangband's eight abilities and one of
 * its twelve high resistances, some of which it has already, and no curse.
 * Made for anyone else it gains aggravation and the Ancient and Foul Curse,
 * and every curse it has goes to the heavy tier.
 */
static int test_the_terror_mask_knows_who_it_was_made_for(void *state)
{
	static const int abilities[] = {
		OF_FEATHER, OF_SEE_INVIS, OF_TELEPATHY, OF_SLOW_DIGEST, OF_REGEN,
		OF_FREE_ACT, OF_HOLD_LIFE
	};
	static const int protections[] = {
		OF_PROT_BLIND, OF_PROT_CONF, OF_PROT_FEAR
	};
	static const int resists[] = {
		ELEM_SOUND, ELEM_SHARD, ELEM_NETHER, ELEM_NEXUS, ELEM_CHAOS,
		ELEM_DISEN, ELEM_POIS, ELEM_DARK, ELEM_LIGHT
	};
	struct object *base = an_artifact("'Terror Mask'");
	bool telepathy = false, nexus = false;
	int i, j;

	require(base);
	require(curse_power(base, "teleportation") == 30);

	require(enter("Warrior", 40));
	for (i = 0; i < 300; i++) {
		struct object *mask = an_artifact("'Terror Mask'");
		bitflag gained[OF_SIZE];
		int ability = 0, resist = 0;

		artifact_made_for(player, mask);
		require(curse_power(mask, "teleportation") == 30);
		require(!curse_power(mask, "siren"));
		require(!curse_power(mask, "ancient and foul"));

		of_copy(gained, mask->flags);
		of_diff(gained, base->flags);
		for (j = 0; j < (int) N_ELEMENTS(abilities); j++)
			if (of_has(gained, abilities[j])) ability++;
		if (mask->modifiers[OBJ_MOD_LIGHT] > base->modifiers[OBJ_MOD_LIGHT])
			ability++;
		for (j = 0; j < (int) N_ELEMENTS(protections); j++)
			if (of_has(gained, protections[j])) resist++;
		for (j = 0; j < (int) N_ELEMENTS(resists); j++)
			if (mask->el_info[resists[j]].res_level
					> base->el_info[resists[j]].res_level)
				resist++;
		require(ability <= 1);
		require(resist <= 1);
		if (of_has(gained, OF_TELEPATHY)) telepathy = true;
		if (mask->el_info[ELEM_NEXUS].res_level
				> base->el_info[ELEM_NEXUS].res_level)
			nexus = true;
		object_free(mask);
	}
	require(telepathy);
	require(nexus);

	require(enter("Mage", 40));
	for (i = 0; i < 20; i++) {
		struct object *mask = an_artifact("'Terror Mask'");
		int weakest, strongest;

		artifact_made_for(player, mask);
		require(curse_power(mask, "siren") == 50);
		require(curse_power(mask, "ancient and foul") == 50);
		require(curse_power(mask, "teleportation") == 50);
		require(curses_on(mask, &weakest, &strongest) == 3);
		require(of_is_equal(mask->flags, base->flags));
		object_free(mask);
	}

	object_free(base);
	ok;
}

/**
 * Iron helms made great at this depth until one is the Terror Mask, as the
 * game makes them: through apply_magic() and make_artifact().  Whatever
 * artifacts it makes on the way are forgotten again, so each class can find
 * the mask in turn.
 */
static struct object *a_terror_mask_in_play(int depth)
{
	const struct artifact *mask = lookup_artifact_name("'Terror Mask'");
	struct object_kind *helm = lookup_kind(TV_HELM,
		lookup_sval(TV_HELM, "Iron Helm"));
	int tries;

	player->depth = depth;
	for (tries = 0; tries < 20000; tries++) {
		struct object *obj = object_new();

		object_prep(obj, helm, depth, RANDOMISE);
		(void) apply_magic(obj, depth, true, true, true, false);
		if (obj->artifact) mark_artifact_created(obj->artifact, false);
		if (obj->artifact == mask) return obj;
		object_free(obj);
	}
	return NULL;
}

/** And a Terror Mask made in play knows who it was made for, too. */
static int test_a_terror_mask_made_in_play_knows_too(void *state)
{
	struct object *mask;

	require(enter("Mage", 60));
	mask = a_terror_mask_in_play(60);
	require(mask);
	require(curse_power(mask, "siren") == 50);
	require(curse_power(mask, "ancient and foul") == 50);
	object_free(mask);

	require(enter("Warrior", 60));
	mask = a_terror_mask_in_play(60);
	require(mask);
	require(!curse_power(mask, "siren"));
	require(!curse_power(mask, "ancient and foul"));
	require(curse_power(mask, "teleportation") == 30);
	object_free(mask);

	ok;
}

const char *suite_name = "player/evil-rune";
struct test tests[] = {
	{ "the-rune-is-zangbands", test_the_rune_is_zangbands },
	{ "a-saved-rune-stays-and-a-sprung-one-goes",
	  test_a_saved_rune_stays_and_a_sprung_one_goes },
	{ "the-deeper-the-rune-the-worse-the-save",
	  test_the_deeper_the_rune_the_worse_the_save },
	{ "the-rune-does-what-the-depth-says",
	  test_the_rune_does_what_the_depth_says },
	{ "an-ordinary-item-takes-an-ordinary-curse",
	  test_an_ordinary_item_takes_an_ordinary_curse },
	{ "an-artifact-takes-it-heavily", test_an_artifact_takes_it_heavily },
	{ "morgul-carries-the-curse", test_morgul_carries_the_curse },
	{ "the-terror-mask-knows-who-it-was-made-for",
	  test_the_terror_mask_knows_who_it_was_made_for },
	{ "a-terror-mask-made-in-play-knows-too",
	  test_a_terror_mask_made_in_play_knows_too },
	{ NULL, NULL }
};
