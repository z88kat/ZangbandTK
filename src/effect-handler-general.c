/**
 * \file effect-handler-general.c
 * \brief Handler functions for general effects
 *
 * Copyright (c) 2007 Andi Sidwell
 * Copyright (c) 2016 Ben Semmler, Nick McConnell
 *
 * This work is free software; you can redistribute it and/or modify it
 * under the terms of either:
 *
 * a) the GNU General Public License as published by the Free Software
 *    Foundation, version 2, or
 *
 * b) the "Angband licence":
 *    This software may be copied and distributed for educational, research,
 *    and not for profit purposes provided that this copyright and statement
 *    are included in all such copies.  Other copyrights may also apply.
 */

#include "cave.h"
#include "dun-type.h"
#include "effect-handler.h"
#include "player-mutation.h"
#include "player-spell.h"
#include "player-virtue.h"
#include "game-input.h"
#include "game-world.h"
#include "generate.h"
#include "init.h"
#include "mon-desc.h"
#include "mon-lore.h"
#include "mon-make.h"
#include "mon-move.h"
#include "mon-predicate.h"
#include "mon-summon.h"
#include "mon-util.h"
#include "obj-chest.h"
#include "obj-curse.h"
#include "obj-desc.h"
#include "obj-gear.h"
#include "obj-power.h"
#include "obj-randart.h"
#include "obj-ignore.h"
#include "obj-knowledge.h"
#include "obj-make.h"
#include "obj-pile.h"
#include "obj-tval.h"
#include "obj-util.h"
#include "player-attack.h"
#include "player-calcs.h"
#include "player-history.h"
#include "player-quest.h"
#include "player-timed.h"
#include "player-util.h"
#include "project.h"
#include "source.h"
#include "target.h"
#include "trap.h"
#include "wild.h"


/**
 * Set value for a chain of effects
 */
static int set_value = 0;

int effect_calculate_value(effect_handler_context_t *context, bool use_boost)
{
	int final = 0;

	if (set_value) {
		return set_value;
	}

	if (context->value.base > 0 ||
		(context->value.dice > 0 && context->value.sides > 0)) {
		final = context->value.base +
			damroll(context->value.dice, context->value.sides);
	}

	/* Device boost */
	if (use_boost) {
		final *= (100 + context->boost);
		final /= 100;
	}

	return final;
}

/**
 * Stat adjectives
 */
static const char *desc_stat(int stat, bool positive)
{
	struct obj_property *prop = lookup_obj_property(OBJ_PROPERTY_STAT, stat);
	if (positive) {
		return prop->adjective;
	}
	return prop->neg_adj;
}

/**
 * Check for monster targeting another monster
 */
struct monster *monster_target_monster(effect_handler_context_t *context)
{
	if (context->origin.what == SRC_MONSTER) {
		struct monster *mon = cave_monster(cave, context->origin.which.monster);
		if (!mon) return NULL;
		if (mon->target.midx > 0) {
			struct monster *t_mon = cave_monster(cave, mon->target.midx);
			assert(t_mon);
			return t_mon;
		}
	}
	return NULL;
}

/**
 * Check that a grid is sufficient for use as teleport destination.
 *
 * \param c is the chunk to examine.
 * \param grid is the grid to test.
 * \param is_player_moving is true if a player is being teleported; it is
 * false if a monster is being teleported.
 * \return true if the specified grid is sufficient for use as a telepoort
 * destination; otherwise, return false
 *
 * In 4.2.4, the sufficient requirements were a floor grid with no players
 * or monsters, no player traps, no webs, and no objects.  Post 4.2.4,
 * the requirements are:
 *     1) passable but not damaging nor automatically triggers a transition
 *         to a different level or environment (i.e. a shop)
 *     2) does not already have a player or monster
 *     3) does not have webs
 *     3) if a player is moving, it does not have player traps
 *     4) if a monster is moving, it does not have a glyph of warding
 * There's some discussion here,
 * https://angband.live/forums/forum/angband/vanilla/10323-the-evil-eye-commands-you-to-return-or-not .
 */
static bool has_teleport_destination_prereqs(struct chunk *c, struct loc grid,
		bool is_player_moving)
{
	if (is_player_moving) {
		if (!square_ispassable(c, grid)) {
			return false;
		}
		if (square_isplayertrap(c, grid)) {
			return false;
		}
	} else {
		if (!square_is_monster_walkable(c, grid)) {
			return false;
		}
		if (square_iswarded(c, grid)) {
			return false;
		}
	}
	if (square(c, grid)->mon
			|| square_isdamaging(c, grid)
			|| square_iswebbed(c, grid)
			|| square_isshop(c, grid)) {
		return false;
	}
	return true;
}

/**
 * Selects items that have at least one removable curse.
 */
static bool item_tester_uncursable(const struct object *obj)
{
	struct curse_data *c = obj->known->curses;
	if (c) {
		size_t i;
		for (i = 1; i < z_info->curse_max; i++) {
			if (c[i].power > 0 && c[i].power < 100) {
				return true;
			}
		}
	}
	return false;
}

/**
 * Attempts to remove a curse from an object.
 */
static bool uncurse_object(struct object *obj, int strength, char *dice_string)
{
	int index = 0;
	int old_weight = obj->number * object_weight_one(obj);
	int new_weight = old_weight;

	if (get_curse(&index, obj, dice_string)) {
		struct curse_data curse = obj->curses[index];
		char o_name[80];

		if (curse.power >= 100) {
			/* Curse is permanent */
			return false;
		} else if (strength >= curse.power) {
			/* Successfully removed this curse */
			remove_object_curse(obj->known, index, false);
			remove_object_curse(obj, index, true);
			new_weight = obj->number * object_weight_one(obj);
		} else if (!of_has(obj->flags, OF_FRAGILE)) {
			/* Failure to remove, object is now fragile */
			object_desc(o_name, sizeof(o_name), obj, ODESC_FULL,
				player);
			msgt(MSG_CURSED, "The spell fails; your %s is now fragile.", o_name);
			of_on(obj->flags, OF_FRAGILE);
			player_learn_flag(player, OF_FRAGILE);
		} else if (one_in_(4)) {
			/* Failure - unlucky fragile object is destroyed */
			struct object *destroyed;
			bool none_left = false;
			int dam = damroll(5, 5);
			char dam_text[16] = "";

			dam = player_apply_damage_reduction(player, dam);
			if (dam > 0 && OPT(player, show_damage)) {
				strnfmt(dam_text, sizeof(dam_text), " (%d)",
					dam);
			}
			msg("%s%s", "There is a bang and a flash!", dam_text);
			if (object_is_carried(player, obj)) {
				destroyed = gear_object_for_use(player, obj,
					1, false, &none_left);
				if (destroyed->artifact) {
					/* Artifacts are marked as lost */
					history_lose_artifact(player, destroyed->artifact);
				}
				object_delete(player->cave, NULL, &destroyed->known);
				object_delete(cave, player->cave, &destroyed);
			} else {
				square_delete_object(cave, obj->grid, obj, true, true);
			}
			take_hit(player, dam, "Failed uncursing");
		} else {
			/* Non-destructive failure */
			msg("The removal fails.");
		}
	} else {
		return false;
	}
	player->upkeep->total_weight += new_weight - old_weight;
	player->upkeep->notice |= (PN_COMBINE);
	player->upkeep->update |= (PU_BONUS);
	player->upkeep->redraw |= (PR_EQUIP | PR_INVEN);
	return true;
}

/**
 * Selects items that have at least one unknown rune.
 */
static bool item_tester_unknown(const struct object *obj)
{
    return object_runes_known(obj) ? false : true;
}

/**
 * Used by the enchant() function (chance of failure)
 */
static const int enchant_table[16] =
{
	0, 10,  20, 40, 80,
	160, 280, 400, 550, 700,
	800, 900, 950, 970, 990,
	1000
};

/**
 * Tries to increase an items bonus score, if possible.
 *
 * \returns true if the bonus was increased
 */
static bool enchant_score(int16_t *score, bool is_artifact)
{
	int chance;

	/* Artifacts resist enchantment half the time */
	if (is_artifact && randint0(100) < 50) return false;

	/* Figure out the chance to enchant */
	if (*score < 0) chance = 0;
	else if (*score > 15) chance = 1000;
	else chance = enchant_table[*score];

	/* If we roll less-than-or-equal to chance, it fails */
	if (randint1(1000) <= chance) return false;

	/* Increment the score */
	++*score;

	return true;
}

/**
 * Helper function for enchant() which tries increasing an item's bonuses
 *
 * \returns true if a bonus was increased
 */
static bool enchant2(struct object *obj, int16_t *score)
{
	bool result = false;
	/*
	 * ZangbandTK (CNT-09): an easily enchanted artifact does not get its
	 * resistance roll.  That is the other half of OF_EASY_ENCHANT, and the
	 * half that matters on the only things it appears on.
	 */
	bool is_artifact = obj->artifact && !of_has(obj->flags, OF_EASY_ENCHANT);
	if (enchant_score(score, is_artifact)) result = true;
	return result;
}

/**
 * Enchant an item
 *
 * Revamped!  Now takes item pointer, number of times to try enchanting, and a
 * flag of what to try enchanting.  Artifacts resist enchantment some of the
 * time. Also, any enchantment attempt (even unsuccessful) kicks off a parallel
 * attempt to uncurse a cursed item.
 *
 * Note that an item can technically be enchanted all the way to +15 if you
 * wait a very, very, long time.  Going from +9 to +10 only works about 5% of
 * the time, and from +10 to +11 only about 1% of the time.
 *
 * Note that this function can now be used on "piles" of items, and the larger
 * the pile, the lower the chance of success.
 *
 * \returns true if the item was changed in some way
 */
static bool enchant(struct object *obj, int n, int eflag)
{
	int i, prob;
	bool res = false;

	/* Large piles resist enchantment */
	prob = obj->number * 100;

	/* Missiles are easy to enchant */
	if (tval_is_ammo(obj)) prob = prob / 20;

	/*
	 * ZangbandTK (CNT-09): and so is anything made to take it.  Twice the
	 * attempts, and the artifact's resistance waived in enchant2() below --
	 * both halves of the original
	 * ([spells3.c:1706](../archive/zangband/src/spells3.c#L1706)).  4.2's
	 * artifacts resist half the time, so there is something there to waive.
	 */
	if (of_has(obj->flags, OF_EASY_ENCHANT)) n *= 2;

	/* Try "n" times */
	for (i = 0; i < n; i++)
	{
		/* Roll for pile resistance */
		if (prob > 100 && randint0(prob) >= 100) continue;

		/* Try the three kinds of enchantment we can do */
		if ((eflag & ENCH_TOHIT) && enchant2(obj, &obj->to_h)) res = true;
		if ((eflag & ENCH_TODAM) && enchant2(obj, &obj->to_d)) res = true;
		if ((eflag & ENCH_TOAC)  && enchant2(obj, &obj->to_a)) res = true;
	}

	/* Update knowledge */
	assert(obj->known);
	obj->known->to_h = obj->to_h;
	obj->known->to_d = obj->to_d;
	obj->known->to_a = obj->to_a;

	/* Failure */
	if (!res) return (false);

	/* Recalculate bonuses, gear */
	player->upkeep->update |= (PU_BONUS | PU_INVEN);

	/* Combine the pack (later) */
	player->upkeep->notice |= (PN_COMBINE);

	/* Redraw stuff */
	player->upkeep->redraw |= (PR_INVEN | PR_EQUIP );

	/* Success */
	return (true);
}

/**
 * Enchant an item (in the inventory or on the floor)
 * Note that "num_ac" requires armour, else weapon
 * Returns true if attempted, false if cancelled
 *
 * Enchanting with the TOBOTH flag will try to enchant
 * both to_hit and to_dam with the same flag.  This
 * may not be the most desirable behavior (ACB).
 */
static bool enchant_spell(int num_hit, int num_dam, int num_ac, struct command *cmd)
{
	bool okay = false;

	struct object *obj;

	char o_name[80];

	const char *q, *s;
	int itemmode = (USE_EQUIP | USE_INVEN | USE_QUIVER | USE_FLOOR);
	item_tester filter = num_ac ? tval_is_armor : tval_is_weapon;

	/* Get an item */
	q = "Enchant which item? ";
	s = "You have nothing to enchant.";
	if (cmd) {
		if (cmd_get_item(cmd, "tgtitem", &obj, q, s, filter,
				itemmode)) {
			return false;
		}
	} else if (!get_item(&obj, q, s, 0, filter, itemmode))
		return false;

	/* Description */
	object_desc(o_name, sizeof(o_name), obj, ODESC_BASE, player);

	/* Describe */
	msg("%s %s glow%s brightly!",
		(object_is_carried(player, obj) ? "Your" : "The"), o_name,
			   ((obj->number > 1) ? "" : "s"));

	/* Enchant */
	if (num_dam && enchant(obj, num_hit, ENCH_TOBOTH)) okay = true;
	else if (enchant(obj, num_hit, ENCH_TOHIT)) okay = true;
	else if (enchant(obj, num_dam, ENCH_TODAM)) okay = true;
	if (enchant(obj, num_ac, ENCH_TOAC)) okay = true;

	/* Failure */
	if (!okay) {
		event_signal(EVENT_INPUT_FLUSH);

		/* Message */
		msg("The enchantment failed.");
	}

	/* Something happened */
	return (true);
}

/**
 * Brand weapons (or ammo)
 *
 * Turns the (non-magical) object into an ego-item of 'brand_type'.
 */
static void brand_object(struct object *obj, const char *name)
{
	int i;
	struct ego_item *ego;
	bool ok = false;

	/* You can never modify artifacts, ego items or worthless items */
	if (obj && obj->kind->cost && !obj->artifact && !obj->ego) {
		char o_name[80];
		char brand[20];

		object_desc(o_name, sizeof(o_name), obj, ODESC_BASE, player);
		strnfmt(brand, sizeof(brand), "of %s", name);

		/* Describe */
		msg("The %s %s surrounded with an aura of %s.", o_name,
			(obj->number > 1) ? "are" : "is", name);

		/* Get the right ego type for the object */
		for (i = 0; i < z_info->e_max; i++) {
			ego = &e_info[i];

			/* Match the name */
			if (!ego->name) continue;
			if (streq(ego->name, brand)) {
				struct poss_item *poss;
				for (poss = ego->poss_items; poss; poss = poss->next)
					if (poss->kidx == obj->kind->kidx)
						ok = true;
			}
			if (ok) break;
		}

		assert(ok);

		/* Make it an ego item */
		obj->ego = &e_info[i];
		ego_apply_magic(obj, 0);
		player_know_object(player, obj);

		/* Update the gear */
		player->upkeep->update |= (PU_INVEN);

		/* Combine the pack (later) */
		player->upkeep->notice |= (PN_COMBINE);

		/* Window stuff */
		player->upkeep->redraw |= (PR_INVEN | PR_EQUIP);

		/* Enchant */
		enchant(obj, randint0(3) + 4, ENCH_TOHIT | ENCH_TODAM);
	} else {
		event_signal(EVENT_INPUT_FLUSH);
		msg("The branding failed.");
	}
}

/**
 * ------------------------------------------------------------------------
 * Effect handlers
 * ------------------------------------------------------------------------ */
/**
 * Dummy effect, to tell the effect code to pick one of the next
 * context->value.base + damroll(context->value.dice, context->value.sides)
 * effects at random.
 */
bool effect_handler_RANDOM(effect_handler_context_t *context)
{
	return true;
}

/**
 * Feed the player, or set their satiety level.
 */
bool effect_handler_NOURISH(effect_handler_context_t *context)
{
	int amount = effect_calculate_value(context, false);
	amount *= z_info->food_value;

	/*
	 * A mouth that ordinary food does not suit (PLR-13).
	 *
	 * Zangband's beak, rock-eating and vampirism mutations all set
	 * `TR_CANT_EAT`, and its eat command gives such a character `pval / 20`
	 * -- a twentieth of the value ([cmd6.c:137](../archive/zangband/src/cmd6.c#L137)).
	 *
	 * Scoped to edible things on purpose. Zangband tests the flag inside
	 * `do_cmd_eat_food()` and nowhere else, while 4.2 reaches this handler
	 * from potions and mushrooms and a class power as well -- so a beaked
	 * character still gets the full incidental nourishment out of a potion of
	 * Cure Light Wounds, which is what Zangband does too.
	 */
	/*
	 * And a mouth that wants blood (PLR-01).
	 *
	 * A Vampire gets `pval / 10` from food
	 * ([cmd6.c:102](../archive/zangband/src/cmd6.c#L102)) -- twice what a
	 * beaked character manages, but still a tenth of a meal.  Tested before
	 * `CANT_EAT` because Zangband tests it first, so a Vampire that acquires
	 * that flag from a mutation keeps the better of the two rates rather than
	 * dropping to a twentieth.
	 */
	if (context->subtype == 0 && amount > 0
			&& player_has(player, PF_BLOOD_DIET)
			&& context->obj && tval_is_edible(context->obj)) {
		amount /= 10;
		msg("Mere victuals hold scant sustenance for a being such as yourself.");
		if (player->timed[TMD_FOOD] < PY_FOOD_HUNGRY)
			msg("Your hunger can only be satisfied with fresh blood!");
	} else if (context->subtype == 0 && amount > 0
			&& player_of_has(player, OF_CANT_EAT)
			&& context->obj && tval_is_edible(context->obj)) {
		amount /= 20;
		msg("This is poor sustenance for you.");
	}

	if (context->subtype == 0) {
		/* Increase food level by amount */
		player_inc_timed(player, TMD_FOOD, MAX(amount, 0), false,
			context->origin.what != SRC_PLAYER || !context->aware,
			false);
	} else if (context->subtype == 1) {
		/* Decrease food level by amount */
		player_dec_timed(player, TMD_FOOD, MAX(amount, 0), false,
			context->origin.what != SRC_PLAYER || !context->aware);
	} else if (context->subtype == 2) {
		/* Set food level to amount, vomiting if necessary */
		bool message = player->timed[TMD_FOOD] > amount;
		if (message) {
			msg("You vomit!");
		}
		player_set_timed(player, TMD_FOOD, MAX(amount, 0), false,
			context->origin.what != SRC_PLAYER || !context->aware);
	} else if (context->subtype == 3) {
		/* Increase food level to amount if needed */
		if (player->timed[TMD_FOOD] < amount) {
			player_set_timed(player, TMD_FOOD, MAX(amount + 1, 0),
				false, context->origin.what != SRC_PLAYER
				|| !context->aware);
		}
	} else {
		return false;
	}
	context->ident = true;
	return true;
}

bool effect_handler_CRUNCH(effect_handler_context_t *context)
{
	if (one_in_(2))
		msg("It's crunchy.");
	else
		msg("It nearly breaks your tooth!");
	context->ident = true;
	return true;
}

/**
 * Cure a player status condition.
 */
bool effect_handler_CURE(effect_handler_context_t *context)
{
	int type = context->subtype;
	(void) player_clear_timed(player, type, true,
		context->origin.what != SRC_PLAYER || !context->aware);
	context->ident = true;
	return true;
}

/**
 * Set a (positive or negative) player status condition.
 */
bool effect_handler_TIMED_SET(effect_handler_context_t *context)
{
	int amount = effect_calculate_value(context, false);
	player_set_timed(player, context->subtype, MAX(amount, 0), true,
		context->origin.what != SRC_PLAYER || !context->aware);
	context->ident = true;
	return true;

}

/**
 * Extend a (positive or negative) player status condition.
 * If context->other is set, increase by that amount if the player already
 * has the status
 */
bool effect_handler_TIMED_INC(effect_handler_context_t *context)
{
	int amount = effect_calculate_value(context, false);
	struct monster *t_mon = monster_target_monster(context);
	struct loc decoy = cave_find_decoy(cave);

	context->ident = true;

	/* Destroy decoy if it's a monster attack */
	if (cave->mon_current > 0 && decoy.y && decoy.x) {
		square_destroy_decoy(cave, decoy);
		return true;
	}

	/* Check for monster targeting another monster */
	if (t_mon) {
		int mon_tmd_effect = -1;

		/* Will do until monster and player timed effects are fused */
		switch (context->subtype) {
			case TMD_CONFUSED: {
				mon_tmd_effect = MON_TMD_CONF;
				break;
			}
			case TMD_SLOW: {
				mon_tmd_effect = MON_TMD_SLOW;
				break;
			}
			case TMD_PARALYZED: {
				mon_tmd_effect = MON_TMD_HOLD;
				break;
			}
			case TMD_BLIND: {
				mon_tmd_effect = MON_TMD_STUN;
				break;
			}
			case TMD_AFRAID: {
				mon_tmd_effect = MON_TMD_FEAR;
				break;
			}
			case TMD_AMNESIA: {
				mon_tmd_effect = MON_TMD_SLEEP;
				break;
			}
			default: {
				break;
			}
		}
		if (mon_tmd_effect >= 0) {
			mon_inc_timed(t_mon, mon_tmd_effect, MAX(amount, 0), 0);
		}
		return true;
	}

	if (!player->timed[context->subtype] || !context->other) {
		player_inc_timed(player, context->subtype, MAX(amount, 0), true,
			context->origin.what != SRC_PLAYER || !context->aware,
			true);
	} else {
		player_inc_timed(player, context->subtype, context->other, true,
			context->origin.what != SRC_PLAYER || !context->aware,
			true);
	}
	return true;
}

/**
 * Extend a (positive or negative) player status condition unresistably.
 * If context->other is set, increase by that amount if the player already
 * has the status
 */
bool effect_handler_TIMED_INC_NO_RES(effect_handler_context_t *context)
{
	int amount = effect_calculate_value(context, false);

	if (!player->timed[context->subtype] || !context->other)
		player_inc_timed(player, context->subtype, MAX(amount, 0),
			true,
			context->origin.what != SRC_PLAYER || !context->aware,
			false);
	else
		player_inc_timed(player, context->subtype, context->other, true,
			context->origin.what != SRC_PLAYER || !context->aware,
			false);
	context->ident = true;
	return true;
}

/**
 * Extend a (positive or negative) monster status condition.
 */
bool effect_handler_MON_TIMED_INC(effect_handler_context_t *context)
{
	assert(context->origin.what == SRC_MONSTER);

	int amount = effect_calculate_value(context, false);
	struct monster *mon = cave_monster(cave, context->origin.which.monster);

	if (mon) {
		mon_inc_timed(mon, context->subtype, MAX(amount, 0), 0);
		context->ident = true;
	}

	return true;
}

/**
 * Reduce a (positive or negative) player status condition.
 * If context->other is set, decrease by the current value / context->other
 */
bool effect_handler_TIMED_DEC(effect_handler_context_t *context)
{
	int amount = effect_calculate_value(context, false);
	if (context->other)
		amount = player->timed[context->subtype] / context->other;
	(void) player_dec_timed(player, context->subtype, MAX(amount, 0), true,
		context->origin.what != SRC_PLAYER || !context->aware);
	context->ident = true;
	return true;
}

