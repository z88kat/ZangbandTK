Objects
=======

ZangbandTK adds 88 object kinds, 51 artifacts and 17 ego types to Angband's,
along with three weapon properties Angband has no equivalent for.

Three new weapon properties
---------------------------

These are the mechanics most likely to change how you fight, and all three can
appear on artifacts or on ordinary ego items.

**Vampiric.** Drains life from living creatures to heal you, by the damage each
blow deals. A killing blow drains nothing, as in Zangband: the life has gone
with the monster, so it is the blows that don't kill that feed you. Undead and
other non-living creatures give you nothing. Found on artifacts and on the
``(Vampiric)`` ego.

**Vorpal.** One blow in six cuts far deeper than it should, doubling that blow's
damage. It multiplies the weapon's own contribution and leaves your damage
bonuses alone, so it favours a large weapon over a heavily enchanted small one.
Found on artifacts and on weapons ``of Sharpness``.

**Chaotic.** One blow in seven discharges an unpredictable effect into whatever
you hit: confusion, terror, slowing, stunning, or flinging the target out of
reach entirely. That last one is a drawback, and it's meant to be, since a
chaotic weapon that only ever helped you would not be chaotic. Found on artifacts
and on the ``(Chaotic)`` ego.

All three announce themselves in an item's description, so you'll know a weapon
has them once you have identified it.

New artifacts
-------------

The 51 imported artifacts include Zangband's chaos and Mythos artifacts, and the
regalia of Amber: Grayswandir, Corwin's blade, and Frakir, the strangling cord.

A few were built on base items Angband no longer has. Angband retired several
object kinds over the years, and where an artifact's original base was one of
them it has been rehoused on the nearest surviving equivalent. Grayswandir is a
cutlass here because Angband no longer has sabres. The artifact keeps its own
damage, weight and value.

New ego types
-------------

There are sixteen, including ``(Vampiric)``, ``(Chaotic)``, ``of Sharpness``,
``(Ghoul Touch)``, ``of Immolation``, and the Amber-flavoured
``(Trump Weapon)`` and ``(Pattern Weapon)``.

Ego items are where most players will meet Zangband's character. Artifacts are
rare, and a vampiric long sword is not.

New objects
-----------

There are eighty-eight of Zangband's own object kinds, which is most of what it
had that Angband does not: thirteen swords including the Diamond Edge and the
Psiblade, nine polearms, eight hafted weapons, eighteen pieces of armour from the
T-shirt to the feathered Hagaromo, and twenty-five rings and amulets. The
remaining fifteen are consumables: five potions, five scrolls, two rods, a wand,
a food and an arrow.

The jewellery is where the interesting things are. An Amulet of Anti-Magic stops
you casting at all, and an Amulet of Anti-Teleportation roots you where you
stand, which is a drawback until the day something tries to teleport you away. A
Ring of Lordly Protection is what its name suggests. An Amulet of Destruction is
not.

A Ring of Wizardry gives a caster more mana. The number on it is per level you
can cast at, so it is worth a little to a novice and a great deal to someone who
has been at it a while. The Ring of Fate has a section of its own, below.

Among the consumables, a Rod of Havoc picks one of twenty-five damage types and
throws it at whatever you aimed at, as a ball or occasionally as a beam, and is
never twice the same rod. A Scroll of Mundanity strips an item back to the plain
thing it was made as: no artifact, no ego, base dice, base armour, and the
identification forgotten with them. It is the only way to be rid of something
that will not come off, and it's indiscriminate. Nothing warns you what you're
about to lose. (A magical figurine keeps its monster, which is what it was made
as.)

Zangband renamed a good deal of what it inherited from Angband. Its Ring of Skill
is Angband's Ring of Accuracy, and its Scroll of Enchant Weapon Deadliness is
Enchant Weapon To-Dam, so importing those by name would have put two of each in
the game under two names. They are compared by the slot they occupy instead of by
what they're called, so the ten renamed ones are recognised as things Angband
already has.

The Ring of Fate
----------------

