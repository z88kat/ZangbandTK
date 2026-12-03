/**
 * \file list-effects.h
 * \brief List of effects
 *
 * name: effect code
 * aim: does the effect require aiming?
 * info: info label for spells
 * args: how many arguments the description takes
 * info flags: flags for object description
 * description: text of description
 * menu_name: format string for menu name; use an empty string if there's no
 * plan to use it from a menu
 */
/* name 							aim		info		args	info flags		description	menu_name */
EFFECT(RANDOM,						false,	NULL,		0,		EFINFO_NONE,	"randomly ",	"")
EFFECT(DAMAGE,						false,	"hurt",		1,		EFINFO_DICE,	"does %s damage to the player",	"")
EFFECT(HEAL_HP,						false,	"heal",		2,		EFINFO_HEAL,	"heals %s hitpoints%s",	"heal self")
EFFECT(MON_HEAL_HP,					false,	NULL,		0,		EFINFO_NONE,	"heals monster hitpoints",	"")
EFFECT(MON_HEAL_KIN,				false,	NULL,		0,		EFINFO_NONE,	"heals fellow monster hitpoints",	"")
EFFECT(NOURISH,						false,	NULL,		3,		EFINFO_FOOD,	"%s for %s turns (%s percent)",	"%s %s")
EFFECT(CRUNCH,						false,	NULL,		0,		EFINFO_NONE,	"crunches",	"")
EFFECT(CURE,						false,	NULL,		1,		EFINFO_CURE,	"cures %s",	"cure %s")
EFFECT(TIMED_SET,					false,	NULL,		2,		EFINFO_TIMED,	"administers %s for %s turns",	"administer %s")
EFFECT(TIMED_INC,					false,	"dur",		2,		EFINFO_TIMED,	"extends %s for %s turns",	"extend %s")
EFFECT(TIMED_INC_NO_RES,			false,	"dur",		2,		EFINFO_TIMED,	"extends %s for %s turns (unresistable)",	"extend %s")
EFFECT(MON_TIMED_INC,				false,	NULL,		2,		EFINFO_TIMED,	"increases monster %s by %s turns",	"")
EFFECT(TIMED_DEC,					false,	NULL,		2,		EFINFO_TIMED,	"reduces length of %s by %s turns",	"reduce %s")
EFFECT(GLYPH,						false,	NULL,		1,		EFINFO_NONE,	"inscribes a glyph beneath you",	"inscribe a glyph")
EFFECT(WEB,							false,	NULL,		0,		EFINFO_NONE,	"creates a web",	"create a web")
EFFECT(RESTORE_STAT,				false,	NULL,		1,		EFINFO_STAT,	"restores your %s",	"restore %s")
EFFECT(DRAIN_STAT,					false,	NULL,		1,		EFINFO_STAT,	"reduces your %s",	"")
EFFECT(LOSE_RANDOM_STAT,			false,	NULL,		1,		EFINFO_STAT,	"reduces a stat other than %s",	"")
EFFECT(GAIN_STAT,					false,	NULL,		1,		EFINFO_STAT,	"increases your %s",	"")
EFFECT(RESTORE_EXP,					false,	NULL,		0,		EFINFO_NONE,	"restores your experience",	"restore experience")
EFFECT(GAIN_EXP,					false,	NULL,		1,		EFINFO_CONST,	"grants %d experience points",	"")
EFFECT(LOSE_EXP,					false,	NULL,		1,		EFINFO_CONST,	"drains %d experience points",	"")
EFFECT(DRAIN_LIGHT,					false,	NULL,		0,		EFINFO_NONE,	"drains your light source",	"")
EFFECT(DRAIN_MANA,					false,	NULL,		0,		EFINFO_NONE,	"drains some mana",	"")
EFFECT(RESTORE_MANA,				false,	NULL,		0,		EFINFO_NONE,	"restores some mana",	"restore some mana")
EFFECT(REMOVE_CURSE,				false,	NULL,		1,		EFINFO_DICE,	"attempts power %s removal of a single curse on an object",	"remove curse")
EFFECT(RECALL,						false,	NULL,		0,		EFINFO_NONE,	"returns you from the dungeon or takes you to the dungeon after a short delay",	"recall")
EFFECT(DEEP_DESCENT,				false,	NULL,		0,		EFINFO_NONE,	"teleports you up to five dungeon levels lower than the lowest point you have reached so far", "descend to the depths")
EFFECT(ALTER_REALITY,				false,	NULL,		0,		EFINFO_NONE,	"creates a new dungeon level",	"alter reality")
EFFECT(MAP_AREA,					false,	NULL,		0,		EFINFO_NONE,	"maps the area around you",	"map surroundings")
EFFECT(READ_MINDS,					false,	NULL,		0,		EFINFO_NONE,	"maps the area around recently detected monsters",	"read minds")
EFFECT(DETECT_TRAPS,				false,	NULL,		0,		EFINFO_NONE,	"detects traps nearby",	"detect traps")
EFFECT(DETECT_DOORS,				false,	NULL,		0,		EFINFO_NONE,	"detects doors nearby",	"detect doors")
EFFECT(DETECT_STAIRS,				false,	NULL,		0,		EFINFO_NONE,	"detects stairs nearby",	"detect stairs")
EFFECT(DETECT_ORE,					false,	NULL,		0,		EFINFO_NONE,	"detects veins nearby",	"detect veins")
EFFECT(SENSE_GOLD,					false,	NULL,		0,		EFINFO_NONE,	"senses gold nearby",	"sense gold")
EFFECT(DETECT_GOLD,					false,	NULL,		0,		EFINFO_NONE,	"detects gold nearby",	"detect gold")
EFFECT(SENSE_OBJECTS,				false,	NULL,		0,		EFINFO_NONE,	"senses objects nearby",	"sense objects")
EFFECT(DETECT_OBJECTS,				false,	NULL,		0,		EFINFO_NONE,	"detects objects nearby",	"detect objects")
EFFECT(DETECT_LIVING_MONSTERS,		false,	NULL,		0,		EFINFO_NONE,	"detects living creatures nearby",	"detect living")
EFFECT(DETECT_VISIBLE_MONSTERS,		false,	NULL,		0,		EFINFO_NONE,	"detects visible creatures nearby",	"detect visible")
EFFECT(DETECT_INVISIBLE_MONSTERS,	false,	NULL,		0,		EFINFO_NONE,	"detects invisible creatures nearby",	"detect invisible")
EFFECT(DETECT_FEARFUL_MONSTERS,		false,	NULL,		0,		EFINFO_NONE,	"detects creatures nearby which are susceptible to fear",	"detect fearful")
EFFECT(IDENTIFY,					false,	NULL,		0,		EFINFO_NONE,	"identifies a single unknown rune on a selected item",	"identify")
EFFECT(DETECT_EVIL,					false,	NULL,		0,		EFINFO_NONE,	"detects evil creatures nearby",	"detect evil")
EFFECT(DETECT_SOUL,					false,	NULL,		0,		EFINFO_NONE,	"detects creatures with a spirit nearby",	"detect souls")
EFFECT(CREATE_STAIRS,				false,	NULL,		0,		EFINFO_NONE,	"creates a staircase beneath your feet",	"create stairs")
EFFECT(DISENCHANT,					false,	NULL,		0,		EFINFO_NONE,	"disenchants one of your wielded items",	"disenchant item")
EFFECT(ENCHANT,						false,	NULL,		0,		EFINFO_NONE,	"attempts to magically enhance an item",	"enchant item")
EFFECT(RECHARGE,					false,	"power",	0,		EFINFO_NONE,	"tries to recharge a wand or staff, destroying the wand or staff on failure",	"recharge")
EFFECT(PROJECT_LOS,					false,	"power",	1,		EFINFO_SEEN,	"%s which are in line of sight",	"%s in line of sight")
EFFECT(PROJECT_LOS_AWARE,			false,	"power",	1,		EFINFO_SEEN,	"%s which are in line of sight",	"%s in line of sight")
EFFECT(ACQUIRE,						false,	NULL,		0,		EFINFO_NONE,	"creates good items nearby",	"create good items")
EFFECT(WAKE,						false,	NULL,		0,		EFINFO_NONE,	"awakens all nearby sleeping monsters",	"awaken all")
EFFECT(SUMMON,						false,	NULL,		1,		EFINFO_SUMM,	"summons %s at the current dungeon level",	"summon %s")
EFFECT(SUMMON_PET,					false,	NULL,		1,		EFINFO_SUMM,	"summons %s to serve you",	"summon %s")
EFFECT(BANISH,						false,	NULL,		0,		EFINFO_NONE,	"removes all of a given creature type from the level",	"banish")
EFFECT(MASS_BANISH,					false,	NULL,		0,		EFINFO_NONE,	"removes all nearby creatures",	"banish all")
EFFECT(PROBE,						false,	NULL,		0,		EFINFO_NONE,	"gives you information on the health and abilities of monsters you can see",	"probe")
EFFECT(TELEPORT,					false,	"range",	2,		EFINFO_TELE,	"teleports %s randomly %s",	"teleport %s %s")
EFFECT(TELEPORT_TO,					false,	NULL,		0,		EFINFO_NONE,	"teleports toward a target",	"teleport to target")
EFFECT(TELEPORT_LEVEL,				false,	NULL,		0,		EFINFO_NONE,	"teleports you one level up or down",	"teleport level")
EFFECT(RUBBLE,						false,	NULL,		0,		EFINFO_NONE,	"causes rubble to fall around you",	"")
EFFECT(GRANITE,						false,	NULL,
0,		EFINFO_NONE,	"causes a granite wall to fall behind you",		"")
EFFECT(DESTRUCTION,					false,	NULL,		1,		EFINFO_QUAKE,	"destroys an area around you in the shape of a circle radius %d, and blinds you for 1d10+10 turns",	"destroy area")
EFFECT(EARTHQUAKE,					false,	NULL,		1,		EFINFO_QUAKE,	"causes an earthquake around you of radius %d",	"cause earthquake")
EFFECT(LIGHT_LEVEL,					false,	NULL,		0,		EFINFO_NONE,	"completely lights up and magically maps the level",	"light level")
EFFECT(DARKEN_LEVEL,				false,	NULL,		0,		EFINFO_NONE,	"completely darkens up and magically maps the level",	"darken level")
EFFECT(LIGHT_AREA,					false,	NULL,		0,		EFINFO_NONE,	"lights up the surrounding area",	"light area")
EFFECT(DARKEN_AREA,					false,	NULL,		0,		EFINFO_NONE,	"darkens the surrounding area",	"darken area")
EFFECT(SPOT,						false,	"dam",		4,		EFINFO_SPOT,	"creates a ball of %s with radius %d, centred on and hitting the player, with full intensity to radius %d, dealing %s damage at the centre",	"engulf with %s")
EFFECT(SPHERE,						false,	"dam",		4,		EFINFO_SPOT,	"creates a ball of %s with radius %d, centred on the player, with full intensity to radius %d, dealing %s damage at the centre",	"project %s")
EFFECT(BALL,						true,	"dam",		3,		EFINFO_BALL,	"fires a ball of %s with radius %d, dealing %s damage at the centre",	"fire a ball of %s")
EFFECT(BREATH,						true,	NULL,		3,		EFINFO_BREATH,	"breathes a cone of %s with width %d degrees, dealing %s damage at the source",	"breathe a cone of %s")
EFFECT(ARC,							true,	"dam",		3,		EFINFO_BREATH,	"produces a cone of %s with width %d degrees, dealing %s damage at the source",	"produce a cone of %s")
EFFECT(SHORT_BEAM,					true,	"dam",		3,		EFINFO_SHORT,	"produces a beam of %s with length %d, dealing %s damage",	"produce a beam of %s")
EFFECT(LASH,						true,	NULL,		2,		EFINFO_LASH,	"fires a beam of %s length %d, dealing damage determined by blows",	"lash with %s")
EFFECT(SWARM,						true,	"dam",		3,		EFINFO_BALL,	"fires a series of %s balls of radius %d, dealing %s damage at the centre of each",	"fire a swarm of %s balls")
EFFECT(STRIKE,						true,	"dam",		3,		EFINFO_BALL,	"creates a ball of %s with radius %d, dealing %s damage at the centre",	"strike with %s")
EFFECT(STAR,						false,	"dam",		2,		EFINFO_BOLTD,	"fires a line of %s in all directions, each dealing %s damage",	"fire a line of %s in all directions")
EFFECT(STAR_BALL,					false,	"dam",		3,		EFINFO_BALL,	"fires balls of %s with radius %d in all directions, dealing %s damage at the centre of each",	"fire balls of %s in all directions")
EFFECT(BOLT,						true,	"dam",		2,		EFINFO_BOLTD,	"casts a bolt of %s dealing %s damage",	"cast a bolt of %s")
EFFECT(BEAM,						true,	"dam",		2,		EFINFO_BOLTD,	"casts a beam of %s dealing %s damage",	"cast a beam of %s")
EFFECT(BOLT_OR_BEAM,				true,	"dam",		2,		EFINFO_BOLTD,	"casts a bolt or beam of %s dealing %s damage",	"cast a bolt or beam of %s")
EFFECT(LINE,						true,	"dam",		2,		EFINFO_BOLTD,	"creates a line of %s dealing %s damage",	"create a line of %s")
EFFECT(ALTER,						true,	NULL,		1,		EFINFO_BOLT,	"creates a line which %s",	"create a line which %s")
EFFECT(BOLT_STATUS,					true,	NULL,		1,		EFINFO_BOLT,	"casts a bolt which %s",	"cast a bolt which %s")
EFFECT(BOLT_STATUS_DAM,				true,	"dam",		2,		EFINFO_BOLTD,	"casts a bolt which %s, dealing %s damage",	"cast a bolt which %s")
EFFECT(BOLT_AWARE,					true,	NULL,		1,		EFINFO_BOLT,	"creates a bolt which %s",	"create a bolt which %s")
EFFECT(TOUCH,						false,	NULL,		1,		EFINFO_TOUCH,	"%s on all adjacent squares",	"%s all adjacent")
EFFECT(TOUCH_AWARE,					false,	NULL,		1,		EFINFO_TOUCH,	"%s on all adjacent squares",	"%s all adjacent")
EFFECT(CURSE_ARMOR,					false,	NULL,		0,		EFINFO_NONE,	"curses your worn armor",	"curse armor")
EFFECT(CURSE_WEAPON,				false,	NULL,		0,		EFINFO_NONE,	"curses your wielded melee weapon",	"curse weapon")
EFFECT(BRAND_WEAPON,				false,	NULL,		0,		EFINFO_NONE,	"brands your wielded melee weapon",	"brand weapon")
EFFECT(BRAND_AMMO,					false,	NULL,		0,		EFINFO_NONE,	"brands a stack of ammunition",	"brand ammunition")
EFFECT(BRAND_BOLTS,					false,	NULL,		0,		EFINFO_NONE,	"brands bolts with fire, in an unbalanced fashion",	"brand bolts")
EFFECT(CREATE_FOOD,					false,	NULL,		0,		EFINFO_NONE,	"conjures a ration of food at your feet",	"create food")
EFFECT(CREATE_ARROWS,				false,	NULL,		0,		EFINFO_NONE,	"uses a staff to create a stack of arrows",	"use staff for arrows")
EFFECT(TAP_DEVICE,					false,	NULL,		0,		EFINFO_NONE,	"drains magical energy from a staff or wand",	"tap device")
EFFECT(TAP_UNLIFE,					false,	"dam",		1,		EFINFO_DICE,	"drains %s mana from the closest undead monster, damaging it",	"tap unlife")
EFFECT(SHAPECHANGE,					false,	NULL,		0,		EFINFO_NONE,	"changes the player's shape",	"change shape")
EFFECT(CURSE,						true,	"dam",		0,		EFINFO_NONE,	"damages a monster directly",	"curse")
EFFECT(COMMAND,						true,	NULL,		0,		EFINFO_NONE,	"takes control of a monster",	"command")
EFFECT(JUMP_AND_BITE,				false,	NULL,		0,		EFINFO_NONE,	"jumps the player to the closest living monster and bites it",	"jump and bite")
EFFECT(MOVE_ATTACK,					true,	"blows",	1,		EFINFO_DICE,	"moves the player up to 4 spaces and executes up to %d melee blows",	"move and attack")
EFFECT(SINGLE_COMBAT,				true,	NULL,		0,		EFINFO_NONE,	"engages a monster in single combat",	"engage in single combat")
EFFECT(MELEE_BLOWS,					true,	"blows",	1,		EFINFO_DICE,	"strikes %d blows against an adjacent monster",	"pummel")
EFFECT(SWEEP,						false,	"blows",	1,		EFINFO_DICE,	"strikes %d blows against all adjacent monsters",	"sweep")
EFFECT(BIZARRE,						true,	NULL,		0,		EFINFO_NONE,	"does bizarre things",	"do bizarre things")
EFFECT(WONDER,						true,	NULL,		0,		EFINFO_NONE,	"creates random and unpredictable effects",	"create random effects")
EFFECT(SELECT,						false,	NULL,		0,		EFINFO_NONE,	"selects one of ",	"")
EFFECT(SET_VALUE,					false,	NULL,		0,		EFINFO_NONE,	"",					"")
EFFECT(CLEAR_VALUE,					false,	NULL,		0,		EFINFO_NONE,	"",					"")
EFFECT(SCRAMBLE_STATS,					false,  NULL,		0,		EFINFO_NONE,	"", 					"")
EFFECT(UNSCRAMBLE_STATS,				false,	NULL,		0,		EFINFO_NONE,	"",					"")
EFFECT(ANCIENT_CURSE,					false,	NULL,		0,		EFINFO_NONE,	"invokes the Ancient and Foul Curse",	"")
EFFECT(MUNDANE,						true,	NULL,		0,		EFINFO_NONE,	"strips an item back to what it was made as",	"")
/*
 * ZangbandTK (PLR-14, PLR-34): the mutation paths, as effects rather than as
 * code, so a patron reward, a potion, a chaos breath and the Chaos Tower can
 * all reach them from data.  Appended -- effects are not written to savefiles
 * by index, but the list is read in order elsewhere and appending is cheapest.
 */