/**
 * Create a glyph.
 */
bool effect_handler_GLYPH(effect_handler_context_t *context)
{
	struct loc decoy = cave_find_decoy(cave);

	/* Always notice */
	context->ident = true;

	/* Only one decoy at a time */
	if (!loc_is_zero(decoy) && (context->subtype == GLYPH_DECOY)) {
		msg("You can only deploy one decoy at a time.");
		return false;
	}

	/* See if the effect works */
	if (!square_istrappable(cave, player->grid)) {
		msg("There is no clear floor on which to cast the spell.");
		return false;
	}

	/* Push objects off the grid */
	if (square_object(cave, player->grid))
		push_object(player->grid);

	/* Create a glyph */
	square_add_glyph(cave, player->grid, context->subtype);

	return true;
}

/**
 * Create a web.
 */
bool effect_handler_WEB(effect_handler_context_t *context)
{
	int rad = 1;
	struct monster *mon = NULL;
	struct loc grid;

	/* Get the monster creating */
	if (cave->mon_current > 0) {
		mon = cave_monster(cave, cave->mon_current);
	} else {
		/* Player can't currently create webs */
		return false;
	}

	/* Always notice */
	context->ident = true;

	/* Increase the radius for higher spell power */
	if (mon->race->spell_power > 40) rad++;
	if (mon->race->spell_power > 80) rad++;

	/* Check within the radius for clear floor */
	for (grid.y = mon->grid.y - rad; grid.y <= mon->grid.y + rad; grid.y++) {
		for (grid.x = mon->grid.x - rad; grid.x <= mon->grid.x + rad; grid.x++){
			if (distance(grid, mon->grid) > rad ||
				!square_in_bounds_fully(cave, grid)) continue;

			/* Require a floor grid with no existing traps or glyphs */
			if (!square_iswebbable(cave, grid)) continue;

			/* Create a web */
			square_add_web(cave, grid);
		}
	}

	return true;
}

/**
 * Restore a stat; the stat index is context->subtype
 */
bool effect_handler_RESTORE_STAT(effect_handler_context_t *context)
{
	int stat = context->subtype;

	/* ID */
	context->ident = true;

	/* Check bounds */
	if (stat < 0 || stat >= STAT_MAX) return false;

	/* Not needed */
	if (player->stat_cur[stat] == player->stat_max[stat])
		return true;

	/* Restore */
	player->stat_cur[stat] = player->stat_max[stat];

	/* Recalculate bonuses */
	player->upkeep->update |= (PU_BONUS);
	update_stuff(player);

	/* Message */
	msgt(MSG_RECOVER, "You feel less %s.", desc_stat(stat, false));

	return (true);
}

/**
 * Drain a stat temporarily.  The stat index is context->subtype.
 */
bool effect_handler_DRAIN_STAT(effect_handler_context_t *context)
{
	int stat = context->subtype;
	int flag = sustain_flag(stat);

	/* Bounds check */
	if (flag < 0) return false;

	/* ID */
	context->ident = true;

	/*
	 * Sustain -- which fails one time in thirteen in nightmare mode (BAL-15,
	 * [effects.c:2807](../archive/zangband/src/effects.c#L2807)).
	 *
	 * §2.8.3 calls this plausibly the cruellest thing in the mode, and the
	 * spoiler does not mention sustains at all. A sustain is a property you
	 * buy and then stop thinking about; one that holds twelve times in
	 * thirteen is a different item from one that holds.
	 */
	if (player_of_has(player, flag)
			&& !(OPT(player, birth_nightmare) && one_in_(13))) {
		/* Notice effect */
		equip_learn_flag(player, flag);

		/* Message */
		msg("You feel very %s for a moment, but the feeling passes.",
				   desc_stat(stat, false));

		return (true);
	}

	/*
	 * Attempt to reduce the stat -- permanently, twelve times in thirteen,
	 * in nightmare mode ([effects.c:2818](../archive/zangband/src/effects.c#L2818)).
	 *
	 * The archive writes the condition as `!one_in_(13)`, so the drain is
	 * temporary on the same one-in-thirteen roll the sustain fails on. Two
	 * separate rolls there and two here; they are not the same draw and were
	 * never meant to be.
	 */
	if (player_stat_dec(player, stat,
			OPT(player, birth_nightmare) && !one_in_(13))){
		int dam = effect_calculate_value(context, false);
		char dam_text[32] = "";

		dam = player_apply_damage_reduction(player, dam);

		/* Notice effect */
		equip_learn_flag(player, flag);

		/* Message */
		if (dam > 0 && OPT(player, show_damage)) {
			strnfmt(dam_text, sizeof(dam_text), " (%d)", dam);
		}
		msgt(MSG_DRAIN_STAT, "You feel very %s.%s",
			desc_stat(stat, false), dam_text);
		take_hit(player, dam, "stat drain");
	}

	return (true);
}

/**
 * Lose a stat point permanently, in a stat other than the one specified
 * in context->subtype.
 */
bool effect_handler_LOSE_RANDOM_STAT(effect_handler_context_t *context)
{
	int safe_stat = context->subtype;
	int loss_stat = randint1(STAT_MAX - 1);

	/* Avoid the safe stat */
	loss_stat = (loss_stat + safe_stat) % STAT_MAX;

	/* Attempt to reduce the stat */
	if (player_stat_dec(player, loss_stat, true)) {
		msgt(MSG_DRAIN_STAT, "You feel very %s.", desc_stat(loss_stat, false));
	}

	/* ID */
	context->ident = true;

	return (true);
}


/**
 * Gain a stat point.  The stat index is context->subtype.
 *
 * ZangbandTK: with context->other set, restore the stat first, as Zangband's
 * do_inc_stat() does ([effects.c:2855](../archive/zangband/src/effects.c#L2855))
 * for a Chaos patron's gifts (DEC-167).  A drained stat that is already at its
 * limit is still put back, and says so.
 */
bool effect_handler_GAIN_STAT(effect_handler_context_t *context)
{
	int stat = context->subtype;
	bool restored = false;

	if (stat < 0 || stat >= STAT_MAX) return false;

	if (context->other && player->stat_cur[stat] < player->stat_max[stat]) {
		player->stat_cur[stat] = player->stat_max[stat];
		player->upkeep->update |= (PU_BONUS);
		player->upkeep->redraw |= (PR_STATS);
		restored = true;
	}

	/* Attempt to increase */
	if (player_stat_inc(player, stat)) {
		msg("You feel very %s!", desc_stat(stat, true));
	} else if (restored) {
		msgt(MSG_RECOVER, "You feel less %s.", desc_stat(stat, false));
	}

	/* Notice */
	context->ident = true;

	return (true);
}

/**
 * Restores any drained experience
 */
bool effect_handler_RESTORE_EXP(effect_handler_context_t *context)
{
	/* Restore experience */
	if (player->exp < player->max_exp) {
		/* Message */
		if (context->origin.what != SRC_NONE)
			msgt(MSG_RECOVER, "You feel your life energies returning.");
		player_exp_gain(player, player->max_exp - player->exp);

		/* Recalculate max. hitpoints */
		update_stuff(player);
	}

	/* Did something */
	context->ident = true;

	return (true);
}

/**
 * Note the divisor of 2, a slight hack to simplify food description.
 *
 * ZangbandTK: context->other, when set, is the most this can give.  A Chaos
 * patron's "Well done, mortal!" is half your experience plus ten, and no more
 * than 100,000 ([xtra2.c:3159](../archive/zangband/src/xtra2.c#L3159)); the
 * half comes from the divisor and the PLAYER_EXP base, and the cap from here
 * (DEC-167).
 */
bool effect_handler_GAIN_EXP(effect_handler_context_t *context)
{
	int amount = effect_calculate_value(context, false);
	if (player->exp < PY_MAX_EXP) {
		int32_t gain = amount / 2;

		if (context->other > 0 && gain > context->other)
			gain = context->other;

		msg("You feel more experienced.");
		player_exp_gain(player, gain);
	}
	context->ident = true;

	return true;
}

/**
 * Take experience away (ZangbandTK, PLR-05).
 *
 * 4.2 has GAIN_EXP and no mirror of it: losing experience happens, but only
 * from inside monster attacks and traps, never from a data-driven effect.  A
 * Chaos-Warrior's patron needs to be able to say "thou hast learned nothing"
 * and mean it, and there is nothing specific to patrons here -- a trap or a
 * monster spell could use it equally well.
 *
 * With context->other set, Hold Life does not stand in the way.  A patron
 * taking back what it thinks you did not deserve is not a drain, and
 * Zangband's lose_exp() never asks ([xtra2.c:3171](../archive/zangband/src/xtra2.c#L3171),
 * DEC-167).
 */
bool effect_handler_LOSE_EXP(effect_handler_context_t *context)
{
	int amount = effect_calculate_value(context, false);
	bool held = !context->other && player_of_has(player, OF_HOLD_LIFE);

	if (player->exp > 0 && !held) {
		msgt(MSG_DRAIN_EXP, "You feel your memories fade.");
		player_exp_lose(player, amount / 2, false);
	} else if (held) {
		equip_learn_flag(player, OF_HOLD_LIFE);
		msg("You feel your memories fade for a moment, but they return.");
	}

	context->ident = true;

	return true;
}

/**
 * Drain some light from the player's light source, if possible
 */
bool effect_handler_DRAIN_LIGHT(effect_handler_context_t *context)
{
	int drain = effect_calculate_value(context, false);

	int light_slot = slot_by_name(player, "light");
	struct object *obj = slot_object(player, light_slot);

	if (obj && !of_has(obj->flags, OF_NO_FUEL) && (obj->timeout > 0)) {
		/* Reduce fuel */
		obj->timeout -= drain;
		if (obj->timeout < 1) obj->timeout = 1;

		/* Notice */
		if (!player->timed[TMD_BLIND]) {
			msg("Your light dims.");
			context->ident = true;
		}

		/* Redraw stuff */
		player->upkeep->redraw |= (PR_EQUIP);
	}

	return true;
}

/**
 * Drain mana from the player, healing the caster.
 */
bool effect_handler_DRAIN_MANA(effect_handler_context_t *context)
{
	int drain = effect_calculate_value(context, false);
	bool monster = context->origin.what != SRC_TRAP;
	char m_name[80];
	struct monster *mon = NULL;
	struct monster *t_mon = monster_target_monster(context);
	struct loc decoy = cave_find_decoy(cave);

	context->ident = true;

	if (monster) {
		assert(context->origin.what == SRC_MONSTER);

		mon = cave_monster(cave, context->origin.which.monster);

		/* Get the monster name (or "it") */
		monster_desc(m_name, sizeof(m_name), mon, MDESC_STANDARD);
	}

	/* Target is another monster - disenchant it */
	if (t_mon) {
		mon_inc_timed(t_mon, MON_TMD_DISEN, MAX(drain, 0), 0);
		return true;
	}

	/* Target was a decoy - destroy it */
	if (decoy.y && decoy.x) {
		square_destroy_decoy(cave, decoy);
		return true;
	}

	/* The player has no mana */
	if (!player->csp) {
		msg("The draining fails.");
		if (monster) {
			update_smart_learn(mon, player, 0, PF_NO_MANA, -1);
		}
		return true;
	}

	/* Drain the given amount if the player has that much, or all of it */
	if (drain >= player->csp) {
		drain = player->csp;
		player->csp = 0;
		player->csp_frac = 0;
	} else {
		player->csp -= drain;
	}

	/* Heal the monster */
	if (monster) {
		if (mon->hp < mon->maxhp) {
			mon->hp += (6 * drain);
			if (mon->hp > mon->maxhp)
				mon->hp = mon->maxhp;

			/* Redraw (later) if needed */
			if (player->upkeep->health_who == mon)
				player->upkeep->redraw |= (PR_HEALTH);

			/* Special message */
			if (monster_is_visible(mon))
				msg("%s appears healthier.", m_name);
		}
	}

	/* Redraw mana */
	player->upkeep->redraw |= PR_MANA;

	return true;
}

bool effect_handler_RESTORE_MANA(effect_handler_context_t *context)
{
	int amount = effect_calculate_value(context, false);
	if (!amount) amount = player->msp;
	if (player->csp < player->msp) {
		player->csp += amount;
		if (player->csp > player->msp) {
			player->csp = player->msp;
			player->csp_frac = 0;
			msg("You feel your head clear.");
		} else
			msg("You feel your head clear somewhat.");
		player->upkeep->redraw |= (PR_MANA);
	}
	context->ident = true;

	return true;
}

/**
 * Attempt to uncurse an object
 */
bool effect_handler_REMOVE_CURSE(effect_handler_context_t *context)
{
	const char *prompt = "Uncurse which item? ";
	const char *rejmsg = "You have no curses to remove.";
	int itemmode = (USE_EQUIP | USE_INVEN | USE_QUIVER | USE_FLOOR);
	int strength = effect_calculate_value(context, false);
	struct object *obj = NULL;
	char dice_string[20];

	context->ident = true;

	if (context->cmd) {
		if (cmd_get_item(context->cmd, "tgtitem", &obj, prompt,
				rejmsg, item_tester_uncursable, itemmode)) {
			return false;
		}
	} else if (!get_item(&obj, prompt, rejmsg, 0, item_tester_uncursable,
			itemmode))
		return false;

	/* Get the possible dice strings */
	if ((context->value.dice == 1) && context->value.base) {
		strnfmt(dice_string, sizeof(dice_string), "%d+d%d",
				context->value.base, context->value.sides);
	} else if (context->value.dice && context->value.base) {
		strnfmt(dice_string, sizeof(dice_string), "%d+%dd%d",
				context->value.base, context->value.dice, context->value.sides);
	} else if (context->value.dice == 1) {
		strnfmt(dice_string, sizeof(dice_string), "d%d", context->value.sides);
	} else if (context->value.dice) {
		strnfmt(dice_string, sizeof(dice_string), "%dd%d",
				context->value.dice, context->value.sides);
	} else {
		strnfmt(dice_string, sizeof(dice_string), "%d", context->value.base);
	}

	return uncurse_object(obj, strength, dice_string);
}

/**
 * Set word of recall as appropriate
 */
bool effect_handler_RECALL(effect_handler_context_t *context)
{
	int target_depth;
	context->ident = true;

	/* No recall */
	if (OPT(player, birth_no_recall) && !player->total_winner) {
		msg("Nothing happens.");
		return true;
	}

	/* No recall from quest levels with force_descend */
	if (OPT(player, birth_force_descend)
			&& is_quest(player, player->depth)) {
		msg("Nothing happens.");
		return true;
	}

	/* No recall from single combat */
	if (player->upkeep->arena_level) {
		msg("Nothing happens.");
		return true;
	}

	/* Warn the player if they're descending to an unrecallable level */
	target_depth = dungeon_get_next_level(player, player->max_depth, 1);
	if (OPT(player, birth_force_descend) && !(player->depth)
			&& is_quest(player, target_depth)) {
		if (!get_check("Are you sure you want to descend? ")) {
			return false;
		}
	}

	/* Activate recall */
	if (!player->word_recall) {
		/*
		 * Reset recall depth -- against this dungeon's own record, which is
		 * where recall brings the player back to (WLD-14), rather than the
		 * deepest they have been anywhere.  Asked against that, the question
		 * came up at the bottom of a shallow dungeon, where recall would bring
		 * them straight back anyway; and a yes set only the player's own
		 * depths, which recall back down does not read, so it did nothing.
		 *
		 * A yes sets the recall depth and nothing else.  4.2's also lowered
		 * the deepest the character has been, because that was the recall
		 * depth there; here it is a separate thing -- the inns pitch their work
		 * from it and the character sheet shows it -- and turning back should
		 * not unmake it.  Not asked under forced descent, whose recall always
		 * goes one below the deepest level, so a yes would change nothing.
		 */
		if (player->depth > 0) {
			if (player->depth != player_dungeon_recall_depth(player)
					&& !OPT(player, birth_levels_persist)
					&& !OPT(player, birth_force_descend)) {
				if (get_check("Set recall depth to current depth? ")) {
					player->recall_depth = player->depth;
					player_set_dungeon_recall_depth(player, player->depth);
				}
			} else {
				player->recall_depth = player->max_depth;
			}
		} else {
			if (OPT(player, birth_levels_persist)) {
				/* Persistent levels players get to choose */
				if (!player_get_recall_depth(player)) return false;
			}
		}

		player->word_recall = randint0(20) + 15;
		msg("The air about you becomes charged...");
	} else {
		/* Deactivate recall */
		if (!get_check("Word of Recall is already active.  Do you want to cancel it? "))
			return false;

		player->word_recall = 0;
		msg("A tension leaves the air around you...");
	}

	/* Redraw status line */
	player->upkeep->redraw |= PR_STATUS;
	handle_stuff(player);

	return true;
}

/**
 * Choose the level word of recall brings you back to in this dungeon: Trump's
 * Reset Recall (Zangband, cmd5.c:1980).
 *
 * Anywhere from the dungeon's own first level to the deeper of where you stand
 * and where recall would take you now -- so the way back down can be brought
 * nearer the surface, or put back where it was, but never below anywhere you
 * have been.  Zangband's range, prompt and default, and its dungeon-only rule:
 * in the open there is no dungeon to set it in, and the spell is not cast.
 */
bool effect_handler_RESET_RECALL(effect_handler_context_t *context)
{
	const struct dun_type *type;
	char buf[16];
	int shallowest, deepest, depth;

	context->ident = true;

	if (player->depth <= 0 || !player->dungeon) {
		msg("You must be in a dungeon to set where recall brings you back.");
		return false;
	}

	type = dun_type_by_index(player->dungeon - 1);
	shallowest = type ? MAX(type->min_depth, 1) : 1;
	deepest = MAX(player->depth, player_dungeon_recall_depth(player));
	if (deepest < shallowest) deepest = shallowest;

	/* The deepest is offered, as Zangband offered it. */
	strnfmt(buf, sizeof(buf), "%d", deepest);
	if (!get_string(format("Reset to which level (%d-%d)? ", shallowest,
			deepest), buf, sizeof(buf)))
		return false;

	depth = MIN(MAX(atoi(buf), shallowest), deepest);
	player_set_dungeon_recall_depth(player, depth);
	msg("Recall depth set to level %d.", depth);

	return true;
}

bool effect_handler_DEEP_DESCENT(effect_handler_context_t *context)
{
	/* Calculate target depth */
	int target_increment = (4 / z_info->stair_skip) + 1;
	int target_depth = dungeon_get_next_level(player, player->max_depth,
		target_increment);

	if (target_depth > player->depth) {
		msgt(MSG_TPLEVEL, "The air around you starts to swirl...");
		player->deep_descent = 3 + randint1(4);

		/* Redraw status line */
		player->upkeep->redraw |= PR_STATUS;
		handle_stuff(player);
	} else {
		msgt(MSG_TPLEVEL, "You sense a malevolent presence blocking passage to the levels below.");
	}
	context->ident = true;
	return true;
}

bool effect_handler_ALTER_REALITY(effect_handler_context_t *context)
{
	/* Don't allow in single combat arenas. */
	if (player->upkeep->arena_level) return true;
	msg("The world changes!");
	dungeon_change_level(player, player->depth);
	context->ident = true;
	return true;
}

/**
 * Map an area around a point, usually the player.
 * The height to map above and below the player is context->y,
 * the width either side of the player context->x.
 * For player level dependent areas, we use the hack of applying value dice
 * and sides as the height and width.
 */
bool effect_handler_MAP_AREA(effect_handler_context_t *context)
{
	/*
	 * Knowing a place without walking it (ZangbandTK, PLR-20).  Zangband put
	 * this on its detection routine ([cave.c:3068](../archive/zangband/src/cave.c#L3068));
	 * 4.2 splits detection across a dozen effects and maps the level with one,
	 * so the one is where it goes.
	 */
	virtue_change(player, V_KNOWLEDGE, 1);
	virtue_change(player, V_ENLIGHTEN, 1);

	int i, x, y;
	int x1, x2, y1, y2;
	int dist_y = context->y ? context->y : context->value.dice;
	int dist_x = context->x ? context->x : context->value.sides;
	struct loc centre = origin_get_loc(context->origin);

	/* Pick an area to map */
	y1 = centre.y - dist_y;
	y2 = centre.y + dist_y;
	x1 = centre.x - dist_x;
	x2 = centre.x + dist_x;

	/* Drag the co-ordinates into the dungeon */
	if (y1 < 0) y1 = 0;
	if (x1 < 0) x1 = 0;
	if (y2 > cave->height - 1) y2 = cave->height - 1;
	if (x2 > cave->width - 1) x2 = cave->width - 1;

	/* Scan the dungeon */
	for (y = y1; y < y2; y++) {
		for (x = x1; x < x2; x++) {
			struct loc grid = loc(x, y);

			/* Some squares can't be mapped */
			if (square_isno_map(cave, grid)) continue;

			/* All non-walls are "checked" */
			if (!square_seemslikewall(cave, grid)) {
				if (!square_in_bounds_fully(cave, grid)) continue;

				/* Memorize normal features */
				if (!square_isfloor(cave, grid))
					square_memorize(cave, grid);

				/* Memorize known walls */
				for (i = 0; i < 8; i++) {
					int yy = y + ddy_ddd[i];
					int xx = x + ddx_ddd[i];

					/* Memorize walls (etc) */
					if (square_seemslikewall(cave, loc(xx, yy)))
						square_memorize(cave, loc(xx, yy));
				}
			}

			/*
			 * Forget grids that are both unprocessed and
			 * misremembered in the mapping area.
			 */
			if (square_ismemorybad(cave, grid)) {
				square_forget(cave, grid);
			}
		}
	}

	/* Unmark grids */
	for (y = y1 - 1; y < y2 + 1; y++) {
		for (x = x1 - 1; x < x2 + 1; x++) {
			struct loc grid = loc(x, y);
			if (!square_in_bounds(cave, grid)) continue;
			square_unmark(cave, grid);
		}
	}

	/* Fully update the visuals */
	player->upkeep->update |= (PU_UPDATE_VIEW | PU_MONSTERS);

	/* Redraw whole map, monster list */
	player->upkeep->redraw |= (PR_MAP | PR_MONLIST | PR_ITEMLIST);

	/* Notice */
	context->ident = true;

	return true;
}

/**
 * Put a stretch of the world map in front of the player (ZangbandTK).
 *
 * The map fragment's effect: the nearest town or way down they have not found,
 * and every block within the effect's base value of it.  wild_map_fragment()
 * says how the stretch is chosen.  The message says which way it lies, since
 * the place is usually beyond the edge of what they have seen and the map is
 * no use if you cannot tell where to start walking.
 *
 * A fragment that would show nothing new is not used up.  That only happens to
 * someone who has seen the whole world, and the price is too high to take for
 * telling them so.
 */
