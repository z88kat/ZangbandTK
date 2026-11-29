/**
 * \file player-spell.c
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

#include "angband.h"
#include "cave.h"
#include "cmd-core.h"
#include "effects.h"
#include "init.h"
#include "monster.h"
#include "obj-tval.h"
#include "obj-util.h"
#include "object.h"
#include "player-calcs.h"
#include "player-spell.h"
#include "mon-summon.h"
#include "player-timed.h"
#include "player-util.h"
#include "project.h"
#include "target.h"

/**
 * Used by get_spell_info() to pass information as it iterates through effects.
 */
struct spell_info_iteration_state {
	const struct effect *pre;
	char pre_special[40];
	random_value pre_rv;
	random_value shared_rv;
	bool have_shared;
};

/**
 * Stat Table (INT/WIS) -- Minimum failure rate (percentage)
 */
static const int adj_mag_fail[STAT_RANGE] =
{
	99	/* 3 */,
	99	/* 4 */,
	99	/* 5 */,
	99	/* 6 */,
	99	/* 7 */,
	50	/* 8 */,
	30	/* 9 */,
	20	/* 10 */,
	15	/* 11 */,
	12	/* 12 */,
	11	/* 13 */,
	10	/* 14 */,
	9	/* 15 */,
	8	/* 16 */,
	7	/* 17 */,
	6	/* 18/00-18/09 */,
	6	/* 18/10-18/19 */,
	5	/* 18/20-18/29 */,
	5	/* 18/30-18/39 */,
	5	/* 18/40-18/49 */,
	4	/* 18/50-18/59 */,
	4	/* 18/60-18/69 */,
	4	/* 18/70-18/79 */,
	4	/* 18/80-18/89 */,
	3	/* 18/90-18/99 */,
	3	/* 18/100-18/109 */,
	2	/* 18/110-18/119 */,
	2	/* 18/120-18/129 */,
	2	/* 18/130-18/139 */,
	2	/* 18/140-18/149 */,
	1	/* 18/150-18/159 */,
	1	/* 18/160-18/169 */,
	1	/* 18/170-18/179 */,
	1	/* 18/180-18/189 */,
	1	/* 18/190-18/199 */,
	0	/* 18/200-18/209 */,
	0	/* 18/210-18/219 */,
	0	/* 18/220+ */
};

/**
 * Stat Table (INT/WIS) -- failure rate adjustment
 */
static const int adj_mag_stat[STAT_RANGE] =
{
	-5	/* 3 */,
	-4	/* 4 */,
	-3	/* 5 */,
	-3	/* 6 */,
	-2	/* 7 */,
	-1	/* 8 */,
	 0	/* 9 */,
	 0	/* 10 */,
	 0	/* 11 */,
	 0	/* 12 */,
	 0	/* 13 */,
	 1	/* 14 */,
	 2	/* 15 */,
	 3	/* 16 */,
	 4	/* 17 */,
	 5	/* 18/00-18/09 */,
	 6	/* 18/10-18/19 */,
	 7	/* 18/20-18/29 */,
	 8	/* 18/30-18/39 */,
	 9	/* 18/40-18/49 */,
	10	/* 18/50-18/59 */,
	11	/* 18/60-18/69 */,
	12	/* 18/70-18/79 */,
	15	/* 18/80-18/89 */,
	18	/* 18/90-18/99 */,
	21	/* 18/100-18/109 */,
	24	/* 18/110-18/119 */,
	27	/* 18/120-18/129 */,
	30	/* 18/130-18/139 */,
	33	/* 18/140-18/149 */,
	36	/* 18/150-18/159 */,
	39	/* 18/160-18/169 */,
	42	/* 18/170-18/179 */,
	45	/* 18/180-18/189 */,
	48	/* 18/190-18/199 */,
	51	/* 18/200-18/209 */,
	54	/* 18/210-18/219 */,
	57	/* 18/220+ */
};

/**
 * A fingerprint of the class's spell list, in the order the savefile indexes it
 * (ZangbandTK, DEC-50).
 *
 * `spell_flags[]` and `spell_order[]` are written to the savefile by flat index
 * across all of a class's books, so what index 7 *means* is decided entirely by
 * the data files.  Change a book's contents and an old character loads with the
 * right number of known spells and the wrong spells: the character sheet looks
 * reasonable and the game plays wrong.  That is the failure this exists to stop.
 *
 * DEC-50 replaces the spell content of four realms outright, so the break is
 * deliberate this time -- but the guard is not written for that one occasion.
 * The fingerprint goes in the savefile and is checked on the way back, so every
 * later change to a spell list is caught by the game rather than remembered by
 * whoever makes it.
 *
 * The index is folded in beside the name so that reordering a book, which keeps
 * every name and changes every meaning, is a different fingerprint too.
 */
uint32_t player_spell_fingerprint(const struct player *p)
{
	uint32_t h = 5381;
	int b, s;

	if (!p || !p->class) return 0;

	for (b = 0; b < p->class->magic.num_books; b++) {
		const struct class_book *book = &p->class->magic.books[b];

		for (s = 0; s < book->num_spells; s++) {
			const struct class_spell *spell = &book->spells[s];
			const char *c;

			h = h * 33u + (uint32_t) spell->sidx;
			for (c = spell->name ? spell->name : ""; *c; c++)
				h = h * 33u + (uint8_t) *c;
		}
	}

	return h;
}