EFFECT(GAIN_MUTATION,					false,	NULL,		0,		EFINFO_NONE,	"changes you, and not always for the better",	"mutate")
EFFECT(LOSE_MUTATION,					false,	NULL,		1,		EFINFO_MUTATION,	"takes away %s",	"lose a mutation")
EFFECT(POLY_SELF,					false,	NULL,		0,		EFINFO_NONE,	"rewrites what chaos has made of you",	"polymorph self")
/*
 * ZangbandTK (DEC-52): an object turned into a third of its worth in gold.
 *
 * Built once for three consumers rather than for whichever arrived first --
 * the Midas touch mutation, Sorcery's Alchemy, and a random-artifact
 * activation -- which is why it takes no parameters: all three call Zangband's
 * `alchemy()` with nothing.
 */
EFFECT(ALCHEMY,						false,	NULL,		0,		EFINFO_NONE,	"turns an object into a third of its worth in gold",	"turn to gold")
/*
 * ZangbandTK (PLR-16, CNT-10): an object pulled to the caster's feet.
 *
 * Aimed, and built once for three consumers rather than for whichever arrived
 * first: the telekinesis mutation, Sorcery's Telekinesis, and the Trump realm's
 * own version. They differ in exactly two ways, so both are parameters -- the
 * weight it can lift comes from the dice, and `other` is 1 when the caster must
 * be able to see what they are taking. Trump and the mutation require sight;
 * Sorcery does not, which is what makes Sorcery's the better spell.
 */
