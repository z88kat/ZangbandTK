/**
 * \file list-object-flags.h
 * \brief object flags for all objects
 *
 * Changing flag order will break savefiles. Flags
 * below start from 1 on line 17, so a flag's sequence number is its line
 * number minus 16.
 *
 * Each sustain flag (SUST_*) has a matching stat in src/list-stats.h,
 * which should be at the same index in that file as the sustain in this file.
 *
 * The second argument to OF is the label used in the debugging commands
 * object flag display.  At most the first five characters are used.
 *
 * Flag properties are defined in lib/gamedata/object_property.txt
 */
OF(SUST_STR, " sStr")
OF(SUST_INT, " sInt")
OF(SUST_WIS, " sWis")
OF(SUST_DEX, " sDex")
OF(SUST_CON, " sCon")
OF(PROT_FEAR, "pFear")
OF(PROT_BLIND, "pBlnd")
OF(PROT_CONF, "pConf")
OF(PROT_STUN, "pStun")
OF(SLOW_DIGEST, "S.Dig")
OF(FEATHER, "Feath")
OF(REGEN, "Regen")
OF(TELEPATHY, "  ESP")
OF(SEE_INVIS, "S.Inv")
OF(FREE_ACT, "FrAct")
OF(HOLD_LIFE, "HLife")
OF(IMPACT, "Impct")
OF(BLESSED, " Bless")
OF(BURNS_OUT, "BuOut")
OF(TAKES_FUEL, "TFuel")
OF(NO_FUEL, "NFuel")
OF(IMPAIR_HP, "ImpHP")
OF(IMPAIR_MANA, "ImpSP")
OF(AFRAID, " Fear")
OF(NO_TELEPORT, "NoTel")
OF(AGGRAVATE, "Aggrv")
OF(DRAIN_EXP, "DrExp")
OF(STICKY, "Stick")
OF(FRAGILE, "Fragl")
OF(LIGHT_2, "Lght2")
OF(LIGHT_3, "Lght3")
OF(DIG_1, " Dig1")
OF(DIG_2, " Dig2")
OF(DIG_3, " Dig3")
OF(EXPLODE, "Expld")
OF(TRAP_IMMUNE, "TrpIm")
OF(THROWING, "Throw")
OF(MULTIPLY_WEIGHT, "MulWg")
OF(VAMPIRIC, " Vamp")
OF(VORPAL, "Vorpl")
OF(CHAOTIC, "Chaos")
/*
 * ZangbandTK (CNT-09): the wearer's side of the monster flags above.  Appended
 * for the same reason -- object flags are written to the savefile as a bitfield
 * and an inserted one would shift every flag after it.
 */
OF(REFLECT, "Reflc")
OF(SH_FIRE, "ShFir")
OF(SH_ELEC, "ShElc")
/* ZangbandTK (CNT-09): more of the wearer's side.  Appended, as above. */
OF(GHOUL_TOUCH, "Ghoul")
OF(PASS_WALL, "PassWall")
OF(RETURN, "Retrn")
OF(LUCK_10, " Luck")
OF(EASY_ENCHANT, "EasEn")
/*
 * ZangbandTK (CNT-11): the three the object import needed.  Appended, as above.
 * STRANGE_LUCK is not a luck bonus -- see src/player-attack.c.
 */
OF(NO_MAGIC, "NoMag")
OF(STRANGE_LUCK, "WrdLk")
OF(PSI_CRIT, "PsiCr")
/* ZangbandTK (CNT-07): a Lord of the Courts takes an interest.  Appended. */
OF(PATRON, "Patrn")
/*
 * ZangbandTK (PLR-13): a mouth that ordinary food does not suit.  Appended.
 *
 * Zangband's TR_CANT_EAT, which a beak sets and which several of its undead
 * races carry.  The beak is the only holder here; the races that had it in
 * Zangband are not among the nine this game took.
 */
OF(CANT_EAT, "NoEat")

/*
 * ZangbandTK (DEC-79): a body with nothing in it to bleed.  Appended, and the
 * position is the point.
 *
 * `set_cut()` zeroes the value outright for a Golem, Skeleton, Spectre and a
 * Zombie above 11 (effects.c:2064), and 4.2 had the other four protections and
 * not this one.  It belongs beside PROT_STUN by meaning, and putting it there
 * would shift the bit index of every flag after it -- which object flags are
 * saved by (save.c:141 writes the raw bitfield), so every savefile in
 * existence would come back with its flags off by one.  The unit-test kinds
 * encode them positionally too and caught it first: `.flags = { 0, 0, 8, 0 }`
 * stopped meaning TAKES_FUEL.
 */
OF(PROT_CUT, "pCut")

/*
 * ZangbandTK (DEC-171): the Ranger's ways in the woods, Zangband's TR_WILD_SHOT
 * and TR_WILD_WALK.  Appended, as above.  A monster standing among trees takes
 * cover from fired missiles, and stepping into trees takes a tenth more energy;
 * each of these takes one away.  See make_ranged_shot() and move_player().
 */
OF(WILD_SHOT, "WShot")
OF(WILD_WALK, "WWalk")
OF(MAX, "")
