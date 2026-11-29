/**
 * \file effects.h
 * \brief effect handling
 *
 * Copyright (c) 2007 Andi Sidwell
 * Copyright (c) 2014 Ben Semmler, Nick McConnell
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
#ifndef INCLUDED_EFFECTS_H
#define INCLUDED_EFFECTS_H

#include "source.h"
#include "object.h"
#include "player-attack.h"
#include "cmds.h"


/* Types of effect */
typedef enum
{
	EF_NONE,
	#define EFFECT(x, a, b, c, d, e, f)	EF_##x,
	#include "list-effects.h"
	#undef EFFECT
	EF_MAX
} effect_index;

/*** Functions ***/

void free_effect(struct effect *source);
bool effect_valid(const struct effect *effect);
bool effect_aim(const struct effect *effect);
const char *effect_info(const struct effect *effect);
const char *effect_desc(const struct effect *effect);
effect_index effect_lookup(const char *name);
int effect_subtype(int index, const char *type);
extern expression_base_value_f effect_value_base_by_name(const char *name);
bool effect_do(struct effect *effect,
	struct source origin,
	struct object *obj,
	bool *ident,
	bool aware,
	int dir,
	int beam,
	int boost,
	struct command *cmd);
bool effect_simple(int index,
	struct source origin,
	const char *dice_string,
	int subtype,
	int radius,
	int other,
	int y,
	int x,
	bool *ident);
int recharge_failure_chance(const struct object *obj, int strength);

/*
 * The gold an object turns into (ZangbandTK, DEC-52).
 *
 * Split out of the effect so the arithmetic can be tested: the effect itself
 * prompts for an object, and a prompt cannot be driven from a unit suite -- so
 * a test of the effect could only assert relationships that hold whatever the
 * divisor is. This is the part worth pinning.
 */
#define ALCHEMY_MAX	30000
int32_t alchemy_price(const struct object *obj, int amt);

/*
 * The Ancient and Foul Curse (ZangbandTK, CNT-15, DEC-172).
 *
 * ancient_curse() is one visitation, carrying Zangband's stop and summoning
 * state in and out for the callers that invoke it several times over;
 * ancient_curse_round() is one roll of the 34, exported so the tests can
 * name the roll.
 */
struct player;
bool ancient_curse(struct player *p, bool stop, bool *summoned);
void ancient_curse_round(struct player *p, int roll, bool *stop,
		bool *summoned);

/*
 * Zangband's wall breaker (DEC-172, DEC-173): the curse's case 34, the Chaos
 * miscast's 16 and 17, and the Tower drawn from Trump's deck.
 */
void wall_breaker(struct player *p);

#endif /* INCLUDED_EFFECTS_H */
