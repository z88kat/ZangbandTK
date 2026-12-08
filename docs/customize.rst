====================
Customising the game
====================

ZangbandTK allows you to change various aspects of the game to suit your tastes.  These include:

* Options - which let you change interface or gameplay behaviour
* :ref:`Ignoring items <ignoring>` and :ref:`inscribing items <inscribing>` to change how the game treats them
* `Showing extra info in subwindows`_
* `Keymaps`_ - a way to assign commonly-used actions to specific keys
* `Visuals`_ - allowing you to change the appearance of in-game entities like objects and monsters
* `Colours`_ - allowing you to make a given color brighter, darker, or even completely different
* :ref:`Interface details <interface-details>` - depending on which interface to the game you use, these give you control over the font, window placement, and graphical tile set

Except for the options, which are linked to the save file, and interface
details, that are handled by the front end rather than the core of the game,
you can save your preferences for these into files, which are called
`user pref files`.  For the options, customize those using the ``=`` command
while playing.


.. _user-pref-files:

User Pref Files
===============

User pref files are ZangbandTK's way of saving and loading certain settings.
They can store:

* Altered visual appearances for game entities
* Inscriptions to automatically apply to items
* Keymaps
* Altered colours
* Subwindow settings
* Colours for different types of messages
* What audio files to play for different types of messages

They are simple text files with an easy to modify format, and the game has
a set of pre-existing pref files in the ``lib/customize/`` folder. It's
recommended you don't modify these.

Several options menu (``=``) items allow you to load existing user pref files,
create new user pref files, or save to a user pref file.

Where to find them
~~~~~~~~~~~~~~~~~~

On macOS, you can find them in your user directory, in ``Documents/ZangbandTK/``.

On Linux, they will be stored in ``~/.angband/ZangbandTK``.

On Windows you can find them in ``lib/user/``.

How do they get loaded?
~~~~~~~~~~~~~~~~~~~~~~~

When the game starts up, after you have loaded or created a character, some user
pref files are loaded automatically. These are the ones mentioned above in the
``lib/customize/`` folder, namely ``pref.prf`` followed by ``font.prf``.  If you
have graphics turned on, then the game will also load some settings from
``lib/tiles/``.

After these are complete, the game will try to load (in order):

* ``window.prf`` - loaded for all characters
* ``user.prf`` - also loaded for all characters, and the usual place to put
  your own settings
* *name*.prf - where *name* is your character's name, so something like
  ``Balin.prf``.  If no file of that name exists, the game looks for one named
  after the savefile instead

.. note::

   There are no per-race or per-class pref files.  Zangband loaded
   ``Dwarf.prf`` and ``Paladin.prf`` alongside the character's own file, but
   Angband 4.2 doesn't, so a ``Mage.prf`` sitting in your user directory will
   never be read.

   What replaced them is better, because it works inside a file that *is*
   loaded.  A pref file can have conditional lines, so you can put everything
   in ``user.prf`` and fence off the parts that should only apply sometimes::

       ?:[EQU $CLASS Mage]
       keymap-act:maa
       keymap-input:0:[F1]
       ?:1

   ``?:`` takes an expression in brackets and switches the rest of the file on
   or off; ``?:1`` switches it back on again.  The variables are ``$CLASS``,
   ``$RACE``, ``$SEX`` (``Male`` or ``Female``, the same as the character's
   portrait) and ``$SYS`` (the front end in use: ``x11``, ``sdl2``, ``win``
   and so on), and the operators are ``EQU``, ``IOR``, ``AND`` and ``NOT``, so
   ``?:[IOR [EQU $SYS xaw] [EQU $SYS x11]]`` is how the shipped ``font.prf``
   picks an X11 font.  The game's own files in ``lib/customize/`` are the
   worked examples.

You may also enter single user pref commands directly, using the special "Enter a
user pref command" command, activated by pressing ``"``.

You may have to use the redraw command (``^r``) after changing certain of the
aspects of the game to allow ZangbandTK to adapt to your changes.

.. _ignoring:

Ignoring items
==============

ZangbandTK allows you to ignore specific items that you don't want to see anymore. These items are marked 'ignored' and any similar items are hidden from view. The easiest way to ignore an item is with the ``k`` (or ``^d``) command; the object is dropped and then hidden from view.  When ignoring an object, you will be given a choice of ignoring just that object, or all objects like it in some way. If you accidentally ignore an item or find yourself in a situation where you want to see if a previously ignored item is available nearby, one way to handle that is to turn off ignoring for all items with the ``K`` (or ``O``) command, go to the item you want, unignore it with the ``k`` (or ``^d``) command, and then turn on ignoring again with the ``K`` (or ``O``) command. When ignoring has been turned off for all items, you will see ``Unignoring`` in the status line at the bottom of the screen.