It sounds like a lucky charm, and it isn't, quite. It sharpens every critical
hit in the game by half again, including the ones landed on you. And roughly one
monster in thirteen generated while you wear it comes from deeper than the level
should produce, sometimes forty levels deeper.

So it is a good ring for a character who kills things quickly and a very bad one
for a character who doesn't, and it will eventually introduce you to something
you were not ready for. Zangband's own source comments the third of its four
effects with "Luck isn't always good for you...", which is the whole item in six
words.

The Scroll of Artifact Creation
-------------------------------

Read one, choose a weapon or a piece of armour, and it becomes an artifact. You
are asked what to call it. Whatever you type goes in single quotes, so typing
*Glimmerward* over a leather shield makes the Leather Shield 'Glimmerward', and
Escape lets the game choose a name. A name another artifact already has is refused, and you're
asked again.

How good it is depends on you. The scroll makes the artifact you'd expect to
find at twice your character level: at level 10 you get something like the
artifacts of that type found around dungeon level 20, and at level 50 anything
in their whole range. It builds on the item as it was, so a sword with good
dice and enchantment comes out stronger than a plain one. The powers it adds
are the ones this game's random artifacts are made from: modifiers,
resistances, slays and brands, and sometimes an activation. Like every
artifact, it can't be damaged by acid, lightning, fire or cold. One in thirteen
comes out cursed, which is the scroll's own warning that artifacts sometimes
have drawbacks as well as benefits.

You know everything about it at once. Every rune on it is learned, so you'll
recognise those runes on anything else from then on, and your history gets a
line that begins "Made" where a found artifact's begins "Found".

It won't change an ego item or an artifact, which are already powerful items,
or dragon armour, which is already magical, and the scroll is used up all the
same. Diggers, ammunition, lights, rings and amulets aren't offered. Read over
a stack, it enchants one and destroys the rest.

The scroll is found from dungeon level 100 and is worth 300,000 gold. A game
has room for 256 artifacts made this way.

The Ancient and Foul Curse
--------------------------

Some equipment has the Curse of Topi Ylinen, and you'll know it: the item
describes itself as ancient and foul. Every weapon of Morgul carries it, and so
does the Terror Mask, unless you're a Warrior.

Roughly once every hundred turns, a cursed item stirs and a misfortune befalls
you. Usually it's one of these: the monsters around you woken and hastened,
something summoned, experience drained, paralysis, a statistic lost, or your
memory torn away. Now and then it's worse. The ground shakes; a portal opens to
a plane of raw mana, destroys everything for twenty grids and burns you; you're
thrown a long way and something terrible is summoned where you land; or the
walls around you break apart. At the bottom of the list is the loss of every
statistic you have, and deeper than dungeon level 65 there are greater demons.

Each misfortune has a chance of *falling through* to the next, and the next
after that, so a woken monster can escalate into a summoning, into paralysis,
into total amnesia, in a single visitation. When it finishes, there's a
one-in-three chance it begins again. The earthquake, the portal and the long
throw only come before anything has been summoned; once something has, the
curse passes over them. Paralysis ends the visitation, and so do the demons.

Free action does not make you immune to the paralysis. It gives you a saving
throw against the curse as if it were a level 80 monster, which is a hard one
to make, and shortens the paralysis to a few turns if you fail. Sustains do
work: a sustained statistic is safe from it.

The Terror Mask knows who has found it. A Warrior hates magic and is glad of a
helm that stops it, so for a Warrior the mask gains an extra ability and a high
resistance. For anyone else it comes heavily cursed, with aggravation and the
Ancient and Foul Curse, and the ordinary Scroll of Remove Curse is too weak to
lift any of it.

Cursed equipment is only worth carrying if what it gives you makes up for all
this, and often it does.

The evil rune
-------------

From dungeon level 20 down, one of the strange runes on the floor is an evil
rune. Step on it and you get a saving throw, less the dungeon level. Make it
and the rune stays where it is, where you can now see it. Fail and there's a
flash of shimmering light, and something you're wearing may be cursed: the
deeper you are the likelier that is, and on an artifact a tenth as often the
curse is a heavy one. Then, if the dungeon level beats a roll of 1d100, the
Ancient and Foul Curse falls on you, sometimes more than once. If it doesn't,
the rune may blast your weapon or your armour instead. Either way the rune is
used up. At level 20 it's a nuisance; at level 90 it can end a game.