/*
 * ZangbandTK (PLR-16): trade places with a monster.
 *
 * `teleport_swap()` in Zangband ([spells2.c:3129]) is the mutation's whole
 * content: TELEPORT_TO brings a monster to you and leaves you where you are,
 * which puts two things in one square. The exchange is the mechanic or there
 * is nothing. 4.2's `monster_swap()` already does the hard half and already
 * handles the player being one of the two, so this is the aiming and the
 * refusals around it.
 */
EFFECT(SWAP_POS,					true,	NULL,		0,		EFINFO_NONE,	"exchanges you with a monster you can see",	"swap position")

/*
 * ZangbandTK (PLR-16): stop everything on the level from breeding.
 *
 * Zangband adds MAX_REPRO to the level's breeder count, which pushes it past
 * the ceiling that `mon-move.c` checks before a breeder may multiply. 4.2 keeps
 * the same counter and the same check, so the same addition has the same
 * effect: breeding stops until enough breeders have died to bring the count
 * back under the ceiling. It is not permanent and Zangband's is not either.
 */
EFFECT(STERILIZE,					false,	NULL,		0,		EFINFO_NONE,	"stops everything on the level from breeding",	"sterilize")

EFFECT(FETCH,						true,	"weight",	1,		EFINFO_DICE,	"pulls an object weighing up to %s to your feet",	"fetch an object")

