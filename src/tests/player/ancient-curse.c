/* player/ancient-curse
 *
 * The Curse of Topi Ylinen, case for case (CNT-15, DEC-172).
 *
 * Zangband's activate_ty_curse() rolls 1d34 into a switch whose cases fall
 * through into one another one time in six, and then the whole curse starts
 * again one time in three.  CNT-15 built it from a spoiler that knew 27 of the
 * 34 cases; DEC-172 put it back to the source.  Each case opens with a message
 * of its own, so these tests read the switch through what it says: the case
 * every roll lands on, how often one case runs on into the next, what stands
 * the three wrecking cases aside, how deep the greater demons need it to be,
 * and what stops the curse for the rest of a visitation.
 *
 * It ran without a test until 3.72.2, which is how the chain came to stop one
 * case short of Zangband's without anything noticing.  Until 3.145.0 the
 * cascade was proved by how often experience was drained over whole
 * visitations.  The seven cases DEC-172 restored moved that rate down to
 * within a standard deviation of the bound, where the test would have failed
 * about one run in four.  Starting a round on a named case measures the
 * cascade itself, and needs no bound between two distributions.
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
#include "player-timed.h"
#include "player-util.h"
#include "project.h"
#include "z-util.h"

static void println(const char *str) {
	printf("%s\n", str);
}

/* What the curse has said since the last listen() */
#define HEARD_MAX 256
static char heard[HEARD_MAX][160];
static int heard_n;

static void hear(game_event_type type, game_event_data *data, void *user) {
	if (data->message.msg && heard_n < HEARD_MAX)
		my_strcpy(heard[heard_n++], data->message.msg, sizeof(heard[0]));
}

static void listen(void) {
	heard_n = 0;
}

/* The stats the character was born with, put back before every trial */
static int16_t born_cur[STAT_MAX], born_max[STAT_MAX];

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
	memcpy(born_cur, player->stat_cur, sizeof(born_cur));
	memcpy(born_max, player->stat_max, sizeof(born_max));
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

/**
 * The case each opening message belongs to, in Zangband's textual order.
 * Paralysis has two, one for when free action saves.
 */
enum step {
	QUAKE, PORTAL, WARP, SURGE, AGGRAVATE, HI_SUMMON, SUMMON, DRAIN,
	PARALYSE, DIMINISH, AMNESIA, DEMONS, RUIN, STEP_MAX
};

static const char *opener[STEP_MAX] = {
	"The ground trembles...",
	"A portal opens to a plane of raw mana!",
	"Space warps about you!",
	"You feel a surge of energy!",
	"You feel a malicious presence draw attention to you!",
	"The air tears open!",
	"Something claws its way through!",
	"You feel your life draining away...",
	"You feel like a statue!",
	"You feel diminished.",
	"Huh? Who am I? What am I doing here?",
	"The floor splits and something vast comes through!",
	"You feel your whole being unravelling!",
};

static const char *shrug = "You shrug off a creeping paralysis.";

/** The case a message opens, or STEP_MAX if it opens none. */
static int step_of(const char *message) {
	int i;

	if (streq(message, shrug)) return PARALYSE;
	for (i = 0; i < STEP_MAX; i++)
		if (streq(message, opener[i])) return i;
	return STEP_MAX;
}

/** The first case the curse opened since listen(), or STEP_MAX. */
static int first_step(void) {
	int i;

	for (i = 0; i < heard_n; i++) {
		int step = step_of(heard[i]);

		if (step != STEP_MAX) return step;
	}
	return STEP_MAX;
}

/** Whether the curse opened this case since listen(). */
static bool opened(int step) {
	int i;

	for (i = 0; i < heard_n; i++)
		if (step_of(heard[i]) == step) return true;
	return false;
}

/** How many cases the curse opened since listen(). */
static int cases_opened(void) {
	int i, n = 0;

	for (i = 0; i < heard_n; i++)
		if (step_of(heard[i]) != STEP_MAX) n++;
	return n;
}

static int stat_total(void) {
	int i, total = 0;

	for (i = 0; i < STAT_MAX; i++) total += player->stat_cur[i];
	return total;
}

/**
 * Send away what the curse summoned.  One at a time: wipe_mon_list() is for a
 * level about to be freed, and a second call frees its monster groups again.
 */