/**
 * Initialise player spells
 */
void player_spells_init(struct player *p)
{
	int i, num_spells = p->class->magic.total_spells;

	/* None */
	if (!num_spells) return;

	/* Allocate */
	p->spell_flags = mem_zalloc(num_spells * sizeof(uint8_t));
	p->spell_order = mem_zalloc(num_spells * sizeof(uint8_t));

	/* None of the spells have been learned yet */
	for (i = 0; i < num_spells; i++)
		p->spell_order[i] = 99;
}

/**
 * Free player spells
 *
 * The pointers are cleared as well as freed. Upstream leaves them dangling,
 * which is harmless while this is only ever called once at teardown and an
 * abort the moment anything frees or re-initialises twice -- as swapping a
 * character's class in place has to.
 */
void player_spells_free(struct player *p)
{
	mem_free(p->spell_flags);
	mem_free(p->spell_order);
	p->spell_flags = NULL;
	p->spell_order = NULL;
}

/**
 * Make a list of the spell realms the player's class has books from
 */
struct magic_realm *class_magic_realms(const struct player_class *c, int *count)
{
	int i;
	struct magic_realm *r = mem_zalloc(sizeof(struct magic_realm));

	*count = 0;

	if (!c->magic.total_spells) {
		mem_free(r);
		return NULL;
	}

	for (i = 0; i < c->magic.num_books; i++) {
		struct magic_realm *r_test = r;
		struct class_book *book = &c->magic.books[i];
		bool found = false;

		/* Test for first realm */
		if (r->name == NULL) {
			memcpy(r, book->realm, sizeof(struct magic_realm));
			r->next = NULL;
			(*count)++;
			continue;
		}

		/* Test for already recorded */
		while (r_test) {
			if (streq(r_test->name, book->realm->name)) {
				found = true;
			}
			r_test = r_test->next;
		}
		if (found) continue;

		/* Add it */
		r_test = mem_zalloc(sizeof(struct magic_realm));
		memcpy(r_test, book->realm, sizeof(struct magic_realm));
		r_test->next = r;
		r = r_test;
		(*count)++;
	}

	return r;
}


/**
 * Get the spellbook structure from any object which is a book
 */
const struct class_book *object_kind_to_book(const struct object_kind *kind)
{
	struct player_class *class = classes;
	while (class) {
		int i;

		for (i = 0; i < class->magic.num_books; i++)
		if ((kind->tval == class->magic.books[i].tval) &&
			(kind->sval == class->magic.books[i].sval)) {
			return &class->magic.books[i];
		}
		class = class->next;
	}

	return NULL;
}

/**
 * What burning one copy of this book is worth to this character, or 0 if
 * burning it would earn nothing (ZangbandTK).
 *
 * Zangband's destroy_item_aux() ([cmd3.c:383](../archive/zangband/src/cmd3.c#L383))
 * paid three attitudes to other people's magic, and only for the rare books:
 * the two of each realm found in the dungeon and never sold.  A Warrior is
 * paid for any of them; a Paladin of Life for any but Life's; a Paladin of
 * Death for Life's alone.  Arcane has no dungeon books here or there, so it
 * never pays.
 *
 * The sum is Zangband's: a twentieth of the character's maximum experience,
 * no more than 10,000, a quarter of that for the first of a realm's two
 * dungeon books (its `sval < 3`, counted from 0), and never less than 1.
 * Nothing at all once experience is at its limit, as there.
 */
int32_t player_book_burn_exp(const struct player *p, const struct object *obj)
{
	const struct class_book *book;
	int32_t exp;

	if (!p || !obj || !obj->kind || !tval_is_book_k(obj->kind)) return 0;
	book = object_kind_to_book(obj->kind);
	if (!book || !book->dungeon || !book->realm) return 0;

	if (player_has(p, PF_HATES_MAGIC)) {
		/* Any realm's */
	} else if (player_has(p, PF_BURNS_HERESY)) {
		/* Zangband asks only whether the first realm is Life */
		bool own_life = p->realm[0] && streq(p->realm[0]->name, "life");
		bool life_book = streq(book->realm->name, "life");

		if (own_life == life_book) return 0;
	} else {
		return 0;
	}

	if (p->exp >= PY_MAX_EXP) return 0;

	exp = MIN(p->max_exp / 20, 10000);
	if (obj->kind->sval < obj->kind->base->num_svals) exp /= 4;
	return MAX(exp, 1);
}

/**
 * Get the spellbook structure from an object which is a book the player can
 * cast from
 */
/**
 * How many distinct realms this class actually has books in (PLR-08).
 *
 * Not the same as how many it is entitled to, and the difference matters: a
 * Priest may study Life or Death and every Priest book in the game is Life. A
 * character's realm choice can only gate a book list that spans realms, so this
 * is what the gate asks.
 */
int class_book_realms(const struct player_class *c)
{
	bool seen[REALM_MAX] = { false };
	int i, n = 0;

	if (!c) return 0;

	for (i = 0; i < c->magic.num_books; i++) {
		const struct magic_realm *r = c->magic.books[i].realm;

		if (!r || seen[r->ridx]) continue;

		seen[r->ridx] = true;
		n++;
	}

	return n;
}