bool effect_handler_MAP_WORLD(effect_handler_context_t *context)
{
	int size = z_info->wild_block_size;
	int radius = MAX(1, context->value.base);
	struct loc here = loc(player->wild_grid.x / size,
						  player->wild_grid.y / size);
	struct loc centre;
	const char *name, *way;
	bool down;

	context->ident = true;

	if (!wild || !wild_map_fragment(wild, player->wild_grid, radius, &centre,
									 &name, &down)) {
		msg("The map shows nothing you do not already know.");
		return false;
	}

	way = wild_compass(here, centre);

	if (name && way)
		msg("You find %s %s the map, away to the %s.", name,
			down ? "marked on" : "on", way);
	else if (name)
		msg("You find %s %s the map.", name, down ? "marked on" : "on");
	else if (way)
		msg("The map shows country you have not seen, away to the %s.", way);
	else
		msg("The map shows country you have not seen.");

	player->upkeep->redraw |= PR_MAP;

	return true;
}

/**
 * Map an area around the recently detected monsters.
 * The height to map above and below each monster is context->y,
 * the width either side of each monster context->x.
 * For player level dependent areas, we use the hack of applying value dice
 * and sides as the height and width.
 */
bool effect_handler_READ_MINDS(effect_handler_context_t *context)
{
	int i;
	int dist_y = context->y ? context->y : context->value.dice;
	int dist_x = context->x ? context->x : context->value.sides;
	bool found = false;

	/* Scan monsters */
	for (i = 1; i < cave_monster_max(cave); i++) {
		struct monster *mon = cave_monster(cave, i);

		/* Skip dead monsters */
		if (!mon->race) continue;

		/* Detect all appropriate monsters */
		if (mflag_has(mon->mflag, MFLAG_MARK)) {
			/* Map around it */
			effect_simple(EF_MAP_AREA, source_monster(i), "0", 0, 0, 0,
						  dist_y, dist_x, NULL);
			found = true;
		}
	}

	if (found) {
		msg("Images form in your mind!");
		context->ident = true;
	}

	return true;
}

/**
 * Detect traps around the player.  The height to detect above and below the
 * player is context->y, the width either side of the player context->x.
 */
bool effect_handler_DETECT_TRAPS(effect_handler_context_t *context)
{
	int x, y;
	int x1, x2, y1, y2;

	bool detect = false;

	struct object *obj;

	/* Pick an area to detect */
	y1 = player->grid.y - context->y;
	y2 = player->grid.y + context->y;
	x1 = player->grid.x - context->x;
	x2 = player->grid.x + context->x;

	if (y1 < 0) y1 = 0;
	if (x1 < 0) x1 = 0;
	if (y2 > cave->height - 1) y2 = cave->height - 1;
	if (x2 > cave->width - 1) x2 = cave->width - 1;


	/* Scan the dungeon */
	for (y = y1; y < y2; y++) {
		for (x = x1; x < x2; x++) {
			struct loc grid = loc(x, y);

			if (!square_in_bounds_fully(cave, grid)) continue;

			/* Detect traps */
			if (square_isplayertrap(cave, grid))
				/* Reveal trap */
				if (square_reveal_trap(cave, grid, true, false))
					detect = true;

			/* Scan all objects in the grid to look for traps on chests */
			for (obj = square_object(cave, grid); obj; obj = obj->next) {
				/* Skip anything not a trapped chest */
				if (!is_trapped_chest(obj)
						|| ignore_item_ok(player, obj)) {
					continue;
				}

				/* Identify once */
				if (!obj->known || obj->known->pval != obj->pval) {
					/* Hack - see the object */
					object_see(player, obj);

					/* Know the trap */
					obj->known->pval = obj->pval;

					/* We found something to detect */
					detect = true;
				}
			}
			/* Mark as trap-detected */
			sqinfo_on(square(cave, loc(x, y))->info, SQUARE_DTRAP);
		}
	}

	/* Describe */
	if (detect)
		msg("You sense the presence of traps!");

	/* Trap detection always makes you aware, even if no traps are present */
	else
		msg("You sense no traps.");

	/* Notice */
	context->ident = true;

	return true;
}

/**
 * Detect doors around the player.  The height to detect above and below the
 * player is context->y, the width either side of the player context->x.
 */
bool effect_handler_DETECT_DOORS(effect_handler_context_t *context)
{
	int x, y;
	int x1, x2, y1, y2;

	bool doors = false;

	/* Pick an area to detect */
	y1 = player->grid.y - context->y;
	y2 = player->grid.y + context->y;
	x1 = player->grid.x - context->x;
	x2 = player->grid.x + context->x;

	if (y1 < 0) y1 = 0;
	if (x1 < 0) x1 = 0;
	if (y2 > cave->height - 1) y2 = cave->height - 1;
	if (x2 > cave->width - 1) x2 = cave->width - 1;

	/* Scan the dungeon */
	for (y = y1; y < y2; y++) {
		for (x = x1; x < x2; x++) {
			struct loc grid = loc(x, y);

			if (!square_in_bounds_fully(cave, grid)) continue;

			if (square_issecretdoor(cave, grid)) {
				/* Detect secret doors */
				/* Put an actual door */
				place_closed_door(cave, grid);

				/* Memorize */
				square_memorize(cave, grid);
				square_light_spot(cave, grid);

				/* Obvious */
				doors = true;
			} else if (square_isdoor(cave, grid)) {
				/* Detect other types of doors. */
				if (square_ismemorybad(cave, grid)) {
					square_memorize(cave, grid);
					square_light_spot(cave, grid);
					doors = true;
				}
			} else if (square_isdoor(player->cave, grid)
					&& square_ismemorybad(cave, grid)) {
				/*
				 * Forget misremembered doors in the mapping
				 * area.
				 */
				square_forget(cave, grid);
			}
		}
	}

	/* Describe */
	if (doors)
		msg("You sense the presence of doors!");
	else if (context->aware)
		msg("You sense no doors.");

	context->ident = true;

	return true;
}

/**
 * Detect stairs around the player.  The height to detect above and below the
 * player is context->y, the width either side of the player context->x.
 */
bool effect_handler_DETECT_STAIRS(effect_handler_context_t *context)
{
	int x, y;
	int x1, x2, y1, y2;

	bool stairs = false;

	/* Pick an area to detect */
	y1 = player->grid.y - context->y;
	y2 = player->grid.y + context->y;
	x1 = player->grid.x - context->x;
	x2 = player->grid.x + context->x;

	if (y1 < 0) y1 = 0;
	if (x1 < 0) x1 = 0;
	if (y2 > cave->height - 1) y2 = cave->height - 1;
	if (x2 > cave->width - 1) x2 = cave->width - 1;

	/* Scan the dungeon */
	for (y = y1; y < y2; y++) {
		for (x = x1; x < x2; x++) {
			struct loc grid = loc(x, y);

			if (!square_in_bounds_fully(cave, grid)) continue;

			/* Detect stairs */
			if (square_isstairs(cave, grid)) {
				/* Memorize */
				square_memorize(cave, grid);
				square_light_spot(cave, grid);

				/* Obvious */
				stairs = true;
			}
		}
	}

	/* Describe */
	if (stairs)
		msg("You sense the presence of stairs!");
	else if (context->aware)
		msg("You sense no stairs.");

	context->ident = true;
	return true;
}


/**
 * Detect buried gold around the player.  The height to detect above and below
 * the player is context->y, the width either side of the player context->x.
 */
bool effect_handler_DETECT_ORE(effect_handler_context_t *context)
{
	int x, y;
	int x1, x2, y1, y2;

	bool gold_buried = false;

	/* Pick an area to detect */
	y1 = player->grid.y - context->y;
	y2 = player->grid.y + context->y;
	x1 = player->grid.x - context->x;
	x2 = player->grid.x + context->x;

	if (y1 < 0) y1 = 0;
	if (x1 < 0) x1 = 0;
	if (y2 > cave->height - 1) y2 = cave->height - 1;
	if (x2 > cave->width - 1) x2 = cave->width - 1;

	/* Scan the dungeon */
	for (y = y1; y < y2; y++) {
		for (x = x1; x < x2; x++) {
			struct loc grid = loc(x, y);

			if (!square_in_bounds_fully(cave, grid)) continue;

			/* Magma/Quartz + Known Gold */
			if (square_hasgoldvein(cave, grid)) {
				/* Memorize */
				square_memorize(cave, grid);
				square_light_spot(cave, grid);

				/* Detect */
				gold_buried = true;
			} else if (square_hasgoldvein(player->cave, grid)) {
				/* Something removed previously seen or
				 * detected buried gold.  Notice the change. */
				square_forget(cave, grid);
			}
		}
	}

	/* Message unless we're silently detecting */
	if (context->origin.what != SRC_NONE) {
		if (gold_buried) {
			msg("You sense the presence of buried treasure!");
		} else if (context->aware) {
			msg("You sense no buried treasure.");
		}
	}

	context->ident = true;
	return true;
}

/**
 * Help effect_handler_SENSE_GOLD() or effect_handler_SENSE_OBJECTS(): sense
 * objects of a given class about the player.  The range of detection in y
 * is within context->y of the player.  The range of detection in x is
 * within context->x of the player.
 */
static bool sense_stuff(effect_handler_context_t *context,
		bool (*pred)(const struct object*),
		const struct object_kind *unknown_kind)
{
	int x, y;
	int x1, x2, y1, y2;

	bool have_stuff = false;

	/* Pick an area to sense */
	y1 = player->grid.y - context->y;
	y2 = player->grid.y + context->y;
	x1 = player->grid.x - context->x;
	x2 = player->grid.x + context->x;

	if (y1 < 0) y1 = 0;
	if (x1 < 0) x1 = 0;
	if (y2 > cave->height - 1) y2 = cave->height - 1;
	if (x2 > cave->width - 1) x2 = cave->width - 1;

	/* Scan the area */
	for (y = y1; y <= y2; y++) {
		for (x = x1; x <= x2; x++) {
			struct loc grid = loc(x, y);
			struct object *obj = square_object(cave, grid);

			for (; !have_stuff && obj; obj = obj->next) {
				if ((*pred)(obj)
						&& (!obj->known
						|| obj->known->kind == unknown_kind
						|| !ignore_item_ok(player, obj))) {
					have_stuff = true;
				}
			}

			/*
			 * Become aware of the parts of the pile that match
			 * the predicate.  Forget remembered parts that match
			 * the predicate which are no longer there.
			 */
			square_sense_pile(cave, grid, pred);
		}
	}

	return have_stuff;
}

/**
 * Help effect_handler_DETECT_GOLD() and effect_handler_DETECT_OBJECTS():
 * detect objects of a given class around the player.  The range of detection
 * in y is within context->y of the player.  The range of detection in x is
 * within context->x of the player.
 */
static bool detect_stuff(effect_handler_context_t *context,
		bool (*pred)(const struct object*))
{
	int x, y;
	int x1, x2, y1, y2;

	bool have_stuff = false;

	/* Pick an area to detect */
	y1 = player->grid.y - context->y;
	y2 = player->grid.y + context->y;
	x1 = player->grid.x - context->x;
	x2 = player->grid.x + context->x;

	if (y1 < 0) y1 = 0;
	if (x1 < 0) x1 = 0;
	if (y2 > cave->height - 1) y2 = cave->height - 1;
	if (x2 > cave->width - 1) x2 = cave->width - 1;

	/* Scan the area */
	for (y = y1; y <= y2; y++) {
		for (x = x1; x <= x2; x++) {
			struct loc grid = loc(x, y);
			struct object *obj = square_object(cave, grid);

			/*
			 * Is there any object matching the predicate which is
			 * not ignored?
			 */
			for (; !have_stuff && obj; obj = obj->next) {
				if ((*pred)(obj) && !ignore_item_ok(player, obj)) {
					have_stuff = true;
				}
			}

			/*
			 * Mark the parts of the pile that match the predicate
			 * as seen.  Forget remembered parts that match the
			 * predicate which are no longer there.
			 */
			square_know_pile(cave, grid, pred);
		}
	}

	return have_stuff;
}

/**
 * Sense money on the floor around the player.
 */
bool effect_handler_SENSE_GOLD(effect_handler_context_t *context)
{
	bool money = sense_stuff(context, tval_is_money, unknown_gold_kind);

	if (money) {
		msg("You sense the presence of gold!");
	} else if (context->aware) {
		msg("You sense no gold.");
	}

	context->ident = true;
	return true;
}

/**
 * Detect money on the floor around the player.
 */
bool effect_handler_DETECT_GOLD(effect_handler_context_t *context)
{
	bool money = detect_stuff(context, tval_is_money);

	if (money) {
		msg("You detect the presence of gold!");
	} else if (context->aware) {
		msg("You detect no gold.");
	}

	context->ident = true;
	return true;
}

/**
 * Help effect_handler_SENSE_OBJECTS() and effect_handler_DETECT_OBJECTS():
 * negate tval_is_money().
 */
static bool tval_is_not_money(const struct object *o)
{
	return !tval_is_money(o);
}

/**
 * Sense objects which are not money around the player.
 */
bool effect_handler_SENSE_OBJECTS(effect_handler_context_t *context)
{
	bool objects = sense_stuff(context, tval_is_not_money,
		unknown_item_kind);

	if (objects) {
		msg("You sense the presence of objects!");
	} else if (context->aware) {
		msg("You sense no objects.");
	}

	/* Redraw object list */
	player->upkeep->redraw |= PR_ITEMLIST;

	context->ident = true;
	return true;
}

/**
 * Detect objects which are not money around the player.
 */
bool effect_handler_DETECT_OBJECTS(effect_handler_context_t *context)
{
	bool objects = detect_stuff(context, tval_is_not_money);

	if (objects) {
		msg("You detect the presence of objects!");
	} else if (context->aware) {
		msg("You detect no objects.");
	}

	/* Redraw object list */
	player->upkeep->redraw |= PR_ITEMLIST;

	context->ident = true;
	return true;
}

/**
 * Detect monsters which satisfy the given predicate around the player.
 * The height to detect above and below the player is y_dist,
 * the width either side of the player x_dist.
 */
static bool detect_monsters(int y_dist, int x_dist, monster_predicate pred)
{
	int i, x, y;
	int x1, x2, y1, y2;

	bool monsters = false;

	/* Set the detection area */
	y1 = player->grid.y - y_dist;
	y2 = player->grid.y + y_dist;
	x1 = player->grid.x - x_dist;
	x2 = player->grid.x + x_dist;

	if (y1 < 0) y1 = 0;
	if (x1 < 0) x1 = 0;
	if (y2 > cave->height - 1) y2 = cave->height - 1;
	if (x2 > cave->width - 1) x2 = cave->width - 1;

	/* Scan monsters */
	for (i = 1; i < cave_monster_max(cave); i++) {
		struct monster *mon = cave_monster(cave, i);

		/* Skip dead monsters */
		if (!mon->race) continue;

		/* Location */
		y = mon->grid.y;
		x = mon->grid.x;

		/* Only detect nearby monsters */
		if (x < x1 || y < y1 || x > x2 || y > y2) continue;

		/* Detect all appropriate, obvious monsters */
		if (pred(mon) && !monster_is_camouflaged(mon)) {
			/* Detect the monster */
			mflag_on(mon->mflag, MFLAG_MARK);
			mflag_on(mon->mflag, MFLAG_SHOW);

			/* Note invisible monsters */
			if (monster_is_invisible(mon)) {
				struct monster_lore *lore = get_lore(mon->race);
				rf_on(lore->flags, RF_INVISIBLE);
			}

			/* Update monster recall window */
			if (player->upkeep->monster_race == mon->race)
				/* Redraw stuff */
				player->upkeep->redraw |= (PR_MONSTER);

			/* Update the monster */
			update_mon(mon, cave, false);

			/* Detect */
			monsters = true;
		}
	}

	return monsters;
}

/**
 * Detect living monsters around the player.  The height to detect above and
 * below the player is context->y.  The width to either side of the player is
 * context->x.
 */
bool effect_handler_DETECT_LIVING_MONSTERS(effect_handler_context_t *context)
{
	bool monsters = detect_monsters(context->y, context->x, monster_is_living);

	if (monsters)
		msg("You sense life!");
	else if (context->aware)
		msg("You sense no life.");

	context->ident = true;
	return true;
}


/**
 * Detect visible monsters around the player; note that this means monsters
 * which are in principle visible, not monsters the player can currently see.
 *
 * The height to detect above and below the player is context->y.  The width
 * to either side of the player is context->x.
 */
bool effect_handler_DETECT_VISIBLE_MONSTERS(effect_handler_context_t *context)
{
	bool monsters = detect_monsters(context->y, context->x,
									monster_is_not_invisible);

	if (monsters)
		msg("You sense the presence of monsters!");
	else if (context->aware)
		msg("You sense no monsters.");

	context->ident = true;
	return true;
}


/**
 * Detect invisible monsters around the player.  The height to detect above and
 * below the player is context->y.  The width to either side of the player is
 * context->x.
 */
bool effect_handler_DETECT_INVISIBLE_MONSTERS(effect_handler_context_t *context)
{
	bool monsters = detect_monsters(context->y, context->x,
									monster_is_invisible);

	if (monsters)
		msg("You sense the presence of invisible creatures!");
	else if (context->aware)
		msg("You sense no invisible creatures.");

	context->ident = true;
	return true;
}

/**
 * Detect monsters susceptible to fear around the player.  The height to detect
 * above and below the player is context->y.  The width to either side of
 * the player is context->x.
 */
bool effect_handler_DETECT_FEARFUL_MONSTERS(effect_handler_context_t *context)
{
	bool monsters = detect_monsters(context->y, context->x, monster_is_fearful);

	if (monsters)
		msg("These monsters could provide good sport.");
	else if (context->aware)
		msg("You smell no fear in the air.");

	context->ident = true;
	return true;
}

/**
 * Detect evil monsters around the player.  The height to detect above and
 * below the player is context->y.  The width to either side of the player
 * is context->x.
 */
bool effect_handler_DETECT_EVIL(effect_handler_context_t *context)
{
	bool monsters = detect_monsters(context->y, context->x, monster_is_evil);

	if (monsters)
		msg("You sense the presence of evil creatures!");
	else if (context->aware)
		msg("You sense no evil creatures.");

	context->ident = true;
	return true;
}

/**
 * Detect monsters possessing a spirit around the player.
 * The height to detect above and below the player is context->y.  The
 * width to either side of the player is context->x.
 */
bool effect_handler_DETECT_SOUL(effect_handler_context_t *context)
{
	bool monsters = detect_monsters(context->y, context->x, monster_has_spirit);

	if (monsters)
		msg("You sense the presence of spirits!");
	else if (context->aware)
		msg("You sense no spirits.");

	context->ident = true;
	return true;
}

/**
 * Identify an unknown rune of an item.
 */
bool effect_handler_IDENTIFY(effect_handler_context_t *context)
{
	struct object *obj;
	const char *q, *s;
	int itemmode = (USE_EQUIP | USE_INVEN | USE_QUIVER | USE_FLOOR);
	bool used = false;

	context->ident = true;

	/* Get an item */
	q = "Identify which item? ";
	s = "You have nothing to identify.";
	if (context->cmd) {
		if (cmd_get_item(context->cmd, "tgtitem", &obj, q, s,
				item_tester_unknown, itemmode)) {
			return used;
		}
	} else if (!get_item(&obj, q, s, 0, item_tester_unknown, itemmode))
		return used;

	/* Identify the object */
	object_learn_unknown_rune(player, obj);

	return true;
}

/**
 * Identify every unknown rune on an object (ZangbandTK).
 *
 * Zangband's identify_fully() ([spells3.c](../archive/zangband/src/spells3.c))
 * told the player everything about one object.  4.2 keeps that knowledge as
 * runes, so everything about an object is every rune on it -- and a rune is
 * the player's, known on whatever else carries it from then on.
 */
bool effect_handler_IDENTIFY_FULLY(effect_handler_context_t *context)
{
	struct object *obj;
	const char *q, *s;
	int itemmode = (USE_EQUIP | USE_INVEN | USE_QUIVER | USE_FLOOR);

	context->ident = true;

	/* Get an item */
	q = "Identify which item fully? ";
	s = "You have nothing to identify.";
	if (context->cmd) {
		if (cmd_get_item(context->cmd, "tgtitem", &obj, q, s,
				item_tester_unknown, itemmode)) {
			return false;
		}
	} else if (!get_item(&obj, q, s, 0, item_tester_unknown, itemmode))
		return false;

	object_learn_all_runes(player, obj);

	return true;
}

/**
 * Learn every rune on the equipment being worn (ZangbandTK).
 *
 * Zangband's self_knowledge() ([spells2.c](../archive/zangband/src/spells2.c))
 * read the true flags of everything worn, known or not, and listed them.  The
 * character sheet already lists what is known, so what is left of the spell
 * is the part it alone did: making the unknown known.
 */
bool effect_handler_SELF_KNOWLEDGE(effect_handler_context_t *context)
{
	bool learned = false;
	int i;

	context->ident = true;

	virtue_change(player, V_KNOWLEDGE, 1);
	virtue_change(player, V_ENLIGHTEN, 1);

	for (i = 0; i < player->body.count; i++) {
		struct object *obj = slot_object(player, i);

		if (!obj || object_runes_known(obj)) continue;
		object_learn_all_runes(player, obj);
		learned = true;
	}

	if (!learned) {
		msg("You already know everything about what you are wearing.");
	}

	return true;
}

/**
 * Bless a melee weapon (ZangbandTK, Life's Bless Weapon).
 *
 * Zangband's bless_weapon() ([spells3.c](../archive/zangband/src/spells3.c))
 * set TR_BLESSED, and 4.2 has the same flag, BLESSED, with the same reward:
 * a priest fights better with a blessed weapon.  A permanent curse drives the
 * blessing off; any other curse is driven off by it, which is Zangband's
 * uncurse less its one-in-three for a heavy curse, there being no heavy
 * curse here.  An artifact takes the blessing one time in three, and
 * otherwise loses a little of its enchantment for the trying.
 */