static void dismiss_monsters(void) {
	int i;

	for (i = cave_monster_max(cave) - 1; i >= 1; i--) {
		struct monster *mon = cave_monster(cave, i);

		if (mon && mon->race) delete_monster_idx(cave, i);
	}
	compact_monsters(cave, 0);
}

/**
 * Deep enough for the greater demons, too healthy to die of the rest, born
 * again in every statistic, and with the level emptied of what earlier trials
 * summoned before it fills.
 */
static void afflicted(int depth) {
	if (cave_monster_count(cave) > 100) dismiss_monsters();
	player->depth = depth;
	player->lev = player->max_lev = 40;
	memcpy(player->stat_cur, born_cur, sizeof(born_cur));
	memcpy(player->stat_max, born_max, sizeof(born_max));
	player->upkeep->update |= (PU_BONUS | PU_HP | PU_SPELLS);
	update_stuff(player);
	player->mhp = 30000;
	player->chp = 30000;
	player->exp = player->max_exp = 5000000;
	player_clear_timed(player, TMD_PARALYZED, false, false);
	player_clear_timed(player, TMD_AMNESIA, false, false);
	listen();
}

/** One round from this roll, with nothing summoned and nothing stopped yet. */
static bool round_from(int roll) {
	bool stop = false, summoned = false;

	ancient_curse_round(player, roll, &stop, &summoned);
	return stop;
}

/**
 * Every roll lands on the case Zangband's switch gives it.
 *
 * The labels are not in numerical order -- five rolls wake the monsters, two
 * of them 16 and 17, and the wrecking cases are 28 to 34 at the top of the
 * switch -- so a census by count would pass a table that had two cases'
 * rolls swapped.  This one checks every roll against its case.
 */
static int test_every_roll_lands_on_its_case(void *state) {
	static const int expected[35] = {
		STEP_MAX,
		AGGRAVATE, AGGRAVATE, AGGRAVATE,		/* 1-3 */
		HI_SUMMON, HI_SUMMON, HI_SUMMON,		/* 4-6 */
		SUMMON, SUMMON, SUMMON,				/* 7-9 */
		DRAIN, DRAIN, DRAIN,				/* 10-12 */
		PARALYSE, PARALYSE, PARALYSE,		/* 13-15 */
		AGGRAVATE, AGGRAVATE,				/* 16-17 */
		SUMMON,								/* 18 */
		PARALYSE, PARALYSE,					/* 19-20 */
		DIMINISH, DIMINISH, DIMINISH,		/* 21-23 */
		AMNESIA,							/* 24 */
		DEMONS,								/* 25, at depth 70 */
		RUIN, RUIN,							/* 26-27 */
		QUAKE, QUAKE,						/* 28-29 */
		PORTAL, PORTAL,						/* 30-31 */
		WARP, WARP,							/* 32-33 */
		SURGE								/* 34 */
	};
	int roll;

	for (roll = 1; roll <= 34; roll++) {
		afflicted(70);
		(void) round_from(roll);
		if (first_step() != expected[roll])
			printf("roll %d opened case %d, not %d\n", roll, first_step(),
				   expected[roll]);
		require(first_step() == expected[roll]);
	}

	ok;
}

/**
 * Each case runs on into the next one time in six, and that one into the next
 * one time in six again.
 *
 * Started on the experience drain, which every round from roll 10 opens, the
 * paralysis follows a sixth of the time and the drain of a statistic after it
 * a thirty-sixth.  Six thousand rounds put the first at 1000 (sd 28.9) and the
 * second at 167 (sd 12.7); each bound is five standard deviations out, and a
 * cascade cut, or one that never stopped, falls far outside both.
 */
static int test_each_case_runs_on_one_time_in_six(void *state) {
	static const int trials = 6000;
	int paralysed = 0, diminished = 0, i;

	for (i = 0; i < trials; i++) {
		afflicted(70);
		(void) round_from(10);
		require(first_step() == DRAIN);
		if (opened(PARALYSE)) paralysed++;
		if (opened(DIMINISH)) diminished++;
	}

	require(paralysed >= 855 && paralysed <= 1145);
	require(diminished >= 103 && diminished <= 230);

	ok;
}

