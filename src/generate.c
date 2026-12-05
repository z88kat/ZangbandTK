/**
 * \file generate.c
 * \brief Dungeon generation.
 *
 * Copyright (c) 1997 Ben Harrison, James E. Wilson, Robert A. Koeneke
 * Copyright (c) 2013 Erik Osheim, Nick McConnell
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
 *
 * This is the top level dungeon generation file, which contains room profiles
 * (for determining what rooms are available and their parameters), cave
 * profiles (for determining the level generation function and parameters for
 * different styles of levels), initialisation functions for template rooms and
 * vaults, and the main level generation function (which calls the level
 * builders from gen-cave.c).
 *
 * See the "vault.txt" file for more on vault generation.
 * See the "room_template.txt" file for more room templates.
 */

#include "angband.h"
#include "cave.h"
#include "datafile.h"
#include "game-event.h"
#include "game-input.h"
#include "game-world.h"
#include "dun-type.h"
#include "generate.h"
#include "init.h"
#include "mon-desc.h"
#include "mon-group.h"
#include "mon-make.h"
#include "mon-predicate.h"
#include "obj-pile.h"
#include "mon-move.h"
#include "mon-spell.h"
#include "mon-timed.h"
#include "mon-util.h"
#include "monster.h"
#include "obj-tval.h"
#include "obj-util.h"
#include "object.h"
#include "player-calcs.h"
#include "player-history.h"
#include "player-quest.h"
#include "player-util.h"
#include "target.h"
#include "trap.h"
#include "wild.h"
#include "z-queue.h"
#include "z-type.h"

/*
 * Array of pit types
 */
struct pit_profile *pit_info;
struct vault *vaults;
static struct cave_profile *cave_profiles;
struct dun_data *dun;
struct room_template *room_templates;

static const struct {
	const char *name;
	cave_builder builder;
} cave_builders[] = {
	#define DUN(a, b) { a, b##_gen },
	#include "list-dun-profiles.h"
	#undef DUN
};

static const struct {
	const char *name;
	int max_height;
	int max_width;
	room_builder builder;
} room_builders[] = {
	#define ROOM(a, b, c, d) { a, b, c, build_##d },
	#include "list-rooms.h"
	#undef ROOM
};

static const char *room_flags[] = {
	"NONE",
	#define ROOMF(a, b) #a,
	#include "list-room-flags.h"
	#undef ROOMF
	NULL
};


/**
 * Parsing functions for dungeon_profile.txt
 */
static enum parser_error parse_profile_name(struct parser *p) {
	struct cave_profile *h = parser_priv(p);
	struct cave_profile *c = mem_zalloc(sizeof *c);
	size_t i;

	c->name = string_make(parser_getstr(p, "name"));
	for (i = 0; i < N_ELEMENTS(cave_builders); i++)
		if (streq(c->name, cave_builders[i].name))
			break;

	if (i == N_ELEMENTS(cave_builders))
		return PARSE_ERROR_NO_BUILDER_FOUND;
	c->builder = cave_builders[i].builder;
	c->next = h;
	parser_setpriv(p, c);
	return PARSE_ERROR_NONE;
}

static enum parser_error parse_profile_params(struct parser *p) {
	struct cave_profile *c = parser_priv(p);

	if (!c)
		return PARSE_ERROR_MISSING_RECORD_HEADER;
	c->block_size = parser_getint(p, "block");
	c->dun_rooms = parser_getint(p, "rooms");
	c->dun_unusual = parser_getint(p, "unusual");
	c->max_rarity = parser_getint(p, "rarity");
	return PARSE_ERROR_NONE;
}

static enum parser_error parse_profile_tunnel(struct parser *p) {
	struct cave_profile *c = parser_priv(p);

	if (!c)
		return PARSE_ERROR_MISSING_RECORD_HEADER;
	c->tun.rnd = parser_getint(p, "rnd");
	c->tun.chg = parser_getint(p, "chg");
	c->tun.con = parser_getint(p, "con");
	c->tun.pen = parser_getint(p, "pen");
	c->tun.jct = parser_getint(p, "jct");
	return PARSE_ERROR_NONE;
}

static enum parser_error parse_profile_streamer(struct parser *p) {
	struct cave_profile *c = parser_priv(p);

	if (!c)
		return PARSE_ERROR_MISSING_RECORD_HEADER;
	c->str.den = parser_getint(p, "den");
	c->str.rng = parser_getint(p, "rng");
	c->str.mag = parser_getint(p, "mag");
	c->str.mc  = parser_getint(p, "mc");
	c->str.qua = parser_getint(p, "qua");
	c->str.qc  = parser_getint(p, "qc");
	return PARSE_ERROR_NONE;
}

static enum parser_error parse_profile_room(struct parser *p) {
	struct cave_profile *c = parser_priv(p);
	struct room_profile *r = c->room_profiles;
	size_t i;

	if (!c)
		return PARSE_ERROR_MISSING_RECORD_HEADER;

	/* Go to the last valid room profile, then allocate a new one */
	if (!r) {
		c->room_profiles = mem_zalloc(sizeof(struct room_profile));
		r = c->room_profiles;
	} else {
		while (r->next)
			r = r->next;
		r->next = mem_zalloc(sizeof(struct room_profile));
		r = r->next;
	}

	/* Now read the data */
	r->name = string_make(parser_getsym(p, "name"));
	for (i = 0; i < N_ELEMENTS(room_builders); i++)
		if (streq(r->name, room_builders[i].name))
			break;

	if (i == N_ELEMENTS(room_builders))
		return PARSE_ERROR_NO_ROOM_FOUND;
	r->builder = room_builders[i].builder;
	r->rating = parser_getint(p, "rating");
	r->height = parser_getint(p, "height");
	r->width = parser_getint(p, "width");
	r->level = parser_getint(p, "level");
	r->pit = (parser_getint(p, "pit") == 1);
	r->rarity = parser_getint(p, "rarity");
	r->cutoff = parser_getint(p, "cutoff");
	return PARSE_ERROR_NONE;
}

static enum parser_error parse_profile_min_level(struct parser *p) {
	struct cave_profile *c = parser_priv(p);

	if (!c)
		return PARSE_ERROR_MISSING_RECORD_HEADER;
	c->min_level = parser_getint(p, "min");
	return PARSE_ERROR_NONE;
}

static enum parser_error parse_profile_alloc(struct parser *p) {
	struct cave_profile *c = parser_priv(p);

	if (!c)
		return PARSE_ERROR_MISSING_RECORD_HEADER;
	c->alloc = parser_getint(p, "alloc");
	return PARSE_ERROR_NONE;
}

static struct parser *init_parse_profile(void) {
	struct parser *p = parser_new();
	parser_setpriv(p, NULL);
	parser_reg(p, "name str name", parse_profile_name);
	parser_reg(p, "params int block int rooms int unusual int rarity", parse_profile_params);
	parser_reg(p, "tunnel int rnd int chg int con int pen int jct", parse_profile_tunnel);
	parser_reg(p, "streamer int den int rng int mag int mc int qua int qc", parse_profile_streamer);
	parser_reg(p, "room sym name int rating int height int width int level int pit int rarity int cutoff", parse_profile_room);
	parser_reg(p, "min-level int min", parse_profile_min_level);
	parser_reg(p, "alloc int alloc", parse_profile_alloc);
	return p;
}

static errr run_parse_profile(struct parser *p) {
	return parse_file_quit_not_found(p, "dungeon_profile");
}

static errr finish_parse_profile(struct parser *p) {
	struct cave_profile *n, *c = parser_priv(p);
	int num;

	/* Count the list */
	z_info->profile_max = 0;
	while (c) {
		z_info->profile_max++;
		c = c->next;
	}

	/* Allocate the array and copy the records to it */
	cave_profiles = mem_zalloc(z_info->profile_max * sizeof(*c));
	num = z_info->profile_max - 1;
	for (c = parser_priv(p); c; c = n) {
		/* Main record */
		memcpy(&cave_profiles[num], c, sizeof(*c));
		n = c->next;
		if (num < z_info->profile_max - 1) {
			cave_profiles[num].next = &cave_profiles[num + 1];
		} else {
			cave_profiles[num].next = NULL;
		}

		if (c->room_profiles) {
			struct room_profile *r_old = c->room_profiles;
			struct room_profile *r_new;
			int i;

			/* Count the room profiles */
			cave_profiles[num].n_room_profiles = 0;
			while (r_old) {
				++cave_profiles[num].n_room_profiles;
				r_old = r_old->next;
			}

			/* Now allocate the room profile array */
			r_new = mem_zalloc(cave_profiles[num].n_room_profiles
				* sizeof(*r_new));

			r_old = c->room_profiles;
			for (i = 0; i < cave_profiles[num].n_room_profiles; i++) {
				struct room_profile *r_temp = r_old;

				/* Copy from the linked list to the array */
				memcpy(&r_new[i], r_old, sizeof(*r_old));

				/* Set the next profile pointer correctly. */
				if (r_new[i].next) {
					r_new[i].next = &r_new[i + 1];
				}

				/* Tidy up and advance to the next profile. */
				r_old = r_old->next;
				mem_free(r_temp);
			}

			cave_profiles[num].room_profiles = r_new;
		} else {
			cave_profiles[num].n_room_profiles = 0;
			cave_profiles[num].room_profiles = NULL;
		}

		mem_free(c);
		num--;
	}

	parser_destroy(p);
	return 0;
}

static void cleanup_profile(void)
{
	int i, j;
	for (i = 0; i < z_info->profile_max; i++) {
		for (j = 0; j < cave_profiles[i].n_room_profiles; j++)
			string_free((char *) cave_profiles[i].room_profiles[j].name);
		mem_free(cave_profiles[i].room_profiles);
		string_free((char *) cave_profiles[i].name);
	}
	mem_free(cave_profiles);
}

static struct file_parser profile_parser = {
	"dungeon_profile",
	init_parse_profile,
	run_parse_profile,
	finish_parse_profile,
	cleanup_profile
};


/**
 * Parsing functions for room_template.txt
 */
static enum parser_error parse_room_name(struct parser *p) {
	struct room_template *h = parser_priv(p);
	struct room_template *t = mem_zalloc(sizeof *t);

	t->name = string_make(parser_getstr(p, "name"));
	t->next = h;
	parser_setpriv(p, t);
	return PARSE_ERROR_NONE;
}

static enum parser_error parse_room_type(struct parser *p) {
	struct room_template *t = parser_priv(p);

	if (!t)
		return PARSE_ERROR_MISSING_RECORD_HEADER;
	t->typ = parser_getuint(p, "type");
	return PARSE_ERROR_NONE;
}

static enum parser_error parse_room_rating(struct parser *p) {
	struct room_template *t = parser_priv(p);

	if (!t)
		return PARSE_ERROR_MISSING_RECORD_HEADER;
	t->rat = parser_getint(p, "rating");
	return PARSE_ERROR_NONE;
}

static enum parser_error parse_room_height(struct parser *p) {
	struct room_template *t = parser_priv(p);
	size_t i;

	if (!t)
		return PARSE_ERROR_MISSING_RECORD_HEADER;
	t->hgt = parser_getuint(p, "height");

	/* Make sure rooms are no higher than the room profiles allow. */
	for (i = 0; i < N_ELEMENTS(room_builders); i++)
		if (streq("room template", room_builders[i].name))
			break;
	if (i == N_ELEMENTS(room_builders))
		return PARSE_ERROR_NO_ROOM_FOUND;
	if (t->hgt > room_builders[i].max_height)
		return PARSE_ERROR_VAULT_TOO_BIG;
	return PARSE_ERROR_NONE;
}