/**
 * Whether this class has any book at all in a realm (PLR-08).
 */
bool class_has_realm_book(const struct player_class *c,
						  const struct magic_realm *realm)
{
	int i;

	if (!c || !realm) return false;

	for (i = 0; i < c->magic.num_books; i++) {
		if (c->magic.books[i].realm == realm) return true;
	}

	return false;
}

/**
 * The realms a class allows in a given slot, as a count (PLR-08).
 *
 * A count of one is an entitlement rather than a choice, and the birth step has
 * to tell those apart: a Ranger's first realm is Nature and asking which of the
 * one they would like is a question with a single answer.
 *
 * **A realm with no books is not offered**, even where Zangband's entitlement
 * table allows it. The table is imported whole and stays that way -- it is the
 * record of what Zangband permits -- but this game gains a realm's content one
 * commit at a time, and in between there is a window where a class is entitled
 * to a realm that has nothing in it. Offering it is a trap: the character is
 * made, the realm is chosen, and the spell menu is empty for the rest of the
 * game with no way back. It happened for real -- Trump is deferred (DEC-54) and
 * Sorcery was in exactly this state between 3.54.2 and 3.55.0 -- so the guard
 * is here rather than in a note saying to remember.
 */
int player_realm_choices(const struct player_class *c, int slot,
						 const struct magic_realm **out, int max)
{
	const struct magic_realm *r;
	int found = 0;

	if (!c || slot < 0 || slot >= REALM_CHOICES) return 0;

	for (r = realms; r; r = r->next) {
		if (!c->magic.realm_allowed[slot][r->ridx]) continue;
		if (!class_has_realm_book(c, r)) continue;
		if (out && found < max) out[found] = r;
		found++;
	}

	return found;
}

/**
 * Put a character on the first realm each of their slots allows (PLR-08).
 *
 * Called whenever the class changes, which is why it clears the slots it does
 * not fill: a character who was a Priest and is now a Rogue must not keep Life
 * in a slot the Rogue does not have.
 */
/**
 * What this character may still pick for a slot (PLR-08).
 *
 * `player_realm_choices()` answers about the *class* -- what a Mage is
 * entitled to -- and cannot answer this, because it never sees the character.
 * A realm already taken in an earlier slot must not be offered again: a Mage
 * of Arcane and Arcane studies thirty-two spells where it should study
 * sixty-four, and starts with one book where Zangband gives it two.
 *
 * Zangband filters the same way and in the same place, excluding the first
 * realm from the second list at
 * [birth.c:963](../archive/zangband/src/birth.c#L963).
 *
 * Kept separate from `player_realm_choices()` rather than folded into it,
 * because the two questions differ and the entitlement one is what the class
 * data means: a Mage is entitled to all seven whatever it has picked so far.
 */
int player_realm_offer(const struct player *p, int slot,
					   const struct magic_realm **out, int max)
{
	const struct magic_realm *all[REALM_MAX];
	int n, i, found = 0;

	if (!p) return 0;

	n = player_realm_choices(p->class, slot, all, REALM_MAX);

	for (i = 0; i < n; i++) {
		int earlier;
		bool taken = false;

		for (earlier = 0; earlier < slot; earlier++)
			if (p->realm[earlier] == all[i]) taken = true;

		if (taken) continue;

		if (out && found < max) out[found] = all[i];
		found++;
	}

	return found;
}

void player_realm_default(struct player *p)
{
	int slot;

	/*
	 * Filled in slot order, and each slot sees what the ones before it took,
	 * so a class entitled to the same realm twice defaults to two different
	 * ones rather than the same one twice.
	 */
	for (slot = 0; slot < REALM_CHOICES; slot++)
		p->realm[slot] = NULL;

	for (slot = 0; slot < REALM_CHOICES; slot++) {
		const struct magic_realm *first = NULL;

		if (!p->class || slot >= p->class->magic.realm_count) continue;

		if (player_realm_offer(p, slot, &first, 1) > 0) {
			p->realm[slot] = first;
		}
	}
}

/**
 * Whether this character studies a realm (PLR-08).
 *
 * A class with no entitlement at all -- a Warrior, or Angband's Druid before
 * its single realm was recorded -- studies nothing and this is false for every
 * realm, which is the right answer rather than a special case.
 */
bool player_studies_realm(const struct player *p, const struct magic_realm *r)
{
	int slot;

	if (!p || !r) return false;

	for (slot = 0; slot < REALM_CHOICES; slot++) {
		if (p->realm[slot] == r) return true;
	}

	return false;
}

