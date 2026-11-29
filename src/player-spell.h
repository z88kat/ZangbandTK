/**
 * \file player-spell.h
 * \brief Spell and prayer casting/praying
 *
 * Copyright (c) 1997 Ben Harrison, James E. Wilson, Robert A. Koeneke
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

/* Declared rather than included: spell_cast() below takes one, and this header
 * is included from save.c, which has no reason to know the command layer. */
struct command;

void player_spells_init(struct player *p);
uint32_t player_spell_fingerprint(const struct player *p);
void player_spells_free(struct player *p);
struct magic_realm *class_magic_realms(const struct player_class *c,
									   int *count);
const struct class_book *object_kind_to_book(const struct object_kind *kind);
int32_t player_book_burn_exp(const struct player *p, const struct object *obj);
int class_book_realms(const struct player_class *c);
bool class_has_realm_book(const struct player_class *c,
						  const struct magic_realm *realm);
/* What this character may still pick for a slot, earlier slots excluded. */
int player_realm_offer(const struct player *p, int slot,
					   const struct magic_realm **out, int max);
int player_realm_choices(const struct player_class *c, int slot,
						 const struct magic_realm **out, int max);
void player_realm_default(struct player *p);
bool player_studies_realm(const struct player *p, const struct magic_realm *r);
const struct class_book *player_object_to_book(const struct player *p,
	const struct object *obj);
const struct class_spell *spell_by_index(const struct player *p, int index);
int spell_collect_from_book(const struct player *p, const struct object *obj,
	int **spells);
int spell_book_count_spells(const struct player *p, const struct object *obj,
	bool (*tester)(const struct player *p, int spell_index));
bool spell_okay_list(const struct player *p,
	bool (*spell_test)(const struct player *p, int spell_index),
	const int spells[], int n_spells);
bool spell_okay_to_cast(const struct player *p, int spell_index);
bool spell_okay_to_study(const struct player *p, int spell_index);
bool spell_okay_to_browse(const struct player *p, int spell_index);
int16_t spell_chance(int spell_index);
int spell_stat_adjust(struct player *p, int stat);
int spell_stat_minfail(struct player *p, int stat);
void spell_learn(int spell_index);
int spell_realm_index(const struct player *p,
					  const struct class_spell *spell);
void death_miscast(struct player *p, int idx, int book);
void wild_magic(struct player *p, int idx);
void wild_magic_band(struct player *p, int idx, int roll);

/** What a failed cast does beyond failing. */
enum spell_backfire {
	BACKFIRE_NONE = 0,
	BACKFIRE_CHAOS,
	BACKFIRE_DEATH
};

enum spell_backfire spell_backfire_kind(const struct class_spell *spell);
bool spell_cast(int spell_index, int dir, struct command *cmd);

extern void get_spell_info(int index, char *buf, size_t len);
extern bool cast_spell(int tval, int index, int dir);
extern bool spell_needs_aim(int spell_index);