/**
 * The three wrecking cases stand aside once the curse has summoned anything,
 * and fall straight through to the wall breaker.
 *
 * Zangband guards each with `if (!count)`: the earthquake, the portal and the
 * long teleport are for a curse that has not yet brought anything, and once
 * it has, rolling one of them is the same as rolling 34.
 */
static int test_the_wrecking_cases_stand_aside_once_something_came(void *state) {
	int roll, i;

	for (roll = 28; roll <= 33; roll++) {
		for (i = 0; i < 5; i++) {
			bool stop = false, summoned = true;

			afflicted(70);
			ancient_curse_round(player, roll, &stop, &summoned);
			require(first_step() == SURGE);
			require(!opened(QUAKE));
			require(!opened(PORTAL));
			require(!opened(WARP));
		}
	}

	ok;
}

/**
 * The greater demons come only below dungeon level 65, and when they come the
 * round ends there and the curse stops for the visitation.
 *
 * Above it the case does nothing but run on, a sixth of the time, into the
 * ruin of every statistic: 600 rounds put that at 100 (sd 9.1).
 */
static int test_the_greater_demons_come_only_deep(void *state) {
	int ruined = 0, came = 0, i;

	for (i = 0; i < 600; i++) {
		afflicted(30);
		require(!round_from(25));
		require(!opened(DEMONS));
		if (opened(RUIN)) ruined++;
	}
	require(ruined >= 55 && ruined <= 145);

	for (i = 0; i < 50; i++) {
		int before;

		afflicted(70);
		before = cave_monster_count(cave);
		require(round_from(25));
		require(first_step() == DEMONS);
		require(!opened(RUIN));
		if (cave_monster_count(cave) > before) came++;
	}
	require(came > 0);

	ok;
}

/**
 * Free action is a saving throw against a level 80 curse, not an immunity.
 *
 * With it and a saving throw of 200 the paralysis never takes.  With it and no
 * saving throw it always does, but for 1d3 turns, not 1d13.  Without it the
 * paralysis always takes, for up to 13.  Each paralysis stops the visitation,
 * and once stopped the case does nothing at all.
 *
 * At dungeon level 30, where the greater demons cannot come: a round from
 * the paralysis that ran on three times would reach them, and they stop the
 * curse too, one time in 216.
 */
static int test_free_action_is_a_save_not_an_immunity(void *state) {
	int longest = 0, i;

	for (i = 0; i < 200; i++) {
		afflicted(30);
		require(!player_of_has(player, OF_FREE_ACT));
		require(round_from(13));
		require(first_step() == PARALYSE);
		require(player->timed[TMD_PARALYZED] >= 1);
		require(player->timed[TMD_PARALYZED] <= 13);
		longest = MAX(longest, player->timed[TMD_PARALYZED]);
	}
	require(longest > 3);

	for (i = 0; i < 200; i++) {
		afflicted(30);
		of_on(player->state.flags, OF_FREE_ACT);
		player->state.skills[SKILL_SAVE] = 0;
		require(round_from(13));
		require(heard_n > 0 && streq(heard[0], opener[PARALYSE]));
		require(player->timed[TMD_PARALYZED] >= 1);
		require(player->timed[TMD_PARALYZED] <= 3);
	}

	for (i = 0; i < 200; i++) {
		afflicted(30);
		of_on(player->state.flags, OF_FREE_ACT);
		player->state.skills[SKILL_SAVE] = 200;
		require(!round_from(13));
		require(heard_n > 0 && streq(heard[0], shrug));
		require(!player->timed[TMD_PARALYZED]);
	}

	for (i = 0; i < 50; i++) {
		bool stop = true, summoned = false;

		afflicted(30);
		ancient_curse_round(player, 13, &stop, &summoned);
		require(stop);
		require(first_step() != PARALYSE);
		require(!player->timed[TMD_PARALYZED]);
	}

	ok;
}

/**
 * A sustain holds a statistic against the curse, as Zangband's do_dec_stat()
 * does; and the ruin at the bottom of the switch takes every one of them.
 */