static enum parser_error parse_room_width(struct parser *p) {
	struct room_template *t = parser_priv(p);
	size_t i;

	if (!t)
		return PARSE_ERROR_MISSING_RECORD_HEADER;
	t->wid = parser_getuint(p, "width");

	/* Make sure rooms are no wider than the room profiles allow. */
	for (i = 0; i < N_ELEMENTS(room_builders); i++)
		if (streq("room template", room_builders[i].name))
			break;
	if (i == N_ELEMENTS(room_builders))
		return PARSE_ERROR_NO_ROOM_FOUND;
	if (t->wid > room_builders[i].max_width)
		return PARSE_ERROR_VAULT_TOO_BIG;
	return PARSE_ERROR_NONE;
}

static enum parser_error parse_room_doors(struct parser *p) {
	struct room_template *t = parser_priv(p);

	if (!t)
		return PARSE_ERROR_MISSING_RECORD_HEADER;
	t->dor = parser_getuint(p, "doors");
	return PARSE_ERROR_NONE;
}

static enum parser_error parse_room_tval(struct parser *p) {
	struct room_template *t = parser_priv(p);
	int tval;

	if (!t)
		return PARSE_ERROR_MISSING_RECORD_HEADER;
	tval = tval_find_idx(parser_getsym(p, "tval"));
	if (tval < 0)
		return PARSE_ERROR_UNRECOGNISED_TVAL;
	t->tval = tval;
	return PARSE_ERROR_NONE;
}

static enum parser_error parse_room_flags(struct parser *p) {
	struct room_template *t = parser_priv(p);
	char *s, *st;

	if (!t)
		return PARSE_ERROR_MISSING_RECORD_HEADER;
	s = string_make(parser_getstr(p, "flags"));
	st = strtok(s, " |");
	while (st && !grab_flag(t->flags, ROOMF_SIZE, room_flags, st)) {
		st = strtok(NULL, " |");
	}
	mem_free(s);

	return st ? PARSE_ERROR_INVALID_FLAG : PARSE_ERROR_NONE;
}

static enum parser_error parse_room_d(struct parser *p) {
	struct room_template *t = parser_priv(p);

	if (!t)
		return PARSE_ERROR_MISSING_RECORD_HEADER;
	t->text = string_append(t->text, parser_getstr(p, "text"));
	return PARSE_ERROR_NONE;
}

static struct parser *init_parse_room(void) {
	struct parser *p = parser_new();
	parser_setpriv(p, NULL);
	parser_reg(p, "name str name", parse_room_name);
	parser_reg(p, "type uint type", parse_room_type);
	parser_reg(p, "rating int rating", parse_room_rating);
	parser_reg(p, "rows uint height", parse_room_height);
	parser_reg(p, "columns uint width", parse_room_width);
	parser_reg(p, "doors uint doors", parse_room_doors);
	parser_reg(p, "tval sym tval", parse_room_tval);
	parser_reg(p, "flags str flags", parse_room_flags);
	parser_reg(p, "D str text", parse_room_d);
	return p;
}

static errr run_parse_room(struct parser *p) {
	return parse_file_quit_not_found(p, "room_template");
}

static errr finish_parse_room(struct parser *p) {
	room_templates = parser_priv(p);
	parser_destroy(p);
	return 0;
}

static void cleanup_room(void)
{
	struct room_template *t, *next;
	for (t = room_templates; t; t = next) {
		next = t->next;
		mem_free(t->name);
		mem_free(t->text);
		mem_free(t);
	}
}

static struct file_parser room_parser = {
	"room_template",
	init_parse_room,
	run_parse_room,
	finish_parse_room,
	cleanup_room
};


/**
 * Parsing functions for vault.txt
 */
static enum parser_error parse_vault_name(struct parser *p) {
	struct vault *h = parser_priv(p);
	struct vault *v = mem_zalloc(sizeof *v);

	v->name = string_make(parser_getstr(p, "name"));
	v->next = h;
	parser_setpriv(p, v);
	return PARSE_ERROR_NONE;
}

static enum parser_error parse_vault_type(struct parser *p) {
	struct vault *v = parser_priv(p);

	if (!v)
		return PARSE_ERROR_MISSING_RECORD_HEADER;
	v->typ = string_make(parser_getstr(p, "type"));
	return PARSE_ERROR_NONE;
}

static enum parser_error parse_vault_rating(struct parser *p) {
	struct vault *v = parser_priv(p);

	if (!v)
		return PARSE_ERROR_MISSING_RECORD_HEADER;
	v->rat = parser_getint(p, "rating");
	return PARSE_ERROR_NONE;
}

static enum parser_error parse_vault_rows(struct parser *p) {
	struct vault *v = parser_priv(p);
	size_t i;

	if (!v)
		return PARSE_ERROR_MISSING_RECORD_HEADER;
	v->hgt = parser_getuint(p, "height");

	/* Make sure vaults are no higher than the room profiles allow. */
	for (i = 0; i < N_ELEMENTS(room_builders); i++)
		if (streq(v->typ, room_builders[i].name))
			break;
	if (i == N_ELEMENTS(room_builders))
		return PARSE_ERROR_NO_ROOM_FOUND;
	if (v->hgt > room_builders[i].max_height)
		return PARSE_ERROR_VAULT_TOO_BIG;
	return PARSE_ERROR_NONE;
}

static enum parser_error parse_vault_columns(struct parser *p) {
	struct vault *v = parser_priv(p);
	size_t i;

	if (!v)
		return PARSE_ERROR_MISSING_RECORD_HEADER;
	v->wid = parser_getuint(p, "width");

	/* Make sure vaults are no wider than the room profiles allow. */
	for (i = 0; i < N_ELEMENTS(room_builders); i++)
		if (streq(v->typ, room_builders[i].name))
			break;
	if (i == N_ELEMENTS(room_builders))
		return PARSE_ERROR_NO_ROOM_FOUND;
	if (v->wid > room_builders[i].max_width)
		return PARSE_ERROR_VAULT_TOO_BIG;
	return PARSE_ERROR_NONE;
}

static enum parser_error parse_vault_min_depth(struct parser *p) {
	struct vault *v = parser_priv(p);

	if (!v)
		return PARSE_ERROR_MISSING_RECORD_HEADER;
	v->min_lev = parser_getuint(p, "min_lev");
	return PARSE_ERROR_NONE;
}

static enum parser_error parse_vault_max_depth(struct parser *p) {
	struct vault *v = parser_priv(p);
	int max_lev;

	if (!v)
		return PARSE_ERROR_MISSING_RECORD_HEADER;
	max_lev = parser_getuint(p, "max_lev");
	v->max_lev = max_lev ? max_lev : z_info->max_depth;
	return PARSE_ERROR_NONE;
}

static enum parser_error parse_vault_flags(struct parser *p) {
	struct vault *v = parser_priv(p);
	char *s, *st;

	if (!v)
		return PARSE_ERROR_MISSING_RECORD_HEADER;
	s = string_make(parser_getstr(p, "flags"));
	st = strtok(s, " |");
	while (st && !grab_flag(v->flags, ROOMF_SIZE, room_flags, st)) {
		st = strtok(NULL, " |");
	}
	mem_free(s);

	return st ? PARSE_ERROR_INVALID_FLAG : PARSE_ERROR_NONE;
}

static enum parser_error parse_vault_d(struct parser *p) {
	struct vault *v = parser_priv(p);
	const char *desc;

	if (!v)
		return PARSE_ERROR_MISSING_RECORD_HEADER;
	desc = parser_getstr(p, "text");
	if (strlen(desc) != v->wid)
		return PARSE_ERROR_VAULT_DESC_WRONG_LENGTH;
	else
		v->text = string_append(v->text, desc);
	return PARSE_ERROR_NONE;
}

struct parser *init_parse_vault(void) {
	struct parser *p = parser_new();
	parser_setpriv(p, NULL);
	parser_reg(p, "name str name", parse_vault_name);
	parser_reg(p, "type str type", parse_vault_type);
	parser_reg(p, "rating int rating", parse_vault_rating);
	parser_reg(p, "rows uint height", parse_vault_rows);
	parser_reg(p, "columns uint width", parse_vault_columns);
	parser_reg(p, "min-depth uint min_lev", parse_vault_min_depth);
	parser_reg(p, "max-depth uint max_lev", parse_vault_max_depth);
	parser_reg(p, "flags str flags", parse_vault_flags);
	parser_reg(p, "D str text", parse_vault_d);
	return p;
}

static errr run_parse_vault(struct parser *p) {
	return parse_file_quit_not_found(p, "vault");
}

static errr finish_parse_vault(struct parser *p) {
	vaults = parser_priv(p);
	parser_destroy(p);
	return 0;
}

static void cleanup_vault(void)
{
	struct vault *v, *next;
	for (v = vaults; v; v = next) {
		next = v->next;
		mem_free(v->name);
		mem_free(v->typ);
		mem_free(v->text);
		mem_free(v);
	}
}

static struct file_parser vault_parser = {
	"vault",
	init_parse_vault,
	run_parse_vault,
	finish_parse_vault,
	cleanup_vault
};

static void run_template_parser(void) {
	/* Initialize room info */
	event_signal_message(EVENT_INITSTATUS, 0,
						 "Initializing arrays... (dungeon profiles)");
	if (run_parser(&profile_parser))
		quit("Cannot initialize dungeon profiles");

	/* Initialize room info */
	event_signal_message(EVENT_INITSTATUS, 0,
						 "Initializing arrays... (room templates)");
	if (run_parser(&room_parser))
		quit("Cannot initialize room templates");

	/* Initialize vault info */
	event_signal_message(EVENT_INITSTATUS, 0,
						 "Initializing arrays... (vaults)");
	if (run_parser(&vault_parser))
		quit("Cannot initialize vaults");
}


/**
 * Free the template arrays
 */
static void cleanup_template_parser(void)
{
	cleanup_parser(&profile_parser);
	cleanup_parser(&room_parser);
	cleanup_parser(&vault_parser);
}


/**
 * Place hidden squares that will be used to generate feeling
 * \param c is the cave struct the feeling squares are being placed in
 */
static void place_feeling(struct chunk *c)
{
	int i, j;
	int tries = 500;
	
	for (i = 0; i < z_info->feeling_total; i++) {
		for (j = 0; j < tries; j++) {
			/* Pick a random dungeon coordinate */
			struct loc grid = loc(randint0(c->width), randint0(c->height));

			/* Check to see if it can be used as a feeling square */
			if (!square_allowsfeel(c, grid))
				continue;

			/* Check to see if it is already marked */
			if (square_isfeel(c, grid))
				continue;

			/* Set the cave square appropriately */
			sqinfo_on(square(c, grid)->info, SQUARE_FEEL);
			
			break;
		}
	}

	/* Reset number of feeling squares */
	c->feeling_squares = 0;
}


/**
 * Calculate the level feeling for objects.
 * \param c is the cave where the feeling is being measured
 * \param p is the player
 */