/*
 * ZangbandTK: choose the level word of recall brings you back to in this
 * dungeon -- Trump's Reset Recall ([cmd5.c:1980]).  Somewhere from the
 * dungeon's first level to the deepest recall would take you, written to the
 * dungeon's own record, which is what recall back down reads (WLD-14).
 */
EFFECT(RESET_RECALL,				false,	NULL,		0,		EFINFO_NONE,	"lets you choose the level word of recall brings you back to in this dungeon",	"reset recall")

/*
 * ZangbandTK: five workings Zangband's realms have and 4.2's effects did not.
 * IDENTIFY_FULLY is identify_fully() in rune terms -- every rune on one object
 * where IDENTIFY learns one -- for Sorcery's Identify True, Life's Holy Vision,
 * Nature's Stone Tell and Trump's Trump Lore.  SELF_KNOWLEDGE is
 * self_knowledge(), which read the true properties of everything worn: every
 * rune on the equipment.  BLESS_WEAPON is Life's Bless Weapon, which sets the
 * blessed flag 4.2 already rewards priests for; REFUEL_LIGHT is Arcane's
 * Phlogiston; RUSTPROOF is Nature's Protect from Corrosion.
 */
EFFECT(IDENTIFY_FULLY,				false,	NULL,		0,		EFINFO_NONE,	"identifies every unknown rune on a selected item",	"identify fully")
EFFECT(SELF_KNOWLEDGE,				false,	NULL,		0,		EFINFO_NONE,	"teaches you every rune on the equipment you are wearing",	"know yourself")
EFFECT(BLESS_WEAPON,				false,	NULL,		0,		EFINFO_NONE,	"blesses a melee weapon, driving out any curse that is not permanent",	"bless weapon")
EFFECT(REFUEL_LIGHT,				false,	NULL,		0,		EFINFO_NONE,	"adds half a full load of fuel to the light you are holding",	"refuel light")
EFFECT(RUSTPROOF,					false,	NULL,		0,		EFINFO_NONE,	"protects a piece of armour from acid for good",	"rustproof armour")