The entire ignoring system can also be accessed from the options menu (``=``) by choosing ``i`` for ``Item ignoring setup``.  This allows ignore settings for non-wearable items, and quality and ego ignore settings (described below) for wearable items, to be viewed or changed.

In the Tcl/Tk front end the same setup is the Ignoring page of the Options window (Other ▸ Preferences ▸ Options). Quality sets how good each kind of gear has to be for you to keep it, Ego items lists the egos you've seen, and each group under those lists its kinds: by name, and by look for the ones you haven't identified. A change takes effect as soon as you make it. An item's own menu, in the Choice pane or the Items window, has Ignore as a submenu of the choices ``k`` would give you.

There is a quality setting for each wearable item type. Ignoring a wearable item will prompt you with a question about whether you wish to ignore all of that type of item with a certain quality setting, or of an ego type, or both.

The quality settings are:

bad
  The weapon/armor has negative AC, to-hit or to-dam.

average
  The weapon/armor has no pluses no minuses.  It is non-magical.

good
  The weapon/armor has positive AC, to-hit or to-dam. However it does not
  have any special abilities, brands, slays, stat-boosts, resistances

non-artifact
  This setting only leaves artifacts unignored.


.. _inscribing:

Inscribing items
================

Inscriptions are notes you can mark on objects using the ``{`` command.  You can use this to give the game commands about the object, which are listed below. You can also set up the game to automatically inscribe certain items whenever you find them, using the object knowledge screens, accessed using ``~``.

In the Tcl/Tk front end, choose an object or a rune in the Knowledge window and type the inscription under Inscribe When Found; what you're carrying is inscribed straight away. File ▸ Save Inscriptions writes them to ``user.prf``, which every character reads, as ``Save autoinscriptions to pref file`` on the options menu does. Only the kinds you've identified are saved there.

Inscribing an item with '!!':
	This will alert you when the item has finished recharging.

Inscribing an item with '=g':
	This marks an item as 'always pick up'.  This is sometimes useful for
	picking up ammunition after a shootout.  If there is a number
	immediately after the 'g', then the amount picked up automatically
	will be limited.  If you have inscribed a spellbook with '=g4' and have
	four or more copies in your pack, you will not automatically pick up
	any more copies when you have the 'pickup if in inventory' option
	enabled.  If you have three copies in your pack with that inscription
	and happen to find a pile of two copies, you'll automatically pick up
	one so there is four in the pack.

Inscribing an item with ``!`` followed by a command letter or ``*``:
	This means "ask me before using this item".  '!w' means 'ask me before
	wielding', '!d' means 'ask me before dropping', and so on.  If you
	inscribe an item with '!*' then the game will confirm any use of an
	item.

	Say you inscribed your potion of Speed with '!q'.  This would prompt
	you when you try to drink it to see if you really mean to.  Multiple
	'!q' inscriptions will prompt multiple times.

	Similarly, using !v!k!d makes it very hard for you to accidentally
	throw, ignore or put down the item it is inscribed on.

	Some adventurers inscribe their Scrolls of Word of Recall with '!r'
	so they don't accidentally return to the dungeon too soon.

Inscribing an item with ``@``, followed by a command letter, followed by 0-9:
	Normally when you select an item from your inventory you must enter the
	letter that corresponds to the item. Since the order of your inventory
	changes as items get added and removed, this can get annoying.  You
	can instead assign certain items numbers when using a command so that
	wherever they are in your backpack, you can use the same keypresses.
	If you have multiple items inscribed with the same thing, the game will
	use the first one.

	For example, if you inscribe a staff of Cure Light Wounds with '\@u1',
	you can refer to it by pressing 1 when ``u``\sing it.  You could also
	inscribe a wand of Wonder with '\@a1', and when using ``a``\, 1 would
	select that wand.

	Spellcasters should inscribe their books, so that if they lose them they
	do not cast the wrong spell.  If you are mage and the beginner's
	spellbook is the first in your inventory, casting 'maa' will cast magic
	missile. But if you lose your spellbook, casting 'maa' will cast the
	first spell in whatever new book is in the top of your inventory. This
	can be a waste in the best case scenario and exceedingly dangerous in
	the worst! By inscribing your spellbooks with '\@m1', '\@m2', etc., if
	you lose your first spellbook and attempt to cast magic missile by
	using 'm1a', you cannot accidentally select the wrong spellbook.

	The '\@v' plus number inscription has the side effect of placing the
	item in the quiver if the item is good for throwing and the quiver has
	room.  So, inscribing a spear with '\@v0' will attempt to put the
	spear in the quiver's first slot.  Ammunition automatically goes into
	the quiver when there is room, but you can inscribe it with '\@f' (for
	the original keyset; use '\@t' for the roguelike keyset) plus the
	desired slot number, 0 to 9, if you want a different ordering of
	items in the quiver than what the game does on its own.  If
	inscriptions assign more than one stack to the same quiver slot, the
	inscribed stack that has been in the inventory the longest will be
        placed in the slot.

Inscribing an item with ``^``, followed by a command letter:
	When you wear an item inscribed with ``^``, the game prompts you before
	doing that action.  You might inscribe '^>' on an item if you want to
	be reminded to take it off before going down stairs.  If the item is in
	your backpack then the game won't prompt you.

	Like with ``!``, you can use ``*`` for the command letter if you want to
	game to prompt you every turn whatever you're doing.  This can get
	very annoying!


.. _showing-extra-info-in-subwindows:

Showing extra info in subwindows
================================

In addition to the main window, you can create additional windows that have
secondary information on them.  You can access the subwindow menu by using
``=`` then ``w``, where you can choose what to display in which window.  The
front end you use may provide a way to directly configure the subwindows
without using that subwindow menu.  For front ends that do not provide that,
you may have to use the front end's controls to make the subwindow visible
after you have made changes in the subwindow menu.  Look at the
:ref:`Interface details section <interface-details>` to see if it describes
the front end you use and how that front end handles subwindows.

There are a variety of subwindow choices and you should experiment to see which ones are the most useful for you.


.. _keymaps:

Keymaps
=======

You can set up keymaps in ZangbandTK, which allow you to map a single keypress, the trigger, to a series of keypresses, the action.  For example you might map the key F1 to "maa" (the keypresses to cast "Magic Missile" as a spellcaster).  This can speed up access to commonly-used features.  To bypass a keymap that's been assigned to a key, press ``\`` before pressing the key.

In the Tcl/Tk front end, Other ▸ Preferences ▸ Keymaps opens a window that draws
your keyboard, with what each key types on the layout you use, coloured by what
it does: one of your keymaps, one of the game's own, a command, or nothing.
Hold Shift or Control to see those keys, and point at a key to read what it
does.  Press a key, or click it, to choose it; then pick a command from the
list, or press Record and type the keys the keymap should send, and click Bind.
Remove takes your keymap off the key again.  The function keys and the keypad
can be bound like any other; the keypad already walks, as the game's own
keymaps have it, and runs with Shift.  F1 opens this manual from the main
window until you bind it, and then it is yours.  There is nothing to save: every
change is written at once to ``user.prf`` in your user folder, which every
character loads, in the same form the options menu below uses, so a keymap
made in either front end works in the other.

To set up keymaps, go to the options menu (``=``) and select "Edit keymaps" (``e``).  There, you can check if a key triggers a keymap:  select "Query a keymap" (``c``) and then press the key to check.  You can also remove an existing keymap:  select "Remove a keymap" (``e``) and then press the key that trigger the keymap to be removed.  To add a new keymap (or overwrite an existing one), select "Create a keymap" (``d``), it will then prompt you for the key that triggers the keymap.  After pressing the trigger key, you'll be prompted for the keymap's action, the series of keypresses that'll be generated when the trigger key is pressed.  If you make a mistake while entering the keypresses for the action, press ``Control-u`` to erase the keypresses already entered for the action.  Once you've finished entering the keypresses for the action, press ``=`` to end the sequence; you'll then be prompted for whether to keep the newly entered keymap.

Within the action for a keymap, it is frequently useful to temporarily suppress -more- prompts since they can swallow keypresses from the keymap.  To disable those prompts from within the action, include ``(``.  To reenable the prompts, include ``)``.  So, a typical action where -more- prompts could happen would look like this: ``(`` your keypresses here ``)``.

The keypresses in the action will be interpreted relative to the keyset you are currently using (original or roguelike).  The game will remember what keyset was in effect when the keymap was created.  So if you change keysets, the keymaps which were only defined for the other keyset won't be visible.  You can have two keymaps, one for the original keyset and another for the roguelike keyset, bound to the same trigger.

Keymaps are not recursive.  If you have F1 as the trigger for a keymap, including F1 as a keypress in the action for that or another keymap won't invoke that keymap.

Any changes you make to keymaps from the options menu only last as long as the game is running.  To have them affect future sessions, save the keymaps to a file.  There's an option to do that from the menu for editing keymaps.  See `User Pref Files`_ for how the name of the file affects whether the file is loaded when the game reloads your character.

Note that the game accounts for the modifier keys (Shift, Control, Alt, Meta) that are pressed along with a key.  On most platforms, the game also distinguishes between the keys on the numeric keypad that have equivalents on the main keyboard.  When a keypress is displayed or saved to the preference file, the modifiers, if any, for the keypress are displayed by code letters (S for Shift, ^ for Control, A for Alt, M for Meta, and K for the numeric keypad) within curly braces prior to the keypress.  There are two exceptions to that:  if Control is the only modifier it will displayed as ^ before the keypress without any curly braces and if Shift is the only modifier it will often be folded into the keypress itself.  For example::

	{^S}& = Control-Shift-&
	{AK}0 = Alt-0 from the numeric keypad
	^d    = Control-d
	A     = Shift-a

Special keys, like F1, F2, or Tab, are all written within square brackets [].
For example::

	^[F1]     = Control-F1
	{^S}[Tab] = Control-Shift-Tab

Special keys include [Escape].

You may find it easier to edit the preference files directly to change a keymap.  Keymaps are written in pref files as::

	keymap-act:<action>
	keymap-input:<type>:<trigger>

The action must always come first,  ```<type>``` means 'keyset type', which is either 0 for the original keyset or 1 for the roguelike keyset.  For example::

	keymap-act:maa
	keymap-input:0:[F1]

An action can have more than one trigger bound to it by having more than
one keymap-input line after it and before the next keymap-act line.  One
reason to do that would be to have the keymap work with either keyset.  For
example::

	keymap-act:maa
	keymap-input:0:[F1]
	keymap-input:1:[F1]

ZangbandTK uses a few built-in keymaps.  These are for the movement keys (they are mapped to ``;`` plus the number, e.g. ``5`` -> ``;5``), amongst others.  You can see the full list in pref.prf, but they shouldn't impact you in any way.

A keymap's action can include multiple commands.  For instance, a priest who has inscribed the first spellbook with '@m1' could have a keymap with the action
of 'm1dm1f' to cast Bless and Heroism.  Such keymaps can abort early without completing the remaining commands if:

* The player is :ref:`disturbed <disturb-player>` before the next command in the keymap.
* (new since 4.2.5-460-... in Vanilla) The next key to be processed in the keymap does not correspond to a command.  Note that if the next key is a space, ESCAPE, or the alert key (ASCII 7), those correspond to the NULL command:  do nothing, successfully, without requiring any input.
* (new since 4.2.5-460-... in Vanilla) The next command has a prerequisite that is not met.  For instance, firing a missile requires an equipped launcher and using a scroll requires being able to read (not blind, not confused, not subject to amnesia, and the current grid is seen).
* (new since 4.2.5-460-... in Vanilla) A scan of the equipped items found an inscription requiring a confirmation (either '^*' to confirm for any action or '^' followed by the next command's key) and that confirmation was denied.

Since 4.2.5-455-... in Vanilla, if the first key in a keymap's action is ESCAPE, the keymap's trigger can break out of a prompt for a direction, a target, an object, a spell, a curse, or an effect.  It will not break out of a prompt for a string (for instance when inscribing an object or adding a note) or prompts for a key (for instance, yes/no prompts, the symbol for monsters to banish, the symbol to identify with ``/``, or the key specified for ``^`` to pass along with the control modifier).  The rest of the keymap's action will not be used after breaking out of the prompt.  As an example, a mage has F1 as the trigger for the action '[ESCAPE]m1a'.  If the game is prompting for a direction, that mage can press F1 to break out of the prompt, but the Magic Missile spell will not be cast.  The mage would have to press F1 again, for the spell to be cast.

Colours
=======

The "Interact with colors" options submenu (``=``, then ``c``) allows you to change how different colours are displayed.  Depending on what kind of computer you have, this may or may not have any effect.

In the Tcl/Tk front end, the Display page of the Options window has ready-made
palettes as well, among them one made for colour-blind players; see `Tcl/Tk`_.

The interface is quite clunky.  You can move through the colours using ``n`` for 'next colour' and ``N`` for 'previous colour'.  Then upper and lower case ``r``, ``g`` and ``b`` will let you tweak the color.  You can then save the results to user pref file.


Visuals
=======

You can change how various in-game entities are displayed using the visuals editor.  This editor is part of the knowledge menus (``~``).  When you are looking at a particular entity - for example, a monster - if you can edit its visuals, that will be mentioned in the prompt at the bottom of the screen.

If you are in graphics mode, you will be able to select a new tile for the entity.  If you are not, you will only be able to change its colours.

Once you have made edits, you can save them from the options menu (``=``).  Press ``v`` for 'save visuals' and choose what you want to save.

.. _interface-details:

Interface details
=================

Some aspects of how the game is presented, notably the font, window placement
and graphical tile set, are controlled by the front end, rather than the core
of the game itself.  Each front end has its own mechanism for setting those
details and recording them between game sessions.  Below are brief descriptions
for what you can configure with the standard `Windows`_, `X11`_, `SDL2`_ and
`Mac`_ front ends, and with the `Tcl/Tk`_ one.

Windows
~~~~~~~

With the Windows front end, the game, by default, displays several of the
the subwindows and uses David Gervais's graphical tiles to display the map.
You can close a subwindow with the standard close control on the window's
upper right corner.  Closing the main window with the standard control causes
the game to save its current state and then exit.  You can reopen or also
close a subwindow via the "Visibility" menu, the first entry in the "Window"
menu for the main window.  To move a window, use the standard procedure:
position the mouse pointer on the window's title bar and then click and drag
the mouse to change the window's position.  Click and drag on the edges or
corners of a window to change its size.  To select the font for a window, use
the "Font" menu, the second entry in the "Window" menu for the main window.

The "Term Options" entry in the "Window" menu for the main window is a shortcut
to access the core game's method for selecting the contents of the subwindows.
You can read more about that in `Showing extra info in subwindows`_.  The
"Reset Layout" will rearrange the windows to conform with the current size and
will have a similar result to what you would get from restarting the Windows
interface without a preset configuration.

The "Bizarre Display" entry in the "Window" menu allows to toggle on or off
an alternate text display algorithm for each window.  That was added for
compatibility with Windows Vista and later.  The default setting, on, should
likely be used, unless text display is garbled on your system and the off
setting allows text to be displayed properly.

The "Increase Tile Width" and "Decrease Tile Width" options in the "Window",
let you increment or decrement, by one pixel, the width of the columns in a
window.  The "Increase Tile Height" and "Decrease Tile Height" options are
similar but work with the height of the rows.  For the primary window, you
could use the "Term 0 Font Tile Size" entry as an alternative to those to set
the width of the columns and height of the rows to certain combinations or to
match the width and height of the font, which is the default.  When the
"Enable Nice Graphics" option is on (it's in the "Options" menu for the main
window), the "Increase Tile Width", "Decrease Tile Width",
"Increase Tile Height", "Decrease Tile Height", and "Term 0 Font Tile Size"
entries will have no effect since the column width and row height are set
automatically when that option is on.

To change whether graphical tiles are used, use the "Graphics" menu, the first
entry in the "Options" menu for the main window.  The "None" option in the
"Graphics" menu will disable graphical tiles and use text for the map.  The
next section section in that menu allows you to select one of the graphical
tile sets.  Turning on the "Enable Nice Graphics" option in the "Graphics"
menu is a shortcut for automatically setting sizes to get a reasonable-looking
result.  When that is turned on or is already on and the tile set is changed,
the width of the columns ("tile width"), height of the rows ("tile height")
and the number of rows and columns used to display a tile (the
"Tile Multiplier") will be adjusted to work well with the current font size and
the native size of the graphical tiles.  You can manually adjust the number of
rows and columns used for displaying a tile with the "Tile Multiplier" entry
in the "Graphics" menu.  Since typical fonts are often twice as tall as wide,
multipliers where the first value, for the width, is twice the second, often
x work better with the tiles that are natively square (the original ones,
Adam Bolt's, both of David Gervais's, Neon and the 1982 set).
Nomad's tiles are 8 x 16 and so usually work best with multipliers that use the
same value for both dimensions.

When you leave the game, the current settings for the Windows interface are
saved as ``angband.INI`` in the directory that holds the executable.  Those
settings will be automatically reloaded the next time you start the Windows
interface.

X11
~~~

With the X11 front end, the number of windows opened is set by the '-n' option
on the command line, i.e. running ``./angband -mx11 -- -n4`` will open the
main window and subwindows one through three if the executable is in the
current working directory.  To control the font, placement, and size used for
each of the windows, set environment variables before running ZangbandTK.  Those
environment variables for window 'z' where 'z' is an integer between 0 (the
main window) and 7 are:

* ANGBAND_X11_FONT_z holds the name of the font to use for the window
* ANGBAND_X11_AT_X_z holds the horizontal coordinate (zero is leftmost) for the upper left corner of the window
* ANGBAND_X11_AT_Y_z holds the vertical coordinate (zero is topmost) for the upper left corner of the window
* ANGBAND_X11_COLS_z holds the number of columns to display in the window
* ANGBAND_X11_ROWS_z holds the number of rows to display in the window

SDL2
~~~~

With the SDL2 front end, the application has one window that contains the
main window and any of the subwindows.  Unused portions of the application
window are black.

The first time you start it, the game opens in a window just big enough for
the main window and the menu bar.  After that it opens the way you left it.

The application window has a menu bar along the top.  The "Menu"
entry at the left end of the menu bar has the main menu for controlling
aspects of the SDL2 interface.

Next to "Menu", are a series of one letter labels that act as toggles for the
terminal windows shown in the application window.  Click on one to toggle it
between on (drawn with a filled rectangle next to it) and off (drawn with an
empty rectangle next to it).  It is not possible to toggle off the main window
shown in the primary application window.

A subwindow you open goes beside the main window, and the application window
grows to make room if it isn't fullscreen, as far as the screen allows.  Until
you change it, subwindow 1 shows messages, 2 your inventory, 3 the monsters you
can see, 4 the items you can see, 5 monster and object recall, 6 the overhead
map and 7 a compact summary of your character.

At the end of the menu bar are two toggle buttons labeled "Move" and "Size".
When the rectangle next to "Move" is empty, the positions of the subwindows
are fixed in place.  Clicking "Move" in that state will turn it on, turn off
"Size", disable input to the game's core, and cause clicks and drags within the
displayed to change the positions of those windows.  Clicking "Move" when it is
on will turn it off and restore passing input to the game's core.  When the
rectangle next to "Size" is empty, the size of the subwindows are fixed.
Clicking "Size" in that state will turn it on, turn off "Move", disable input
to the game's core, and cause clicks and drags withing the displayed windows
to change the sizes for those subwindows.  Clicking "Size" when it is on will
turn it off and restore passing input to the game's core.

Within "Menu", the first entries control properties for each of the displayed
terminal windows within that application window.  For the main window, you
can set the font, graphical tile set, whether the window is shown with borders
or not, and whether or not the window will be shown on top of the other windows.
For subwindows, you can set the font, the purpose (which is a shortcut for
enabling the subwindow content as described in
`Showing extra info in subwindows`_), the opaqueness ("alpha") of the window,
whether the window is shown with borders or not, and whether or not the window
will be shown on top of the other windows.

Below the entries for the contained terminal windows, is an entry,
"Fullscreen" for toggling fullscreen mode for that application window.  That
entry will display a filled rectangle at the end of the entry when fullscreen
mode is on and an empty rectangle when fullscreen mode is off.

In the primary application window which contains the main window, there is an
entry, "Send Keypad Modifier", after that for whether key strokes from the
numeric keypad will be sent to the game with the keypad modifier set.  That
entry will have an empty rectangle at the end  when the modifier is not sent
and a filled rectangle when the modifier is sent.  Sending the modifier allows
some predefined keymaps to work, for instance shift with 8 from the numeric
keypad to run north, at the cost of compatibility issues with some keyboard
layouts that differ from the standard English keyboard layout for which normal
keys have equivalents on the numeric keypad.
https://github.com/angband/angband/issues/4522 has an example of the
problems that can be avoided by not sending the keypad modifier.

Below "Send Keypad Modifier" in the primary application window's "Menu" is
"Menu Shortcuts...".  That allows you to set a keystroke to transfer control
to the menu bar.  By default, no such keystroke is defined.  That avoids
potential conflicts with any keymaps you may have.  While in the menus,
keystrokes can be used for navigation.  The in-game horizontal and vertical
movement keys will work to move between controls as will Tab (to go to the
"next" control) and Shift-Tab (to go to the previous control).  Enter will
activate a menu item if it can be activated.  Trying to descend further into
the menus with the in-game movement keys will also activate if a menu item if
it is as deep as you can go.

The final three entries in "Menu" are "About" for displaying an information
dialog about the game, "SDL Details" for displaying an information dialog
with diagnostic details about SDL2, and "Quit" to save the game and exit.

When you leave the game, the current settings for the SDL interface are saved
as ``sdl2init.txt`` in the same directory as is used for preference files, see
`User Pref Files`_ for details.  Those settings will be automatically reloaded
the next time you start the SDL2 interface.

Mac
~~~

With the Mac-specific front end, you can use Apple's standard mechanisms to
control window placement:  click and drag on a window's title bar to move it,
click and drag on a window's edge or corner to change the window's dimensions,
and click the red button at the top left corner of a subwindow to close it.
To reopen a subwindow that you closed, use the Window menu from the Mac's
menu bar while the game is the active application and select the entry near the
bottom of that menu that corresponds to the subwindow you want to see.  For a
subwindow's entry to be enabled in the Window menu, that subwindow must be
configured to display at least one category of information:  see
`Showing extra info in subwindows`_ for details.

To change the font for a window, click on the window's title bar and select
"Edit Font" from the Settings menu in the Mac's menu bar.  That will open a
dialog which displays the family, typeface and size for the current font.
Changing the selection for any of those will change the font in the window.

Whether the game's map is displayed as text or as graphical tiles can be set
by selecting Settings from the Mac's menu bar while the game is the active
application and then choosing from one of the entries in the Graphics option.
Choosing "Classic ASCII" will display the map as text.  Any of the other options
will use some form of graphical tiles to display the map.  If you wish to
adjust how graphical tiles are scaled to match up with the currently selected
font in the main window, use the 'Tile Size' menu in the Settings menu.  The
100% entry in the 'Tile Size' menu will cause a tile to be displayed as
close as possible to its native resolution.  The 200% entry will cause a
tile to be displayed as close as possible to twice the tile's native width and
height.

When you leave the game, the current Mac-specific settings are saved and will
be automatically reloaded when you restart.  The settings are stored in
``Library/Preferences/org.zangbandtk.zangbandtk.plist`` within your user
directory.
If you suspect those settings have been corrupted in some way or would like to
start again from the default settings, quit the game if it is running, open a
Terminal window (i.e. select 'Go->Utilities->Terminal' from the Finder's
menus), and, in that Terminal window, run this::

	defaults delete org.zangbandtk.zangbandtk

to clear the contents of the preferences file and any cached preferences that
may be retained in memory.

Tcl/Tk
~~~~~~

The Tcl/Tk front end, ``ZangbandTK.app``, keeps the map and its panes in one
window.  Drag the dividers between the panes to change their sizes.  Where you
leave them, and the size of the window, are kept for the next session in
``tk-settings.txt``, though not where the window sits on the screen.  F1 in any
window opens this manual where it covers that window; from the main window,
that's Playing the Game.

On a Mac, ⌘S saves the game from any window, as File ▸ Save does, and ⌘W
closes the window in front, as its close button would: Close in most windows,
Leave in a shop or a building.  ⌘W does nothing in the main window, since
closing that one saves and quits; ⌘Q is there for quitting.  No other Command
key reaches the game, so ⌘D won't drop anything.

Point at the map and the line under it says what's there, in the look
command's words: *You see a Kobold (unhurt, asleep)*, *You recall a granite
wall*.  Over a monster or an item, the Recall pane shows what you know about
it, as it does when you look at it with ``l``.  Pointing takes no time, and
tells you nothing ``l`` wouldn't.  The line stays empty while the game is
waiting for you to answer something else, and while you run or rest.

Click on the map and you take one step towards the click.  The map is cut into
eight slices around you, one for each point of the compass, and a click
anywhere in the north-east slice is a step north-east, however far out it is.
Hold the button down and you keep walking, a step at a time, towards wherever
the pointer is, until you let go.  You go along a wall you know about rather
than into it, wait at ``-more-`` until you've read it, and stop by yourself
only if a step costs you more than 15 per cent of your hit points; let go and
press again to walk on.  Shift-click runs that way.  Double-click a square to
walk there.  The first click takes its step as usual, and the game finds the
rest of the way, through squares you haven't seen yet if it must.  The walk stops if a
monster comes into view or stands in the way, and a click stops it, as it stops
a run or a rest.  When there's no way to the square, the line under the map
reads *You know of no way there.*  A click at ``-more-`` shows the next message.  The option *Allow
mouse clicks to move the player*, on the Interface page of the Options window,
turns all of this off.

How the window draws is set on the Display page of the Options window
(Other ▸ Preferences ▸ Options, or Preferences in the application menu):

* **Tile set** chooses the graphical tiles, or None to draw the map in letters.
* **Tile size** draws the map's tiles Small, Medium or Large.  The overhead map
  uses the same size, so its tiles grow too, and so does the isometric view:
  Medium draws it twice as large and Large three times, every pixel of it.
  The ASCII view is the exception, since its size is its font's.
* **Map view** draws the map flat, as it always has been, or isometrically:
  every square a diamond, walls standing up off the floor, and your character
  in the middle, or near it, by the *Center map continuously* option.  There
  are four styles of it.  Ink is black on cream, the way
  the old rulebooks were printed.  Blue is the blue of the old printed
  adventure maps.  Colour is a dungeon in colour: stone walls and flagstone
  floors on black, roads of yellow brick, and each shop's door in the shop's
  own colour.  ASCII stands the letter map itself up, so a wall is a stack of
  its ``#``, in the map's font from **Fonts** below and spaced to its size.  It
  needs the None tile set, and switches to it while it's on and back again
  when you leave it.

  In the other three, monsters, items and your character are the tile set's
  own pictures, standing on their squares.  Anything the set has no picture
  for stands there as its letter on a black disc.  Traps and runes lie flat on
  the floor instead, and in ASCII they take the place of the floor's dot.
  Places you haven't found aren't drawn at all, and places you remember are
  fainter, as they are on the flat map.  With **Color: Illuminate torchlight in
  yellow** on, among the game's interface options, the squares your own light
  reaches are warmed, as they are on the flat map.  Walls, doors and shops
  just in front of you are cut down to their footings so they never hide you.
  The mouse works as it does on the flat map, and the square you look at or
  aim at gets a yellow ring.
* **Fonts** sets the font and size of the map, of the text panes beside and
  below it, and of the overhead map.  A pane's font decides how many rows and
  columns fit in it, so a larger font shows less of the map.  As well as the
  monospaced fonts your system has, ZangbandTK brings five of its own:
  JetBrains Mono, IBM Plex Mono, Source Code Pro, Space Mono and Red Hat Mono.  **Window text**
  sets the size of the text in every other window (the Character, Items and
  Knowledge windows, the shops, the Options window itself and the manual in the
  Help window), with headings and the rest scaled to match.
* **Colours** chooses between the game's colours, a high-contrast palette, a
  palette made for colour-blind players, and your own.  Click a colour in the
  row of swatches to change it, which makes the palette your own.  The palettes
  colour the map when it's drawn in letters, the sidebar, the messages, the
  lists and the health and mana bars.  A tile set keeps the colours of its
  tiles, with one exception.  Neon comes in a second version, "Neon tiles,
  colour-blind safe", the same tiles in colours chosen so that monsters of one
  kind stay apart for players who are red-green or blue-yellow colour-blind.
  Choosing the colour-blind palette while the map is in Neon switches to it,
  and choosing the game's or the high-contrast palette switches back.  It can
  be chosen as a tile set of its own as well, and then stays whatever the
  palette.
* **Item lists** has *Show icons in item lists*, which puts each item's tile
  where the windows would show its letter: the pack and the paper doll in the
  Items window, the shops and your home, the Choice pane, the Flags page's
  column headings and the top of the Knowledge window.  Rows grow to fit the
  tiles, and the tiles grow with the text in whole steps, so they stay sharp.
  It's on until you turn it off, and does nothing while the map is in letters.
  Neon and the 1982 set have a tile for every item.  The older sets have none
  for 55 of the items brought in from Zangband, among them weapons, armour and
  four scrolls, and Gervais' two and Nomad's have none for the statues or the
  figurine either.  Those keep their letters, in the lists and on the map.

Everything on the Display page takes effect at once, and is kept for the next
session in ``tk-settings.txt``, in the same user folder as your pref files.
Display Defaults puts it all back.

The Sound page beside it switches the game's sounds on and off and sets how
loud they are; Try plays one, so the volume can be set before a game is
started.  The switch is the ``use_sound`` option, so it belongs to the character
and starts off for a new one; Other ▸ Use Sound switches it as well.  The volume
is kept in ``tk-settings.txt``.  The sounds are Angband 4.2's, and which one
plays for what is set in ``lib/customize/sound.prf``, as for every front end.

Under them, **Your music** plays music of your own while you play: no music
comes with the game, so choose a folder of it.  The folders inside it are read
too, and the tracks play in a shuffled order, with a volume of their own and
Previous, Pause and Next.  MP3, AAC, FLAC, Ogg, Opus, WAV and AIFF all play.
Whether it's on, the folder and the volume are kept in ``tk-settings.txt``,
for every character.