static int calc_obj_feeling(struct chunk *c, struct player *p)
{
	uint32_t x;

	/* Town gets no feeling */
	if (c->depth == 0) return 0;

	/* Artifacts trigger a special feeling when they can be easily lost */
	if (c->good_item && OPT(p, birth_lose_arts)) return 10;

	/* Check the loot adjusted for depth */
	x = c->obj_rating / c->depth;

	/* Apply a minimum feeling if there's an artifact on the level */
	if (c->good_item && x < 641) return 60;

	if (x > 160000) return 20;
	if (x > 40000) return 30;
	if (x > 10000) return 40;
	if (x > 2500) return 50;
	if (x > 640) return 60;
	if (x > 160) return 70;
	if (x > 40) return 80;
	if (x > 10) return 90;
	return 100;
}

/**
 * Calculate the level feeling for monsters.
 * \param c is the cave where the feeling is being measured
 */
static int calc_mon_feeling(struct chunk *c)
{
	uint32_t x;

	/* Town gets no feeling */
	if (c->depth == 0) return 0;

	/* Check the monster power adjusted for depth */
	x = c->mon_rating / c->depth;

	if (x > 7000) return 1;
	if (x > 4500) return 2;
	if (x > 2500) return 3;
	if (x > 1500) return 4;
	if (x > 800) return 5;
	if (x > 400) return 6;
	if (x > 150) return 7;
	if (x > 50) return 8;
	return 9;
}

/**
 * Find a cave_profile by name
 * \param name is the name of the cave_profile being looked for
 */
const struct cave_profile *find_cave_profile(const char *name)
{
	int i;

	for (i = 0; i < z_info->profile_max; i++) {
		const struct cave_profile *profile;

		profile = &cave_profiles[i];
		if (streq(name, profile->name))
			return profile;
	}

	/* Not there */
	return NULL;
}

/**
 * Do d_m's prime check for labyrinths
 * \param depth is the depth where we're trying to generate a labyrinth
 */
static bool labyrinth_check(int depth)
{
	/* There's a base 2 in 100 to accept the labyrinth */
	int chance = 2;

	/* If we're too shallow then don't do it */
	if (depth < 13) return false;

	/* Certain numbers increase the chance of having a labyrinth */
	if (depth % 3 == 0) chance += 1;
	if (depth % 5 == 0) chance += 1;
	if (depth % 7 == 0) chance += 1;
	if (depth % 11 == 0) chance += 1;
	if (depth % 13 == 0) chance += 1;

	/* Only generate the level if we pass a check */
	if (randint0(100) >= chance) return false;

	/* Successfully ran the gauntlet! */
	return true;
}

/**
 * Whether a profile can be used in a game of small levels (ZangbandTK, DEC-163).
 *
 * The gauntlet's caverns and the hard centre's vault are sized against a full
 * level, and a greater vault is two-thirds of one high, so neither can be made
 * small.  birth_small_levels promises that every level is, so they are not
 * used.  Every other profile is small already or is made so by its builder.
 */
static bool profile_allowed(const struct player *p,
		const struct cave_profile *profile)
{
	if (!OPT(p, birth_small_levels)) return true;
	return !streq(profile->name, "gauntlet")
		&& !streq(profile->name, "hard centre");
}

/**
 * Choose a cave profile
 * \param p is the player
 */
static const struct cave_profile *choose_profile(struct player *p)
{
	const struct cave_profile *profile = NULL;
	const struct cave_profile *moria_profile = find_cave_profile("moria");
	const struct cave_profile *labyrinth_profile =
		find_cave_profile("labyrinth");
	int moria_alloc = (moria_profile) ? moria_profile->alloc : 0;
	int labyrinth_alloc = (labyrinth_profile) ?
		labyrinth_profile->alloc : 0;

	/* A bit of a hack, but worth it for now NRM */
	if (p->noscore & NOSCORE_JUMPING) {
		char name[30] = "";

		/* Cancel the query */
		p->noscore &= ~(NOSCORE_JUMPING);

		/* Ask debug players for the profile they want */
		if (get_string("Profile name (eg classic): ", name, sizeof(name)))
			profile = find_cave_profile(name);

		/* If no valid profile name given, fall through */
		if (profile) return profile;
	}

	/*
	 * ZangbandTK (WLD-14): a dungeon has a shape of its own.  Each names the
	 * cave profile it prefers -- caverns for Kolvir, a labyrinth for the city
	 * in the sky -- and gets it wherever the profile is willing to be used at
	 * this depth.  A profile asked for above its own minimum level is declined
	 * rather than forced: its builder is entitled to assume the depth it says
	 * it wants, and Arden's first level is not the place to find out otherwise.
	 */
	if (p->depth > 0 && p->dungeon) {
		const struct dun_type *type = dun_type_by_index(p->dungeon - 1);

		if (type && type->profile) {
			const struct cave_profile *want = find_cave_profile(type->profile);

			if (want && want->min_level <= p->depth && profile_allowed(p, want))
				return want;
		}
	}

	/* Make the profile choice */
	if (p->depth == 0) {
		profile = find_cave_profile("town");
	} else if (is_quest(p, p->depth)) {
		/* Quest levels must be normal levels */
		profile = find_cave_profile("classic");
	} else if (labyrinth_check(p->depth) &&
			(labyrinth_alloc > 0 || labyrinth_alloc == -1)) {
		profile = labyrinth_profile;
	} else if ((p->depth >= 10) && (p->depth < 40) && one_in_(40) &&
			(moria_alloc > 0 || moria_alloc == -1)) {
		profile = moria_profile;
	} else {
		int total_alloc = 0;
		size_t i;

		/*
		 * Use PowerWyrm's selection algorithm from
		 * get_random_monster_object() so the selection can be done in
		 * one pass and without auxiliary storage (at the cost of more
		 * calls to randint0()).  The mth valid profile out of n valid
		 * profiles appears with probability, alloc(m) /
		 * sum(i = 0 to m, alloc(i)) * product(j = m + 1 to n - 1,
		 * 1 - alloc(j) / sum(k = 0 to j, alloc(k))) which is equal to
		 * alloc(m) / sum(i = 0 to m, alloc(i)) * product(j = m + 1 to
		 * n - 1, sum(k = 0 to j - 1, alloc(k)) / sum(l = 0 to j,
		 * alloc(l))) which, by the canceling of successive numerators
		 * and denominators is alloc(m) / sum(l = 0 to n - 1, alloc(l)).
		 */
		for (i = 0; i < z_info->profile_max; i++) {
			struct cave_profile *test_profile = &cave_profiles[i];
			if (test_profile->alloc <= 0 ||
				 p->depth < test_profile->min_level ||
				 !profile_allowed(p, test_profile)) continue;
			total_alloc += test_profile->alloc;
			if (randint0(total_alloc) < test_profile->alloc) {
				profile = test_profile;
			}
		}
		if (!profile) {
			profile = find_cave_profile("classic");
		}
	}

	/* Return the profile or fail horribly */
	if (profile)
		return profile;
	else
		quit("Failed to find cave profile!");

	return NULL;
}

/**
 * Get information for constructing stairs in the correct places
 */
static void get_join_info(struct player *p, struct dun_data *dd)
{
	struct level *lev;
	struct chunk *check;

	/* Check level above */
	lev = level_by_depth(p->depth - 1);
	if (lev) {
		check = chunk_find_name(lev->name);
	} else {
		check = NULL;
	}
	if (check) {
		struct connector *join = check->join;
		while (join) {
			if (join->feat == FEAT_MORE) {
				struct connector *new = mem_zalloc(sizeof *new);
				new->grid.y = join->grid.y;
				new->grid.x = join->grid.x;
				new->feat = FEAT_LESS;
				new->next = dd->join;
				dd->join = new;
			}
			join = join->next;
		}
	} else {
		/*
		 * When there isn't a level above but there is one two levels
		 * up, remember where the down staircases are so up staircases
		 * on this level won't conflict with them if the level above is
		 * ever generated.
		 */
		lev = level_by_depth(p->depth - 2);
		if (lev) {
			check = chunk_find_name(lev->name);
		} else {
			check = NULL;
		}
		if (check) {
			struct connector *join;

			for (join = check->join; join; join = join->next) {
				if (join->feat == FEAT_MORE) {
					struct connector *nc =
						mem_zalloc(sizeof(*nc));

					nc->grid = join->grid;
					nc->feat = FEAT_MORE;
					nc->next = dd->one_off_above;
					dd->one_off_above = nc;
				}
			}
		}
	}

	/* Check level below */
	lev = level_by_depth(p->depth + 1);
	if (lev) {
		check = chunk_find_name(lev->name);
	} else {
		check = NULL;
	}
	if (check) {
		struct connector *join = check->join;
		while (join) {
			if (join->feat == FEAT_LESS) {
				struct connector *new = mem_zalloc(sizeof *new);
				new->grid.y = join->grid.y;
				new->grid.x = join->grid.x;
				new->feat = FEAT_MORE;
				new->next = dd->join;
				dd->join = new;
			}
			join = join->next;
		}
	} else {
		/* Same logic as above for looking one past the next level */
		lev = level_by_depth(p->depth + 2);
		if (lev) {
			check = chunk_find_name(lev->name);
		} else {
			check = NULL;
		}
		if (check) {
			struct connector *join;

			for (join = check->join; join; join = join->next) {
				if (join->feat == FEAT_LESS) {
					struct connector *nc =
						mem_zalloc(sizeof(*nc));

					nc->grid = join->grid;
					nc->feat = FEAT_LESS;
					nc->next = dd->one_off_below;
					dd->one_off_below = nc;
				}
			}
		}
	}
}

/**
 * Check the size of the level above or below the next level to be generated
 * to make sure stairs can connect
 */
static void get_min_level_size(struct chunk *check, int *min_height,
							   int *min_width, bool above)
{
	struct connector *join = check->join;

	while (join) {
		if ((above && (join->feat == FEAT_MORE)) ||
			(!above && (join->feat == FEAT_LESS))) {
			*min_height = MAX(*min_height, join->grid.y + 2);
			*min_width = MAX(*min_width, join->grid.x + 2);
		}
		join = join->next;
	}
}


/**
 * Store a dungeon level for reloading
 */
static void cave_store(struct chunk *c, bool known, bool keep_all)
{
	struct chunk *stored;
	if (keep_all) {
		stored = c;
	} else {
		stored = chunk_write(c);
	}
	if (stored->name) {
		string_free(stored->name);
	}
	stored->name = string_make(level_by_depth(c->depth)->name);
	if (known) {
		stored->name = string_append(stored->name, " known");
	}
	stored->turn = turn;
	chunk_list_add(stored);
}


/**
 * Clear the dungeon, ready for generation to begin.
 */
static void cave_clear(struct chunk *c, struct player *p)
{
	/* Clear the monsters */
	wipe_mon_list(c, p);

	/* Free the chunk */
	cave_free(c);
}


/**
 * Release the dynamically allocated resources in a dun_data structure.
 */
static void cleanup_dun_data(struct dun_data *dd)
{
	int i;

	cave_connectors_free(dun->join);
	cave_connectors_free(dun->one_off_above);
	cave_connectors_free(dun->one_off_below);
	mem_free(dun->cent);
	mem_free(dun->ent_n);
	for (i = 0; i < z_info->level_room_max; ++i) {
		mem_free(dun->ent[i]);
	}
	mem_free(dun->ent);
	if (dun->ent2room) {
		for (i = 0; dun->ent2room[i]; ++i) {
			mem_free(dun->ent2room[i]);
		}
		mem_free(dun->ent2room);
	}
	mem_free(dun->door);
	mem_free(dun->wall);
	mem_free(dun->tunn);
}


/**
 * Generate a random level.
 *
 * Confusingly, this function also generates the town level (level 0).
 * \param p is the current player struct, in practice the global player
 * \param height is the minimum height, in grids, for the level
 * \param width is the minimum width, in grids, for the level
 * \return a pointer to the new level
 */