const struct class_book *player_object_to_book(const struct player *p,
		const struct object *obj)
{
	int i;

	for (i = 0; i < p->class->magic.num_books; i++) {
		const struct class_book *book = &p->class->magic.books[i];

		if (obj->tval != book->tval || obj->sval != book->sval) continue;

		/*
		 * And in a realm this character studies (PLR-08).
		 *
		 * A class carries the books of every realm it *may* study, because a
		 * book has nowhere else to live -- a spell belongs to a book belonging
		 * to a class. So once Sorcery, Chaos and Trump arrive a Mage's list
		 * holds all seven realms, and the choice made at birth is what decides
		 * which of them the character can open. Without this test a Mage of
		 * Life and Death could read a Chaos book and choosing a realm would
		 * mean nothing.
		 *
		 * Gated on the class actually *having* books in more than one realm,
		 * not on it being entitled to more than one. The difference is a live
		 * regression rather than a nicety: a Priest is entitled to Life or
		 * Death and every Priest book in the game is Life, so filtering on the
		 * entitlement leaves a Priest who chose Death unable to read anything
		 * at all. Filtering on what the class carries makes this inert until
		 * the realm whose books are missing has some -- which is the same
		 * sequencing DEC-50's import order follows.
		 */
		if (book->realm && class_book_realms(p->class) > 1
				&& !player_studies_realm(p, book->realm)) {
			continue;
		}

		return book;
	}

	return NULL;
}

const struct class_spell *spell_by_index(const struct player *p, int index)
{
	int book = 0, count = 0;
	const struct class_magic *magic = &p->class->magic;

	/* Check index validity */
	if (index < 0 || index >= magic->total_spells)
		return NULL;

	/* Find the book, count the spells in previous books */
	while (count + magic->books[book].num_spells - 1 < index)
		count += magic->books[book++].num_spells;

	/* Find the spell */
	return &magic->books[book].spells[index - count];
}

/**
 * Collect spells from a book into the spells[] array, allocating
 * appropriate memory.
 */
int spell_collect_from_book(const struct player *p, const struct object *obj,
		int **spells)
{
	const struct class_book *book = player_object_to_book(p, obj);
	int i, n_spells = 0;

	if (!book) {
		return n_spells;
	}

	/* Count the spells */
	for (i = 0; i < book->num_spells; i++)
		n_spells++;

	/* Allocate the array */
	*spells = mem_zalloc(n_spells * sizeof(*spells));

	/* Write the spells */
	for (i = 0; i < book->num_spells; i++)
		(*spells)[i] = book->spells[i].sidx;

	return n_spells;
}


/**
 * Return the number of castable spells in the spellbook 'obj'.
 */
int spell_book_count_spells(const struct player *p, const struct object *obj,
		bool (*tester)(const struct player *p, int spell))
{
	const struct class_book *book = player_object_to_book(p, obj);
	int i, n_spells = 0;

	if (!book) {
		return n_spells;
	}

	for (i = 0; i < book->num_spells; i++)
		if (tester(p, book->spells[i].sidx))
			n_spells++;

	return n_spells;
}


/**
 * True if at least one spell in spells[] is OK according to spell_test.
 */
bool spell_okay_list(const struct player *p,
		bool (*spell_test)(const struct player *p, int spell),
		const int spells[], int n_spells)
{
	int i;
	bool okay = false;

	for (i = 0; i < n_spells; i++)
		if (spell_test(p, spells[i]))
			okay = true;

	return okay;
}

/**
 * True if the spell is castable.
 */
bool spell_okay_to_cast(const struct player *p, int spell)
{
	return (p->spell_flags[spell] & PY_SPELL_LEARNED);
}

/**
 * True if the spell can be studied.
 */
bool spell_okay_to_study(const struct player *p, int spell_index)
{
	const struct class_spell *spell = spell_by_index(p, spell_index);
	return spell && spell->slevel <= p->lev
		&& !(p->spell_flags[spell_index] & PY_SPELL_LEARNED);
}

/**
 * True if the spell is browsable.
 */
bool spell_okay_to_browse(const struct player *p, int spell_index)
{
	const struct class_spell *spell = spell_by_index(p, spell_index);
	return spell && spell->slevel < 99;
}

/**
 * The same two adjustments, for anything that is spell-like without being a
 * spell -- racial powers (PLR-02).  Exposed here rather than duplicated so a
 * power and a spell price a stat identically.
 */
int spell_stat_adjust(struct player *p, int stat)
{
	return adj_mag_stat[p->state.stat_ind[stat]];
}

int spell_stat_minfail(struct player *p, int stat)
{
	return adj_mag_fail[p->state.stat_ind[stat]];
}

/**
 * Spell failure adjustment by casting stat level
 */
static int fail_adjust(struct player *p, const struct class_spell *spell)
{
	int stat = spell->realm->stat;
	return adj_mag_stat[p->state.stat_ind[stat]];
}

/**
 * Spell minimum failure by casting stat level
 */
static int min_fail(struct player *p, const struct class_spell *spell)
{
	int stat = spell->realm->stat;
	return adj_mag_fail[p->state.stat_ind[stat]];
}

/**
 * Returns chance of failure for a spell
 */