bool effect_handler_BLESS_WEAPON(effect_handler_context_t *context)
{
	struct object *obj;
	char o_name[80];
	const char *q = "Bless which weapon? ";
	const char *s = "You have no weapon to bless.";
	int itemmode = (USE_EQUIP | USE_INVEN | USE_FLOOR);
	bool many;
	int i;

	context->ident = true;

	if (context->cmd) {
		if (cmd_get_item(context->cmd, "tgtitem", &obj, q, s,
				tval_is_melee_weapon, itemmode)) {
			return false;
		}
	} else if (!get_item(&obj, q, s, 0, tval_is_melee_weapon, itemmode))
		return false;

	object_desc(o_name, sizeof(o_name), obj, ODESC_BASE, player);
	many = obj->number > 1;

	if (obj->curses) {
		for (i = 0; i < z_info->curse_max; i++) {
			if (obj->curses[i].power >= 100) {
				msg("The black aura on the %s disrupts the blessing!",
					o_name);
				return true;
			}
		}

		/* The last curse removed frees the array */
		for (i = 0; obj->curses && i < z_info->curse_max; i++) {
			remove_object_curse(obj, i, false);
		}
		msg("A malignant aura leaves the %s.", o_name);
		update_player_object_knowledge(player);
	}

	if (of_has(obj->flags, OF_BLESSED)) {
		msg("The %s %s blessed already.", o_name, many ? "were" : "was");
	} else if (!obj->artifact || one_in_(3)) {
		msg("The %s shine%s!", o_name, many ? "" : "s");
		of_on(obj->flags, OF_BLESSED);
		player_learn_flag(player, OF_BLESSED);
	} else {
		bool lost = false;

		msg("The artifact resists your blessing!");
		if (obj->to_h > 0) {
			obj->to_h--;
			lost = true;
		}
		if (obj->to_h > 5 && randint0(100) < 33) obj->to_h--;
		if (obj->to_d > 0) {
			obj->to_d--;
			lost = true;
		}
		if (obj->to_d > 5 && randint0(100) < 33) obj->to_d--;
		if (obj->to_a > 0) {
			obj->to_a--;
			lost = true;
		}
		if (obj->to_a > 5 && randint0(100) < 33) obj->to_a--;
		if (lost) {
			msg("There is a static feeling in the air...");
			msg("The %s %s disenchanted!", o_name, many ? "were" : "was");
		}
	}

	player->upkeep->notice |= (PN_COMBINE);
	player->upkeep->update |= (PU_BONUS);
	player->upkeep->redraw |= (PR_EQUIP | PR_INVEN);

	return true;
}

/**
 * Add fuel to the light being held (ZangbandTK, Arcane's Phlogiston).
 *
 * Zangband's phlogiston() ([spells3.c](../archive/zangband/src/spells3.c)):
 * half of a full load, up to a full one, in a torch or a lantern.  A light
 * that burns nothing takes none, and a burnt-out torch is gone, so neither
 * costs the casting.
 */
bool effect_handler_REFUEL_LIGHT(effect_handler_context_t *context)
{
	struct object *light = equipped_item_by_slot_name(player, "light");
	char o_name[80];
	int most;

	context->ident = true;

	if (light && of_has(light->flags, OF_TAKES_FUEL)) {
		most = z_info->fuel_lamp;
	} else if (light && of_has(light->flags, OF_BURNS_OUT)) {
		most = z_info->fuel_torch;
	} else {
		msg("You are not wielding anything which uses phlogiston.");
		return false;
	}

	object_desc(o_name, sizeof(o_name), light, ODESC_BASE, player);
	if (light->timeout >= most) {
		msg("No more phlogiston can be put in your %s.", o_name);
		return false;
	}

	light->timeout += most / 2;
	msg("You add phlogiston to your %s.", o_name);
	if (light->timeout >= most) {
		light->timeout = most;
		msg("Your %s is full.", o_name);
	}

	player->upkeep->update |= (PU_TORCH);
	player->upkeep->redraw |= (PR_EQUIP);

	return true;
}

/**
 * Armour not yet known to ignore acid.
 */
static bool item_tester_rustproof(const struct object *obj)
{
	return tval_is_armor(obj) && !(obj->known
		&& (obj->known->el_info[ELEM_ACID].flags & EL_INFO_IGNORE));
}

/**
 * Make a piece of armour ignore acid (ZangbandTK, Nature's Protect from
 * Corrosion).
 *
 * Zangband's rustproof() ([spells3.c](../archive/zangband/src/spells3.c)) set
 * TR_IGNORE_ACID, and 4.2 keeps the same thing as an object's ignore flag for
 * the element.  Uncursed armour that acid had already eaten into is restored
 * as well, as it was there.  The caster learns acid's rune, so the armour
 * shows what was done to it.
 */
bool effect_handler_RUSTPROOF(effect_handler_context_t *context)
{
	struct object *obj;
	char o_name[80];
	const char *q = "Rustproof which piece of armour? ";
	const char *s = "You have nothing to rustproof.";
	int itemmode = (USE_EQUIP | USE_INVEN | USE_FLOOR);
	bool many;

	context->ident = true;

	if (context->cmd) {
		if (cmd_get_item(context->cmd, "tgtitem", &obj, q, s,
				item_tester_rustproof, itemmode)) {
			return false;
		}
	} else if (!get_item(&obj, q, s, 0, item_tester_rustproof, itemmode))
		return false;

	object_desc(o_name, sizeof(o_name), obj, ODESC_BASE, player);
	many = obj->number > 1;

	obj->el_info[ELEM_ACID].flags |= EL_INFO_IGNORE;
	if (obj->to_a < 0 && !obj->curses) {
		msg("The %s look%s as good as new!", o_name, many ? "" : "s");
		obj->to_a = 0;
	}
	msg("The %s %s now protected against corrosion.", o_name,
		many ? "are" : "is");
	player_learn_element(player, ELEM_ACID);

	player->upkeep->notice |= (PN_COMBINE);
	player->upkeep->update |= (PU_BONUS);
	player->upkeep->redraw |= (PR_EQUIP | PR_INVEN);

	return true;
}


/**
 * Create stairs at the player location
 */
bool effect_handler_CREATE_STAIRS(effect_handler_context_t *context)
{
	context->ident = true;

	/* Only allow stairs to be created on empty floor */
	if (!square_isfloor(cave, player->grid)) {
		msg("There is no empty floor here.");
		return false;
	}

	/* Fails for persistent levels (for now) and arenas */
	if (OPT(player, birth_levels_persist) || player->upkeep->arena_level) {
		msg("Nothing happens!");
		return false;
	}

	/*
	 * And in nightmare mode, where there is no escape hatch at all (BAL-15,
	 * [dungeon.c:2913](../archive/zangband/src/dungeon.c#L2913)).
	 *
	 * Zangband forces both `create_down_stair` and `create_up_stair` off, which
	 * covers stair scumming and Deep Descent alike. 4.2 reaches the same two
	 * through this effect, so one refusal here is the whole of it. §2.8.3
	 * counts it among the four the spoiler never warns anyone about.
	 */
	if (OPT(player, birth_nightmare)) {
		msg("Nothing happens!");
		return false;
	}

	/* Push objects off the grid */
	if (square_object(cave, player->grid))
		push_object(player->grid);

	square_add_stairs(cave, player->grid, player->depth);

	return true;
}

/**
 * Apply disenchantment to the player's stuff.
 */
bool effect_handler_DISENCHANT(effect_handler_context_t *context)
{
	int i, count = 0;
	struct object *obj;
	char o_name[80];

	/* Count slots */
	for (i = 0; i < player->body.count; i++) {
		/* Ignore rings, amulets and lights */
		if (slot_type_is(player, i, EQUIP_RING)) continue;
		if (slot_type_is(player, i, EQUIP_AMULET)) continue;
		if (slot_type_is(player, i, EQUIP_LIGHT)) continue;

		/* Count disenchantable slots */
		count++;
	}

	/* Pick one at random */
	for (i = player->body.count - 1; i >= 0; i--) {
		/* Ignore rings, amulets and lights */
		if (slot_type_is(player, i, EQUIP_RING)) continue;
		if (slot_type_is(player, i, EQUIP_AMULET)) continue;
		if (slot_type_is(player, i, EQUIP_LIGHT)) continue;

		if (one_in_(count--)) break;
	}

	/* Notice */
	context->ident = true;

	/* Get the item */
	obj = slot_object(player, i);

	/* No item, nothing happens */
	if (!obj) return true;

	/* Nothing to disenchant */
	if ((obj->to_h <= 0) && (obj->to_d <= 0) && (obj->to_a <= 0))
		return true;

	/* Describe the object */
	object_desc(o_name, sizeof(o_name), obj, ODESC_BASE, player);

	/* Artifacts have a 60% chance to resist */
	if (obj->artifact && (randint0(100) < 60)) {
		/* Message */
		msg("Your %s (%c) resist%s disenchantment!", o_name,
			gear_to_label(player, obj),
			((obj->number != 1) ? "" : "s"));

		return true;
	}

	/* Apply disenchantment, depending on which kind of equipment */
	if (slot_type_is(player, i, EQUIP_WEAPON)
			|| slot_type_is(player, i, EQUIP_BOW)) {
		/* Disenchant to-hit */
		if (obj->to_h > 0) obj->to_h--;
		if ((obj->to_h > 5) && (randint0(100) < 20)) obj->to_h--;
		obj->known->to_h = obj->to_h;

		/* Disenchant to-dam */
		if (obj->to_d > 0) obj->to_d--;
		if ((obj->to_d > 5) && (randint0(100) < 20)) obj->to_d--;
		obj->known->to_d = obj->to_d;
	} else {
		/* Disenchant to-ac */
		if (obj->to_a > 0) obj->to_a--;
		if ((obj->to_a > 5) && (randint0(100) < 20)) obj->to_a--;
		obj->known->to_a = obj->to_a;
	}

	/* Message */
	msgt(MSG_DISENCHANT, "Your %s (%c) %s disenchanted!", o_name,
		gear_to_label(player, obj),
		((obj->number != 1) ? "were" : "was"));

	/* Recalculate bonuses */
	player->upkeep->update |= (PU_BONUS);

	/* Window stuff */
	player->upkeep->redraw |= (PR_EQUIP);

	return true;
}

/**
 * Enchant an item (in the inventory or on the floor)
 * Note that armour, to hit or to dam is controlled by context->subtype
 *
 * Work on incorporating enchant_spell() has been postponed...NRM
 */
bool effect_handler_ENCHANT(effect_handler_context_t *context)
{
	/* Putting your faith in the work rather than the world (PLR-20). */
	virtue_change(player, V_ENCHANT, 1);

	int value = randcalc(context->value, player->depth, RANDOMISE);
	bool used = false;
	context->ident = true;

	if ((context->subtype & ENCH_TOBOTH) == ENCH_TOBOTH) {
		if (enchant_spell(value, value, 0, context->cmd))
			used = true;
	}
	else if (context->subtype & ENCH_TOHIT) {
		if (enchant_spell(value, 0, 0, context->cmd))
			used = true;
	}
	else if (context->subtype & ENCH_TODAM) {
		if (enchant_spell(0, value, 0, context->cmd))
			used = true;
	}
	if (context->subtype & ENCH_TOAC) {
		if (enchant_spell(0, 0, value, context->cmd))
			used = true;
	}

	return used;
}

/**
 * Recharge a wand or staff from the pack or on the floor.  Recharge strength
 * is context->value.base.
 *
 * It is harder to recharge high level, and highly charged wands.
 */
bool effect_handler_RECHARGE(effect_handler_context_t *context)
{
	int i, t;
	int strength = context->value.base
		+ damroll(context->value.dice, context->value.sides);
	int itemmode = (USE_INVEN | USE_FLOOR | SHOW_RECHARGE);
	struct object *obj;
	bool used = false;
	const char *q, *s;

	/* Immediately obvious */
	context->ident = true;

	/* Used to show recharge failure rates */
	player->upkeep->recharge_pow = strength;

	/* Get an item */
	q = "Recharge which item? ";
	s = "You have nothing to recharge.";
	if (context->cmd) {
		if (cmd_get_item(context->cmd, "tgtitem", &obj, q, s,
				tval_can_have_charges, itemmode)) {
			return used;
		}
	} else if (!get_item(&obj, q, s, 0, tval_can_have_charges, itemmode)) {
		return (used);
	}

	i = recharge_failure_chance(obj, strength);
	/* Back-fire */
	if ((i <= 1) || one_in_(i)) {
		struct object *destroyed;
		bool none_left = false;

		msg("The recharge backfires!");
		msg("There is a bright flash of light.");

		/* Reduce and describe inventory */
		if (object_is_carried(player, obj)) {
			destroyed = gear_object_for_use(player, obj, 1, true,
				&none_left);
		} else {
			destroyed = floor_object_for_use(player, obj, 1, true,
				&none_left);
		}
		if (destroyed->known)
			object_delete(player->cave, NULL, &destroyed->known);
		object_delete(cave, player->cave, &destroyed);
	} else {
		/* Extract a "power" */
		int ease_of_recharge = (100 - obj->kind->level) / 10;
		t = (strength / (10 - ease_of_recharge)) + 1;

		/* Recharge based on the power */
		if (t > 0) obj->pval += 2 + randint1(t);
	}

	/* Combine the pack (later) */
	player->upkeep->notice |= (PN_COMBINE);

	/* Redraw stuff */
	player->upkeep->redraw |= (PR_INVEN);

	/* Something was done */
	return true;
}

/**
 * Make objects out of nothing.  The number is the dice.
 *
 * ZangbandTK: with context->other set they are good rather than great, which
 * is the difference between a Chaos patron's GOOD_OBJ and GREA_OBJ in Zangband
 * ([xtra2.c:3175](../archive/zangband/src/xtra2.c#L3175)).  4.2's acquirement
 * only ever made great ones, so until DEC-167 every patron gift was the larger
 * of the two.
 */
bool effect_handler_ACQUIRE(effect_handler_context_t *context)
{
	int num = effect_calculate_value(context, false);
	acquirement(player->grid, player->depth, num, !context->other);
	context->ident = true;
	return true;
}

/**
 * Wake up all monsters in line of sight
 */
bool effect_handler_WAKE(effect_handler_context_t *context)
{
	int i;
	bool woken = false;

	struct loc origin = origin_get_loc(context->origin);

	/* Wake everyone nearby */
	for (i = 1; i < cave_monster_max(cave); i++) {
		struct monster *mon = cave_monster(cave, i);
		if (mon->race) {
			int radius = z_info->max_sight * 2;
			int dist = distance(origin, mon->grid);

			/* Skip monsters too far away */
			if ((dist < radius) && mon->m_timed[MON_TMD_SLEEP]) {
				/* Monster wakes, closer means likelier to become aware */
				monster_wake(mon, false, 100 - 2 * dist);
				woken = true;
			}
		}
	}

	/* Messages */
	if (woken) {
		msg("You hear a sudden stirring in the distance!");
	}

	context->ident = true;

	return true;
}

/**
 * Summon context->value monsters of context->subtype type.
 */
bool effect_handler_SUMMON(effect_handler_context_t *context)
{
	int summon_max = effect_calculate_value(context, false);
	int summon_type = context->subtype;
	int level_boost = context->other;
	int message_type = summon_message_type(summon_type);
	int fallback_type = summon_fallback_type(summon_type);
	int count = 0, val = 0, attempts = 0;

	/* A monster's summoning spell has played it already, with its message. */
	if (context->origin.what != SRC_MONSTER) sound(message_type);

	/* No summoning in arena levels */
	if (player->upkeep->arena_level) return true;

	/* Monster summon */
	if (context->origin.what == SRC_MONSTER) {
		struct monster *mon = cave_monster(cave, context->origin.which.monster);
		int rlev;

		assert(mon);

		/* Set the kin_base if necessary */
		if (summon_type == summon_name_to_idx("KIN")) {
			kin_base = mon->race->base;
		}

		/* Continue summoning until we reach the current dungeon level */
		rlev = mon->race->level;
		while ((val < player->depth * rlev) && (attempts < summon_max)) {
			int temp;

			/* Get a monster */
			temp = summon_specific(mon->grid, rlev + level_boost, summon_type,
								   false, false);

			val += temp * temp;

			/* Increase the attempt in case no monsters were available. */
			attempts++;

			/* Increase count of summoned monsters */
			if (val > 0)
				count++;
		}

		/* If the summon failed and there's a fallback type, use that */
		if ((count == 0) && (fallback_type >= 0)) {
			attempts = 0;
			while ((val < player->depth * rlev) && (attempts < summon_max)) {
				int temp;

				/* Get a monster */
				temp = summon_specific(mon->grid, rlev + level_boost,
									   fallback_type, false, false);

				val += temp * temp;

				/* Increase the attempt in case no monsters were available. */
				attempts++;

				/* Increase count of summoned monsters */
				if (val > 0)
					count++;
			}
		}

		/* Summoner failed */
		if (!count)
			msg("But nothing comes.");
	} else {
		/* If not a monster summon, it's simple */
		while (summon_max) {
			count += summon_specific(player->grid, player->depth + level_boost,
									 summon_type, true, one_in_(4));
			summon_max--;
		}
	}

	/* Identify */
	context->ident = true;

	/* Message for the blind */
	if (count && player->timed[TMD_BLIND])
		msgt(message_type, "You hear %s appear nearby.",
			 (count > 1 ? "many things" : "something"));

	return true;
}

/**
 * Summon monsters that arrive on the player's side (ZangbandTK, PLR-28).
 *
 * The same handler as `SUMMON`, with the pet flag set around it. A separate
 * effect rather than a parameter on the old one, because the two are different
 * spells with different descriptions -- "summons animals" and "summons animals
 * to serve you" are not the same promise -- and the effect name is what the
 * spell description is generated from.
 *
 * There is no monster-summoner branch here: a monster casting this would be
 * summoning pets for the *player*, which no spell should do. A monster's
 * summons inherit its own side in `summon_specific()` instead.
 */
bool effect_handler_SUMMON_PET(effect_handler_context_t *context)
{
	int summon_max = effect_calculate_value(context, false);
	int summon_type = context->subtype;
	int level_boost = context->other;
	int message_type = summon_message_type(summon_type);
	int count = 0;

	sound(message_type);

	/* No summoning in arena levels */
	if (player->upkeep->arena_level) return true;

	summon_pets_scope(true);
	while (summon_max) {
		count += summon_specific(player->grid, player->depth + level_boost,
								 summon_type, true, false);
		summon_max--;
	}
	summon_pets_scope(false);

	context->ident = true;

	if (!count) {
		msg("Nothing comes.");
	} else if (player->timed[TMD_BLIND]) {
		msgt(message_type, "You hear %s appear nearby.",
			 (count > 1 ? "many things" : "something"));
	}

	return true;
}

/**
 * Delete all non-unique monsters of a given "type" from the level
 * -------
 * Warning - this function assumes that the entered monster symbol is an ASCII
 *		   character, which may not be true in the future - NRM
 * -------
 */
bool effect_handler_BANISH(effect_handler_context_t *context)
{
	int i;
	unsigned dam = 0;

	char typ;

	context->ident = true;

	/* Don't allow in an arena. */
	if (player->upkeep->arena_level) {
		msg("Nothing happens.");
		return true;
	}

	if (!get_com("Choose a monster race (by symbol) to banish: ", &typ))
		return false;

	/* Delete the monsters of that "type" */
	for (i = 1; i < cave_monster_max(cave); i++) {
		struct monster *mon = cave_monster(cave, i);

		/* Paranoia -- Skip dead monsters */
		if (!mon->race) continue;

		/* Skip Unique Monsters */
		if (monster_is_unique(mon)) continue;

		/*
		 * Skip "wrong" monsters (see warning above); for shape shifters
		 * it is the original race that matters not whatever shape the
		 * monster has now.
		 */
		if (mon->original_race) {
			if ((char) mon->original_race->d_char != typ) continue;
		} else {
			if ((char) mon->race->d_char != typ) continue;
		}

		/* Delete the monster */
		delete_monster_idx(cave, i);

		/* Take some damage */
		dam += randint1(4);
	}

	/*
	 * Hurt the player -- unless a Chaos patron did the banishing.  Zangband
	 * passes genocide(FALSE) from a patron's reward
	 * ([xtra2.c:3511](../archive/zangband/src/xtra2.c#L3511)), and the
	 * strain is the caster's, not the beneficiary's (DEC-167).
	 */
	if (!context->other) {
		dam = player_apply_damage_reduction(player, dam);
		if (dam > 0 && OPT(player, show_damage)) {
			msg("You take %d damage.", dam);
		}
		take_hit(player, dam, "the strain of casting Banishment");
	}

	/* Update monster list window */
	player->upkeep->redraw |= PR_MONLIST;

	/* Success */
	return true;
}

/**
 * Delete all nearby (non-unique) monsters.  The radius of effect is
 * context->radius if passed, otherwise the player view radius.
 */
bool effect_handler_MASS_BANISH(effect_handler_context_t *context)
{
	int i;
	int radius = context->radius ? context->radius : z_info->max_sight;
	unsigned dam = 0;

	context->ident = true;

	/* Don't allow in an arena. */
	if (player->upkeep->arena_level) {
		msg("Nothing happens.");
		return true;
	}

	/* Delete the (nearby) monsters */
	for (i = 1; i < cave_monster_max(cave); i++) {
		struct monster *mon = cave_monster(cave, i);

		/* Paranoia -- Skip dead monsters */
		if (!mon->race) continue;

		/* Skip unique monsters */
		if (monster_is_unique(mon)) continue;

		/* Skip distant monsters */
		if (mon->cdis > radius) continue;

		/* Delete the monster */
		delete_monster_idx(cave, i);

		/* Take some damage */
		dam += randint1(3);
	}

	/* Hurt the player, unless it was a patron's gift (see BANISH) */
	if (!context->other) {
		dam = player_apply_damage_reduction(player, dam);
		if (dam > 0 && OPT(player, show_damage)) {
			msg("You take %d damage.", dam);
		}
		take_hit(player, dam, "the strain of casting Mass Banishment");
	}

	/* Update monster list window */
	player->upkeep->redraw |= PR_MONLIST;

	return true;
}

/**
 * Remove every creature on the level but the uniques and the quest monsters
 * (ZangbandTK, Death's Omnicide).
 *
 * Zangband's ([cmd5.c:1689](../archive/zangband/src/cmd5.c#L1689)) is Mass
 * Banishment with no radius: each creature costs 1d4 hit points and pays
 * back a point of mana, up to twice the caster's maximum.  Creatures on your
 * side go with the rest, as they did there.  Nothing is killed, so nothing is
 * dropped and nothing is learned.
 */
bool effect_handler_OMNICIDE(effect_handler_context_t *context)
{
	int i;
	unsigned dam = 0;

	context->ident = true;

	/* Don't allow in an arena. */
	if (player->upkeep->arena_level) {
		msg("Nothing happens.");
		return true;
	}

	for (i = 1; i < cave_monster_max(cave); i++) {
		struct monster *mon = cave_monster(cave, i);

		if (!mon->race) continue;
		if (monster_is_unique(mon)) continue;
		if (rf_has(mon->race->flags, RF_QUESTOR)) continue;

		delete_monster_idx(cave, i);
		dam += randint1(4);

		/* The soul's power, up to twice your mana */
		if (player->csp < player->msp * 2) player->csp++;
	}

	dam = player_apply_damage_reduction(player, dam);
	if (dam > 0 && OPT(player, show_damage)) {
		msg("You take %d damage.", dam);
	}
	take_hit(player, dam, "the strain of casting Omnicide");

	player->upkeep->redraw |= (PR_MONLIST | PR_MANA);

	return true;
}