static struct chunk *cave_generate(struct player *p, int height, int width)
{
	const char *error = "no generation";
	int i, tries = 0;
	struct chunk *chunk = NULL;

	/* Arena levels handled separately */
	if (p->upkeep->arena_level) {
		/* Generate level */
		event_signal_string(EVENT_GEN_LEVEL_START, "arena");
		chunk = arena_gen(p, height, width);

		/* Allocate new known level, light it if requested */
		p->cave = cave_new_known(chunk->height, chunk->width);
		p->cave->depth = chunk->depth;
		p->cave->objects = mem_realloc(p->cave->objects, (chunk->obj_max + 1)
									   * sizeof(struct object*));
		p->cave->obj_max = chunk->obj_max;
		for (i = 0; i <= p->cave->obj_max; i++) {
			p->cave->objects[i] = NULL;
		}

		wiz_light(chunk, p, false);
		chunk->turn = turn;

		return chunk;
	}

	/* Generate */
	for (tries = 0; tries < 100 && error; tries++) {
		int y, x;
		struct dun_data dun_body;

		/*
		 * Can not break out (need to generate a level), but keep the
		 * user interface responsive.
		 */
		(void)check_break(false, 0);

		error = NULL;

		/* Mark the dungeon as being unready (to avoid artifact loss, etc) */
		character_dungeon = false;

		/* Allocate global data (will be freed when we leave the loop) */
		dun = &dun_body;
		dun->cent = mem_zalloc(z_info->level_room_max * sizeof(struct loc));
		dun->ent_n = mem_zalloc(z_info->level_room_max * sizeof(*dun->ent_n));
		dun->ent = mem_zalloc(z_info->level_room_max * sizeof(*dun->ent));
		dun->ent2room = NULL;
		dun->door = mem_zalloc(z_info->level_door_max * sizeof(struct loc));
		dun->wall = mem_zalloc(z_info->wall_pierce_max * sizeof(struct loc));
		dun->tunn = mem_zalloc(z_info->tunn_grid_max * sizeof(struct loc));
		dun->join = NULL;
		dun->one_off_above = NULL;
		dun->one_off_below = NULL;
		dun->curr_join = NULL;
		dun->nstair_room = 0;
		dun->quest = is_quest(p, p->depth);

		/* Get connector info for persistent levels */
		if (OPT(p, birth_levels_persist)) {
			dun->persist = true;
			get_join_info(p, dun);
		} else {
			dun->persist = false;
		}


		/* Choose a profile and build the level */
		dun->profile = choose_profile(p);
		event_signal_string(EVENT_GEN_LEVEL_START, dun->profile->name);
		chunk = dun->profile->builder(p, height, width, &error);
		if (!chunk) {
			if (!error) {
				error = "unspecified level builder failure";
			}
			if (OPT(p, cheat_room)) {
				msg("Generation restarted: %s.", error);
			}
			cleanup_dun_data(dun);
			event_signal_flag(EVENT_GEN_LEVEL_END, false);
			continue;
		}

		/* Ensure quest monsters */
		if (dun->quest) {
			for (i = 0; i < z_info->quest_max; i++) {
				struct quest *q = &player->quests[i];
				struct monster_group_info info = { 0, 0 };
				struct loc grid;

				if (q->level != chunk->depth) continue;

				/* If the quest monster is unique and has already been placed, don't place again */
				if (rf_has(q->race->flags, RF_UNIQUE) && q->race->cur_num > 0) continue;

				/* Pick a location and place the monster(s) */
				for (int n = 0; n < q->max_num; n++) {
					find_empty(chunk, &grid);
					place_new_monster(chunk, grid, q->race, true, true, info,
									  ORIGIN_DROP);
				}
			}
		}

		/*
		 * ZangbandTK (WLD-14): floor the level in whatever this dungeon is
		 * floored with.  Done after the builder rather than inside it, so that
		 * every builder gets it without any of them having to know about
		 * dungeons -- and only plain floor is repainted, so a builder's own
		 * lava, water, rubble and shop entrances stay as it laid them.
		 */
		if (p->depth > 0 && p->dungeon) {
			const struct dun_type *type = dun_type_by_index(p->dungeon - 1);

			if (type && type->floor != FEAT_NONE
					&& type->floor != FEAT_FLOOR) {
				for (y = 0; y < chunk->height; y++)
					for (x = 0; x < chunk->width; x++) {
						struct loc grid = loc(x, y);

						if (square(chunk, grid)->feat == FEAT_FLOOR)
							square_set_feat(chunk, grid, type->floor);
					}
			}
		}

		/* Clear generation flags, add connecting info */
		for (y = 0; y < chunk->height; y++) {
			for (x = 0; x < chunk->width; x++) {
				struct loc grid = loc(x, y);

				sqinfo_off(square(chunk, grid)->info, SQUARE_WALL_INNER);
				sqinfo_off(square(chunk, grid)->info, SQUARE_WALL_OUTER);
				sqinfo_off(square(chunk, grid)->info, SQUARE_WALL_SOLID);
				sqinfo_off(square(chunk, grid)->info, SQUARE_MON_RESTRICT);

				if (square_isstairs(chunk, grid)) {
					size_t n;
					struct connector *new = mem_zalloc(sizeof *new);
					new->grid = grid;
					new->feat = square_feat(chunk, grid)->fidx;
					new->info = mem_zalloc(SQUARE_SIZE * sizeof(bitflag));
					for (n = 0; n < SQUARE_SIZE; n++) {
						new->info[n] = square(chunk, grid)->info[n];
					}
					new->next = chunk->join;
					chunk->join = new;
				}
			}
		}

		/*
		 * ZangbandTK (BAL-15): nightmare mode's invisible walls.
		 *
		 * Zangband makes them two ways -- one door in 666 becomes one
		 * ([grid.c:125](../archive/zangband/src/grid.c#L125)), and a level
		 * gets `Rand_normal(3, 3)` of them scattered over its floor
		 * ([generate.c:945](../archive/zangband/src/generate.c#L945)).
		 * Both numbers are transplanted as written (DEC-83): they are against
		 * Zangband's generator, its level sizes and its door counts, none of
		 * which are ours, so the *observed* density will differ. That is
		 * expected rather than a bug.
		 *
		 * Done here rather than in a builder, for the same reason the dungeon
		 * floor is: every builder gets it and none of them has to know.
		 */
		if (p->depth > 0 && OPT(p, birth_nightmare)) {
			int nm_want = Rand_normal(3, 3);
			int nm_try, nm_y, nm_x;

			/* One door in 666. */
			for (nm_y = 0; nm_y < chunk->height; nm_y++)
				for (nm_x = 0; nm_x < chunk->width; nm_x++) {
					struct loc where = loc(nm_x, nm_y);

					if (square_isdoor(chunk, where) && one_in_(666))
						square_set_feat(chunk, where, FEAT_INVIS_WALL);
				}

			/* And a few laid over open floor. */
			for (nm_try = 0; nm_want > 0 && nm_try < 2000; nm_try++) {
				struct loc where = loc(randint0(chunk->width),
					randint0(chunk->height));

				if (!square_in_bounds_fully(chunk, where)) continue;
				if (!square_isfloor(chunk, where)) continue;
				if (square_object(chunk, where)) continue;
				if (square_monster(chunk, where)) continue;
				if (loc_eq(where, p->grid)) continue;

				square_set_feat(chunk, where, FEAT_INVIS_WALL);
				nm_want--;
			}
		}

		/* Regenerate levels that overflow their maxima */
		if (cave_monster_max(chunk) >= chunk->mon_size)
			error = "too many monsters";

		if (error) {
			if (OPT(p, cheat_room)) {
				msg("Generation restarted: %s.", error);
			}
			uncreate_artifacts(chunk);
			cave_clear(chunk, p);
			event_signal_flag(EVENT_GEN_LEVEL_END, false);
		}

		cleanup_dun_data(dun);
	}

	if (error) quit_fmt("cave_generate() failed 100 times!");

	/* Place dungeon squares to trigger feeling (not in town) */
	if (p->depth) {
		place_feeling(chunk);
	}

	chunk->feeling = calc_obj_feeling(chunk, p) + calc_mon_feeling(chunk);

	/* Validate the dungeon (we could use more checks here) */
	chunk_validate_objects(chunk);

	/* Allocate new known level, light it if requested */
	p->cave = cave_new_known(chunk->height, chunk->width);
	p->cave->depth = chunk->depth;
	p->cave->objects = mem_realloc(p->cave->objects, (chunk->obj_max + 1)
								   * sizeof(struct object*));
	p->cave->obj_max = chunk->obj_max;
	for (i = 0; i <= p->cave->obj_max; i++) {
		p->cave->objects[i] = NULL;
	}
	if (p->upkeep->light_level) {
		wiz_light(chunk, p, false);
		p->upkeep->light_level = false;
	}

	chunk->turn = turn;

	return chunk;
}

static void sanitize_player_loc(struct chunk *c, struct player *p)
{
	/* TODO potential problem: stairs in vaults? */

	/* allow direct transfer if target location is teleportable */
	if (square_in_bounds_fully(c, p->grid)
		&& square_isarrivable(c, p->grid)
		&& !square_isvault(c, p->grid)) {
		return;
	}

	/* TODO should use something similar to teleport code, but this will
	 *  do for now as a quick'n dirty fix
	 */
	int tx, ty; // test locations
	int ix, iy; // initial location
	int vx = 1, vy = 1; // fallback vault location
	int try = 1000; // attempts

	/* a bunch of random locations */
	while (try) {
		try = try - 1;
		tx = randint0(c->width - 1) + 1;
		ty = randint0(c->height - 1) + 1;
		if (square_isempty(c, loc(tx, ty))
			&& !square_isvault(c, loc(tx, ty))) {
			p->grid.y = ty;
			p->grid.x = tx;
			return;
		}
	}

	/* whelp, that didnt work */
	ix = randint0(c->width - 1) + 1;
	iy = randint0(c->height - 1) + 1;
	ty = iy;
	tx = ix + 1;
	if (tx >= c->width - 1) {
		tx = 1;
		ty = ty + 1;
		if (ty >= c->height -1) {
			ty = 1;
		}
	}

	while (1) {		//until full loop through dungeon
		if (square_isempty(c, loc(tx, ty))) {
			if (!square_isvault(c, loc(tx, ty))) {
				// ok location
				p->grid.y = ty;
				p->grid.x = tx;
				return;
			}
			// vault, but lets remember it just in case
			vy = ty;
			vx = tx;
		}
		// oops tried *every* tile...
		if (tx == ix && ty == iy) {
			break;
		}
		tx = tx + 1;
		if (tx >= c->width - 1) {
			tx = 1;
			ty = ty + 1;
			if (ty >= c->height -1) {
				ty = 1;
			}
		}
	}

	// fallback vault location (or at least a non-crashy square)
	p->grid.x = vx;
	p->grid.y = vy;
}

/**
 * Prepare the level the player is about to enter, either by generating
 * or reloading
 *
 * \param p is the current player struct, in practice the global player
*/
/**
 * ------------------------------------------------------------------------
 * Pets follow the player between levels (PLR-26, DEC-60)
 * ------------------------------------------------------------------------ */