int16_t spell_chance(int spell_index)
{
	int chance = 100, minfail;

	const struct class_spell *spell;

	/* Paranoia -- must be literate */
	if (!player->class->magic.total_spells) return chance;

	/* Get the spell */
	spell = spell_by_index(player, spell_index);
	if (!spell) return chance;

	/* Extract the base spell failure rate */
	chance = spell->sfail;

	/* Reduce failure rate by "effective" level adjustment */
	chance -= 3 * (player->lev - spell->slevel);

	/* Reduce failure rate by casting stat level adjustment */
	chance -= fail_adjust(player, spell);

	/* Not enough mana to cast */
	if (spell->smana > player->csp)
		chance += 5 * (spell->smana - player->csp);

	/* Get the minimum failure rate for the casting stat level */
	minfail = min_fail(player, spell);

	/* Non zero-fail characters never get better than 5 percent */
	if (!player_has(player, PF_ZERO_FAIL) && minfail < 5) {
		minfail = 5;
	}

	/* Necromancers are punished by being on lit squares */
	if (player_has(player, PF_UNLIGHT) && square_islit(cave, player->grid)) {
		chance += 25;
	}

	/* Fear makes spells harder (before minfail) */
	/* Note that spells that remove fear have a much lower fail rate than
	 * surrounding spells, to make sure this doesn't cause mega fail */
	if (player_of_has(player, OF_AFRAID)) chance += 20;

	/* Minimal and maximal failure rate */
	if (chance < minfail) chance = minfail;
	if (chance > 50) chance = 50;

	/* Stunning makes spells harder (after minfail) */
	if (player->timed[TMD_STUN] > 50) {
		chance += 25;
	} else if (player->timed[TMD_STUN]) {
		chance += 15;
	}

	/* Amnesia makes spells very difficult */
	if (player->timed[TMD_AMNESIA]) {
		chance = 50 + chance / 2;
	}

	/* Always a 5 percent chance of working */
	if (chance > 95) {
		chance = 95;
	}

	/* Return the chance */
	return (chance);
}


/**
 * Learn the specified spell.
 */
void spell_learn(int spell_index)
{
	int i;
	const struct class_spell *spell = spell_by_index(player, spell_index);

	/* Learn the spell */
	player->spell_flags[spell_index] |= PY_SPELL_LEARNED;

	/* Find the next open entry in "spell_order[]" */
	for (i = 0; i < player->class->magic.total_spells; i++)
		if (player->spell_order[i] == 99) break;

	/* Add the spell to the known list */
	player->spell_order[i] = spell_index;

	/* Mention the result */
	msgt(MSG_STUDY, "You have learned the %s of %s.", spell->realm->spell_noun,
		 spell->name);

	/* One less spell available */
	player->upkeep->new_spells--;

	/* Message if needed */
	if (player->upkeep->new_spells)
		msg("You can learn %d more %s%s.", player->upkeep->new_spells,
			spell->realm->spell_noun, PLURAL(player->upkeep->new_spells));

	/* Redraw Study Status */
	player->upkeep->redraw |= (PR_STUDY | PR_OBJECT);
}

static int beam_chance(void)
{
	int plev = player->lev;
	return (player_has(player, PF_BEAM) ? plev : (plev / 2));
}

/**
 * Where a spell sits inside its own realm, 0 to 31 (CNT-10).
 *
 * `sidx` counts across the whole class, so Chaos's first spell is index 0 for
 * a Chaos-Warrior and index 62 for a Mage. Zangband's wild magic is scaled by
 * the realm-relative number -- deeper Chaos spells backfire harder -- so the
 * offset of the realm's first book has to come off first.
 */
int spell_realm_index(const struct player *p,
					  const struct class_spell *spell)
{
	int b, offset = 0;

	if (!spell || !spell->realm) return 0;

	for (b = 0; b < p->class->magic.num_books; b++) {
		const struct class_book *book = &p->class->magic.books[b];

		if (book->realm == spell->realm) break;
		offset += book->num_spells;
	}

	return spell->sidx - offset;
}

/**
 * Wild magic: what a Chaos spell that fails does instead (CNT-10, PLR-13),
 * and what Trump's Shuffle deals as the Wheel of Fortune.
 *
 * The spoiler promises this -- "Chaos spells are known to backfire easily and
 * produce undesired effects" -- and `wild_magic()`
 * ([cmd5.c:452](../archive/zangband/src/cmd5.c)) is the promise. The roll is
 * `randint0(spell) + randint0(9)`, so a deeper spell reaches further down a
 * table that gets worse as it goes: a short teleport at the top, the Ancient
 * and Foul Curse at the bottom.
 *
 * The bands are Zangband's, boundary for boundary. What changed is what sits
 * in one of them, where 4.2 has no counterpart: `summon_cyber()` calls a
 * Cyberdemon, and the nearest here is a greater demon. `wall_breaker()` was a
 * KILL_WALL sphere until 3.146.0, when the curse's port of it (DEC-172) took
 * its place here too (DEC-173).
 *
 * Zangband's six *bizarre* summon groups were a third until 3.127.0, and the
 * first summoning band called eight ordinary monsters for want of them. They
 * are in summon.txt now (DEC-139, DEC-141), so it calls eight of one group, as
 * Zangband's did, a level and a half deep.
 *
 * Everything else -- the teleports, the light and dark, the doors and traps,
 * the earthquake, the mutation, the disenchantment, the forgetting, the chaos
 * ball, the granite, and the curse at the bottom -- is an effect 4.2 already
 * has, several of them because earlier milestones built them.
 */
void wild_magic(struct player *p, int idx)
{
	wild_magic_band(p, idx, (idx > 0 ? randint0(idx) : 0) + randint0(9));
}