/**
 * Draw a card from the Trump deck (ZangbandTK, Trump's Shuffle).
 *
 * Zangband's ([cmd5.c:1803](../archive/zangband/src/cmd5.c#L1803)) is a deck
 * of twenty-one cards over unequal bands of one draw, the bad cards low and
 * common and the good ones high and rare, which is why the spell waited for
 * an effect of its own: RANDOM picks between its branches uniformly.  The
 * draw is the effect's value -- a d120, or for a Rogue or a High-Mage, card
 * sharps both, d110 plus a fifth of their level -- so the class difference
 * lives in class.txt rather than here.
 *
 * Every card is something the game already does, and where it already does it
 * for Zangband the same way it is done the same way here: the Wheel of
 * Fortune is the wild magic of a failed Chaos spell, the Hanged Man is the
 * Ancient Curse, the Tower's wall breaker is the wild magic's, and Death's
 * high summons are the Ancient Curse's.  Monsters drawn as pictures come a
 * level and a half deep, as Zangband's (depth * 3) / 2.
 */
bool effect_handler_SHUFFLE(effect_handler_context_t *context)
{
	static const char *const strange[] = {
		"BIZARRE_MOLD", "BIZARRE_BAT", "BIZARRE_QUYLTHULG",
		"BIZARRE_VORTEX", "BIZARRE_COINS", "BIZARRE_MIMIC",
	};
	static const char *const friendly[] = {
		"BIZARRE_MOLD", "BIZARRE_BAT", "BIZARRE_VORTEX", "BIZARRE_COINS",
	};
	struct source me = source_player();
	int die = effect_calculate_value(context, false);
	int deeper = player->depth / 2;
	int i;

	context->ident = true;

	msg("You shuffle the deck and draw a card...");
	if (die < 30) virtue_change(player, V_CHANCE, 1);

	if (die < 7) {
		msg("Oh no! It's Death!");
		for (i = randint1(3); i > 0; i--) {
			effect_simple(EF_SUMMON, me, "3+1d3", 0, 0, 0, 0, 0, NULL);
		}
	} else if (die < 14) {
		msg("Oh no! It's the Devil!");
		effect_simple(EF_SUMMON, me, "1", summon_name_to_idx("DEMON"), 0, 0,
			0, 0, NULL);
	} else if (die < 18) {
		msg("Oh no! It's the Hanged Man.");
		effect_simple(EF_ANCIENT_CURSE, me, "0", 0, 0, 0, 0, 0, NULL);
	} else if (die < 22) {
		msg("It's the swords of discord.");
		effect_simple(EF_WAKE, me, "0", 0, 0, 0, 0, 0, NULL);
	} else if (die < 26) {
		msg("It's the Fool.");
		effect_simple(EF_DRAIN_STAT, me, "0", STAT_INT, 0, 0, 0, 0, NULL);
		effect_simple(EF_DRAIN_STAT, me, "0", STAT_WIS, 0, 0, 0, 0, NULL);
	} else if (die < 30) {
		msg("It's the picture of a strange monster.");
		effect_simple(EF_SUMMON, me, "1",
			summon_name_to_idx(strange[randint0(N_ELEMENTS(strange))]), 0,
			deeper, 0, 0, NULL);
	} else if (die < 33) {
		msg("It's the Moon.");
		effect_simple(EF_DARKEN_AREA, me, "0", 0, 0, 0, 0, 0, NULL);
		effect_simple(EF_SPHERE, me, "10", PROJ_DARK_WEAK, 3, 0, 0, 0, NULL);
	} else if (die < 38) {
		msg("It's the Wheel of Fortune.");
		wild_magic(player, randint0(32));
	} else if (die < 40) {
		msg("It's a teleport trump card.");
		effect_simple(EF_TELEPORT, me, "10", 0, 0, 0, 0, 0, NULL);
	} else if (die < 42) {
		msg("It's Justice.");
		effect_simple(EF_TIMED_INC, me, format("%d", player->lev), TMD_BLESSED,
			0, 0, 0, 0, NULL);
	} else if (die < 47) {
		msg("It's a teleport trump card.");
		effect_simple(EF_TELEPORT, me, "100", 0, 0, 0, 0, 0, NULL);
	} else if (die < 52) {
		msg("It's a teleport trump card.");
		effect_simple(EF_TELEPORT, me, "200", 0, 0, 0, 0, 0, NULL);
	} else if (die < 60) {
		msg("It's the Tower.");
		wall_breaker(player);
	} else if (die < 72) {
		msg("It's Temperance.");
		effect_simple(EF_TOUCH_AWARE, me, format("%d", player->lev),
			PROJ_SLEEP_ALL, 0, 0, 0, 0, NULL);
	} else if (die < 80) {
		msg("It's the Tower.");
		effect_simple(EF_EARTHQUAKE, me, "0", 0, 5, 0, 0, 0, NULL);
	} else if (die < 88) {
		msg("It's the picture of a friendly monster.");
		effect_simple(EF_SUMMON_PET, me, "1",
			summon_name_to_idx(friendly[(die - 80) / 2]), 0, deeper, 0, 0,
			NULL);
	} else if (die < 96) {
		msg("It's the Lovers.");
		effect_simple(EF_BOLT_AWARE, me, format("%d", MIN(player->lev, 20)),
			PROJ_MON_CHARM, 0, 0, 0, 0, NULL);
	} else if (die < 101) {
		msg("It's the Hermit.");
		effect_simple(EF_GRANITE, me, "0", 0, 0, 0, 0, 0, NULL);
	} else if (die < 111) {
		msg("It's the Judgement.");
		effect_simple(EF_RERATE_HP, me, "0", 0, 0, 0, 0, 0, NULL);
		if (player_mutation_total(player) > 0) {
			msg("You are cured of all mutations.");
			effect_simple(EF_LOSE_MUTATION, me, "1000", 0, 0, 0, 0, 0, NULL);
		}
	} else if (die < 120) {
		msg("It's the Sun.");
		effect_simple(EF_LIGHT_LEVEL, me, "0", 0, 0, 0, 0, 0, NULL);
	} else {
		msg("It's the World.");
		if (player->exp < PY_MAX_EXP) {
			int32_t ee = player->exp / 25 + 1;

			if (ee > 5000) ee = 5000;
			msg("You feel more experienced.");
			player_exp_gain(player, ee);
		}
	}

	return true;
}

/**
 * Tell the player how dangerous the level is (ZangbandTK, the WARNING
 * mutation).
 *
 * Zangband's ([mutation.c:1669](../archive/zangband/src/mutation.c#L1669)):
 * every creature on the level at the player's level or above adds how far
 * above it is, plus one, and the sum is read off six feelings.  Creatures on
 * the player's side are left out, which Zangband did not do: a pet is not a
 * danger, and a warning that grows with your own stable is no warning.
 */
bool effect_handler_SENSE_DANGER(effect_handler_context_t *context)
{
	int i, danger = 0;

	context->ident = true;

	for (i = 1; i < cave_monster_max(cave); i++) {
		struct monster *mon = cave_monster(cave, i);

		if (!mon->race || !monster_is_hostile(mon)) continue;
		if (mon->race->level >= player->lev) {
			danger += mon->race->level - player->lev + 1;
		}
	}

	if (danger > 100) {
		msg("You feel utterly terrified!");
	} else if (danger > 50) {
		msg("You feel terrified!");
	} else if (danger > 20) {
		msg("You feel very worried!");
	} else if (danger > 10) {
		msg("You feel paranoid!");
	} else if (danger > 5) {
		msg("You feel almost safe.");
	} else {
		msg("You feel lonely.");
	}

	return true;
}

/**
 * Heal wounds with spell points, point for point (ZangbandTK, the SP_TO_HP
 * mutation, [mutation.c:1711](../archive/zangband/src/mutation.c#L1711)).
 */
bool effect_handler_SP_TO_HP(effect_handler_context_t *context)
{
	int wounds = player->mhp - player->chp;
	int healing = MIN(player->csp, wounds);

	context->ident = true;

	if (healing > 0) {
		effect_simple(EF_HEAL_HP, source_player(), format("%d", healing), 0,
			0, 0, 0, 0, NULL);
		player->csp -= healing;
		player->upkeep->redraw |= (PR_MANA);
	}

	return true;
}

/**
 * Restore spell points from hit points, point for point (ZangbandTK, the
 * HP_TO_SP mutation, [mutation.c:1729](../archive/zangband/src/mutation.c#L1729)).
 *
 * As much as is missing, or as much as the character has: Zangband takes up
 * to every hit point, which leaves you at none and alive.
 */
bool effect_handler_HP_TO_SP(effect_handler_context_t *context)
{
	int wounds = player->msp - player->csp;
	int healing = MIN(player->chp, wounds);

	context->ident = true;

	if (healing > 0) {
		player->csp += healing;
		player->upkeep->redraw |= (PR_MANA);
		take_hit(player, healing, "blood rushing to the head");
	}

	return true;
}

/**
 * Zangband's words for how long a timed effect has left
 * ([spells2.c:781](../archive/zangband/src/spells2.c#L781)).
 */
static const char *magic_duration(int turns)
{
	if (turns <= 5) return "for a short time";
	if (turns <= 10) return "for a little while";
	if (turns <= 20) return "for a while";
	if (turns <= 50) return "for a long while";
	if (turns <= 100) return "for a long time";
	if (turns <= 200) return "for a very long time";
	return "for an incredibly long time";
}

/**
 * Report how long each magic upon the player will last (ZangbandTK, the
 * WEIGH_MAG mutation's Weigh Magic).
 *
 * Zangband's report_magics() ([spells2.c:829](../archive/zangband/src/spells2.c#L829)).
 * The status line names each effect but not how long it has, which is what
 * this tells you, in Zangband's words rather than turns.  Effects measured by
 * how bad they are rather than how long -- hunger, cuts, stunning and
 * bloodlust, the ones with grades -- are not durations, and are left out.
 */
bool effect_handler_REPORT_MAGICS(effect_handler_context_t *context)
{
	bool any = false;
	int i;

	context->ident = true;

	for (i = 0; i < TMD_MAX; i++) {
		const struct timed_effect_data *t = &timed_effects[i];
		char what[80];

		if (!player->timed[i] || !t->desc) continue;
		if (t->grade && t->grade->next && t->grade->next->next) continue;

		my_strcpy(what, t->desc, sizeof(what));
		my_strcap(what);
		msg("%s will last %s.", what, magic_duration(player->timed[i]));
		any = true;
	}

	if (player->word_recall) {
		msg("You are waiting to be recalled %s.",
			magic_duration(player->word_recall));
		any = true;
	}
	if (player->deep_descent) {
		msg("The floor will open beneath you %s.",
			magic_duration(player->deep_descent));
		any = true;
	}

	if (!any) msg("You sense no magic upon you.");

	return true;
}

/**
 * Throw an object as hard as a launcher would (ZangbandTK, the LAUNCHER
 * mutation's power): the effect's value is the launcher's might.
 */
bool effect_handler_THROW(effect_handler_context_t *context)
{
	context->ident = true;
	player_throw_with_might(player, effect_calculate_value(context, false),
		NULL);
	return true;
}

/**
 * Probe nearby monsters
 */
bool effect_handler_PROBE(effect_handler_context_t *context)
{
	int i;

	bool probe = false;

	/* Probe all (nearby) monsters */
	for (i = 1; i < cave_monster_max(cave); i++) {
		struct monster *mon = cave_monster(cave, i);

		/* Paranoia -- Skip dead monsters */
		if (!mon->race) continue;

		/* Require line of sight */
		if (!square_isview(cave, mon->grid)) continue;

		/* Probe visible monsters */
		if (monster_is_visible(mon)) {
			char m_name[80];

			/* Start the message */
			if (!probe) msg("Probing...");

			/* Get "the monster" or "something" */
			monster_desc(m_name, sizeof(m_name), mon,
				MDESC_IND_HID | MDESC_CAPITAL | MDESC_COMMA);

			/* Describe the monster */
			msg("%s has %d hit point%s.", m_name, mon->hp, (mon->hp == 1) ? "" : "s");

			/* Learn all of the non-spell, non-treasure flags */
			lore_do_probe(mon);

			/* Probe worked */
			probe = true;
		}
	}

	/* Done */
	if (probe) {
		msg("That's all.");
		context->ident = true;
	}

	return true;
}

/**
 * Teleport player or monster up to context->value.base grids away.
 *
 * If no spaces are readily available, the distance may increase.
 * Try very hard to move the player/monster at least a quarter that distance.
 * Setting context->subtype allows monsters to teleport the player away.
 * Setting context->y and context->x treats them as y and x coordinates
 * and teleports the monster from that grid.
 */
bool effect_handler_TELEPORT(effect_handler_context_t *context)
{
	struct loc start = loc(context->x, context->y);
	int dis = context->value.base
		+ damroll(context->value.dice, context->value.sides);
	int perc = context->value.m_bonus;
	int pick;
	struct loc grid;

	struct jumps {
		struct loc grid;
		struct jumps *next;
	} *spots = NULL;
	int num_spots = 0;
	int current_score = 2 * MAX(z_info->dungeon_wid, z_info->dungeon_hgt);
	bool only_vault_grids_possible = true;

	bool is_player = (context->origin.what != SRC_MONSTER || context->subtype);
	struct monster *t_mon = monster_target_monster(context);

	context->ident = true;

	/* No teleporting in arena levels */
	if (player->upkeep->arena_level) return true;

	/* Establish the coordinates to teleport from, if we don't know already */
	if (!loc_is_zero(start)) {
		/* We're good */
	} else if (t_mon) {
		/* Monster targeting another monster */
		start = t_mon->grid;
	} else if (is_player) {
		/* Decoys get destroyed */
		struct loc decoy = cave_find_decoy(cave);
		if (!loc_is_zero(decoy) && context->subtype) {
			square_destroy_decoy(cave, decoy);
			return true;
		}

		start = player->grid;

		/* Check for a no teleport grid */
		if (square_isno_teleport(cave, start) &&
			((dis > 10) || (dis == 0))) {
			msg("Teleportation forbidden!");
			return true;
		}

		/* Check for a no teleport curse */
		if (player_of_has(player, OF_NO_TELEPORT)) {
			equip_learn_flag(player, OF_NO_TELEPORT);
			msg("Teleportation forbidden!");
			return true;
		}
	} else {
		assert(context->origin.what == SRC_MONSTER);
		struct monster *mon = cave_monster(cave, context->origin.which.monster);
		start = mon->grid;
	}

	/* Percentage of the largest cardinal distance to an edge */
	if (perc) {
		int vertical = MAX(start.y, cave->height - start.y);
		int horizontal = MAX(start.x, cave->width - start.x);
		dis = (MAX(vertical, horizontal) * perc) / 100;
	}

	/*
	 * Randomise the distance a little, besides what is allowed by the dice
	 */
	if (one_in_(2)) {
		dis -= randint0(dis / 4);
	} else {
		dis += randint0(dis / 4);
	}

	/* Make a list of the best grids, scoring by how good an approximation
	 * the distance from the start is to the distance we want */
	for (grid.y = 1; grid.y < cave->height - 1; grid.y++) {
		for (grid.x = 1; grid.x < cave->width - 1; grid.x++) {
			int d = distance(grid, start);
			int score = ABS(d - dis);
			struct jumps *new;

			/* Must move */
			if (d == 0) continue;

			if (!has_teleport_destination_prereqs(cave, grid,
					is_player)) continue;

			/* No teleporting into vaults and such, unless there's no choice */
			if (square_isvault(cave, grid)) {
				if (!only_vault_grids_possible) {
					continue;
				}
			} else {
				/* Just starting to consider non-vault grids, so reset score */
				if (only_vault_grids_possible) {
					current_score = 2 * MAX(z_info->dungeon_wid,
											z_info->dungeon_hgt);
				}
				only_vault_grids_possible = false;
			}

			/* Do we have better spots already? */
			if (score > current_score) continue;

			/* Make a new spot */
			new = mem_zalloc(sizeof(struct jumps));
			new->grid = grid;

			/* If improving start a new list, otherwise extend the old one */
			if (score < current_score) {
				current_score = score;
				while (spots) {
					struct jumps *next = spots->next;
					mem_free(spots);
					spots = next;
				}
				spots = new;
				num_spots = 1;
			} else {
				new->next = spots;
				spots = new;
				num_spots++;
			}
		}
	}

	/* Report failure (very unlikely) */
	if (!num_spots) {
		if (is_player) {
			msg("Failed to find teleport destination!");
		} else {
			/*
			 * With either teleport self or teleport other, it'll
			 * be the caster that is puzzled.
			 */
			struct monster *mon = cave_monster(cave,
				context->origin.which.monster);

			if (square_isseen(cave, mon->grid)) {
				add_monster_message(mon, MON_MSG_BRIEF_PUZZLE,
					true);
			}
		}
		return true;
	}

	/* Pick a spot */
	pick = randint0(num_spots);
	while (pick) {
		struct jumps *next = spots->next;
		mem_free(spots);
		spots = next;
		pick--;
	}

	/* Sound */
	sound(is_player ? MSG_TELEPORT : MSG_TPOTHER);

	/* Move player or monster */
	monster_swap(start, spots->grid);
	if (is_player) {
		player_handle_post_move(player, true,
			context->origin.what == SRC_MONSTER);
	}

	/* Clear any projection marker to prevent double processing */
	sqinfo_off(square(cave, spots->grid)->info, SQUARE_PROJECT);

	/* Clear monster target if it's no longer visible */
	if (!target_able(target_get_monster())) {
		target_set_monster(NULL);
	}

	/* Lots of updates after monster_swap */
	handle_stuff(player);

	while (spots) {
		struct jumps *next = spots->next;
		mem_free(spots);
		spots = next;
	}

	return true;
}

/**
 * Teleport player or target monster to a grid near the given location
 * Setting context->y and context->x treats them as y and x coordinates
 * Setting context->subtype allows monsters to teleport toward the player.
 *
 * This function is slightly obsessive about correctness.
 * This function allows teleporting into vaults (!)
 */
bool effect_handler_TELEPORT_TO(effect_handler_context_t *context)
{
	struct monster *mon = NULL;
	struct loc start, aim, land;
	int dis = 0, ctr = 0, dir = DIR_TARGET;
	struct monster *t_mon = monster_target_monster(context);
	bool dim_door = false;
	bool player_moves = false;

	context->ident = true;

	/* No teleporting in arena levels */
	if (player->upkeep->arena_level) return true;

	if (context->origin.what == SRC_MONSTER) {
		mon = cave_monster(cave, context->origin.which.monster);
		assert(mon);
	}

	/* Where are we coming from? */
	if (t_mon) {
		/* Monster being teleported */
		start = t_mon->grid;
	} else if (context->subtype) {
		if (!mon) {
			msg("Bug: TELEPORT_TO:SELF effect used that is not "
				"cast by a monster.");
			return true;
		}
		/* Monster teleporting to the player */
		start = mon->grid;
	} else {
		/* Targeted decoys get destroyed */
		if (mon && monster_is_decoyed(mon)) {
			square_destroy_decoy(cave, cave_find_decoy(cave));
			return true;
		}

		/* Player being teleported */
		player_moves = true;
		start = player->grid;

		/* Check for a no teleport grid */
		if (square_isno_teleport(cave, start)) {
			msg("Teleportation forbidden!");
			return true;
		}

		/* Check for a no teleport curse */
		if (player_of_has(player, OF_NO_TELEPORT)) {
			equip_learn_flag(player, OF_NO_TELEPORT);
			msg("Teleportation forbidden!");
			return true;
		}
	}

	/* Where are we going? */
	if (context->y && context->x) {
		/* Effect was given co-ordinates */
		aim = loc(context->x, context->y);
	} else if (mon) {
		/* Spell cast by monster */
		if (context->subtype) {
			/* Monster teleporting to player */
			aim = player->grid;
			dis = 2;
		} else {
			/* Player being teleported to monster */
			aim = mon->grid;
		}
	} else {
		/* Player choice */
		do {
			if (!get_aim_dir(&dir)) return false;
		} while (dir == DIR_TARGET && !target_okay());

		if (dir == DIR_TARGET)
			target_get(&aim);
		else
			aim = loc_offset(start, ddx[dir], ddy[dir]);

		/* Randomise the landing a bit if it's a vault */
		if (square_isvault(cave, aim)) dis = 10;
		dim_door = true;
	}

	/* Find a usable location */
	while (1) {
		/* Pick a nearby legal location */
		while (1) {
			land = rand_loc(aim, dis, dis);
			if (square_in_bounds_fully(cave, land)) break;
		}

		if (has_teleport_destination_prereqs(cave, land,
				player_moves)) break;

		/* Occasionally advance the distance */
		if (++ctr > (4 * dis * dis + 4 * dis + 1)) {
			ctr = 0;
			dis++;
		}
	}

	/* Sound, unless a monster's spell has played it with its message */
	if (context->origin.what != SRC_MONSTER) sound(MSG_TELEPORT);

	/* Move player or monster */
	monster_swap(start, land);
	if (player_moves) {
		player_handle_post_move(player, true,
			context->origin.what == SRC_MONSTER);
	}

	/* Cancel target if necessary */
	if (dim_door) {
		target_set_location(0, 0);
	}

	/* Clear any projection marker to prevent double processing */
	sqinfo_off(square(cave, land)->info, SQUARE_PROJECT);

	/* Lots of updates after monster_swap */
	handle_stuff(player);

	return true;
}

/**
 * Teleport the player one level up or down (random when legal)
 */
bool effect_handler_TELEPORT_LEVEL(effect_handler_context_t *context)
{
	bool up = true;
	bool down = true;
	int target_depth = dungeon_get_next_level(player, player->max_depth, 1);
	struct monster *t_mon = monster_target_monster(context);
	struct loc decoy = cave_find_decoy(cave);

	context->ident = true;

	/* No teleporting in arena levels */
	if (player->upkeep->arena_level) return true;

	/* Check for monster targeting another monster */
	if (t_mon) {
		/* Monster is just gone */
		add_monster_message(t_mon, MON_MSG_DISAPPEAR, false);
		delete_monster_idx(cave, t_mon->midx);
		return true;
	}

	/* Targeted decoys get destroyed */
	if (decoy.y && decoy.x) {
		square_destroy_decoy(cave, decoy);
		return true;
	}

	/* Check for a no teleport grid */
	if (square_isno_teleport(cave, player->grid)) {
		msg("Teleportation forbidden!");
		return true;
	}

	/* Check for a no teleport curse */
	if (player_of_has(player, OF_NO_TELEPORT)) {
		equip_learn_flag(player, OF_NO_TELEPORT);
		msg("Teleportation forbidden!");
		return true;
	}

	/* Resist hostile teleport */
	if (context->origin.what == SRC_MONSTER &&
			player_resists(player, ELEM_NEXUS)) {
		msg("You resist the effect!");
		return true;
	}

	/* No going up with force_descend or in the town */
	if (OPT(player, birth_force_descend) || !player->depth)
		up = false;

	/* No forcing player down to quest levels if they can't leave */
	if (!up && is_quest(player, target_depth))
		down = false;

	/* Can't leave quest levels or go down deeper than the dungeon */
	if (is_quest(player, player->depth)
			|| (player->depth >= z_info->max_depth - 1))
		down = false;

	/* Determine up/down if not already done */
	if (up && down) {
		if (randint0(100) < 50)
			up = false;
		else
			down = false;
	}

	/*
	 * Now actually do the level change; flush the command queue to
	 * prevent the character from losing an action when first entering
	 * the new level (for instance, player moves putting an autopickup
	 * command in the queue and is then hit by a teleport level spell)
	 */
	if (up) {
		msgt(MSG_TPLEVEL, "You rise up through the ceiling.");
		cmdq_flush();
		target_depth = dungeon_get_next_level(player,
			player->depth, -1);
		dungeon_change_level(player, target_depth);
	} else if (down) {
		msgt(MSG_TPLEVEL, "You sink through the floor.");

		cmdq_flush();
		if (OPT(player, birth_force_descend)) {
			target_depth = dungeon_get_next_level(player,
				player->max_depth, 1);
			dungeon_change_level(player, target_depth);
		} else {
			target_depth = dungeon_get_next_level(player,
				player->depth, 1);
			dungeon_change_level(player, target_depth);
		}
	} else {
		msg("Nothing happens.");
	}

	return true;
}