/**
 * The pets in transit, and how many.
 *
 * A file-static rather than something on the player, deliberately: the list is
 * filled and emptied inside one call of `prepare_next_level()`, so it cannot
 * be reached by a save and needs no savefile block. That is worth having as a
 * property rather than as a hope -- a carried monster written to a savefile
 * would be a monster in no chunk, and there is no honest way to read one back.
 *
 * Sorted by how far each pet was from the player when it was collected, so
 * that when there is not room for all of them the ones that were actually
 * following get the grids. That is what "stay close" ought to buy.
 */
static struct monster *pets_in_transit;
static int pets_in_transit_count;

/**
 * Why a pet is not coming.
 *
 * Four reasons, and they are four messages rather than one, because they mean
 * different things to the player. Three of them leave a pet standing on the
 * old level, still yours, recoverable if the level persists. The fourth does
 * not: `PET_LEFT_GONE` is a creature that has left to find a new owner and is
 * removed from the game. Telling those apart in one line is the whole point of
 * having four messages instead of one.
 */
enum pet_left {
	PET_LEFT_CAP,		/* over pets:max-carried */
	PET_LEFT_GONE,		/* it left for good (PLR-26, DEC-68) */
	PET_LEFT_NO_ROOM,	/* nowhere to put it at the arrival */
	PET_LEFT_MIMIC		/* its disguise belongs to the old level */
};

/**
 * The pets that will not be coming, by name.
 *
 * Held rather than said at the time. Everything that decides a pet cannot
 * follow happens *before* the old level is torn down -- refused, over the cap,
 * or a mimic -- and a message put out there arrives while the screen is being
 * rebuilt for a level the player has not seen yet. So the names are kept and
 * said on arrival, next to whatever else is being reported, where they will be
 * read.
 *
 * Sized by the cap, plus the collection: nothing can decline more pets than
 * were on the level.
 */
static char **pets_left_behind;
static enum pet_left *pets_left_why;
static int pets_left_behind_count;
static int pets_left_behind_size;

/** Remember that this one is staying, and why, to be said on arrival. */
static void note_left_behind(const struct monster *mon, enum pet_left why)
{
	char m_name[80];

	/*
	 * MDESC_SHOW, not MDESC_IND_VIS: name the race whether or not the player
	 * can see it. Nothing is visible during a level transition, so the
	 * indefinite form gave "It cannot follow you." for every pet -- and since
	 * the message log collapses identical lines, three animals declined
	 * produced *one* useless line. A player knows their own animals by name.
	 */
	monster_desc(m_name, sizeof(m_name), mon, MDESC_CAPITAL | MDESC_SHOW);

	if (pets_left_behind_count >= pets_left_behind_size) {
		pets_left_behind_size = pets_left_behind_size
			? pets_left_behind_size * 2 : 8;
		pets_left_behind = mem_realloc(pets_left_behind,
									   pets_left_behind_size
									   * sizeof(*pets_left_behind));
		pets_left_why = mem_realloc(pets_left_why, pets_left_behind_size
									* sizeof(*pets_left_why));
	}

	pets_left_why[pets_left_behind_count] = why;
	pets_left_behind[pets_left_behind_count++] = string_make(m_name);
}

/**
 * Does this one stay with you?  (PLR-26, DEC-68.)
 *
 * A flat chance, per pet, per level change. The project owner's number and his
 * reasoning: *"5% per pet. Checked at each level. So there is a 1 in 20 chance
 * the pet will leave"*, and *"That's fair enough given the original zangband
 * was 100%"*. Zangband deleted every pet at every staircase; this loses one in
 * twenty.
 *
 * It was built the clever way first -- fear, wounds and a flat extra for
 * animals, all read off state the game already kept -- and that was not what
 * was asked for. The design is that a pet sometimes just goes, the way a cat
 * does; a derived quantity would have made it a consequence of how the last
 * level went, which is a different and more managed thing. A flat roll says
 * what it means.
 *
 * Checked **once**, here, at the transition, for every pet on the level and
 * before the cap. Not a loyalty simulation running every turn: one roll per
 * pet per descent, and then a message.
 *
 * Takes no argument, and does not need one. It is not static so that the rate
 * can be measured directly: one in twenty is not something a handful of
 * descents can show, and every descent costs a level generation.
 */
bool pet_stays_with_you(void)
{
	if (!z_info->pet_leave_chance) return true;

	return randint0(100) >= z_info->pet_leave_chance;
}


/**
 * Say what followed and what did not, one line per animal.
 *
 * Every pet that stayed behind is named individually, however many lines that
 * takes. A player who walks downstairs with six and arrives with four, and is
 * told only that "some pets could not follow", has been given the shape of the
 * information and not the information: which two do they now not have?
 */
static void report_pets(int arrived, bool scrolling)
{
	int i;

	/*
	 * Not on a scroll of the wilderness window (DEC-177).  Nobody went down
	 * anything: the pets that come this way were left a long way behind, and
	 * they have caught up.  The ones nearer than that never moved at all.
	 */
	if (scrolling) {
		/* Nothing to announce */
	} else if (arrived == 1) {
		msg("Your pet follows you down.");
	} else if (arrived > 1) {
		msg("Your %d pets follow you down.", arrived);
	}

	for (i = 0; i < pets_left_behind_count; i++) {
		switch (pets_left_why[i]) {
			case PET_LEFT_GONE:
				msg("%s does a runner, looking for a new owner.",
					pets_left_behind[i]);
				break;
			case PET_LEFT_CAP:
				msg("%s stays behind; you cannot lead more than %d.",
					pets_left_behind[i], (int) z_info->pet_max_carried);
				break;
			case PET_LEFT_NO_ROOM:
				msg("There is no room here for %s.", pets_left_behind[i]);
				break;
			case PET_LEFT_MIMIC:
			default:
				msg("%s cannot follow you.", pets_left_behind[i]);
				break;
		}
		string_free(pets_left_behind[i]);
		pets_left_behind[i] = NULL;
	}

	pets_left_behind_count = 0;
}

/** Ordering for arrival grids: nearest the player first. */
static int cmp_grid_distance(const void *a, const void *b)
{
	const struct loc *ga = a;
	const struct loc *gb = b;
	int da = distance(*ga, player->grid);
	int db = distance(*gb, player->grid);

	if (da != db) return (da < db) ? -1 : 1;
	if (ga->y != gb->y) return (ga->y < gb->y) ? -1 : 1;

	return (ga->x < gb->x) ? -1 : (ga->x > gb->x) ? 1 : 0;
}

/** Ordering for the collection: nearest the player first. */
static int cmp_pet_distance(const void *a, const void *b)
{
	const struct monster *ma = a;
	const struct monster *mb = b;

	if (ma->cdis != mb->cdis) return (ma->cdis < mb->cdis) ? -1 : 1;

	/* Stable enough: two pets at the same distance keep their list order */
	return (ma->midx < mb->midx) ? -1 : (ma->midx > mb->midx) ? 1 : 0;
}

/**
 * Take the player's pets off the level, before the level is taken down.
 *
 * Every pet, not only the ones on a short leash: a pet across the level is
 * still yours, and the project owner's reasoning for PLR-26 was that people do
 * not leave their pets behind. The cap is `pets:max-carried`.
 *
 * The bookkeeping mirrors `wipe_mon_list()` for everything except the freeing:
 * the racial counter comes down here because `place_monster()` will put it back
 * up, and a unique carried without that would have `cur_num` at two and never
 * be generated again. The monster leaves its group here too, so that a level
 * stored under the persistent-levels option does not keep a group entry
 * pointing at a monster that has gone.
 */
static void collect_pets(struct chunk *c, struct player *p, bool scrolling)
{
	int i;

	pets_in_transit_count = 0;

	/* Nothing follows you into an arena, and nothing follows you out */
	if (p->upkeep->arena_level) return;
	if (!z_info->pet_max_carried) return;
	if (!c) return;

	if (!pets_in_transit) {
		pets_in_transit = mem_zalloc(z_info->pet_max_carried
									 * sizeof(*pets_in_transit));
	}

	for (i = 1; i < cave_monster_max(c); i++) {
		struct monster *mon = cave_monster(c, i);

		if (!mon->race || !monster_is_pet(mon)) continue;

		/*
		 * A mimic stays behind, and that is not a limitation to be lifted.
		 *
		 * What a mimic pretends to be is an object *on the floor*, with a grid
		 * and a place in a floor pile -- it belongs to the level, not to the
		 * monster. Carrying the monster and leaving the disguise would produce
		 * a creature imitating something that is not there; carrying the
		 * object would move a piece of the old level's furniture onto the new
		 * one. Neither is the spell's promise, and a mimic charmed into
		 * service has stopped pretending anyway.
		 */
		if (mon->mimicked_obj) {
			note_left_behind(mon, PET_LEFT_MIMIC);
			continue;
		}

		/*
		 * It may simply leave (DEC-68).
		 *
		 * Rolled for every pet and *before* the cap, which is the literal
		 * reading of "5% per pet, checked at each level": the roll asks
		 * whether the creature is still yours, not whether it gets one of the
		 * four places. Checking after the cap would exempt the pets beyond it.
		 *
		 * That ordering turns out to be very nearly unobservable, and the
		 * attempt to falsify it is worth recording so nobody repeats it. The
		 * cap counter only advances when a pet is actually *collected*, so a
		 * departure never fills a place under either order; and a high leave
		 * chance stops anything being collected, while a low one produces
		 * almost no departures, so the two effects cancel. Three constructions
		 * were tried and none separated the orders. It is kept this way
		 * because it is what the rule says, not because a test can tell.
		 *
		 * The name is taken before the deletion, because after it there is no
		 * monster to name. Deleting here is safe: this loop walks indices and
		 * does not hold a pointer across the call.
		 *
		 * Not on a scroll of the wilderness window (DEC-177), which is not a
		 * level: crossing an invisible line in open country every forty steps
		 * gave every pet a one-in-twenty chance of bolting each time.
		 */
		if (!scrolling && !pet_stays_with_you()) {
			note_left_behind(mon, PET_LEFT_GONE);
			delete_monster_idx(c, i);
			continue;
		}

		if (pets_in_transit_count >= z_info->pet_max_carried) {
			note_left_behind(mon, PET_LEFT_CAP);
			continue;
		}

		/*
		 * What it is carrying comes off both object lists, without being
		 * freed.
		 *
		 * A held object belongs to this chunk twice over: `obj->oidx` is a
		 * slot in `c->objects`, and the player's knowledge of it is a separate
		 * object in the same slot of `p->cave->objects`. Both have to be
		 * released or `cave_free()` will sweep them -- it deletes anything in
		 * the list with no grid, which is every held object -- and the carried
		 * copy would arrive pointing at freed memory. That is the defect the
		 * integrity checker caught when this phase was first attempted.
		 *
		 * Known twin first: `delist_object()` refuses to release a real object
		 * while its known counterpart is still listed. The idiom is
		 * `monster_carry()`'s, run backwards.
		 */
		{
			struct object *obj;

			for (obj = mon->held_obj; obj; obj = obj->next) {
				if (obj->known) delist_object(p->cave, obj->known);
				delist_object(c, obj);
			}
		}

		/* Take a copy, then unhook the original without freeing it */
		memcpy(&pets_in_transit[pets_in_transit_count], mon, sizeof(*mon));
		pets_in_transit_count++;

		/*
		 * The racial counter is deliberately *not* touched here.
		 *
		 * A pet in transit still exists, and `race->cur_num` means "how many
		 * of these are in the game". Releasing the count at collection time
		 * looks tidier and is wrong: the new level is generated between the
		 * collection and the placement, so a carried **unique** would be
		 * available to the generator and the player could arrive to find a
		 * second copy of their own pet standing there. That is not
		 * hypothetical -- `a-carried-unique-stays-unique` found exactly two
		 * Grips.
		 *
		 * The hand-over happens in `place_carried_pets()`, one decrement
		 * immediately before `place_monster()` puts the count back.
		 */
		monster_remove_from_groups(c, mon);
		square_set_mon(c, mon->grid, 0);
		memset(mon, 0, sizeof(*mon));
		c->mon_cnt--;
	}

	if (pets_in_transit_count > 1) {
		sort(pets_in_transit, pets_in_transit_count,
			 sizeof(*pets_in_transit), cmp_pet_distance);
	}
}