static int test_sustains_hold_and_the_ruin_takes_everything(void *state) {
	static const int sustain[] = {
		OF_SUST_STR, OF_SUST_INT, OF_SUST_WIS, OF_SUST_DEX, OF_SUST_CON
	};
	int i, s;

	for (i = 0; i < 50; i++) {
		int before;

		afflicted(70);
		for (s = 0; s < (int) N_ELEMENTS(sustain); s++)
			of_on(player->state.flags, sustain[s]);
		before = stat_total();
		(void) round_from(21);
		require(first_step() == DIMINISH);
		require(stat_total() == before);
	}

	for (i = 0; i < 50; i++) {
		int before;

		afflicted(70);
		before = stat_total();
		(void) round_from(21);
		require(stat_total() < before);
	}

	for (i = 0; i < 20; i++) {
		afflicted(70);
		(void) round_from(26);
		require(first_step() == RUIN);
		for (s = 0; s < STAT_MAX; s++)
			require(player->stat_cur[s] < born_cur[s]);
	}

	ok;
}

/**
 * The curse comes back one time in three, unless it has stopped.
 *
 * Two thousand visitations open two or more cases about 767 times (sd 21.7)
 * when they start fresh, and about 231 (sd 14.3) when the curse is already
 * stopped and runs a single round, leaving only the cascade inside it.  500
 * is twelve standard deviations from each.  The figures come from simulating
 * the switch, the repeat and the stop, 400,000 visitations each way.
 */
static int test_the_curse_comes_back_unless_stopped(void *state) {
	static const int trials = 2000;
	int fresh = 0, stopped = 0, i;

	for (i = 0; i < trials; i++) {
		bool summoned = false;

		afflicted(70);
		(void) ancient_curse(player, false, &summoned);
		if (cases_opened() >= 2) fresh++;

		summoned = false;
		afflicted(70);
		require(ancient_curse(player, true, &summoned));
		if (cases_opened() >= 2) stopped++;
	}

	require(fresh >= 500);
	require(stopped < 500);

	ok;
}

/**
 * A path that runs on past its target stops at the edge of the level.
 *
 * The wilderness ends in open sea, which can be seen and shot across, and the
 * curse's wall breaker is a beam that goes on past its grid.  project_path()
 * used to keep the first grid past the edge before its own wall test stopped
 * it, and project() was handed a grid off the level; the first run of these
 * tests that reached the wall breaker died of it.  An arena ringed with the
 * sea, and paths every way to its edge.
 */
static int test_a_path_out_to_sea_stays_on_the_level(void *state) {
	static const struct loc targets[] = {
		{ 10, 5 }, { 0, 5 }, { 5, 10 }, { 5, 0 },	/* straight */
		{ 10, 10 }, { 0, 0 }, { 10, 0 }, { 0, 10 },	/* diagonal */
		{ 10, 7 }, { 7, 10 }, { 0, 3 }, { 3, 0 }	/* shallow, steep */
	};
	struct chunk *c = t_build_arena(11, 11);
	struct loc path[512];
	int t, x, y, n, i;

	for (y = 0; y < 11; y++) {
		for (x = 0; x < 11; x++) {
			if (x == 0 || y == 0 || x == 10 || y == 10)
				square_set_feat(c, loc(x, y), FEAT_WORLD_EDGE);
		}
	}

	for (t = 0; t < (int) N_ELEMENTS(targets); t++) {
		n = project_path(c, path, z_info->max_range, loc(5, 5), targets[t],
						 PROJECT_THRU);
		require(n > 0);
		for (i = 0; i < n; i++) require(square_in_bounds(c, path[i]));
	}

	cave_free(c);
	ok;
}

const char *suite_name = "player/ancient-curse";
struct test tests[] = {
	{ "a-path-out-to-sea-stays-on-the-level",
	  test_a_path_out_to_sea_stays_on_the_level },
	{ "every-roll-lands-on-its-case", test_every_roll_lands_on_its_case },
	{ "each-case-runs-on-one-time-in-six",
	  test_each_case_runs_on_one_time_in_six },
	{ "the-wrecking-cases-stand-aside-once-something-came",
	  test_the_wrecking_cases_stand_aside_once_something_came },
	{ "the-greater-demons-come-only-deep",
	  test_the_greater_demons_come_only_deep },
	{ "free-action-is-a-save-not-an-immunity",
	  test_free_action_is_a_save_not_an_immunity },
	{ "sustains-hold-and-the-ruin-takes-everything",
	  test_sustains_hold_and_the_ruin_takes_everything },
	{ "the-curse-comes-back-unless-stopped",
	  test_the_curse_comes_back_unless_stopped },
	{ NULL, NULL }
};