/**
 * The rubble effect
 *
 * This causes rubble to fall into empty squares.
 */
bool effect_handler_RUBBLE(effect_handler_context_t *context)
{
	/*
	 * First we work out how many grids we want to fill with rubble.  Then we
	 * check that we can actually do this, by counting the number of grids
	 * available, limiting the number of rubble grids to this number if
	 * necessary.
	 */
	int rubble_grids = randint1(3);
	int open_grids = count_neighbors(NULL, cave, player->grid,
		square_isempty, false);

	if (rubble_grids > open_grids) {
		rubble_grids = open_grids;
	}

	/* Avoid infinite loops */
	int iterations = 0;

	while (rubble_grids > 0 && iterations < 10) {
		/* Look around the player */
		for (int d = 0; d < 8; d++) {
			/* Extract adjacent (legal) location */
			struct loc grid = loc_sum(player->grid, ddgrid_ddd[d]);
			if (!square_in_bounds_fully(cave, grid)) continue;
			if (!square_isempty(cave, grid)) continue;

			if (one_in_(3)) {
				if (one_in_(2))
					square_set_feat(cave, grid, FEAT_PASS_RUBBLE);
				else
					square_set_feat(cave, grid, FEAT_RUBBLE);
				if (cave->depth == 0)
					expose_to_sun(cave, grid, is_daytime());
				rubble_grids--;
			}
		}

		iterations++;
	}

	context->ident = true;

	/* Fully update the visuals */
	player->upkeep->update |= (PU_UPDATE_VIEW | PU_MONSTERS);

	/* Redraw monster list */
	player->upkeep->redraw |= (PR_MONLIST | PR_ITEMLIST);

	return true;
}

bool effect_handler_GRANITE(effect_handler_context_t *context)
{
	struct trap *trap = context->origin.which.trap;
	square_set_feat(cave, trap->grid, FEAT_GRANITE);
	if (cave->depth == 0) expose_to_sun(cave, trap->grid, is_daytime());

	player->upkeep->update |= (PU_UPDATE_VIEW | PU_MONSTERS);
	player->upkeep->redraw |= (PR_MONLIST | PR_ITEMLIST);

	return true;
}

bool effect_handler_LIGHT_LEVEL(effect_handler_context_t *context)
{
	bool full = context->value.base ? true : false;
	if (full)
		msg("An image of your surroundings forms in your mind...");
	wiz_light(cave, player, full);
	context->ident = true;
	return true;
}

bool effect_handler_DARKEN_LEVEL(effect_handler_context_t *context)
{
	bool full = context->value.base ? true : false;
	if (full)
		msg("A great blackness rolls through the dungeon...");
	wiz_dark(cave, player, full);
	context->ident = true;
	return true;
}

/**
 * Call light around the player
 */
bool effect_handler_LIGHT_AREA(effect_handler_context_t *context)
{
	/* Message */
	if (!player->timed[TMD_BLIND])
		msg("You are surrounded by a white light.");

	/* Light up the room */
	light_room(player->grid, true);

	/* Assume seen */
	context->ident = true;
	return (true);
}


/**
 * Call darkness around the player or target monster
 */
bool effect_handler_DARKEN_AREA(effect_handler_context_t *context)
{
	struct loc target = player->grid;
	bool message = player->timed[TMD_BLIND] ? false : true;
	struct monster *mon = NULL;
	struct monster *t_mon = monster_target_monster(context);
	struct loc decoy = cave_find_decoy(cave);
	bool decoy_unseen = false;

	if (context->origin.what == SRC_MONSTER) {
		mon = cave_monster(cave, context->origin.which.monster);
	}

	/* Check for monster targeting another monster */
	if (t_mon) {
		char m_name[80];
		target = t_mon->grid;
		monster_desc(m_name, sizeof(m_name), t_mon, MDESC_TARG);
		if (message) {
			msg("Darkness surrounds %s.", m_name);
			message = false;
		}
	}

	/* Check for decoy */
	if (mon && monster_is_decoyed(mon)) {
		target = decoy;
		if (!los(cave, player->grid, decoy) ||
			player->timed[TMD_BLIND]) {
			decoy_unseen = true;
		}
		if (message && !decoy_unseen) {
			msg("Darkness surrounds the decoy.");
			message = false;
		}
	}

	if (message) {
		msg("Darkness surrounds you.");
	}

	/* Darken the room */
	light_room(target, false);

	/* Hack - blind the player directly if player-cast */
	if (context->origin.what == SRC_PLAYER &&
		!player_resists(player, ELEM_DARK)) {
		(void)player_inc_timed(player, TMD_BLIND, 3 + randint1(5),
			true, !context->aware, true);
	}

	/* Assume seen */
	context->ident = !decoy_unseen;
	return (true);
}

/**
 * Curse the player's armor
 */
bool effect_handler_CURSE_ARMOR(effect_handler_context_t *context)
{
	struct object *obj;

	char o_name[80];

	/* Curse the body armor */
	obj = equipped_item_by_slot_name(player, "body");

	/* Nothing to curse */
	if (!obj) return (true);

	/* Describe */
	object_desc(o_name, sizeof(o_name), obj, ODESC_FULL, player);

	/* Attempt a saving throw for artifacts */
	if (obj->artifact && (randint0(100) < 50)) {
		msg("A %s tries to %s, but your %s resists the effects!",
				   "terrible black aura", "surround your armor", o_name);
	} else {
		int num = randint1(3);
		int max_tries = 20;
		int old_weight = obj->number * object_weight_one(obj);

		msg("A terrible black aura blasts your %s!", o_name);

		/* Take down bonus a wee bit */
		obj->to_a -= randint1(3);

		/* Try to find enough appropriate curses */
		while (num && max_tries) {
			int pick = randint1(z_info->curse_max - 1);
			int power = 10 * m_bonus(9, player->depth);
			if (!curses[pick].poss[obj->tval]) {
				max_tries--;
				continue;
			}
			append_object_curse(obj, pick, power);
			num--;
		}

		/* Account for a weight change, if any */
		player->upkeep->total_weight +=
			(obj->number * object_weight_one(obj)) - old_weight;

		/* Recalculate bonuses */
		player->upkeep->update |= (PU_BONUS);

		/* Recalculate mana */
		player->upkeep->update |= (PU_MANA);

		/* Window stuff */
		player->upkeep->redraw |= (PR_INVEN | PR_EQUIP);
	}

	context->ident = true;

	return (true);
}


/**
 * Curse the player's weapon
 */
bool effect_handler_CURSE_WEAPON(effect_handler_context_t *context)
{
	struct object *obj;

	char o_name[80];

	/* Curse the weapon */
	obj = equipped_item_by_slot_name(player, "weapon");

	/* Nothing to curse */
	if (!obj) return (true);

	/* Describe */
	object_desc(o_name, sizeof(o_name), obj, ODESC_FULL, player);

	/* Attempt a saving throw */
	if (obj->artifact && (randint0(100) < 50)) {
		msg("A %s tries to %s, but your %s resists the effects!",
				   "terrible black aura", "surround your weapon", o_name);
	} else {
		int num = randint1(3);
		int max_tries = 20;
		int old_weight = obj->number * object_weight_one(obj);

		msg("A terrible black aura blasts your %s!", o_name);

		/* Hurt it a bit */
		obj->to_h = 0 - randint1(3);
		obj->to_d = 0 - randint1(3);

		/* Curse it */
		while (num && max_tries) {
			int pick = randint1(z_info->curse_max - 1);
			int power = 10 * m_bonus(9, player->depth);
			if (!curses[pick].poss[obj->tval]) {
				max_tries--;
				continue;
			}
			append_object_curse(obj, pick, power);
			num--;
		}

		/* Account for a weight change, if any */
		player->upkeep->total_weight +=
			(obj->number * object_weight_one(obj)) - old_weight;

		/* Recalculate bonuses */
		player->upkeep->update |= (PU_BONUS);

		/* Recalculate mana */
		player->upkeep->update |= (PU_MANA);

		/* Window stuff */
		player->upkeep->redraw |= (PR_INVEN | PR_EQUIP);
	}

	context->ident = true;

	/* Notice */
	return (true);
}


/**
 * Brand the current weapon
 */
bool effect_handler_BRAND_WEAPON(effect_handler_context_t *context)
{
	struct object *obj = equipped_item_by_slot_name(player, "weapon");

	/* Select the brand */
	const char *brand = one_in_(2) ? "Flame" : "Frost";

	/* Brand the weapon */
	brand_object(obj, brand);

	context->ident = true;
	return true;
}


/**
 * Brand some (non-magical) ammo
 */
bool effect_handler_BRAND_AMMO(effect_handler_context_t *context)
{
	struct object *obj;
	const char *q, *s;
	int itemmode = (USE_INVEN | USE_QUIVER | USE_FLOOR);
	bool used = false;

	/* Select the brand */
	const char *brand = one_in_(3) ? "Flame" : (one_in_(2) ? "Frost" : "Venom");

	context->ident = true;

	/* Get an item */
	q = "Brand which kind of ammunition? ";
	s = "You have nothing to brand.";
	if (context->cmd) {
		if (cmd_get_item(context->cmd, "tgtitem", &obj, q, s,
				tval_is_ammo, itemmode)) {
			return used;
		}
	} else if (!get_item(&obj, q, s, 0, tval_is_ammo, itemmode))
		return used;

	/* Brand the ammo */
	brand_object(obj, brand);

	/* Done */
	return (true);
}

/**
 * Enchant some (non-magical) bolts
 */
bool effect_handler_BRAND_BOLTS(effect_handler_context_t *context)
{
	struct object *obj;
	const char *q, *s;
	int itemmode = (USE_INVEN | USE_QUIVER | USE_FLOOR);
	bool used = false;

	context->ident = true;

	/* Get an item */
	q = "Brand which bolts? ";
	s = "You have no bolts to brand.";
	if (context->cmd) {
		if (cmd_get_item(context->cmd, "tgtitem", &obj, q, s,
				tval_is_bolt, itemmode)) {
			return used;
		}
	} else if (!get_item(&obj, q, s, 0, tval_is_bolt, itemmode))
		return used;

	/* Brand the bolts */
	brand_object(obj, "Flame");

	/* Done */
	return (true);
}


/**
 * Turn a staff into arrows
 */
/**
 * Conjure a ration of food at the caster's feet.
 *
 * A Hobbit's racial power, which Zangband does exactly this way: prepare the
 * ration kind and `drop_near` it (spells2.c:4117). It is not NOURISH -- the
 * point is an object you can carry, share or sell, not a full stomach now, and
 * a Hobbit who is not hungry still wants the ration.
 *
 * 4.2 had no effect that makes an object at all except ACQUIRE and
 * CREATE_ARROWS, both of which consume something. This is the smallest thing
 * that restores the archive's behaviour with an object 4.2 already ships.
 */
bool effect_handler_CREATE_FOOD(effect_handler_context_t *context)
{
	struct object_kind *kind = lookup_kind(TV_FOOD,
		lookup_sval(TV_FOOD, "Ration of Food"));
	struct object *food;

	if (!kind) return false;

	food = object_new();
	object_prep(food, kind, 0, MINIMISE);
	food->number = 1;
	food->origin = ORIGIN_ACQUIRE;
	player_know_object(player, food);

	drop_near(cave, &food, 0, player->grid, true, false);

	context->ident = true;
	return true;
}

bool effect_handler_CREATE_ARROWS(effect_handler_context_t *context)
{
	int lev;
	struct object *obj, *staff, *arrows;
	const char *q, *s;
	int itemmode = (USE_INVEN | USE_FLOOR);
	bool good = false, great = false;
	bool none_left = false;

	/* Get an item */
	q = "Make arrows from which staff? ";
	s = "You have no staff to use.";
	if (context->cmd) {
		if (cmd_get_item(context->cmd, "tgtitem", &obj, q, s,
				tval_is_staff, itemmode)) {
			return false;
		}
	} else if (!get_item(&obj, q, s, 0, tval_is_staff, itemmode)) {
		return false;
	}

	/* Extract the object "level" */
	lev = obj->kind->level;

	/* Roll for good */
	if (randint1(lev) > 25) {
		good = true;
		/* Roll for great */
		if (randint1(lev) > 50) {
			great = true;
		}
	}

	/* Destroy the staff */
	if (object_is_carried(player, obj)) {
		staff = gear_object_for_use(player, obj, 1, true, &none_left);
	} else {
		staff = floor_object_for_use(player, obj, 1, true, &none_left);
	}

	if (staff->known) {
		object_delete(player->cave, NULL, &staff->known);
	}
	object_delete(cave, player->cave, &staff);

	/* Make some arrows */
	arrows = make_object(cave, player->lev, good, great, false, NULL, TV_ARROW);
	drop_near(cave, &arrows, 0, player->grid, true, true);

	return true;
}

/**
 * Draw energy from a magical device
 */
bool effect_handler_TAP_DEVICE(effect_handler_context_t *context)
{
	int lev;
	int energy = 0;
	struct object *obj;
	bool used = false;
	int itemmode = (USE_INVEN | USE_FLOOR);
	const char *q, *s;
	const char *item = "";

	/* Get an item */
	q = "Drain charges from which item? ";
	s = "You have nothing to drain charges from.";
	if (context->cmd) {
		if (cmd_get_item(context->cmd, "tgtitem", &obj, q, s,
				tval_can_have_charges, itemmode)) {
			return used;
		}
	} else if (!get_item(&obj, q, s, 0, tval_can_have_charges, itemmode)) {
		return (used);
	}

	/* Extract the object "level" */
	lev = obj->kind->level;

	/* Extract the object's energy and get its generic name. */
	if (tval_is_staff(obj)) {
		energy = (5 + lev) * 3 * obj->pval / 2;
		item = "staff";
	} else if (tval_is_wand(obj)) {
		energy = (5 + lev) * 3 * obj->pval / 2;
		item = "wand";
	}

	/* Turn energy into mana. */
	if (energy < 36) {
		/* Require a resonable amount of energy */
		msg("That %s had no useable energy", item);
	} else {
		/* If mana below maximum, increase mana and drain object. */
		if (player->csp < player->msp) {
			/* Drain the object. */
			obj->pval = 0;


			/* Combine / Reorder the pack (later) */
			player->upkeep->notice |= (PN_COMBINE);

			/* Redraw stuff */
			player->upkeep->redraw |= (PR_INVEN);

			/* Increase mana. */
			player->csp += energy / 6;
			player->csp_frac = 0;
			if (player->csp > player->msp) {
				(player->csp = player->msp);
			}

			msg("You feel your head clear.");
			used = true;
			player_inc_timed(player, TMD_STUN, randint1(2), true,
				context->origin.what != SRC_PLAYER
				|| !context->aware, true);

			player->upkeep->redraw |= (PR_MANA);
		} else {
			char *cap = string_make(item);
			my_strcap(cap);
			msg("Your mana was already at its maximum.  %s not drained.", cap);
			string_free(cap);
		}
	}

	return (used);
}

/**
 * Perform a player shapechange
 */
bool effect_handler_SHAPECHANGE(effect_handler_context_t *context)
{
	struct player_shape *shape = player_shape_by_idx(context->subtype);
	bool ident = false;

	assert(shape);

	/* Change shape */
	player->shape = lookup_player_shape(shape->name);
	msg("You assume the shape of a %s!", shape->name);
	msg("Your gear merges into your body.");

	/* Do effect */
	if (shape->effect) {
		(void) effect_do(shape->effect, source_player(), NULL, &ident, true,
						 0, 0, 0, NULL);
	}

	/* Update */
	shape_learn_on_assume(player, shape->name);
	player->upkeep->update |= (PU_BONUS);
	player->upkeep->redraw |= (PR_TITLE | PR_MISC);
	handle_stuff(player);

	return true;
}

/**
 * Take control of a monster
 */
bool effect_handler_COMMAND(effect_handler_context_t *context)
{
	int amount = effect_calculate_value(context, false);
	struct monster *mon = target_get_monster();

	context->ident = true;

	/* Need to choose a monster, not just point */
	if (!mon) {
		msg("No monster selected!");
		return false;
	}

	/* Wake up, become aware */
	monster_wake(mon, false, 100);

	/* Explicit saving throw */
	if (randint1(player->lev) < randint1(mon->race->level)) {
		char m_name[80];
		monster_desc(m_name, sizeof(m_name), mon, MDESC_STANDARD);
		msg("%s resists your command!", m_name);
		/* Take a turn and deduct mana when the monster resists. */
		return true;
	}

	/* Player is commanding */
	player_set_timed(player, TMD_COMMAND, MAX(amount, 0), false, false);

	/* Monster is commanded */
	mon_inc_timed(mon, MON_TMD_COMMAND, MAX(amount, 0), 0);

	return true;
}

/**
 * One Ring activation
 */
bool effect_handler_BIZARRE(effect_handler_context_t *context)
{
	context->ident = true;

	/* Pick a random effect */
	switch (randint1(10))
	{
		case 1:
		case 2:
		{
			/* Message */
			msg("You are surrounded by a malignant aura.");

			/* Decrease all stats (permanently) */
			player_stat_dec(player, STAT_STR, true);
			player_stat_dec(player, STAT_INT, true);
			player_stat_dec(player, STAT_WIS, true);
			player_stat_dec(player, STAT_DEX, true);
			player_stat_dec(player, STAT_CON, true);

			/* Lose some experience (permanently) */
			player_exp_lose(player, player->exp / 4, true);

			return true;
		}

		case 3:
		{
			/* Message */
			msg("You are surrounded by a powerful aura.");

			/* Dispel monsters */
			effect_simple(EF_PROJECT_LOS, context->origin, "1000", PROJ_DISP_ALL, 0, 0, 0, 0, NULL);

			return true;
		}

		case 4:
		case 5:
		case 6:
		{
			/* Mana Ball */
			int flg = PROJECT_THRU | PROJECT_STOP | PROJECT_GRID | PROJECT_ITEM | PROJECT_KILL;
			struct loc target = loc_sum(player->grid, ddgrid[context->dir]);

			/* Ask for a target if no direction given */
			if ((context->dir == DIR_TARGET) && target_okay()) {
				flg &= ~(PROJECT_STOP | PROJECT_THRU);

				target_get(&target);
			}

			/* Aim at the target, explode */
			return (project(source_player(), 3, target, 300, PROJ_MANA, flg, 0,
							0, context->obj));
		}

		case 7:
		case 8:
		case 9:
		case 10:
		{
			/* Mana Bolt */
			int flg = PROJECT_STOP | PROJECT_KILL | PROJECT_THRU;
			struct loc target = loc_sum(player->grid, ddgrid[context->dir]);

			/* Use an actual target */
			if ((context->dir == DIR_TARGET) && target_okay())
				target_get(&target);

			/* Aim at the target, do NOT explode */
			return project(source_player(), 0, target, 250, PROJ_MANA, flg, 0,
						   0, context->obj);
		}
	}

	return false;
}

/**
 * Dummy effect, to tell the effect code to pick one of the next
 * context->value.base + damroll(context->value.dice, context->value.sides)
 * effects at the player's selection or, if the effect wasn't initiated by
 * the player, at random.
 */
bool effect_handler_SELECT(effect_handler_context_t *context)
{
	return true;
}

/**
 * Dummy effect, to tell the effect code to set a value for a string of
 * following effects to use, rather than setting their own value.
 * The value will not use the device boost, which should not be a problem
 * as it is unlikely to be used for damage (the main use case is to
 * synchronise the end of timed effects).
 */
bool effect_handler_SET_VALUE(effect_handler_context_t *context)
{
	set_value = effect_calculate_value(context, false);
	return true;
}

/**
 * Dummy effect, to tell the effect code to clear a value set by the
 * SET_VALUE effect.
 */
bool effect_handler_CLEAR_VALUE(effect_handler_context_t *context)
{
	set_value = 0;
	return true;
}

/**
 * Scramble the player's stats.  This is only intended for use by the
 * timed effect, TMD_SCRAMBLE.  Other effect chains wanting to incur a
 * scrambling effect should use TIMED_INC:SCRAMBLE or TIMED_INC_NO_RES:SCRAMBLE.
 */
bool effect_handler_SCRAMBLE_STATS(effect_handler_context_t *context)
{
	player_scramble_stats(player);
	return true;
}

/**
 * Unscramble the player's stats.  This is only intended for use by the
 * timed effect, TMD_SCRAMBLE.  Other effect chains wanting to undo a
 * scrambling effect should use CURE:SCRAMBLE (or perhaps TIMED_DEC:SCRAMBLE
 * to merely reduce the duration of an existing scramble effect).
 */
bool effect_handler_UNSCRAMBLE_STATS(effect_handler_context_t *context)
{
	player_fix_scramble(player);
	return true;
}

/**
 * ------------------------------------------------------------------------
 * The Ancient and Foul Curse (ZangbandTK: CNT-15, DEC-172)
 * ------------------------------------------------------------------------
 *
 * The Curse of Topi Ylinen: Zangband's activate_ty_curse()
 * ([spells2.c:3576](../archive/zangband/src/spells2.c#L3576)), case for case.
 *
 * CNT-15 first built it from the spoiler, tycurse.txt, which describes a curse
 * of 27 cases.  The source rolls 34, and the seven the spoiler never saw are
 * the ones that wreck the dungeon: an earthquake, a portal that destroys
 * everything for twenty grids, a long teleport into a greater summoning, and a
 * wall breaker.  The spoiler also gave waking the monsters four cases where
 * the source has five, invented a twenty-seventh case on which nothing
 * happens, and made the greater demons come at any depth.  DEC-172 put all of
 * it back to the source, which is the port (BAL-18).
 */