/**
 * Put them down again on the new level, and say which ones did not make it.
 *
 * Radius one, then two, then three from wherever the player arrived. Not
 * further: something four squares away through a wall has not followed you.
 *
 * A pet that cannot be placed is named. Losing one silently is the same defect
 * as not carrying them at all, wearing a different hat -- the player who walks
 * downstairs with six animals and arrives with four should be told which two,
 * however many lines that takes.
 */
static void place_carried_pets(struct chunk *c, struct player *p,
							   bool scrolling)
{
	struct loc *grids;
	int i, next = 0, found = 0, arrived = 0;

	/*
	 * Still say what stayed behind even when nothing is in transit: a level
	 * whose only pets were mimics, or a cap of zero, declines them all at
	 * collection time and there is nothing to place.
	 */
	if (!pets_in_transit_count) {
		report_pets(0, scrolling);
		return;
	}

	/*
	 * Ask for every grid at once, ring by ring.
	 *
	 * `scatter_ext()` collects *all* the feasible grids within a radius and
	 * hands back as many distinct ones as asked for, so one call per ring
	 * finds everything there is -- where a call per pet is a dart at the same
	 * neighbourhood and can miss what is plainly available. Ring by ring
	 * rather than one call at radius three because the pets are sorted
	 * nearest-first and should get grids in that order: what "stay close"
	 * ought to buy is being the one that fits.
	 */
	grids = mem_zalloc(pets_in_transit_count * sizeof(*grids));

	/*
	 * One call at the full radius, then sorted by distance.
	 *
	 * `scatter_ext()` gathers every feasible grid inside the radius and hands
	 * back as many *distinct* ones as asked for, so a single call finds
	 * everything there is. Asking ring by ring instead -- radius one, then
	 * two, then three -- looks like it would prefer close grids and does not:
	 * a grid within one is also within two, so the rings return the same grids
	 * over and over, the count of what was found is inflated by the
	 * duplicates, and the later pets are handed grids an earlier one has
	 * already taken. It produced exactly 54 arrivals out of 80 on every run,
	 * whatever the seed, which is what a structural miscount looks like next
	 * to the level-to-level variation it was mistaken for.
	 *
	 * The nearest-first preference is kept by sorting afterwards, which is
	 * what the collection order is for: on a crowded arrival the pets that
	 * were following closest get the closest grids.
	 *
	 * No line-of-sight requirement, and that is measured too. `scatter_ext()`
	 * offers it because a summoned monster should be seen to arrive; a pet
	 * that walked down the stairs behind the player does not need to be
	 * visible, only near. With sight: one to four grids inside radius three.
	 * Without: two to eight. The radius itself is `pets:carry-radius`, where
	 * the numbers behind five rather than three are written down.
	 */
	found = scatter_ext(c, grids, pets_in_transit_count, p->grid,
						z_info->pet_carry_radius, false, square_isempty);
	if (found > 1) {
		sort(grids, found, sizeof(*grids), cmp_grid_distance);
	}

	for (i = 0; i < pets_in_transit_count; i++) {
		struct monster *mon = &pets_in_transit[i];
		bool placed = false;

		/*
		 * A fresh identity in the new chunk. Zeroing midx puts
		 * `place_monster()` on its not-loading path, which pops a new index
		 * and starts a new singleton group -- the old group is gone with the
		 * old chunk, and a stale index would name a group that never existed
		 * here. The monster target goes for the same reason.
		 */
		mon->midx = 0;
		memset(mon->group_info, 0, sizeof(mon->group_info));
		mon->target.midx = 0;
		mon->target.grid = loc(0, 0);
		mflag_off(mon->mflag, MFLAG_HANDLED);

		/*
		 * Hand the racial count over. It was held through the generation of
		 * this level so that a carried unique could not be generated onto it
		 * as well (see `collect_pets()`); `place_monster()` puts it straight
		 * back, and if the placement fails the monster has ceased to exist
		 * and the count is right to have gone.
		 */
		if (mon->original_race) mon->original_race->cur_num--;
		else mon->race->cur_num--;

		while (next < found && !placed) {
			struct loc grid = grids[next++];
			int16_t midx;

			/* An earlier pet may have taken it since the search */
			if (!square_isempty(c, grid)) continue;

			midx = place_monster(c, grid, mon, 0);
			if (midx <= 0) continue;
			placed = true;

			/*
			 * And its belongings join the new chunk's lists, at matching
			 * indices in the real and the known array -- which is what
			 * `object_lists_check_integrity()` requires and what
			 * `monster_carry()` does when a monster picks something up.
			 *
			 * `place_monster()` copied the struct, so the objects belong to
			 * the placed monster now and must name its new index.
			 */
			{
				struct monster *placed_mon = cave_monster(c, midx);
				struct object *obj;

				for (obj = placed_mon->held_obj; obj; obj = obj->next) {
					obj->held_m_idx = placed_mon->midx;
					list_object(c, obj);
					if (obj->known) {
						obj->known->oidx = obj->oidx;
						p->cave->objects[obj->oidx] = obj->known;
					}
				}
			}
		}

		if (!placed) {
			note_left_behind(mon, PET_LEFT_NO_ROOM);

			/*
			 * No counter change here: the decrement above already accounts
			 * for this monster ceasing to exist. Doing it twice drove
			 * `cur_num` to -1, which blocks nothing immediately and quietly
			 * corrupts the allocation table -- it surfaced as an unrelated
			 * test failing several tests later.
			 *
			 * What it was carrying does have to go, though. Those objects are
			 * off both chunks' lists and nothing else will ever reach them, so
			 * this is the only place they can be freed. It is a real loss to
			 * the player and the message above is the only notice of it --
			 * which is the argument for the carry radius being generous.
			 */
			object_pile_free(NULL, NULL, mon->held_obj);
			mon->held_obj = NULL;
		} else {
			arrived++;
		}
	}

	mem_free(grids);
	pets_in_transit_count = 0;

	report_pets(arrived, scrolling);
}

/**
 * Release the transit buffer (called from cleanup).
 */
void pets_in_transit_free(void)
{
	int i;

	mem_free(pets_in_transit);
	pets_in_transit = NULL;
	pets_in_transit_count = 0;

	for (i = 0; i < pets_left_behind_count; i++) {
		string_free(pets_left_behind[i]);
	}
	mem_free(pets_left_behind);
	pets_left_behind = NULL;
	mem_free(pets_left_why);
	pets_left_why = NULL;
	pets_left_behind_count = 0;
	pets_left_behind_size = 0;
}

/**
 * ------------------------------------------------------------------------
 * ZangbandTK (DEC-177): a scroll of the wilderness window keeps its monsters
 * ------------------------------------------------------------------------
 *
 * The surface is rebuilt whenever the player nears the edge of the window,
 * about every forty steps.  It used to be rebuilt with a fresh population, so
 * every monster in sight was replaced at once: the wolf you were fighting
 * vanished, and something else stood where it had been.  WLD-04b had ruled
 * that ordinary monsters are scenery and re-rolling them looks the same as
 * their wandering off, which is true of the ones left behind and not of the
 * one at your elbow.
 *
 * So a scroll lifts every monster standing on country the new window shares
 * with the old, before the old one comes down, and sets each back on the same
 * world grid afterwards: hurt as it was, asleep or afraid as it was, carrying
 * what it carried, in its group, still your pet if it was.  The new window is
 * populated only where it is new.  What the new window has no room for goes
 * the way everything on the surface went before: forgotten, unless it is a
 * unique the player has hurt (WLD-04b), or the player's pet, which catches up.
 *
 * The bookkeeping is the pets' (PLR-26): a monster belongs to a chunk by its
 * index, its held objects' indices, its group and the grid that names it, and
 * all four have to move.
 */

/**
 * The monsters a scroll is carrying, and how many.
 *
 * File-static and filled and emptied inside one call of prepare_next_level(),
 * as the pets in transit are, so a save can never see one.  While a monster is
 * out of any chunk its grid holds where in the world it stands.
 */
static struct monster *window_carried;
static int window_carried_count;
static int window_carried_size;

/** Which of them the player had targeted, and whose health was showing. */
static int window_carried_target = -1;
static int window_carried_health = -1;

/**
 * Lift the monsters the new window will have room for off the old one.
 *
 * \param c is the surface about to be taken down.
 * \param next is where in the world the new window will start
 * (wild_window_for()).
 */
static void lift_window_monsters(struct chunk *c, struct player *p,
								 struct loc next)
{
	/* The new window's insides: nothing stands on the border ring */
	struct wild_area room = { loc(next.x + 1, next.y + 1),
							  c->width - 2, c->height - 2 };
	struct monster *target = target_get_monster();
	int i;

	window_carried_count = 0;
	window_carried_target = -1;
	window_carried_health = -1;

	for (i = 1; i < cave_monster_max(c); i++) {
		struct monster *mon = cave_monster(c, i);
		struct monster *keep;
		struct object *obj;
		struct loc world_grid;

		if (!mon->race) continue;

		world_grid = loc(p->wild_offset.x + mon->grid.x,
					p->wild_offset.y + mon->grid.y);
		if (!wild_area_holds(&room, world_grid)) continue;

		if (window_carried_count == window_carried_size) {
			window_carried_size = window_carried_size ?
				window_carried_size * 2 : 64;
			window_carried = mem_realloc(window_carried,
				window_carried_size * sizeof(*window_carried));
		}

		/*
		 * What it is carrying comes off both object lists, without being
		 * freed, as a pet's does in collect_pets(): the known twin first,
		 * because delist_object() will not release a real object while its
		 * known counterpart is still listed.
		 */
		for (obj = mon->held_obj; obj; obj = obj->next) {
			if (obj->known) delist_object(p->cave, obj->known);
			delist_object(c, obj);
		}

		if (mon == target) window_carried_target = window_carried_count;
		if (mon == p->upkeep->health_who)
			window_carried_health = window_carried_count;

		keep = &window_carried[window_carried_count++];
		memcpy(keep, mon, sizeof(*mon));
		keep->grid = world_grid;

		/*
		 * A mimic's disguise is an object on the floor, and belongs to the
		 * floor: it stays to go down with the old surface (wild_harvest()
		 * leaves disguises alone, or every unmasked mimic would leave a free
		 * potion in the world's memory).  The mimic takes a copy, on no list,
		 * and puts it down where it lands -- the same potion, so a player who
		 * has walked past it once does not see it change.
		 */
		if (mon->mimicked_obj) {
			struct object *disguise = object_new();

			object_copy(disguise, mon->mimicked_obj);
			disguise->oidx = 0;
			disguise->known = NULL;
			disguise->mimicking_m_idx = 0;
			disguise->grid = loc(0, 0);
			keep->mimicked_obj = disguise;
		}
	}