/*
 * ZangbandTK: Death's Omnicide -- MASS_BANISH with no radius, each creature
 * costing a little health and paying back a point of mana (DEC-140).
 */
EFFECT(OMNICIDE,					false,	NULL,		0,		EFINFO_NONE,	"removes every creature on the level but the uniques, each costing you a little health and giving you a point of mana",	"omnicide")

/*
 * ZangbandTK: Trump's Shuffle -- one card from a deck of twenty-one, on
 * Zangband's unequal bands, the value being the draw (DEC-141).
 */
EFFECT(SHUFFLE,						false,	NULL,		0,		EFINFO_NONE,	"draws a card from the Trump deck: now and then a good one, more often a bad one",	"shuffle")

/*
 * ZangbandTK: five mutations' workings (DEC-142).  SENSE_DANGER is the
 * WARNING mutation, SP_TO_HP and HP_TO_SP are the two that trade one pool for
 * the other, REPORT_MAGICS is Weigh Magic, and THROW is the LAUNCHER power: a
 * throw with the might of a launcher.
 */
EFFECT(SENSE_DANGER,				false,	NULL,		0,		EFINFO_NONE,	"tells you how dangerous the creatures on this level are, taken together",	"sense danger")
EFFECT(SP_TO_HP,					false,	NULL,		0,		EFINFO_NONE,	"heals your wounds with your spell points",	"")
EFFECT(HP_TO_SP,					false,	NULL,		0,		EFINFO_NONE,	"restores your spell points from your hit points",	"")
EFFECT(REPORT_MAGICS,				false,	NULL,		0,		EFINFO_NONE,	"tells you how long each magic upon you will last",	"weigh magic")
EFFECT(THROW,						false,	NULL,		1,		EFINFO_DICE,	"throws an object as hard as a launcher of might %s",	"throw")
/*
 * ZangbandTK: what a Lord of the Courts of Chaos does to a servant, ported from
 * Zangband's gain_level_reward() (DEC-167). ONE_IN is a control effect like
 * RANDOM: it runs the effect after it one time in its dice and skips it
 * otherwise, which is how Zangband's WRATH curses a weapon and armour each on
 * an even chance. HI_SUMMON is activate_hi_summon(), RUIN_STATS is a dec_stat()
 * on every stat, POLY_WOUNDS is do_poly_wounds() and CHAOS_BLADE is the
 * patron's weapon.
 */