/**
 * Zangband's player_save(): a saving throw against something of this power,
 * `randint0(100) < save - power`
 * ([xtra1.c:3827](../archive/zangband/src/xtra1.c#L3827)).
 */
static bool curse_saved(const struct player *p, int power)
{
	return randint0(100) < p->state.skills[SKILL_SAVE] - power;
}

/**
 * Run a summoning effect, and say whether anything came of it.
 *
 * Zangband counts what the curse has summoned, and only ever asks the count
 * whether it is nought: the three dungeon-wrecking cases stand aside once
 * anything has come.  Measured by the monsters on the level rather than inside
 * the effect, so the effect keeps its own rules -- no summoning in an arena,
 * the message for the blind.
 */
static bool curse_calls(int effect, const char *dice, int type, int boost)
{
	int before = cave_monster_count(cave);

	effect_simple(effect, source_player(), dice, type, 0, boost, 0, 0, NULL);
	return cave_monster_count(cave) > before;
}

/**
 * Zangband's wall_breaker()
 * ([spells2.c:3888](../archive/zangband/src/spells2.c#L3888)).
 *
 * Mostly a single beam of wall-breaking at a grid within four, in sight and
 * not underfoot -- a chance that shrinks as the character's level grows.
 * Otherwise an earthquake of radius 1 seven times in ten, and the rest of the
 * time 5d3 beams at once.
 *
 * Zangband calls it from three places, and so does this: the curse's case 34,
 * the Chaos miscast's 16 and 17 (`wild_magic()`), and the Tower drawn from
 * Trump's deck (DEC-173).
 */
void wall_breaker(struct player *p)
{
	int flg = PROJECT_BEAM | PROJECT_THRU | PROJECT_GRID | PROJECT_ITEM
		| PROJECT_KILL;
	int beams, i;

	if (randint1(80 + p->lev) < 70) {
		beams = 1;
	} else if (randint1(100) > 30) {
		effect_simple(EF_EARTHQUAKE, source_player(), "0", 0, 1, 0, 0, 0,
					  NULL);
		return;
	} else {
		beams = damroll(5, 3);
	}

	for (i = 0; i < beams; i++) {
		struct loc grid = p->grid;
		int tries = 1000;

		while (tries-- && loc_eq(grid, p->grid))
			scatter(cave, &grid, p->grid, 4, true);
		if (loc_eq(grid, p->grid)) continue;

		project(source_player(), 0, grid, rand_range(20, 50), PROJ_KILL_WALL,
				flg, 0, 0, NULL);
	}
}

/**
 * The portal to a plane of raw mana: everything within twenty grids is
 * destroyed, and a 10d5 mana ball bursts where the character stands.
 *
 * Zangband fires the ball as monster 1 -- `project(1, 3, ...)` -- which is how
 * it reaches the character at all, since `project_p()` will not let a player's
 * ball hurt the player; and mana is never resisted.  Here the ball is the
 * player's, for the monsters and the floor around, and the hurt is taken
 * directly, named for what did it.
 */
static void mana_portal(struct player *p)
{
	int dam = damroll(10, 5);

	msg("A portal opens to a plane of raw mana!");
	effect_simple(EF_DESTRUCTION, source_player(), "0", ELEM_LIGHT, 20, 0, 0,
				  0, NULL);
	project(source_player(), 3, p->grid, dam, PROJ_MANA,
			PROJECT_GRID | PROJECT_ITEM | PROJECT_KILL | PROJECT_JUMP, 0, 0,
			NULL);
	take_hit(p, player_apply_damage_reduction(p, dam),
			 "the Ancient and Foul Curse");
}

/**
 * One round of the curse.
 *
 * Zangband's switch, with its case labels and its fall-through in the same
 * order, so that the two can be read side by side.  Every case ends with a
 * one-in-six chance of running on into the next, all the way down to the ruin
 * of every statistic at the bottom, and so a mild result can become a
 * summoning, a paralysis and a forgetting in one round.  The cases are not in
 * numerical order: the three that wreck the dungeon come first, and fall into
 * the wall breaker and through it into the rest.
 *
 * \param p is the afflicted player.
 * \param roll is Zangband's `randint1(34)`.
 * \param stop is Zangband's `stop_ty`, set once the character is paralysed or
 * the greater demons are loose; either is quite enough for one visitation, and
 * neither happens twice in one.
 * \param summoned is set once anything has been summoned, after which the first
 * three cases do nothing but fall through.
 */
void ancient_curse_round(struct player *p, int roll, bool *stop,
		bool *summoned)
{
	switch (roll) {
		case 28: case 29:
			if (!*summoned) {
				msg("The ground trembles...");
				effect_simple(EF_EARTHQUAKE, source_player(), "0", 0,
							  rand_range(5, 15), 0, 0, 0, NULL);
				if (!one_in_(6)) break;
			}
			/* fall through */

		case 30: case 31:
			if (!*summoned) {
				mana_portal(p);
				if (!one_in_(6)) break;
			}
			/* fall through */

		case 32: case 33:
			if (!*summoned) {
				msg("Space warps about you!");
				effect_simple(EF_TELEPORT, source_player(), "10d10", 0, 0, 0,
							  0, 0, NULL);
				if (!one_in_(13) && curse_calls(EF_HI_SUMMON, "0", 0, 0))
					*summoned = true;
				if (!one_in_(6)) break;
			}
			/* fall through */

		case 34:
			msg("You feel a surge of energy!");
			wall_breaker(p);
			if (one_in_(7))
				effect_simple(EF_SPHERE, source_player(), "50",
							  PROJ_KILL_WALL, 7, 0, 0, 0, NULL);
			if (!one_in_(6)) break;
			/* fall through */

		case 1: case 2: case 3: case 16: case 17:
			/* aggravate_monsters(): wake them, and hasten those in sight */
			msg("You feel a malicious presence draw attention to you!");
			effect_simple(EF_WAKE, source_player(), "0", 0, 0, 0, 0, 0, NULL);
			effect_simple(EF_PROJECT_LOS, source_player(), "25",
						  PROJ_MON_SPEED, 0, 0, 0, 0, NULL);
			if (!one_in_(6)) break;
			/* fall through */

		case 4: case 5: case 6:
			msg("The air tears open!");
			if (curse_calls(EF_HI_SUMMON, "0", 0, 0)) *summoned = true;
			if (!one_in_(6)) break;
			/* fall through */

		case 7: case 8: case 9: case 18:
			msg("Something claws its way through!");
			if (curse_calls(EF_SUMMON, "1", summon_name_to_idx("ANY"), 0))
				*summoned = true;
			if (!one_in_(6)) break;
			/* fall through */

		case 10: case 11: case 12:
			msgt(MSG_DRAIN_EXP, "You feel your life draining away...");
			player_exp_lose(p, p->exp / 16, false);
			if (!one_in_(6)) break;
			/* fall through */

		case 13: case 14: case 15: case 19: case 20:
			/*
			 * "The TY_CURSE is effectively a level 80 monster": free action
			 * is a saving throw against that, not an immunity, and failing
			 * it still shortens the paralysis.
			 */
			if (*stop) {
				/* Already as bad as this visitation gets */
			} else if (player_of_has(p, OF_FREE_ACT) && curse_saved(p, 80)) {
				equip_learn_flag(p, OF_FREE_ACT);
				msg("You shrug off a creeping paralysis.");
			} else {
				msg("You feel like a statue!");
				if (player_of_has(p, OF_FREE_ACT)) {
					equip_learn_flag(p, OF_FREE_ACT);
					(void) player_inc_timed(p, TMD_PARALYZED, randint1(3),
											true, true, false);
				} else {
					(void) player_inc_timed(p, TMD_PARALYZED, randint1(13),
											true, true, false);
				}
				*stop = true;
			}
			if (!one_in_(6)) break;
			/* fall through */

		case 21: case 22: case 23:
			/* do_dec_stat(), which a sustain holds off */
			msg("You feel diminished.");
			effect_simple(EF_DRAIN_STAT, source_player(), "0",
						  randint0(STAT_MAX), 0, 0, 0, 0, NULL);
			if (!one_in_(6)) break;
			/* fall through */

		case 24:
			msg("Huh? Who am I? What am I doing here?");
			(void) player_inc_timed(p, TMD_AMNESIA, 20 + randint1(20), true,
									true, false);
			if (!one_in_(6)) break;
			/* fall through */

		case 25:
			/*
			 * Zangband's Cyberdemons, only deep in the dungeon, and the
			 * curse summons nothing after them.  Here they are greater
			 * demons, as the Chaos backfire's are; as many, and from as
			 * deep.
			 */
			if (p->depth > 65 && !*stop) {
				msg("The floor splits and something vast comes through!");
				if (curse_calls(EF_SUMMON,
						format("%d", p->depth / 50 + (int) randint1(6)),
						summon_name_to_idx("HI_DEMON"), 100 - p->depth))
					*summoned = true;
				*stop = true;
				break;
			}
			if (!one_in_(6)) break;
			/* fall through */

		default: {
			/* Every statistic, and each may drag the next point down too */
			int stat;

			msg("You feel your whole being unravelling!");
			for (stat = 0; stat < STAT_MAX; stat++) {
				do {
					effect_simple(EF_DRAIN_STAT, source_player(), "0", stat,
								  0, 0, 0, 0, NULL);
				} while (one_in_(2));
			}
			break;
		}
	}
}

/**
 * One visitation of the Ancient and Foul Curse.
 *
 * A round, and then a one-in-three chance of another, until the curse stops
 * itself.  Zangband passes `stop_ty` and the summoning count in and out
 * because two of its callers invoke the curse several times over and the
 * state carries across: a dying Amberite's blood curse, and the evil rune.
 * Everything else starts it fresh, through the effect.
 *
 * Zangband's repeat has no bound.  This one stops at five rounds, which a
 * one-in-three chance would pass about one visitation in 240: a curse that
 * empties a character sheet because the random number generator had a run is
 * a bug, not a feature.
 *
 * \return whether the curse has stopped itself, for the next call.
 */
bool ancient_curse(struct player *p, bool stop, bool *summoned)
{
	int rounds = 0;

	msg("You feel a malicious presence from beyond the world.");

	do {
		ancient_curse_round(p, randint1(34), &stop, summoned);
		rounds++;
	} while (!p->is_dead && !stop && rounds < 5 && one_in_(3));

	return stop;
}

/**
 * Invoke the Ancient and Foul Curse, fresh.
 *
 * An effect rather than a part of the curse system, because Zangband reaches
 * the curse from so many places: cursed equipment, a failed Chaos spell, the
 * Hanged Man, the evil rune, a dying Amberite, a Chaos patron's displeasure and
 * the nightmare-mode midnight bell.
 */
bool effect_handler_ANCIENT_CURSE(effect_handler_context_t *context)
{
	bool summoned = false;

	(void) ancient_curse(player, false, &summoned);
	context->ident = true;
	return true;
}

/**
 * Curse a piece of the player's equipment: Zangband's curse_equipment()
 * ([mspells1.c:435](../archive/zangband/src/mspells1.c#L435)).
 *
 * One slot is picked, full or empty, and the curse takes context->value per
 * cent of the time, twice as often for a character with STRANGE_LUCK.  A
 * blessed item has a further save.  On an artifact the curse is heavy
 * context->other per cent of the time; otherwise, and on anything else, it is
 * an ordinary one.
 *
 * Zangband's curse was a flag, and the heavy curse another, so an item already
 * cursed gained nothing from an ordinary one, and a heavy one only made the
 * curse it had harder to lift.  4.2's curses are named, each with a power, so
 * an uncursed item gets one named curse it can carry, and a heavy curse lifts
 * any curse already there to the heavy tier.  The powers are zconv's for
 * Zangband's tiers: 30, which the Scroll of Remove Curse lifts about half the
 * time, and 50, which it never does.
 */
bool effect_handler_CURSE_EQUIPMENT(effect_handler_context_t *context)
{
	struct player *p = player;
	int chance = effect_calculate_value(context, false);
	int heavy_chance = context->other;
	struct object *obj = slot_object(p, randint0(p->body.count));
	bool heavy, cursed = false, changed = false;
	int power, i;

	context->ident = true;

	if (player_of_has(p, OF_STRANGE_LUCK)) {
		chance *= 2;
		heavy_chance *= 2;
	}

	if (randint1(100) > chance) return true;
	if (!obj) return true;

	if (of_has(obj->flags, OF_BLESSED) && randint1(888) > chance) {
		char o_name[80];

		object_desc(o_name, sizeof(o_name), obj, ODESC_BASE, p);
		msg("Your %s resists cursing!", o_name);
		return true;
	}

	heavy = randint1(100) <= heavy_chance && obj->artifact;
	power = heavy ? 50 : 30;

	if (obj->curses) {
		for (i = 0; i < z_info->curse_max; i++) {
			if (!obj->curses[i].power) continue;
			cursed = true;
			if (heavy && obj->curses[i].power < power) {
				obj->curses[i].power = power;
				changed = true;
			}
		}
	}

	if (!cursed) {
		int tries = 100;

		while (tries-- && !changed) {
			int pick = randint1(z_info->curse_max - 1);

			if (curses[pick].poss[obj->tval])
				changed = append_object_curse(obj, pick, power);
		}
	}

	if (changed) {
		msg("There is a malignant black aura surrounding you...");
		player_know_object(p, obj);
		p->upkeep->update |= (PU_BONUS | PU_MANA);
		p->upkeep->redraw |= (PR_INVEN | PR_EQUIP);
	}

	return true;
}

/**
 * The evil rune: Zangband's evil_trap()
 * ([fields.c:1557](../archive/zangband/src/fields.c#L1557)).
 *
 * It curses a piece of equipment as often as the dungeon is deep, in per cent,
 * and heavily a tenth as often.  Then, if the depth beats 1d100, the Ancient
 * and Foul Curse falls, and one time in six falls again, carrying its stop and
 * its summoning across; failing that, if the depth beats 1d500, the weapon is
 * blasted, and failing that, on another 1d500, the armour.  So it is
 * a nuisance at dungeon level 20, where it first appears, and a catastrophe
 * at 90.
 */
bool effect_handler_EVIL_TRAP(effect_handler_context_t *context)
{
	struct player *p = player;
	int depth = p->depth;

	context->ident = true;

	effect_simple(EF_CURSE_EQUIPMENT, context->origin, format("%d", depth), 0,
				  0, depth / 10, 0, 0, NULL);

	if (depth > randint1(100)) {
		bool stop = false, summoned = false;

		do {
			stop = ancient_curse(p, stop, &summoned);
		} while (!p->is_dead && one_in_(6));
	} else if (depth > randint1(500)) {
		effect_simple(EF_CURSE_WEAPON, context->origin, "0", 0, 0, 0, 0, 0,
					  NULL);
	} else if (depth > randint1(500)) {
		effect_simple(EF_CURSE_ARMOR, context->origin, "0", 0, 0, 0, 0, 0,
					  NULL);
	}

	return true;
}

/**
 * Strip an item back to what it was made as (ZangbandTK, CNT-11).
 *
 * Zangband's `mundane_spell()` ([spells3.c:2217](../archive/zangband/src/spells3.c#L2217))
 * resets an object to its kind: no artifact, no ego, base dice, base armour,
 * base weight, base pval, and the identification forgotten with them. It is
 * mostly a curse-removal of last resort -- there is no other way to be rid of
 * a sticky artifact -- and it is indiscriminate, which is the point. Nothing
 * in the message warns you what you are about to lose.
 *
 * 4.2 keeps an object's power in more places than 2.8.1 did: runes and curses
 * as well as the numbers. `object_prep()` rebuilds all of it from the kind,
 * which is the same operation Zangband was performing field by field.
 *
 * It also clears everything else in the structure, and until 3.129.0 nothing
 * but the stack size was put back.  The pile links went -- so the object was
 * cut out of the pack, and everything after it with it -- and so did the
 * pointer to the player's own record of it, which nearly every description of
 * an object reads; and the arrays the old runes and curses lived in were
 * leaked rather than freed.  What belongs to the object rather than its magic
 * now comes through: where it is and which list it is on, the record, how it
 * was found, a rod's charging, and the monster in a figurine, which is what
 * the figurine was made as.  The inscription goes, as Zangband's did.
 */
bool effect_handler_MUNDANE(effect_handler_context_t *context)
{
	struct object *obj;
	struct object kept;
	char o_name[80], plain[80];
	const char *q = "Make what mundane? ";
	const char *s = "You have nothing to strip.";
	int itemmode = (USE_EQUIP | USE_INVEN | USE_QUIVER | USE_FLOOR);

	context->ident = true;

	if (context->cmd) {
		if (cmd_get_item(context->cmd, "tgtitem", &obj, q, s, NULL,
						 itemmode)) {
			return false;
		}
	} else if (!get_item(&obj, q, s, 0, NULL, itemmode)) {
		return false;
	}

	object_desc(o_name, sizeof(o_name), obj, ODESC_BASE, player);

	/*
	 * `object_prep()` clears the whole structure, so what is not the
	 * object's magic has to survive it by hand -- a scroll read over five
	 * arrows must not leave one.
	 */
	kept = *obj;
	mem_free(obj->slays);
	mem_free(obj->brands);
	mem_free(obj->curses);
	object_prep(obj, obj->kind, 0, MINIMISE);
	obj->prev = kept.prev;
	obj->next = kept.next;
	obj->known = kept.known;
	obj->oidx = kept.oidx;
	obj->grid = kept.grid;
	obj->number = kept.number;
	obj->held_m_idx = kept.held_m_idx;
	obj->mimicking_m_idx = kept.mimicking_m_idx;
	obj->origin = kept.origin;
	obj->origin_depth = kept.origin_depth;
	obj->origin_race = kept.origin_race;
	obj->race = kept.race;
	if (tval_is_rod(obj)) obj->timeout = kept.timeout;

	/*
	 * And what the player knew of the old one goes with it: no artifact, no
	 * ego, no activation, and only what the runes they know say about the
	 * rest -- which player_know_object() works out afresh from the object
	 * as it now is.
	 */
	if (obj->known) {
		obj->known->artifact = NULL;
		obj->known->ego = NULL;
		obj->known->activation = NULL;
		obj->known->effect = NULL;
		obj->known->race = obj->race;
		/* Rebuilt below only if the object still has any */
		mem_free(obj->known->brands);
		obj->known->brands = NULL;
		mem_free(obj->known->slays);
		obj->known->slays = NULL;
		player_know_object(player, obj);
	}

	/*
	 * Named after the change, as it now is.  This used to print the kind's
	 * raw name from object.txt, markers and all: "a & Dagger~ once more".
	 */
	object_desc(plain, sizeof(plain), obj,
		ODESC_BASE | (obj->number == 1 ? ODESC_PREFIX : 0), player);
	msg("There is a bright flash of light! Your %s %s %s once more.",
		o_name, obj->number == 1 ? "is" : "are", plain);

	player->upkeep->update |= (PU_BONUS | PU_INVEN);
	player->upkeep->notice |= (PN_COMBINE);
	player->upkeep->redraw |= (PR_INVEN | PR_EQUIP);

	return true;
}

/**
 * ------------------------------------------------------------------------
 * What a Lord of the Courts does to a servant (ZangbandTK, DEC-167)
 * ------------------------------------------------------------------------
 *
 * Four pieces of Zangband's gain_level_reward() that 4.2 has nothing for.
 * Each is written as an effect rather than inside the patron code, because
 * Zangband reaches all four from elsewhere too: a greater summoning from the
 * Ancient Curse and the Trump deck, a polymorphed wound from a mutation, and
 * a ruined stat from half the punishments a Lord can hand out.
 */

/**
 * Dummy effect: ONE_IN is handled inside effect_do(), as RANDOM is.
 */
bool effect_handler_ONE_IN(effect_handler_context_t *context)
{
	return true;
}

/**
 * A greater summoning: Zangband's activate_hi_summon()
 * ([spells2.c:3744](../archive/zangband/src/spells2.c#L3744)).
 *
 * A handful of summonings, each of one kind, and the kinds get worse with
 * depth.  At the surface the roll reaches ants, spiders and hounds as often
 * as dragons and demons; by 1000 feet nearly every pass is the last case,
 * anything at all from half again as deep.
 *
 * Kept as it is in the source, including the loop bound being re-rolled on
 * every pass -- it averages about three and a half summonings, not five --
 * and the level 100 for the greater demons, which stand in for Zangband's
 * cyberdemons as they do in the Ancient Curse.  summon_specific() halves the
 * level against the dungeon's, as Zangband's did, so 100 is deep but not
 * absurd.  There is no ant summoning here, so ants are called as kin.
 */
bool effect_handler_HI_SUMMON(effect_handler_context_t *context)
{
	int i, depth = player->depth;

	context->ident = true;

	/* No summoning in arena levels */
	if (player->upkeep->arena_level) return true;

	for (i = 0; i < randint1(9) + depth / 40; i++) {
		const char *type;
		int lev = depth;

		switch ((randint1(26) + depth / 20) / 2) {
			case 1:
				kin_base = lookup_monster_base("ant");
				type = kin_base ? "KIN" : "ANIMAL";
				break;
			case 2: type = "SPIDER"; break;
			case 3: type = "HOUND"; break;
			case 4: type = "HYDRA"; break;
			case 5: type = "AINU"; break;
			case 6: type = "UNDEAD"; break;
			case 7: type = "DRAGON"; break;
			case 8: type = "DEMON"; break;
			case 9: type = "AMBERITE"; break;
			case 10: type = "UNIQUE"; break;
			case 11: type = "HI_UNDEAD"; break;
			case 12: type = "HI_DRAGON"; break;
			case 13: type = "HI_DEMON"; lev = 100; break;
			default: type = "ANY"; lev = (depth * 3) / 2 + 5; break;
		}

		(void) summon_specific(player->grid, lev, summon_name_to_idx(type),
							   true, false);
	}

	return true;
}

/**
 * Every stat goes down: Zangband's dec_stat() called on each in turn with an
 * amount of 10 to 25 ([effects.c:2590](../archive/zangband/src/effects.c#L2590)).
 *
 * Zangband keeps stats in tenths, and at that amount dec_stat() takes one bite
 * out of a stat, and a second when the amount is over 20 -- five times in
 * sixteen.  One bite is what player_stat_dec() takes, so that is the port.
 * Sustains do not help: dec_stat() never looks at them, and only the gentler
 * do_dec_stat() does.
 *
 * context->other set makes the loss permanent, as it is when a Lord ruins you;
 * unset, it is a drain that restoration can mend, as WRATH's is.
 */
bool effect_handler_RUIN_STATS(effect_handler_context_t *context)
{
	bool permanent = context->other != 0, lost = false;
	int stat;

	context->ident = true;

	for (stat = 0; stat < STAT_MAX; stat++) {
		int amount = rand_range(10, 25);

		if (player_stat_dec(player, stat, permanent)) lost = true;
		if (amount > 20 && player_stat_dec(player, stat, permanent))
			lost = true;
	}

	if (lost) msgt(MSG_DRAIN_STAT, "You feel less powerful!");

	return true;
}