/**
 * One roll of wild magic's table, for a spell `idx` deep in its realm: the
 * switch `wild_magic()` rolls into, exported so the tests can name the band.
 */
void wild_magic_band(struct player *p, int idx, int roll)
{
	static const char *const bizarre[] = {
		"BIZARRE_MOLD", "BIZARRE_BAT", "BIZARRE_QUYLTHULG",
		"BIZARRE_VORTEX", "BIZARRE_COINS", "BIZARRE_MIMIC",
	};
	int i, type;

	switch (roll) {
		case 1: case 2: case 3:
			effect_simple(EF_TELEPORT, source_player(), "10", 0, 0, 0, 0, 0,
						  NULL);
			break;

		case 4: case 5: case 6:
			effect_simple(EF_TELEPORT, source_player(), "100", 0, 0, 0, 0, 0,
						  NULL);
			break;

		case 7: case 8:
			effect_simple(EF_TELEPORT, source_player(), "200", 0, 0, 0, 0, 0,
						  NULL);
			break;

		case 9: case 10: case 11:
			effect_simple(EF_DARKEN_AREA, source_player(), "0", 0, 0, 0, 0, 0,
						  NULL);
			effect_simple(EF_SPHERE, source_player(), "10", PROJ_DARK_WEAK, 3,
						  0, 0, 0, NULL);
			break;

		case 12: case 13: case 14:
			effect_simple(EF_LIGHT_AREA, source_player(), "0", 0, 0, 0, 0, 0,
						  NULL);
			effect_simple(EF_SPHERE, source_player(), "2d3", PROJ_LIGHT_WEAK,
						  2, 0, 0, 0, NULL);
			break;

		case 15:
			effect_simple(EF_TOUCH, source_player(), "0", PROJ_KILL_DOOR, 0, 0,
						  0, 0, NULL);
			break;

		case 16: case 17:
			wall_breaker(p);
			break;

		case 18:
			effect_simple(EF_TOUCH_AWARE, source_player(), "0", PROJ_SLEEP_ALL,
						  0, 0, 0, 0, NULL);
			break;

		case 19: case 20:
			effect_simple(EF_TOUCH, source_player(), "0", PROJ_MAKE_TRAP, 0, 0,
						  0, 0, NULL);
			break;

		case 21: case 22:
			effect_simple(EF_TOUCH, source_player(), "0", PROJ_MAKE_DOOR, 0, 0,
						  0, 0, NULL);
			break;

		case 23: case 24: case 25:
			effect_simple(EF_WAKE, source_player(), "0", 0, 0, 0, 0, 0, NULL);
			break;

		case 26:
			effect_simple(EF_EARTHQUAKE, source_player(), "0", 0, 5, 0, 0, 0,
						  NULL);
			break;

		case 27: case 28:
			effect_simple(EF_GAIN_MUTATION, source_player(), "0", 0, 0, 0, 0,
						  0, NULL);
			break;

		case 29: case 30:
			effect_simple(EF_DISENCHANT, source_player(), "0", 0, 0, 0, 0, 0,
						  NULL);
			break;

		case 31:
			msg("You forget where you have been.");
			player_forget_the_world(p);
			break;

		case 32:
			effect_simple(EF_SPHERE, source_player(), format("%d", idx + 5),
						  PROJ_CHAOS, 1 + idx / 10, 0, 0, 0, NULL);
			break;

		case 33:
			effect_simple(EF_GRANITE, source_player(), "0", 0, 0, 0, 0, 0,
						  NULL);
			break;

		case 34: case 35:
			type = summon_name_to_idx(bizarre[randint0(N_ELEMENTS(bizarre))]);
			for (i = 0; i < 8; i++) {
				effect_simple(EF_SUMMON, source_player(), "1", type, 0,
							  p->depth / 2, 0, 0, NULL);
			}
			break;

		case 36: case 37:
			effect_simple(EF_SUMMON, source_player(), "2+1d3", 0, 0, 0, 0, 0,
						  NULL);
			break;

		case 38:
			effect_simple(EF_SUMMON, source_player(), "1",
						  summon_name_to_idx("HI_DEMON"), 0, 0, 0, 0, NULL);
			break;

		default:
			effect_simple(EF_ANCIENT_CURSE, source_player(), "0", 0, 0, 0, 0,
						  0, NULL);
			break;
	}
}

/**
 * A Chaos spell gone wrong: wild magic, from as deep in the table as the
 * spell sits in its realm.
 */
static void chaos_backfires(struct player *p, int idx)
{
	msg("You produce a chaotic effect!");
	wild_magic(p, idx);
}