	/*
	 * Then unhooked, without being freed, and only once every copy is taken.
	 * Taking a group's leader out of its group promotes a member in its place,
	 * and a member copied after that would land as a second leader.
	 *
	 * The copy still holds the old index, which is how the original is found
	 * here.  The racial counter is left alone: the monster still exists, and a
	 * unique carried with its count released could be rolled again by the new
	 * window before it lands (see collect_pets()).
	 */
	for (i = 0; i < window_carried_count; i++) {
		struct monster *mon = cave_monster(c, window_carried[i].midx);

		monster_remove_from_groups(c, mon);
		square_set_mon(c, mon->grid, 0);
		memset(mon, 0, sizeof(*mon));
		c->mon_cnt--;
	}
}

/**
 * Whether a carried monster can be set down on this grid.
 */
static bool window_grid_takes(struct chunk *c, struct loc grid,
							  const struct monster *mon)
{
	if (!square_in_bounds_fully(c, grid)) return false;
	if (square_monster(c, grid) || square_isplayer(c, grid)) return false;

	/*
	 * The world draws every grid the same way each time, so the ground it
	 * stood on a moment ago is the ground here, and a ghost in a wall goes
	 * back in its wall.  Asked anyway, for whatever the surface does change:
	 * a town gate shut since.
	 */
	if (monster_passes_walls(mon)) return true;
	if (monster_is_aquatic(mon->race) && !square_iswater(c, grid)) return false;
	return square_is_monster_walkable(c, grid);
}

/**
 * Set the lifted monsters down on the new window.
 *
 * \param offset is where in the world the new window starts.
 */
static void land_window_monsters(struct chunk *c, struct player *p,
								 struct loc offset)
{
	int *group_from, *group_to, groups = 0;
	int pass, i;

	if (!window_carried_count) return;

	/* Old group index to new, for the groups the carried monsters were in */
	group_from = mem_zalloc(window_carried_count * sizeof(*group_from));
	group_to = mem_zalloc(window_carried_count * sizeof(*group_to));

	/*
	 * Leaders first, so each group is started again by the monster that led
	 * it rather than by whichever member happens to come first.
	 */
	for (pass = 0; pass < 2; pass++) {
		for (i = 0; i < window_carried_count; i++) {
			struct monster *mon = &window_carried[i];
			struct loc world_grid = mon->grid;
			struct loc grid = loc(world_grid.x - offset.x,
				world_grid.y - offset.y);
			int old_group = mon->group_info[PRIMARY_GROUP].index;
			enum monster_group_role role =
				mon->group_info[PRIMARY_GROUP].role;
			struct object *disguise = mon->mimicked_obj;
			int16_t midx = 0;
			int g;

			/* A monster on its own leads a group of one */
			if ((role == MON_GROUP_LEADER) != (pass == 0)) continue;

			/*
			 * A fresh identity in the new chunk, as a carried pet gets: a
			 * zero index puts place_monster() on its not-loading path.  The
			 * group is the one the rest of its old group joined, if any did
			 * yet, in the role it had (the zero role is leader, so it has to
			 * be put back); failing that it starts its own and leads it.  The
			 * summon group and the monster's own target are dropped, since
			 * both name things in the old chunk.
			 */
			mon->midx = 0;
			mon->mimicked_obj = NULL;
			memset(mon->group_info, 0, sizeof(mon->group_info));
			for (g = 0; g < groups; g++) {
				if (group_from[g] == old_group) {
					mon->group_info[PRIMARY_GROUP].index = group_to[g];
					mon->group_info[PRIMARY_GROUP].role = role;
					break;
				}
			}
			mon->target.midx = 0;
			mon->target.grid = loc(0, 0);
			mflag_off(mon->mflag, MFLAG_HANDLED);

			/*
			 * The player's command over it ended when the old surface was
			 * left (on_leave_level() clears TMD_COMMAND), so the monster's
			 * half goes too, or it would stand waiting for orders.
			 */
			mon->m_timed[MON_TMD_COMMAND] = 0;

			/* place_monster() counts it back in */
			if (mon->original_race) mon->original_race->cur_num--;
			else mon->race->cur_num--;

			/* Where it stood; failing that, beside it */
			if (!window_grid_takes(c, grid, mon)) {
				struct loc near;

				if (scatter_ext(c, &near, 1, grid, 2, false,
								square_isempty) == 1 &&
						window_grid_takes(c, near, mon)) {
					grid = near;
				} else {
					grid = loc(-1, -1);
				}
			}

			if (grid.x >= 0) midx = place_monster(c, grid, mon, 0);

			if (midx > 0) {
				struct monster *placed = cave_monster(c, midx);
				struct object *obj;

				/* Its belongings join the new chunk's lists, as a pet's do */
				for (obj = placed->held_obj; obj; obj = obj->next) {
					obj->held_m_idx = placed->midx;
					list_object(c, obj);
					if (obj->known) {
						obj->known->oidx = obj->oidx;
						p->cave->objects[obj->oidx] = obj->known;
					}
				}

				/* The first of its old group here: the rest follow it */
				if (old_group && (g == groups)) {
					group_from[groups] = old_group;
					group_to[groups] =
						placed->group_info[PRIMARY_GROUP].index;
					groups++;
				}

				/*
				 * A mimic not yet found out puts its disguise back down, as
				 * mon_create_mimicked_object() does with a new one.  If the
				 * floor will not take it the mimicry is over, as it is there.
				 */
				if (disguise) {
					bool dummy = true;

					/* Named first, so that it cannot merge into a pile */
					disguise->mimicking_m_idx = midx;
					if (monster_is_camouflaged(placed) &&
							floor_carry(c, grid, disguise, &dummy)) {
						list_object(c, disguise);
						placed->mimicked_obj = disguise;
					} else {
						disguise->mimicking_m_idx = 0;
						object_delete(c, NULL, &disguise);
						mflag_off(placed->mflag, MFLAG_CAMOUFLAGE);
					}
					disguise = NULL;
				}

				if (i == window_carried_target) target_keep_monster(placed);
				if (i == window_carried_health)
					health_track(p->upkeep, placed);
			} else {
				/*
				 * Nowhere to put it after all.  A hurt unique is remembered,
				 * as one left behind is, and a pet is named, as one with no
				 * room on arrival is.  Its belongings are off every list and
				 * nothing else will reach them.
				 */
				struct object *obj;

				wild_remember_unique(wild, mon, world_grid);
				if (monster_is_pet(mon)) note_left_behind(mon, PET_LEFT_NO_ROOM);
				for (obj = mon->held_obj; obj; obj = obj->next) {
					if (obj->artifact && !obj_is_known_artifact(obj))
						mark_artifact_created(obj->artifact, false);
				}
				object_pile_free(NULL, NULL, mon->held_obj);
				mon->held_obj = NULL;
				if (disguise) object_delete(c, NULL, &disguise);
			}
		}
	}

	mem_free(group_from);
	mem_free(group_to);
	window_carried_count = 0;
	window_carried_target = -1;
	window_carried_health = -1;
}

/**
 * Release the carrying buffer (called from cleanup).
 */
void window_carried_free(void)
{
	mem_free(window_carried);
	window_carried = NULL;
	window_carried_count = 0;
	window_carried_size = 0;
}