EFFECT(ONE_IN,						false,	NULL,		0,		EFINFO_NONE,	"sometimes ",	"")
EFFECT(HI_SUMMON,					false,	NULL,		0,		EFINFO_NONE,	"calls up a horde of dangerous monsters around you",	"")
EFFECT(RUIN_STATS,					false,	NULL,		0,		EFINFO_NONE,	"drains every one of your stats",	"")
EFFECT(POLY_WOUNDS,					false,	NULL,		0,		EFINFO_NONE,	"turns your wounds into lesser ones, healing you, though one time in five it opens a new one",	"")
EFFECT(CHAOS_BLADE,					false,	NULL,		0,		EFINFO_NONE,	"conjures a (Chaotic) sword sized to your level",	"")
/*
 * ZangbandTK: Zangband's do_cmd_rerate(), which its potion of New Life and its
 * Judgement card both call (DEC-168).
 */
EFFECT(RERATE_HP,					false,	NULL,		0,		EFINFO_NONE,	"gambles your hit points on a fresh roll",	"")
/*
 * ZangbandTK: Zangband's artifact_scroll(), for its Scroll of Artifact
 * Creation (DEC-170).
 */
EFFECT(CREATE_ARTIFACT,				false,	NULL,		0,		EFINFO_NONE,	"turns an ordinary weapon or piece of armour into an artifact",	"")
/*
 * ZangbandTK: Zangband's curse_equipment() and evil_trap(), for the evil rune
 * and a dying Amberite's blood curse (DEC-172).
 */
EFFECT(CURSE_EQUIPMENT,				false,	NULL,		0,		EFINFO_NONE,	"may curse a piece of your equipment",	"")
EFFECT(EVIL_TRAP,					false,	NULL,		0,		EFINFO_NONE,	"curses your equipment, and deep in the dungeon calls down the Ancient and Foul Curse",	"")
/*
 * ZangbandTK: the map fragment.  Puts the nearest town or way down you have
 * not found on the world map, with the country around it.
 */
EFFECT(MAP_WORLD,					false,	NULL,		0,		EFINFO_NONE,	"shows you the nearest town or way down you have not found, and the country around it",	"map the world")