/**
 * A Death spell that fails hurts the caster (CNT-10, DEC-53 addendum).
 *
 * The other half of the pair `chaos_backfires()` is: Zangband punishes a
 * miscast Death spell as surely as it lets a Chaos one run wild, on the same
 * roll -- `randint1(100) < spell`, the spell's own place in its realm -- and the
 * punishment is graded by which book it came out of.
 *
 * Out of the first three books it is simply pain: `(sval + 1)d6` hit points --
 * eight spells to a book, so the book is the spell's realm index over eight,
 * and the deeper the book the worse the miscast -- and above the realm's midpoint a
 * one-in-six chance of losing experience with it, which Hold Life prevents.
 *
 * Out of the **Necronomicon** it is worse half the time. Zangband rolls two
 * saving throws: fail the first and you are confused, and one time in three
 * hallucinating badly; fail the second instead and you lose a point of
 * intelligence and a point of wisdom. Zangband's `player_save(100)` is a roll
 * against the character's saving throw, and 4.2 spells that out at each site as
 * `randint0(100) < state.skills[SKILL_SAVE]`, which is what is written here --
 * the shape is kept whole. This is the one spell-failure path in the game that
 * can cost a character a stat, and it is the reason the Necronomicon is
 * frightening rather than merely expensive.
 *
 * Deliberately left out of 3.59.0 with Chaos's, because it changes the balance
 * of a class whose content had not been replaced yet. It has been now.
 */
void death_miscast(struct player *p, int idx, int book)
{
	/* The Necronomicon is the fourth book, and shakes the reader. */
	if (book == 3 && one_in_(2)) {
		msg("Your sanity is shaken by reading the Necronomicon!");

		if (randint0(100) >= p->state.skills[SKILL_SAVE]) {
			if (!player_of_has(p, OF_PROT_CONF)) {
				(void) player_inc_timed(p, TMD_CONFUSED, rand_range(4, 8),
										true, true, true);
			}
			if (!player_resists(p, ELEM_CHAOS) && one_in_(3)) {
				(void) player_inc_timed(p, TMD_IMAGE, rand_range(150, 400),
										true, true, true);
			}
		} else if (randint0(100) >= p->state.skills[SKILL_SAVE]) {
			(void) player_stat_dec(p, STAT_INT, false);
			(void) player_stat_dec(p, STAT_WIS, false);
		}

		return;
	}

	msg("It hurts!");
	take_hit(p, damroll(book + 1, 6), "a miscast Death spell");

	/*
	 * Zangband's `spell > 15` is the realm's midpoint: the second half of the
	 * realm can cost experience and the first half cannot.
	 */
	if (idx > 15 && one_in_(6) && !player_of_has(p, OF_HOLD_LIFE)) {
		player_exp_lose(p, idx * 250, false);
	}
}

/**
 * What a failed cast of this spell does beyond failing (CNT-10).
 *
 * Two realms punish a miscast and five do not, and which is which is a fact
 * about the spell rather than a step in casting it -- so it is a function that
 * can be asked, rather than a pair of `streq` calls buried in a branch that
 * only runs on a failed roll of a failed cast. Removing the Death arm of that
 * branch was caught by nothing at all; `player/miscast` walks every spell of
 * every class through this and would catch it now.
 */
enum spell_backfire spell_backfire_kind(const struct class_spell *spell)
{
	if (!spell || !spell->realm) return BACKFIRE_NONE;
	if (streq(spell->realm->name, "chaos")) return BACKFIRE_CHAOS;
	if (streq(spell->realm->name, "death")) return BACKFIRE_DEATH;

	return BACKFIRE_NONE;
}

/**
 * Cast the specified spell
 */
bool spell_cast(int spell_index, int dir, struct command *cmd)
{
	int chance;
	bool ident = false;
	int beam  = beam_chance();

	/* Get the spell */
	const struct class_spell *spell = spell_by_index(player, spell_index);

	/* Spell failure chance */
	chance = spell_chance(spell_index);

	/* Fail or succeed */
	if (randint0(100) < chance) {
		int idx = spell_realm_index(player, spell);

		event_signal(EVENT_INPUT_FLUSH);
		msgt(MSG_FAIL, "You failed to concentrate hard enough!");

		/*
		 * Chaos and Death do not merely fail (CNT-10). The chance is the
		 * spell's own place in its realm, so Magic Missile never
		 * backfires and Call the Void nearly always does -- Zangband's
		 * arithmetic, and the same roll for both realms.
		 */
		if (randint1(100) < idx) {
			switch (spell_backfire_kind(spell)) {
				case BACKFIRE_CHAOS:
					chaos_backfires(player, idx);
					break;
				case BACKFIRE_DEATH:
					death_miscast(player, idx, idx / 8);
					break;
				case BACKFIRE_NONE:
					break;
			}
		}
	} else {
		/* Cast the spell */
		if (!effect_do(spell->effect, source_player(), NULL, &ident, true, dir,
					   beam, 0, cmd)) {
			return false;
		}

		/* Reward COMBAT_REGEN with small HP recovery */
		if (player_has(player, PF_COMBAT_REGEN)) {
			convert_mana_to_hp(player, spell->smana << 16);
		}

		/* A spell was cast */
		sound(MSG_SPELL);

		if (!(player->spell_flags[spell_index] & PY_SPELL_WORKED)) {
			int e = spell->sexp;

			/* The spell worked */
			player->spell_flags[spell_index] |= PY_SPELL_WORKED;

			/* Gain experience */
			player_exp_gain(player, e * spell->slevel);

			/* Redraw object recall */
			player->upkeep->redraw |= (PR_OBJECT);
		}
	}

	/* Sufficient mana? */
	if (spell->smana <= player->csp) {
		/* Use some mana */
		player->csp -= spell->smana;
	} else {
		int oops = spell->smana - player->csp;

		/* No mana left */
		player->csp = 0;
		player->csp_frac = 0;

		/* Over-exert the player */
		player_over_exert(player, PY_EXERT_FAINT, 100, 5 * oops + 1);
		player_over_exert(player, PY_EXERT_CON, 50, 0);
	}

	/* Redraw mana */
	player->upkeep->redraw |= (PR_MANA);

	return true;
}