void prepare_next_level(struct player *p)
{
	bool persist = OPT(p, birth_levels_persist) || p->upkeep->arena_level;
	struct chunk *kept_known = NULL;
	struct loc kept_offset = loc(0, 0);

	/*
	 * Whether this is the wilderness window scrolling rather than a level
	 * change (DEC-177), and if so, the stretch of the world the old window
	 * already had a population for.
	 */
	bool scrolling = false;
	struct wild_area kept = { { 0, 0 }, 0, 0 };

	/* Deal with any existing current level */
	if (character_dungeon) {
		assert (p->cave);

		scrolling = p->upkeep->scroll_world && cave && wild_is_surface(cave)
			&& wild && (p->depth == 0) && !p->upkeep->arena_level;

		/*
		 * ZangbandTK (DEC-177): the monsters the new window has room for are
		 * lifted before anything else touches the old one -- before the pets,
		 * so a pet standing in shared country stays where it stood instead of
		 * being gathered to the player's heels, and before wild_harvest(), so
		 * a hurt unique that is coming along is not also remembered as left.
		 * (wild_restore() would throw such a record away, unable to place a
		 * second copy, but there is no reason to write it.)
		 */
		if (scrolling) {
			lift_window_monsters(cave, p,
								 wild_window_for(wild, p->wild_grid));
			kept.origin = loc(p->wild_offset.x + 1, p->wild_offset.y + 1);
			kept.wid = cave->width - 2;
			kept.hgt = cave->height - 2;
		}

		/*
		 * ZangbandTK (PLR-26): the pets come too.
		 *
		 * Here, before either teardown branch and before `cave_store()` on
		 * the persistent path -- a stored level must not keep a monster the
		 * player has taken with them, and the non-persistent path is about to
		 * free everything it can see.
		 */
		collect_pets(cave, p, scrolling);

		/*
		 * Take what the player left lying on the surface into the world's
		 * memory (WLD-04).  Before either teardown path, and before the
		 * artifact sweep below decides anything among it has been lost -- it
		 * has not been lost; it is where they put it.
		 */
		if (wild_is_surface(cave)) {
			wild_harvest(wild, p, cave, p->wild_offset);
		}

		if (persist) {
			/*
			 * Arenas don't get stored, and neither does the surface: it is not
			 * a level, it regenerates from the world seed, and storing it
			 * would file it under the town's name and leak a chunk pair into
			 * chunk_list on every scroll of the window.
			 */
			if ((!cave->name || !streq(cave->name, "arena")) &&
				!wild_is_surface(cave)) {
				/* Tidy up */
				compact_monsters(cave, 0);
				if (!p->upkeep->arena_level) {
					/* Leave the player marker if going to an arena */
					square_set_mon(cave, p->grid, 0);
				}

				/* Save level and known level */
				cave_store(cave, false, true);
				cave_store(p->cave, true, true);
			} else if (wild_is_surface(cave)) {
				/*
				 * Nothing stored the surface, so this path owns it and has to
				 * take it down -- the same way the non-persistent path below
				 * does.  Left undone, persistent levels leaked a chunk pair on
				 * every scroll of the window, wiped the player's map of the
				 * world every few dozen steps because the known surface was
				 * never carried over, and abandoned the monster list so that a
				 * unique standing in open country kept its cur_num for the rest
				 * of the game and could never be generated again.
				 *
				 * No artifact sweep: wild_harvest() above already took every
				 * object on the ground into the world's memory, where it stays
				 * until the player comes back for it.
				 */
				if (p->cave) {
					if (!p->upkeep->arena_level) {
						kept_known = p->cave;
						kept_offset = p->wild_offset;
					} else {
						cave_free(p->cave);
					}
					p->cave = NULL;
				}

				cave_clear(cave, p);
				cave = NULL;
			}
		} else {
			/*
			 * Save the town.  ZangbandTK's town is part of the surface rather
			 * than a level of its own, so there is nothing to store when
			 * leaving it: wild.c keeps the layout, and the surface is rebuilt
			 * from the world seed.
			 */
			if (!cave->depth && !wild_is_surface(cave) &&
				!chunk_find_name("Town")) {
				cave_store(cave, false, false);
			}

			/* Forget knowledge of old level */
			if (p->cave) {
				int x, y;

				/* Deal with artifacts */
				for (y = 0; y < cave->height; y++) {
					for (x = 0; x < cave->width; x++) {
						struct object *obj = square_object(cave, loc(x, y));
						while (obj) {
							if (obj->artifact) {
								bool found = obj_is_known_artifact(obj);
								if (OPT(p, birth_lose_arts) || found) {
									history_lose_artifact(p, obj->artifact);
									mark_artifact_created(obj->artifact, true);
								} else {
									mark_artifact_created(obj->artifact, false);
								}
							}

							obj = obj->next;
						}
					}
				}

				/*
				 * Free the known cave -- unless the player is only scrolling
				 * the window, in which case what they know of the world is
				 * kept and carried over to the rebuilt surface below.
				 */
				if (wild_is_surface(cave) && !p->upkeep->arena_level) {
					kept_known = p->cave;
					kept_offset = p->wild_offset;
				} else {
					cave_free(p->cave);
				}
				p->cave = NULL;
			}

			/* Clear the old cave */
			if (cave) {
				cave_clear(cave, p);
				cave = NULL;
			}
		}
	}

	/* Prepare the new level */
	if (p->depth == 0 && !p->upkeep->arena_level) {
		/*
		 * ZangbandTK (WLD-24): the surface of the world, not a level.  Depth
		 * zero is the overworld -- the town stands on it, and the country
		 * around the town is the same map.  Crossing between them is walking,
		 * not a level change, so the window onto the world is rebuilt only
		 * when the player nears its edge.
		 */
		struct loc offset;
		int i;

		wild_ensure(seed_flavor);

		/* A character who has never stood on the surface starts in the town. */
		if (loc_eq(p->wild_grid, loc(0, 0)))
			p->wild_grid = wild_town_start(wild, p);
		p->in_wild = true;

		event_signal_string(EVENT_GEN_LEVEL_START, "wilderness");
		cave = wild_surface(wild, p, p->wild_grid, &offset);

		/* Place the player at their world position within the window. */
		p->wild_offset = offset;
		p->grid = loc(p->wild_grid.x - offset.x, p->wild_grid.y - offset.y);
		wild_settle_player(cave, p);
		wild_track_move(p, p->grid);
		player_place(cave, p, p->grid);

		/*
		 * And the town they are standing in counts as visited (WLD-16c).
		 * wild_track_move() does this too, but only on a step: a character who
		 * has just been born, or has just come up the stairs, has not taken one
		 * yet, and their own village was not on the magetower's list until they
		 * happened to walk a pace inside it.
		 */
		wild_note_visit(wild, p->wild_grid);

		/*
		 * And the starting village always is, whatever the savefile says.
		 * Every character begins there -- wild_town_start() puts them on its
		 * staircase -- so it is not a thing to be recorded and possibly missed.
		 * A character who had walked half the world was being told by the
		 * magetower that they had been nowhere, because the flag was only ever
		 * set on a step and their steps were taken before it existed.
		 */
		if (wild_town_count(wild) > 0)
			wild->towns[0].visited = 1;

		/*
		 * Everything a level needs that the dungeon generator would otherwise
		 * have done: the parallel chunk holding what the player knows, and the
		 * turn the level came into being.
		 */
		p->cave = cave_new_known(cave->height, cave->width);
		p->cave->depth = cave->depth;
		p->cave->objects = mem_realloc(p->cave->objects,
									   (cave->obj_max + 1)
									   * sizeof(struct object *));
		p->cave->obj_max = cave->obj_max;
		for (i = 0; i <= p->cave->obj_max; i++)
			p->cave->objects[i] = NULL;

		/*
		 * What the player already knew of the world stays known (WLD-25) --
		 * whether they merely scrolled the window, in which case it is in hand,
		 * or went down to the dungeon and came back, in which case wild.c has
		 * been holding it.
		 */
		if (!kept_known)
			kept_known = wild_take_knowledge(&kept_offset);

		if (kept_known) {
			wild_carry_knowledge(kept_known, kept_offset, p->cave, offset);
			cave_free(kept_known);
			kept_known = NULL;
		}

		cave->turn = turn;

		/*
		 * What was standing in sight a moment ago is still standing there
		 * (DEC-177).  First of all, so that it has its own grid back before
		 * anything else can be put on it.
		 */
		land_window_monsters(cave, p, offset);

		/*
		 * What the player left here comes back next (WLD-04, WLD-04b).  A
		 * remembered unique has to reclaim its slot in the race's count before
		 * wild_populate() can roll a fresh copy of it -- otherwise the random
		 * roll wins, placement of the wounded one fails, and the damage the
		 * player did is quietly thrown away.
		 */
		wild_restore(wild, p, cave, offset);

		/*
		 * Then the town's people, and the country's own (CNT-05) -- on a
		 * scroll, only in the country the old window did not cover.
		 */
		wild_populate(wild, p, cave, offset, scrolling ? &kept : NULL);
		wild_town_people(wild, p, cave, offset, scrolling ? &kept : NULL);

		event_signal_flag(EVENT_GEN_LEVEL_END, true);
	} else if (persist) {
		char *name = level_by_depth(p->depth)->name;
		struct chunk *old_level = chunk_find_name(name);

		/* If we found an old level, load the known level and assign */
		if (old_level && (old_level != cave)) {
			int i;
			bool arena = cave->name && streq(cave->name, "arena");
			char *known_name = string_make(format("%s known", name));
			struct chunk *old_known = chunk_find_name(known_name);
			assert(old_known);

			/* Assign the new ones */
			cave = old_level;
			p->cave = old_known;

			/* Associate known objects */
			for (i = 0; i < p->cave->obj_max; i++) {
				if (cave->objects[i] && p->cave->objects[i]) {
					cave->objects[i]->known = p->cave->objects[i];
				}
			}

			/* Allow monsters to recover */
			restore_monsters();

			/* Leaving arenas requires special treatment */
			if (arena) {
				int y, x;
				bool found = false;

				/* Use the stored player grid */
				if (!loc_eq(p->old_grid, loc(0, 0))) {
					p->grid = p->old_grid;
					p->old_grid = loc(0, 0);
					found = true;
				}

				/* Look for the old player mark, place them by hand */
				if (!found) {
					for (y = 0; y < cave->height; y++) {
						for (x = 0; x < cave->width; x++) {
							struct loc grid = loc(x, y);
							if (square(cave, grid)->mon == -1) {
								p->grid = grid;
								found = true;
								break;
							}
						}
						if (found) break;
					}
				}

				/* Failed to find, try near the killed monster */
				if (!found) {
					int k;
					int ty = cave->monsters[1].grid.y;
					int tx = cave->monsters[1].grid.x;
					for (k = 1; k < 10; k++) {
						for (y = ty - k; y <= ty + k; y++) {
							for (x = tx - k; x <= tx + k; x++) {
								struct loc grid = loc(x, y);
								if (square_in_bounds_fully(cave, grid) &&
									square_isempty(cave, grid) &&
									!square_isvault(cave, grid)) {
									p->grid = grid;
									found = true;
									break;
								}
							}
							if (found) break;
						}
						if (found) break;
					}
				}

				/* Still failed to find, try anywhere */
				if (!found) {
					p->grid = cave->monsters[1].grid;
					sanitize_player_loc(cave, p);
				}

				square_set_mon(cave, p->grid, -1);;
			} else {
				/* Map boundary changes may not cooperate with level teleport */
				sanitize_player_loc(cave, p);

				/* Place the player */
				player_place(cave, p, p->grid);
			}

			/* Remove from the list */
			chunk_list_remove(name);
			chunk_list_remove(known_name);
			string_free(known_name);
		} else if (p->upkeep->arena_level) {
			/* We're creating a new arena level */
			cave = cave_generate(p, 6, 6);
			event_signal_flag(EVENT_GEN_LEVEL_END, true);
		} else {
			/* Check dimensions */
			struct level *lev;
			int min_height = 0, min_width = 0;

			/* Check level above */
			lev = level_by_depth(p->depth - 1);
			if (lev) {
				struct chunk *check = chunk_find_name(lev->name);
				if (check) {
					get_min_level_size(check, &min_height, &min_width, true);
				}
			}

			/* Check level below */
			lev = level_by_depth(p->depth + 1);
			if (lev) {
				struct chunk *check = chunk_find_name(lev->name);
				if (check) {
					get_min_level_size(check, &min_height, &min_width, false);
				}
			}

			/* Generate a new level */
			cave = cave_generate(p, min_height, min_width);
			event_signal_flag(EVENT_GEN_LEVEL_END, true);
		}
	} else {
		/* Generate a new level */
		cave = cave_generate(p, 0, 0);
		event_signal_flag(EVENT_GEN_LEVEL_END, true);
	}

	/* Know the town */
	if (!(p->depth)) {
		if (wild_is_surface(cave)) {
			/*
			 * The surface is open country under an open sky, so it takes the
			 * daylight whether or not levels are persistent -- but daylight is
			 * not knowledge.  Only the town is known from the start; the rest
			 * of the world has to be walked.
			 */
			cave_illuminate(cave, is_daytime(), false);
			wild_town_known(wild, p, cave, p->wild_offset);
		} else {
			cave_known(p);
			if (persist) {
				cave_illuminate(cave, is_daytime(), true);
			}
		}
	}

	/* Paranoia: a kept map with nowhere to go is still a map to free. */
	/*
	 * Not consumed, which means this call did not end on the surface: the
	 * player has gone below.  Keep it for when they come back up.
	 */
	if (kept_known)
		wild_keep_knowledge(kept_known, kept_offset);

	/*
	 * ZangbandTK (PLR-26): and the pets arrive.
	 *
	 * Last, after the player has been placed and the level is otherwise
	 * finished, because the scatter is around the player's arrival grid and
	 * there is no arrival grid before `player_place()`.
	 */
	place_carried_pets(cave, p, scrolling);

	/* The dungeon is ready */
	character_dungeon = true;
}

/**
 * Return the number of room builders available.
 */
int get_room_builder_count(void)
{
	return (int) N_ELEMENTS(room_builders);
}

/**
 * Convert the name of a room builder into its index.  Return -1 if the
 * name does not match any of the room builders.
 */
int get_room_builder_index_from_name(const char *name)
{
	int i = 0;

	while (1) {
		if (i >= (int) N_ELEMENTS(room_builders)) {
			return -1;
		}
		if (streq(name, room_builders[i].name)) {
			return i;
		}
		++i;
	}
}

/**
 * Get the name of a room builder given its index.  Return NULL if the index
 * is out of bounds (less than one or greater than or equal to
 * get_room_builder_count()).
 */
const char *get_room_builder_name_from_index(int i)
{
	return (i >= 0 && i < (int) get_room_builder_count()) ?
		room_builders[i].name : NULL;
}

/**
 * Convert the name of a level profile into its index in the cave_profiles
 * list.  Return -1 if the name does not match any of the profiles.
 */
int get_level_profile_index_from_name(const char *name)
{
	const struct cave_profile *p = find_cave_profile(name);

	return (p) ? (int) (p - cave_profiles) : -1;
}

/**
 * Get the name of a level profile given its index.  Return NULL if the index
 * is out of bounds (less than one or greater than or equal to
 * z_info->profile_max).
 */
const char *get_level_profile_name_from_index(int i)
{
	return (i >= 0 && i < z_info->profile_max) ?
		cave_profiles[i].name : NULL;
}

/**
 * The generate module, which initialises template rooms and vaults
 * Should it clean up?
 */
struct init_module generate_module = {
	.name = "generate",
	.init = run_template_parser,
	.cleanup = cleanup_template_parser
};