/**
 * Wounds turned into lesser ones: Zangband's do_poly_wounds()
 * ([effects.c:3015](../archive/zangband/src/effects.c#L3015)).
 *
 * A heal of the character's level in d5, and a cut that closes by half as
 * much -- except that one time in five the chaos opens a new one instead, and
 * that one costs half the heal back.  With nothing to heal and no bad luck it
 * does nothing at all, and says nothing.
 *
 * The POLY_WOUND mutation fires this too.  Until DEC-167 it cured your cuts and
 * then hurt you, which was the opposite of what Zangband's did.
 */
bool effect_handler_POLY_WOUNDS(effect_handler_context_t *context)
{
	int wounds = player->timed[TMD_CUT];
	int hurt = player->mhp - player->chp;
	int change = damroll(MAX(player->lev, 1), 5);
	bool nasty = one_in_(5);
	char heal[16];

	context->ident = true;

	if (!wounds && hurt <= 0 && !nasty) return true;

	msg("Your wounds are polymorphed into less serious ones.");
	strnfmt(heal, sizeof(heal), "%d", change);
	effect_simple(EF_HEAL_HP, source_player(), heal, 0, 0, 0, 0, 0, NULL);

	if (nasty) {
		msg("A new wound was created!");
		take_hit(player, change / 2, "a polymorphed wound");
		if (!player->is_dead && player_inc_check(player, TMD_CUT, false))
			(void) player_set_timed(player, TMD_CUT, change, true, true);
	} else {
		(void) player_set_timed(player, TMD_CUT,
								MAX(wounds - change / 2, 0), true, true);
	}

	return true;
}

/**
 * A worthy blade: the sword a Chaos patron hands a servant who pleased it
 * ([xtra2.c:3191](../archive/zangband/src/xtra2.c#L3191)).
 *
 * Which sword is a roll against the character's level, down Zangband's own
 * list from dagger to Blade of Chaos, so a young servant is given a
 * main gauche and an old one may be given a zweihander.  It is always
 * (Chaotic), the ego a Lord takes notice through, and it comes with +3 to +12
 * to hit and to damage depending on how deep it is given.
 *
 * Three of Zangband's swords are not in this game, and each is replaced by
 * the one with its dice: the small sword (1d6) by the rapier, the sabre (1d7)
 * by the short sword, and the two-handed sword (3d6) by the zweihander.
 */
bool effect_handler_CHAOS_BLADE(effect_handler_context_t *context)
{
	static const struct {
		int upto;
		const char *name;
	} blades[] = {
		{ 1, "Dagger" }, { 3, "Main Gauche" }, { 4, "Tanto" },
		{ 6, "Rapier" }, { 8, "Rapier" }, { 10, "Basillard" },
		{ 13, "Short Sword" }, { 15, "Short Sword" }, { 17, "Cutlass" },
		{ 18, "Wakizashi" }, { 19, "Khopesh" }, { 20, "Tulwar" },
		{ 21, "Broad Sword" }, { 23, "Long Sword" }, { 25, "Scimitar" },
		{ 26, "Ninjato" }, { 27, "Katana" }, { 29, "Bastard Sword" },
		{ 30, "Great Scimitar" }, { 31, "Claymore" }, { 32, "Espadon" },
		{ 33, "Zweihander" }, { 34, "Flamberge" }, { 35, "No-dachi" },
		{ 36, "Executioner's Sword" }, { 37, "Zweihander" },
		{ 38, "Diamond Edge" }, { 9999, "Blade of Chaos" },
	};
	int roll = randint1(MAX(player->lev, 1));
	int depth = player->depth;
	int sval = -1;
	size_t i;
	struct object_kind *kind;
	struct ego_item *ego;
	struct object *obj;

	context->ident = true;

	for (i = 0; i < N_ELEMENTS(blades); i++) {
		if (roll > blades[i].upto) continue;
		sval = lookup_sval(TV_SWORD, blades[i].name);
		break;
	}

	kind = (sval >= 0) ? lookup_kind(TV_SWORD, sval) : NULL;
	if (!kind) return false;

	obj = object_new();
	object_prep(obj, kind, depth, RANDOMISE);

	ego = lookup_ego_item("(Chaotic)", TV_SWORD, sval);
	if (ego) {
		obj->ego = ego;
		ego_apply_magic(obj, depth);
	}

	/* Two separate rolls, as in the source; randint1(0) is not one */
	obj->to_h = 3 + (depth > 0 ? randint1(depth) : 1) % 10;
	obj->to_d = 3 + (depth > 0 ? randint1(depth) : 1) % 10;

	obj->origin = ORIGIN_ACQUIRE;
	obj->origin_depth = convert_depth_to_origin(depth);

	drop_near(cave, &obj, 0, player->grid, true, false);

	return true;
}

/**
 * Hit points rolled afresh: Zangband's do_cmd_rerate()
 * ([wizard2.c:21](../archive/zangband/src/wizard2.c#L21)), which its potion of
 * New Life and its Judgement card both call (DEC-168).
 *
 * The roll is player_rerate_hp(), the wizard's rerate command, and it is the
 * roll this game makes at birth: one die of the whole hit die a level, kept in
 * the band birth allows.  Zangband rolled the race's and the class's dice
 * separately, but it did that at birth too; what matters is that a rerate
 * draws from the same spread the character was born from.
 *
 * The life rating is told, as Zangband told it.  It is the only way to learn
 * whether the gamble paid.
 */
bool effect_handler_RERATE_HP(effect_handler_context_t *context)
{
	context->ident = true;

	msg("Current Life Rating is %d/100.", player_rerate_hp(player));

	return true;
}

/**
 * What a Scroll of Artifact Creation will take: Zangband's
 * item_tester_hook_weapon_armour() (object1.c:1491), swords to gloves.  Not a
 * digger, ammunition, a light or jewellery.  Dragon armour is offered and
 * then refused, as Zangband offers and refuses it.
 */
static bool obj_takes_artifact_scroll(const struct object *obj)
{
	switch (obj->tval) {
		case TV_SWORD:
		case TV_HAFTED:
		case TV_POLEARM:
		case TV_BOW:
		case TV_DRAG_ARMOR:
		case TV_HARD_ARMOR:
		case TV_SOFT_ARMOR:
		case TV_SHIELD:
		case TV_CLOAK:
		case TV_CROWN:
		case TV_HELM:
		case TV_BOOTS:
		case TV_GLOVES:
			return true;
		default:
			return false;
	}
}

/**
 * Let the player name what they made, as Zangband asks "What do you want to
 * call the artifact?" and puts the answer in single quotes.  Escape, or
 * nothing typed, keeps the name the designer drew.  A name another artifact
 * already has is refused and asked again: objects are saved by their
 * artifact's name, so two with one name would load as the same artifact.
 *
 * Sixty characters, where Zangband took seventy-nine: the history log keeps
 * an artifact's name in 80 with "Made the Long Sword " in front of it.
 */
static void name_made_artifact(struct artifact *art)
{
	char buf[61];
	char name[64];

	buf[0] = '\0';
	while (get_string("What do you want to call the artifact? ", buf,
			sizeof(buf))) {
		if (!buf[0]) return;
		strnfmt(name, sizeof(name), "'%s'", buf);
		if (streq(name, art->name)) return;
		if (!artifact_name_taken(name)) {
			string_free(art->name);
			art->name = string_make(name);
			return;
		}
		msg("There is already an artifact called %s.", name);
		buf[0] = '\0';
	}
}

/**
 * Zangband's artifact_scroll() (spells3.c:1873), for its Scroll of Artifact
 * Creation (DEC-170).  A weapon or piece of armour becomes an artifact as
 * strong as one found at twice the player's level, named by the player.
 *
 * Zangband's rules are kept: the item glows whatever happens next; dragon
 * armour is "already magical" and an artifact or ego item "already a powerful
 * item" (Zangband tests `xtra_name`, which its ego items carry too); of a
 * stack, one is enchanted and the rest are destroyed; a refusal still uses the
 * scroll, and only putting it away unread keeps it.  The powers are this
 * game's -- see randart_make_from_object() -- and the artifact comes out known
 * through and through, as identify_fully_aux() left Zangband's.
 */
bool effect_handler_CREATE_ARTIFACT(effect_handler_context_t *context)
{
	struct object *obj;
	struct artifact *art = NULL;
	char o_name[80];
	const char *q = "Enchant which item? ";
	const char *s = "You have nothing to enchant.";
	int itemmode = (USE_EQUIP | USE_INVEN | USE_QUIVER | USE_FLOOR);

	context->ident = true;

	if (context->cmd) {
		if (cmd_get_item(context->cmd, "tgtitem", &obj, q, s,
				obj_takes_artifact_scroll, itemmode)) {
			return false;
		}
	} else if (!get_item(&obj, q, s, 0, obj_takes_artifact_scroll,
			itemmode)) {
		return false;
	}

	object_desc(o_name, sizeof(o_name), obj, ODESC_BASE, player);
	msg("The %s radiate%s a blinding light!", o_name,
		(obj->number > 1) ? "" : "s");

	if (obj->tval == TV_DRAG_ARMOR) {
		msg("The %s %s already magical!", o_name,
			(obj->number > 1) ? "are" : "is");
	} else if (obj->artifact || obj->ego) {
		msg("The %s %s already %s!", o_name,
			(obj->number > 1) ? "are" : "is",
			(obj->number > 1) ? "powerful items" : "a powerful item");
	} else {
		if (obj->number > 1) {
			msg("Not enough energy to enchant more than one object!");
			msg("%d of your %s %s destroyed!", obj->number - 1, o_name,
				(obj->number > 2) ? "were" : "was");
			obj->number = 1;
			if (obj->known) obj->known->number = 1;
		}
		art = randart_make_from_object(obj, player->lev * 2);
	}

	if (!art) {
		event_signal(EVENT_INPUT_FLUSH);
		msg("The enchantment failed.");
		if (one_in_(3)) virtue_change(player, V_ENCHANT, -1);
		return true;
	}

	/* Known through and through, every rune of it learned */
	if (obj->known) {
		obj->known->artifact = art;
		obj->known->notice |= OBJ_NOTICE_ASSESSED;
		object_learn_all_runes(player, obj);
	}

	name_made_artifact(art);
	history_make_artifact(player, art);
	sound(MSG_IDENT_ART);

	/* create_artifact()'s, then artifact_scroll()'s */
	virtue_change(player, V_INDIVIDUALISM, 2);
	virtue_change(player, V_ENCHANT, 5);
	virtue_change(player, V_ENCHANT, 1);

	player->upkeep->update |= (PU_BONUS | PU_INVEN);
	player->upkeep->notice |= (PN_COMBINE | PN_IGNORE);
	player->upkeep->redraw |= (PR_INVEN | PR_EQUIP);

	return true;
}

/**
 * Chaos changes you (PLR-14, PLR-34).
 *
 * The single entry point for every route in `spoilers/mutation.txt` that adds
 * a mutation: a patron's gift, the chaos gift mutation, being hit by raw chaos
 * without resisting it, Polymorph Self, and a chaos or death spell going
 * wrong. Written as an effect rather than as five calls to the same function
 * so that the routes which live in data -- a monster's breath, a potion, a
 * patron's ladder -- can reach it without new code each time.
 */
bool effect_handler_GAIN_MUTATION(effect_handler_context_t *context)
{
	context->ident = true;

	return player_mutate(player);
}

/**
 * And occasionally takes one back.
 *
 * The "strangely normal" mutation, the Chaos Tower and Polymorph Self all want
 * one; a potion of New Life wants every one there is, and asks for more than a
 * character can carry rather than needing an effect of its own. Losing nothing
 * is not a failure -- a character with no mutations can be told they feel
 * normal without anything having gone wrong -- so this returns true either
 * way.
 */
bool effect_handler_LOSE_MUTATION(effect_handler_context_t *context)
{
	int wanted = effect_calculate_value(context, false);
	int shed = 0;

	context->ident = true;

	if (wanted < 1) wanted = 1;

	while (shed < wanted && player_lose_random_mutation(player)) shed++;

	if (!shed) msg("You feel oddly normal.");

	return true;
}

/**
 * Polymorph Self, as far as 4.2 goes (PLR-34).
 *
 * Zangband's `do_poly_self()` ([effects.c:3040](../archive/zangband/src/effects.c#L3040))
 * does four things at once: it can change the character's sex, change their
 * race outright, drain stats, and shed and add mutations. Only the last of
 * those survives here, and the reason is already on the record -- DEC-38 ruled
 * on the race change when the patron's "Thou needst a new form, mortal!" came
 * up, and took 4.2's shapechange instead of Zangband's permanent race
 * mangling. The same ruling applies to the same code reached a different way.
 *
 * What is kept is the gate structure, because that is what makes this
 * frightening at high level and merely odd at low: both the shedding and the
 * gaining loop against `power > randint0(N)`, so a level-40 character can lose
 * several mutations and gain several more in one go, and a level-5 character
 * usually gets nothing at all.
 */
bool effect_handler_POLY_SELF(effect_handler_context_t *context)
{
	int power = player->lev;

	context->ident = true;

	msg("You feel a change coming over you...");

	/* Courting chaos deliberately, and it is noticed (PLR-20). */
	virtue_change(player, V_CHANCE, 1);

	while ((power > randint0(20)) && one_in_(10)) {
		if (!player_lose_random_mutation(player)) break;
	}

	while ((power > randint0(15)) && one_in_(3)) {
		(void) player_mutate(player);
	}

	return true;
}

/**
 * Turn an object into gold (DEC-52).
 *
 * Zangband's `alchemy()`
 * ([spells3.c:1489](../archive/zangband/src/spells3.c#L1489)), and the numbers
 * are its numbers rather than anybody's guess at them:
 *
 * - **A third of the object's real value**, not its shop value and not what the
 *   character believes it is worth. `object_value_real()` is the same function
 *   4.2 prices a sale with, so an unidentified ring of speed pays what a ring of
 *   speed is worth -- which is generous, and is what Zangband does.
 * - **Divided before it is multiplied.** `price /= 3` happens first and the
 *   quantity multiplies afterwards, so ten items worth two gold each pay nothing
 *   at all rather than six. That is integer division doing what integer division
 *   does, and reproducing it matters more than tidying it.
 * - **Capped at 30,000.** One object cannot make a character rich in a single
 *   act, however deep it was found.
 * - **Artifacts refuse.** Zangband guards with `can_player_destroy_object()`,
 *   whose whole purpose for this call is that one-of-a-kind items are not
 *   currency.
 * - **A worthless object becomes fool's gold**: destroyed, and nothing paid. The
 *   spell is not a way to tidy a pack for free.
 *
 * Written for three consumers at once, which is why it asks for the object
 * itself rather than being handed one: the mutation, the spell and the artifact
 * activation all reach it the same way, and all three of Zangband's callers pass
 * no arguments.
 */
int32_t alchemy_price(const struct object *obj, int amt)
{
	int64_t price;

	if (!obj || amt < 1) return 0;

	/*
	 * A third of the real value, in that order: the division is integer and
	 * happens before the quantity multiplies it, exactly as Zangband has it.
	 * Ten objects worth two gold each pay nothing rather than six, and
	 * reproducing that matters more than tidying it.
	 *
	 * Widened to 64 bits for the multiply, which is a deliberate divergence.
	 * Zangband does this in a signed 32-bit value and caps afterwards, so a
	 * sufficiently valuable stack wraps negative and pays nothing -- it takes a
	 * cost above about sixty-five million to reach, which Zangband's own data
	 * does not contain, so the bug is latent there rather than live. Copying it
	 * would be copying an accident: the cap is meant to be a ceiling and a
	 * ceiling that can be jumped is not one.
	 */
	price = (int64_t) (object_value_real(obj, 1) / 3);
	if (amt > 1) price *= amt;
	if (price > ALCHEMY_MAX) price = ALCHEMY_MAX;
	if (price < 0) price = 0;

	return (int32_t) price;
}

bool effect_handler_ALCHEMY(effect_handler_context_t *context)
{
	struct object *obj, *destroyed;
	int32_t price;
	int amt = 1;
	bool none_left = false;
	char o_name[80];
	const char *q = "Turn which item to gold? ";
	const char *s = "You have nothing to turn to gold.";
	int itemmode = (USE_INVEN | USE_FLOOR);

	context->ident = true;

	if (context->cmd) {
		if (cmd_get_item(context->cmd, "tgtitem", &obj, q, s, NULL,
						 itemmode)) {
			return false;
		}
	} else if (!get_item(&obj, q, s, 0, NULL, itemmode)) {
		return false;
	}

	object_desc(o_name, sizeof(o_name), obj, ODESC_PREFIX | ODESC_FULL,
				player);

	/* One of a kind is not currency. */
	if (obj->artifact) {
		msg("You fail to turn %s to gold!", o_name);
		return false;
	}

	if (obj->number > 1) {
		amt = get_quantity(NULL, obj->number);
		if (amt <= 0) return false;
	}

	price = alchemy_price(obj, amt);

	destroyed = gear_object_for_use(player, obj, amt, false, &none_left);
	object_delete(cave, player->cave, &destroyed);

	if (price <= 0) {
		msg("You turn %s to fool's gold.", o_name);
	} else {
		msg("You turn %s to %d coins worth of gold.", o_name, (int) price);
		player->au += price;
		player->upkeep->redraw |= (PR_GOLD);
	}

	return true;
}

/**
 * Trade places with a monster (PLR-16).
 *
 * Zangband's `teleport_swap()` ([spells2.c:3129]) refuses three things and this
 * refuses the same three: nothing there, out of bounds, and a monster that
 * resists teleportation. Aimed at a target it reaches anything targetable;
 * aimed along a direction it reaches the adjacent square only, which is
 * Zangband's behaviour and not a simplification of it.
 *
 * `monster_swap()` does the exchange. It is 4.2's own primitive, run on every
 * monster turn, and it already knows one of the two grids may hold the player.
 */
bool effect_handler_SWAP_POS(effect_handler_context_t *context)
{
	struct loc target;
	struct monster *mon;

	context->ident = true;

	if (context->dir == DIR_TARGET && target_okay()) {
		target_get(&target);
	} else {
		target = loc_sum(player->grid, ddgrid[context->dir]);
	}

	if (!square_in_bounds_fully(cave, target)) {
		msg("You can't trade places with that!");
		return false;
	}

	mon = square_monster(cave, target);
	if (!mon) {
		msg("You can't trade places with that!");
		return false;
	}

	if (rf_has(mon->race->flags, RF_RES_TELE)) {
		msg("Your teleportation is blocked!");
		return false;
	}

	monster_swap(player->grid, target);
	player_handle_post_move(player, true, true);

	return true;
}

/**
 * Stop everything on the level from breeding (PLR-16).
 *
 * Zangband does `num_repro += MAX_REPRO`, which is not a flag and not
 * permanent: it pushes the level's breeder count past the ceiling
 * `mon-move.c` checks before a breeder may multiply, and breeding resumes once
 * enough breeders have died to bring it back under. 4.2 keeps the same counter
 * and the same check, so the same addition means the same thing.
 *
 * The headache is the mutation's own `DAMAGE` effect rather than part of this,
 * so an effect that stops breeding is only an effect that stops breeding.
 */
bool effect_handler_STERILIZE(effect_handler_context_t *context)
{
	context->ident = true;

	msg("You suddenly have a headache!");
	cave->num_repro += repro_monster_cap();

	return true;
}

/**
 * Pull an object to the caster's feet (PLR-16, CNT-10).
 *
 * Zangband's `fetch()`
 * ([spells3.c:1139](../archive/zangband/src/spells3.c#L1139)), and its rules are
 * more particular than the name suggests. Every one of them is here because
 * leaving one out turns a spell with texture into a spell that just moves
 * things:
 *
 * - **Not while standing on something.** There is nowhere to put what arrives,
 *   and Zangband refuses rather than stacking.
 * - **A weight limit**, which is the whole balance of the spell: `plev * 15` for
 *   Sorcery and Trump, `level * 10` for the mutation. It comes from the dice.
 * - **Artifacts refuse** — "The object seems to have a will of its own!" One of
 *   a kind does not come when called.
 * - **Line of sight, for two of the three callers.** Trump and the mutation
 *   require it; Sorcery's does not, which is exactly what makes Sorcery's
 *   version the better spell and is worth preserving rather than levelling.
 * - **Aimed at a target, or along a direction.** Given a direction rather than a
 *   target it walks outward until it finds an object, and stops at a wall.
 *
 * The one rule not carried across is Zangband's refusal to fetch out of a vault
 * (`CAVE_ICKY`). 4.2 marks vault squares differently and the equivalent test
 * would be inventing a rule rather than porting one; recorded here rather than
 * silently dropped.
 */
bool effect_handler_FETCH(effect_handler_context_t *context)
{
	int limit = effect_calculate_value(context, false);
	bool need_los = (context->other != 0);
	struct loc grid, target;
	struct object *obj;

	context->ident = true;

	/* Nowhere to put what arrives. */
	if (square_object(cave, player->grid)) {
		msg("You can't fetch when you're already standing on something.");
		return false;
	}

	if (context->dir == DIR_TARGET && target_okay()) {
		target_get(&target);

		if (distance(player->grid, target) > z_info->max_range
				|| !square_in_bounds_fully(cave, target)) {
			msg("You can't fetch something that far away!");
			return false;
		}
		if (!square_object(cave, target)) {
			msg("There is no object at this place.");
			return false;
		}
		if (need_los && !square_isview(cave, target)) {
			msg("You have no direct line of sight to that location.");
			return false;
		}
		grid = target;
	} else {
		/*
		 * Along a direction: outward until something is found, stopping at a
		 * wall or the edge of range. Zangband walks the same way.
		 */
		grid = player->grid;
		while (true) {
			grid = loc_sum(grid, ddgrid[context->dir]);

			if (!square_in_bounds_fully(cave, grid)) return false;
			if (distance(player->grid, grid) > z_info->max_range) return false;
			if (!square_isprojectable(cave, grid)) return false;
			if (square_object(cave, grid)) break;
		}
	}

	obj = square_object(cave, grid);
	if (!obj) return false;

	if (obj->weight > limit) {
		msg("The object is too heavy.");
		return false;
	}
	if (obj->artifact) {
		msg("The object seems to have a will of its own!");
		return false;
	}

	square_excise_object(cave, grid, obj);
	if (!floor_carry(cave, player->grid, obj, false)) {
		/* Put it back rather than losing it. */
		floor_carry(cave, grid, obj, false);
		return false;
	}

	msg("It flies through the air to your feet.");
	square_note_spot(cave, player->grid);
	player->upkeep->redraw |= (PR_MAP);

	return true;
}