Activations
-----------

Zangband scripted its artifact activations in a scripting language ZangbandTK
doesn't have, so each one uses the nearest Angband activation instead. An
artifact that threw a fireball still throws a fireball, with the same recharge
time, but the effect is Angband's version and won't behave exactly like
Zangband's.

The lotus
---------

There's a mushroom that takes your memory. It looks like every other mushroom
you haven't identified, some colour and a comma on the floor, and eating it says
only that you feel a little dizzy. Five turns later you forget everything you
know:

- the map of the level you are standing on;
- the world map, and every town and dungeon mouth you had found on it;
- everything you had learned about every monster;
- what every flavoured thing is, so your potions go back to being coloured
  liquids and have to be drunk to find out what they are;
- and every spell you had learned, which must be studied again from the book.

It takes nothing you cannot get back: no experience, no levels, no items. But
none of it comes back quickly, so the price of eating a strange mushroom is
measured in hours of play. A consumable that could end a run outright is one
nobody eats twice.

One thing survives: you always know where home is. The village you started in
stays on the map, along with the country immediately around it, so there's
always one place you can name and one direction worth walking. The reason is
the magetower, which only carries you to places you've found. A character who
had forgotten every place including their own would have a blank map, no travel
and nothing to aim at.

That's also where the idea comes from. The first of Zelazny's Amber novels opens
on a man who has lost his memory and knows only that there is a place called
Amber, and that he is of it.

Something that took your memory the moment you swallowed it would be an ordinary
bad mushroom. The five turns are long enough to work out what you've done, and
not long enough to do anything about it.

Map fragments
-------------

Finding out what's in the wilderness by walking across it is slow, and it's
dangerous. A **map fragment** is a torn piece of somebody's map of the world.
Read one and the nearest town or dungeon mouth you haven't found goes onto your
world map, along with ten blocks of country around it in every direction: the
road that leads in, the river in the way, the mountains you'd rather walk round.
The message says which way it lies from where you're standing, which matters,
because it's usually somewhere you haven't been near.

You read it like a scroll, so you need light and your eyesight, and fire burns
it. But anyone can tell a map is a map, so there's nothing to identify. It's a
Map Fragment from the moment you pick it up.

Read several in a row and the map opens outwards from you, nearest place first.
That's the order the inn's true dreams find places in, and for the same reason:
a map of somewhere three days' walk away is a plan. One fragment can turn up two
places if they're close together. Once every place is found, a fragment shows
the nearest country you haven't seen instead. If you've seen the whole world,
it has nothing to show, and you keep it.

Like a dream, it shows you a place and doesn't take you there. A town goes on
the map, but the magetower won't carry you to it until you've walked in. A
dungeon mouth goes onto the mages' list straight away, since they only need you
to have seen one.

Every general store keeps them, at 750 gold each. That's dear on purpose. The
world is meant to be walked, and a character who could buy a stack of maps
early would skip it. They also turn up in the dungeon from about level 5.

Eight more from Zangband
------------------------

**Returning.** A thrown weapon comes back to your hand, nineteen throws in
twenty. The twentieth is what keeps it a weapon you can lose.

**Luck.** Improves your saving throw. Zangband wrote this as a flat value, which
made a lucky novice better at shrugging things off than an unlucky veteran. Here
it's the bonus the name promises.

**A ghoul's touch.** What you strike falls asleep, but only if you strike it
bare-handed. Gloves of this kind are for someone who fights with their hands,
and putting a weapon in them turns the property off entirely.

**Easily enchanted.** Takes twice as many enchantment attempts, and an artifact
so made does not get its usual chance to resist being enchanted at all.

**Weird luck.** The Ring of Fate's property, described above, with both its
edges and a third thing besides. Once in about seven levels gained, something in
the Courts of Chaos notices you and hands down a reward. It won't be a Lord of
your own, and one that was never yours is gentler than one that is: it takes a
passing interest in you, and has no claim on you.