bool spell_needs_aim(int spell_index)
{
	const struct class_spell *spell = spell_by_index(player, spell_index);
	assert(spell);
	return effect_aim(spell->effect);
}

static size_t append_random_value_string(char *buffer, size_t size,
										 random_value *rv)
{
	size_t offset = 0;

	if (rv->base > 0) {
		offset += strnfmt(buffer + offset, size - offset, "%d", rv->base);

		if (rv->dice > 0 && rv->sides > 0) {
			offset += strnfmt(buffer + offset, size - offset, "+");
		}
	}

	if (rv->dice == 1 && rv->sides > 0) {
		offset += strnfmt(buffer + offset, size - offset, "d%d", rv->sides);
	} else if (rv->dice > 1 && rv->sides > 0) {
		offset += strnfmt(buffer + offset, size - offset, "%dd%d", rv->dice,
						  rv->sides);
	}

	return offset;
}

static void spell_effect_append_value_info(const struct effect *effect,
		char *p, size_t len, struct spell_info_iteration_state *ist)
{
	random_value rv = { 0, 0, 0, 0 };
	const char *type = NULL;
	char special[40] = "";
	size_t offset = strlen(p);

	if (effect->index == EF_CLEAR_VALUE) {
		ist->have_shared = false;
	} else if (effect->index == EF_SET_VALUE && effect->dice) {
		ist->have_shared = true;
		dice_roll(effect->dice, &ist->shared_rv);
	}

	type = effect_info(effect);
	if (type == NULL) return;

	if (effect->dice != NULL) {
		dice_roll(effect->dice, &rv);
	} else if (ist->have_shared) {
		rv = ist->shared_rv;
	}

	/* Handle some special cases where we want to append some additional info */
	switch (effect->index) {
		case EF_HEAL_HP:
			/* Append percentage only, as the fixed value is always displayed */
			if (rv.m_bonus) {
				strnfmt(special, sizeof(special), "/%d%%",
					rv.m_bonus);
			}
			break;
		case EF_TELEPORT:
			/* m_bonus means it's a weird random thing */
			if (rv.m_bonus) {
				my_strcpy(special, "random", sizeof(special));
			}
			break;
		case EF_SPHERE:
			/* Append radius */
			if (effect->radius) {
				int rad = effect->radius;
				strnfmt(special, sizeof(special), ", rad %d",
					rad);
			} else {
				my_strcpy(special, ", rad 2", sizeof(special));
			}
			break;
		case EF_BALL:
			/* Append radius */
			if (effect->radius) {
				int rad = effect->radius;
				if (effect->other) {
					rad += player->lev / effect->other;
				}
				strnfmt(special, sizeof(special), ", rad %d",
					rad);
			} else {
				my_strcpy(special, "rad 2", sizeof(special));
			}
			break;
		case EF_STRIKE:
			/* Append radius */
			if (effect->radius) {
				strnfmt(special, sizeof(special), ", rad %d",
					effect->radius);
			}
			break;
		case EF_SHORT_BEAM: {
			/* Append length of beam */
			int beam_len = effect->radius;
			if (effect->other) {
				beam_len += player->lev / effect->other;
				beam_len = MIN(beam_len, z_info->max_range);
			}
			strnfmt(special, sizeof(special), ", len %d", beam_len);
			break;
		}
		case EF_SWARM:
			/* Append number of projectiles. */
			strnfmt(special, sizeof(special), "x%d", rv.m_bonus);
			break;
	}

	/*
	 * Only display if have dice and it isn't redundant with the
	 * previous one that was displayed.
	 */
	if ((rv.base > 0 || (rv.dice > 0 && rv.sides > 0))
			&& (!ist->pre
			|| ist->pre->index != effect->index
			|| !streq(special, ist->pre_special)
			|| ist->pre_rv.base != rv.base
			|| (((ist->pre_rv.dice > 0 && ist->pre_rv.sides > 0)
			|| (rv.dice > 0 && rv.sides > 0))
			&& (ist->pre_rv.dice != rv.dice
			|| ist->pre_rv.sides != rv.sides)))) {
		if (offset) {
			offset += strnfmt(p + offset, len - offset, ";");
		}

		offset += strnfmt(p + offset, len - offset, " %s ", type);
		offset += append_random_value_string(p + offset, len - offset, &rv);

		if (strlen(special) > 1) {
			strnfmt(p + offset, len - offset, "%s", special);
		}

		ist->pre = effect;
		my_strcpy(ist->pre_special, special, sizeof(ist->pre_special));
		ist->pre_rv = rv;
	}
}

void get_spell_info(int spell_index, char *p, size_t len)
{
	struct effect *effect = spell_by_index(player, spell_index)->effect;
	struct spell_info_iteration_state ist = {
		NULL, "", { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, false };

	p[0] = '\0';

	while (effect) {
		spell_effect_append_value_info(effect, p, len, &ist);
		effect = effect->next;
	}
}