**Magic-powered criticals.** A weapon that spends your mana to land critical
hits, and to make the ones it lands worse (one to three points each time). The
Psiblade has it. With an empty mana pool it does nothing at all, so it's only a
warrior's weapon in the hands of a warrior who casts.

**An anti-magic shell.** You cannot cast. There's no reduced chance or higher
cost: the spell just doesn't happen. Studying and browsing still work, so you
can keep learning spells you are unable to use.

**A chaos patron.** The ``(Chaotic)`` ego has it. A Lord of the Courts takes an
interest in whoever holds it, and every level you gain from then on brings a
reward from the same ladder a Chaos-Warrior climbs, from the generous down to
the actively hostile. Wearing one is not the same as being sworn to one, and the
difference runs the way you wouldn't guess: a Lord with no claim on you is
*less* likely to reach for the bottom of the ladder. It's only glancing over,
and the borrowed reward is a smaller thing in both directions.

Two for the woods
-----------------

Trees slow you down a little and hide what stands in them. A step into trees
takes a tenth more energy than a step across open ground. A monster standing in
trees is harder to hit with anything you fire from a launcher: it gets a fifth
of its armour class again, plus five. Thrown objects and melee blows ignore the
trees, and monsters push through them at full pace, as they did in Zangband.

**Shooting through trees** (``WILD_SHOT``) takes the cover away, so a monster
in a wood is as easy to shoot as one in the open. Launchers ``of Hunting`` have
it.

**Walking through trees** (``WILD_WALK``) takes the slowness away. Boots ``of
the Wild`` have it, and it's all they have.

A Ranger has both: shooting through trees from the start, and walking through
them from level 10. On an item you learn either one the first time it does
something, so you'll find out what a pair of boots is for when you step into a
wood. Zangband's ``WILD_WALK`` also spared you the climb over a mountain and
the poison of a swamp, but here a mountainside is a wall and a swamp poisons
nobody, so that half of it has nothing to do.

Not yet implemented
-------------------

One Zangband object property is left off every item: passing through walls.
A Spectre walks through walls, and so does anyone in wraith form (see
:doc:`mutations`), but no item grants it, because wall-walking you can put on
takes the dungeon away as an obstacle. Zangband's one item with it, the cloak
'Soulless One', comes without it and works in every other respect.

Fifteen of Zangband's object kinds had to wait for something else in the
game, and all fifteen are in. The Scroll of Artifact Creation waited for
somewhere to keep an artifact made during play (see above). The Wand of Rockets waited for a rocket element until the Chaos realm
settled that a rocket is shards: it fires a ball of shards for 250, the same
rocket as the *Magic Rocket* spell, and shard resistance is the defence against
it. The Wand of Tame Monster needed pets, and has them (:doc:`pets`). The
Potion of New Life strips every mutation you carry (:doc:`mutations`) and, as
Zangband's did, rolls your hit points again. The Magical Figurine needed an
object that could name a monster: *a Magical Figurine of a cave spider*, thrown,
breaks and leaves the cave spider behind as your pet (:doc:`pets`).

The other ten are statues, which needed the same thing and then a reason. A
statue is a monster rendered in a material (*a Golden Statue of Smeagol*; any
monster at all, uniques included), and it does nothing. It is treasure, worth
what its material is worth, from 75 gold for wood to 10,000 for mithril, and
it's heavy: twenty pounds for the wooden one and fifty for the rest. Statues are
found from level 9 down, never stack, and no monster will pick one up. The
**Statue Store**, which Zangband's great cities had and this game turned away
while it had no statues to sell, buys and sells them, and the general store and
the black market will take one too (:doc:`towns`).

The Scroll of Rumour is dropped for good. Zangband's 647 rumours are in the
archive, and Angband already has the machinery to hold a list like it, so the
mechanism was never the obstacle. But a good many of the lines name things this
game doesn't have or contradict what it does, and a scroll whose whole purpose
is to tell you something true is the wrong place for text that isn't. Sorting
the true from the false is 647 judgements for one flavour scroll, and it is not
worth them.
