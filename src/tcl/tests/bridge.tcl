# Drive the bridge from outside the game.
#
# Sourced by the front end when ZANGBAND_TCL_SCRIPT names it, once the window,
# the terms and the bridge commands all exist.  Reports to stdout and leaves a
# status behind for the runner; see scripts/run-tcl-bridge-test.
#
# Nothing here presses a key.  That is the point of T3: the front end asks the
# game questions and gives it commands, and a test can do the same.

set failures 0
set log {}

# Everything is written to the result file rather than to stdout.
#
# Tk closes stdout when it is not a terminal -- the same redirection that hid
# the whole of the T0 launch failure -- so a run from CI, or from a shell that
# redirects, would print nothing at all about which check failed.  The file is
# the report; the runner prints it.
proc say {line} {
	lappend ::log $line
}

proc check {what script expected} {
	global failures
	if {[catch {uplevel 1 $script} got]} {
		say "FAIL $what: error: $got"
		incr failures
		return
	}
	# No `$expected ne ""` here.  It was, and an empty expectation is the
	# normal way a check in this file says "and `bad` came back empty", so
	# that guard turned seven of them into checks that could not fail --
	# including one whose body cannot raise either, because its own `catch`es
	# swallow everything, leaving it incapable of reporting anything at all.
	if {$got ne $expected} {
		say "FAIL $what: got '$got', wanted '$expected'"
		incr failures
		return
	}
	say "ok   $what ($got)"
}

# --- the command table ------------------------------------------------------

set cmds [angband_commands]
check "the command table is not empty" {expr {[llength $::cmds] > 50}} 1
check "every row has nine fields" {
	set bad 0
	foreach row $::cmds { if {[llength $row] != 9} { incr bad } }
	set bad
} 0

# The debug groups are reached through access points that name them.  Without
# the link, a Debug menu would have to know the internal group names.
check "the debug access points name the groups they open" {
	set opens {}
	foreach row $::cmds {
		lassign $row gidx group idx label key enabled level code opened
		if {$group eq "Debug" && $opened ne ""} { lappend opens $opened }
	}
	set groups {}
	foreach row $::cmds { lappend groups [lindex $row 1] }
	set missing {}
	foreach o $opens { if {$o ni $groups} { lappend missing $o } }
	list [expr {[llength $opens] > 5}] $missing
} "1 {}"

# The groups are the game's, not ours, so name one we know and count the rest.
check "the table names its groups" {
	set groups {}
	foreach row $::cmds {
		set g [lindex $row 1]
		if {$g ni $groups} { lappend groups $g }
	}
	expr {"Items" in $groups && "Action commands" in $groups}
} 1

# Descriptions are what a menu shows, so none may be blank.
check "every command has a description" {
	set bad 0
	foreach row $::cmds { if {[lindex $row 3] eq ""} { incr bad } }
	set bad
} 0

# Most commands have a key even now.  cmd_init runs inside textui_init, which
# is after the front end starts, so cmd_lookup_key answers nothing yet -- but
# struct cmd_info carries the table's own key as well, and the accessor falls
# back to it.  That is what lets a menu built early still show accelerators;
# once cmd_init has run, a command with a code answers from the live keymap
# instead, so a player's rebinding shows through.
check "most commands carry a key even before the keymap is built" {
	set keyed 0
	foreach row $::cmds { if {[lindex $row 4] ne ""} { incr keyed } }
	expr {$keyed > 100}
} 1

# Before a character exists nothing is allowed, and asking must not crash --
# the prereqs read the character and the level without checking either.
check "no command is enabled without a character" {
	set on 0
	foreach row $::cmds { if {[lindex $row 5]} { incr on } }
	set on
} 0

check "angband_command refuses a bad group" {
	catch {angband_command 9999 0} e
	set e
} "no such command group"

check "angband_command refuses a bad index" {
	catch {angband_command 0 9999} e
	set e
} "no such command"

check "angband_command refuses without a character" {
	catch {angband_command 0 0} e
	set e
} "not allowed just now"

# The menu bar is generated from the table, so the two numbers in every row
# have to address the row they came from.  If they ever stop agreeing, every
# menu item runs the wrong command.
check "each row's group index names its group" {
	set groups {}
	foreach row $::cmds {
		lassign $row gidx group idx label key enabled level code
		if {[dict exists $groups $gidx] && [dict get $groups $gidx] ne $group} {
			return "group $gidx is both [dict get $groups $gidx] and $group"
		}
		dict set groups $gidx $group
	}
	expr {[dict size $groups] > 5}
} 1

# Both ENTER_GAME and LEAVE_BIRTH fire for a new character, so the menus are
# built twice and must survive it.  They did not: the rows accumulated and the
# second build tried to create every debug submenu again.
check "building the menus twice changes nothing" {
	commands_build
	set first [.menubar index end]
	set rows [[commands_menu_path Inventory] index end]
	set help [.menubar.about index end]
	commands_build
	commands_build
	list [expr {[.menubar index end] == $first}] \
		[expr {[[commands_menu_path Inventory] index end] == $rows}] \
		[expr {[.menubar.about index end] == $help}]
} "1 1 1"

# The menus are the original's layout, and every one of the game's commands is
# somewhere in them -- a command added to the game and given no place fails
# here.  The layout may name one the game lacks only if it is the Borg's, which
# a build can leave out.
check "the menu bar is the original's, and every command has a place" {
	commands_build
	set bar {}
	for {set i 0} {$i <= [.menubar index end]} {incr i} {
		if {[.menubar type $i] eq "cascade"} {
			lappend bar [.menubar entrycget $i -label]
		}
	}
	set placed $commands(instead)
	foreach {name entries} [array get commands entries,*] {
		foreach e $entries { lappend placed [lindex $e 1] }
	}
	set missing {}
	foreach row [angband_commands] {
		lassign $row gidx group idx label key enabled level
		if {$level == 0 && $label ni $placed} { lappend missing $label }
	}
	set extra [lsearch -all -inline -not -exact $commands(absent) "Borg commands"]
	list $bar $missing $extra
} "{File Inventory Action Other Window Help} {} {}"

check "the entries carry their own short names and the game's keys" {
	set m [commands_menu_path Inventory]
	set magic [$m entrycget [$m index Magic] -menu]
	set o [commands_menu_path Other]
	set prefs [$o entrycget [$o index Preferences] -menu]
	list [$m entrycget 0 -label] [$m entrycget 0 -accelerator] \
		[$magic entrycget 2 -label] [$magic entrycget 2 -accelerator] \
		[$prefs entrycget 0 -label] [$prefs entrycget 0 -command] \
		[$prefs entrycget 0 -accelerator] \
		[expr {"Interact with options" in $commands(instead)}]
} "Equipment e {Drink Potion} q Options options_window {} 1"

# The Debug menu follows player->wizard, which is what ^W toggles and what the
# sidebar shows -- not NOSCORE_DEBUG, which only ^A sets.  Keying it off the
# second alone meant it never appeared for somebody who had just turned wizard
# mode on.
check "the debug menu follows the wizard flag" {
	rename angband_player _player_was
	proc angband_player {args} {
		if {[llength $args] == 1 && [lindex $args 0] eq "wizard"} { return 1 }
		if {[llength $args] == 1 && [lindex $args 0] eq "debug"} { return 0 }
		return [_player_was {*}$args]
	}
	commands_check_debug
	set on [expr {[commands_bar_index Debug] >= 0}]

	proc angband_player {args} {
		if {[llength $args] == 1 && [lindex $args 0] in {wizard debug}} {
			return 0
		}
		return [_player_was {*}$args]
	}
	commands_check_debug
	set off [expr {[commands_bar_index Debug] < 0}]

	rename angband_player {}
	rename _player_was angband_player
	list $on $off
} "1 1"

# AppKit draws a key equivalent as a key, so v is shown as V -- and V is
# Version info, not Throw.  On the Mac an uppercase key has to be asked for as
# Shift-V, which is drawn as ⇧V, and ^S as Control-s; anywhere else the
# accelerator is drawn as given, and the game's own spelling is the one to give.
check "a command's key is shown exactly as it must be typed" {
	set got {}
	foreach k {v V ^S | Tab ""} { lappend got [commands_accel $k] }
	set got
} [expr {[tk windowingsystem] eq "aqua"
	? {v Shift-V Control-s | Tab {}} : {v V ^S | Tab {}}}]

check "a group name becomes a legal menu path" {
	list [commands_menu_path "Action commands"] [commands_menu_path Items]
} ".menubar.cmdactioncommands .menubar.cmditems"

# --- the command queue ------------------------------------------------------

# Most table entries name a cmd_code; the rest are UI actions with a hook.
check "the table names its command codes" {
	set coded 0
	foreach row $::cmds { if {[lindex $row 7] ne ""} { incr coded } }
	expr {$coded > 60}
} 1

check "angband_push refuses a command that does not exist" {
	catch {angband_push CMD_FLY} e
	set e
} "no such command: CMD_FLY"

check "angband_push refuses the sentinel" {
	catch {angband_push CMD_NULL} e
	set e
} "CMD_NULL is the absence of a command"

check "angband_push wants argument names in pairs" {
	catch {angband_push CMD_WALK direction} e
	string match "wrong # args*" $e
} 1

check "angband_push refuses an argument it cannot type" {
	catch {angband_push CMD_DROP item 3} e
	set e
} "item: unknown argument, or one that needs an object"

check "angband_push wants a grid as a pair" {
	catch {angband_push CMD_PATHFIND point 12} e
	set e
} "point: wanted a grid as {x y}"

# CMD_REPEAT has no entry in the game's own command table -- it is handled in
# the UI -- so the queue refuses it, and the refusal has to say so.
check "angband_push reports what the queue would not take" {
	catch {angband_push CMD_REPEAT} e
	string match "CMD_REPEAT was not queued:*" $e
} 1

# The positive case.  This only proves the command reached the queue: nothing
# drains CTX_GAME until there is a character, so that a pushed command is then
# carried out is T8's to show, once birth can be driven from here too.
check "a command with an argument reaches the queue" {
	angband_push CMD_PATHFIND point {12 34}
	set _ ok
} "ok"

# --- the events -------------------------------------------------------------

# Every event the game can send has to be bindable.  Generating them by hand
# proves the names are real Tk virtual event names and that a binding fires.
set seen {}
foreach name {MAP STATS HP MANA MESSAGE INPUT_FLUSH ENTER_WORLD} {
	bind . <<Angband_$name>> [list lappend ::seen $name]
	event generate . <<Angband_$name>>
}
check "bindings fire for the game's events" {llength $::seen} 7

# --- the panes --------------------------------------------------------------

check "the layout reported a cell size" {
	expr {$::angband(cellw) > 0 && $::angband(cellh) > 0}
} 1
# Five panes, four of them terms: the fifth is the Choice pane, a list rather
# than a term, so that it can be clicked.
check "the layout built five panes, four of them terms" {
	list [llength $::angband(terms)] \
		[expr {[llength [.pw.top panes]] + [llength [.pw.bottom panes]]}] \
		[winfo class .pw.bottom.choice.t]
} "4 5 Text"

# The layout is kept (lib/tcl/layout.tcl).  The runner's user folder is new,
# so this session started with nothing to put back; the second session the
# runner starts finds what finish leaves behind.
check "a first start has no layout to put back" {set ::layout(restored)} 0

check "a divider moved is kept, with the window's size" {
	set was [.pw.bottom sashpos 0]
	.pw.bottom sashpos 0 [expr {$was - 40}]
	update idletasks
	layout_save
	settings_load
	set kept [settings_get layout,main {}]
	list [expr {[lindex [dict get $kept .pw.bottom] 0] == $was - 40}] \
		[expr {[dict get $kept size] eq [list [winfo width .] [winfo height .]]}] \
		[llength [dict get $kept .pw.bottom]] [llength [dict get $kept .pw]]
} "1 1 2 1"

check "a kept layout is put back, the window and then the dividers" {
	set kept [settings_get layout,main {}]
	set want [lindex [dict get $kept .pw.bottom] 0]
	lassign [dict get $kept size] w h
	.pw.bottom sashpos 0 [expr {$want + 60}]
	wm geometry . [expr {$w - 20}]x[expr {$h - 20}]
	update
	set moved [list [winfo width .] [.pw.bottom sashpos 0]]
	set r [layout_restore]
	set size [list [winfo width .] [winfo height .]]
	list [expr {$moved ne [list $w $want]}] $r \
		[expr {[.pw.bottom sashpos 0] == $want}] \
		[expr {$size eq [list $w $h] ? "" : "[join $size x] for ${w}x$h,\
			asking [winfo reqwidth .]x[winfo reqheight .],\
			screen [winfo screenwidth .]x[winfo screenheight .]"}]
} "1 1 1 {}"

check "a drag is saved when it stops, not as it goes" {
	after cancel $::layout(pending)
	set ::layout(pending) ""
	.pw.bottom sashpos 0 [expr {[.pw.bottom sashpos 0] - 10}]
	update
	set r [expr {$::layout(pending) ne ""}]
	layout_restore
	set r
} 1

check "a layout for other panes is passed over, and so is one that is not a layout" {
	set saved [settings_get layout,main {}]
	set was [.pw.bottom sashpos 0]
	settings_set layout,main [dict replace $saved .pw.bottom {5 10 15}]
	set r1 [layout_restore]
	set now [.pw.bottom sashpos 0]
	settings_set layout,main {not a layout at all}
	set r2 [layout_restore]
	settings_set layout,main $saved
	list $r1 [expr {$now == $was}] $r2
} "1 1 0"

# --- pointing at the map, before there is a map -------------------------------

check "pointing at the map says nothing before there is a character" {
	list [angband_look 100 100] [angband_look 100 100 recall] \
		[.pw.top.map.look cget -text]
} {{} {} {}}
check "angband_look names the one word it takes" {
	list [catch {angband_look 1 1 nope} e] $e
} {1 {expected recall, not: nope}}
check "clicking the map does nothing before there is a character" {
	list [angband_walk 100 100] [angband_walk 100 100 run] \
		[angband_walk 100 100 travel]
} {{} {} {}}

# --- the input hooks --------------------------------------------------------

check "the hooks are listed, and none is taken yet" {
	set taken 0
	foreach row [angband_hook] { if {[lindex $row 1]} { incr taken } }
	list [llength [angband_hook]] $taken
} "8 0"

check "an unknown hook is refused by name" {
	catch {angband_hook fly {}} e
	string match "no such hook: fly*" $e
} 1

check "a hook remembers its script" {
	angband_hook check {say yes}
	angband_hook check
} "say yes"

check "and gives it back" {
	angband_hook check {}
	angband_hook check
} ""

# --- the options ------------------------------------------------------------

# These belong to the character, so before there is one the answer is an error
# that says so rather than a default nobody asked for.
check "options need a character" {
	catch {angband_option use_old_target} e
	set e
} "the options belong to a character, and there is not one yet"

# Ignoring is the character's too, and its page in the Options window says so
# rather than showing an empty list.
check "ignoring needs a character, and its page says so" {
	catch {angband_ignore quality} e
	options_window ignore
	update
	set said [lmap w [winfo children $::ignore(inner)] {$w cget -text}]
	destroy .options
	list $e $said
} {{there is no character yet} {{Ignoring belongs to a character, and there is not one yet.}}}

# --- the player ---------------------------------------------------------------

# The names are discoverable without a character, because a window is laid out
# before there is one to put in it.
check "the player's fields can be listed before there is a player" {
	set f [angband_player fields]
	expr {[llength $f] > 30 && "level" in $f && "hitpoints" in $f
			&& "armor_class" in $f}
} 1

check "and reading one says why it cannot" {
	catch {angband_player level} e
	set e
} "there is no character yet"

check "a field nobody has heard of is refused" {
	catch {angband_player wisdom} e
	string match "no such field: wisdom*" $e
} 1

check "angband_player takes at most one field" {
	catch {angband_player level gold} e
	string match "wrong # args*" $e
} 1

# --- the Close controls -----------------------------------------------------

# None of these were asserted anywhere before: `btns.close` appeared nowhere
# in this file, so every window's Close button was untested and the Pets
# window having none at all went unnoticed until somebody looked at it.
# Written over all five rather than only the new one, because the gap was
# general rather than the Pets window's.
check "every window with a Close button agrees on its shape" {
	set bad {}
	foreach {w maker} {.character character_window .knowledge knowledge_window
					   .items items_window .pet pet_window} {
		$maker
		set b $w.f.btns.close
		if {![winfo exists $b]} {
			lappend bad "$w: no Close button"
		} else {
			foreach {opt want} {-text Close -underline 0 -width 10
								-default active} {
				set got [$b cget $opt]
				if {$got ne $want} { lappend bad "$w $opt=$got want $want" }
			}
		}
		destroy $w
	}
	set bad
} ""

# book.tcl is the one that differs: it has the accelerator but not the
# underline that advertises it, so its button is checked for the rest only.
check "the Spell Book's Close button is the odd one, and only in its underline" {
	book_window
	set b .book.f.btns.close
	set r [list [$b cget -text] [$b cget -width] [$b cget -default] \
		[$b cget -underline]]
	destroy .book
	set r
} {Close 10 active {}}

# Three ways out, all of which this window lacked entirely.
check "the Pets window closes by button, by accelerator and by its close box" {
	pet_window
	set wired [list [expr {[string trim [bind .pet <Alt-c>]] ne ""}] \
		[expr {[string trim [wm protocol .pet WM_DELETE_WINDOW]] ne ""}] \
		[expr {[string trim [bind .pet <Escape>]] ne ""}]]
	.pet.f.btns.close invoke
	lappend wired [expr {![winfo exists .pet]}]
	set wired
} {1 1 1 1}

# --- the Command keys, on the Mac -------------------------------------------

# ⌘S saves and ⌘W closes the window in front (accel.tcl).  The bindings'
# scripts are run here rather than keys generated, for the reason the keymap
# checks give: a generated key goes where the focus is.

set ::aqua [expr {[tk windowingsystem] eq "aqua"}]

check "⌘S and ⌘W are bound on the Mac, in every window, and nowhere else" {
	set got {}
	foreach tag {all .} {
		foreach seq {<Command-KeyPress-s> <Command-Lock-KeyPress-S>
				<Command-KeyPress-w> <Command-Lock-KeyPress-W>} {
			if {[catch {bind $tag $seq} script]} { set script "" }
			lappend got [expr {[string trim $script] ne ""}]
		}
	}
	lsort -unique $got
} $::aqua

check "⌘S runs the game's Save, as File > Save does" {
	set ::ran {}
	rename angband_command _command_was
	proc angband_command {args} { lappend ::ran $args }
	set how [expr {$::aqua ? [bind . <Command-KeyPress-s>] : "cmdkeys_save"}]
	set code [catch {uplevel #0 $how}]
	rename angband_command {}
	rename _command_was angband_command
	set m [commands_menu_path File]
	set menu [lrange [$m entrycget [$m index Save] -command] 1 end]
	list [expr {$::ran eq [list $menu]}] $code
} [list 1 [expr {$::aqua ? 3 : 0}]]

check "with no character to save, ⌘S rings the bell and nothing more" {
	set ::rang 0
	rename bell _bell_was
	proc bell {args} { incr ::rang }
	set code [catch cmdkeys_save]
	rename bell {}
	rename _bell_was bell
	list $code $::rang
} "0 1"

check "File > Save shows ⌘S on the Mac, and the game's key elsewhere" {
	set m [commands_menu_path File]
	$m entrycget [$m index Save] -accelerator
} [expr {$::aqua ? "Command-s" : "^S"}]

check "⌘W is a window's close button, and does nothing in the main window" {
	pet_window
	if {$::aqua} {
		catch {uplevel #0 [string map {%W .pet.f.btns.close} \
			[bind all <Command-KeyPress-w>]]}
	} else {
		cmdkeys_close .pet.f.btns.close
	}
	set pet [winfo exists .pet]

	set ::closed 0
	toplevel .cmdw
	wm protocol .cmdw WM_DELETE_WINDOW { incr ::closed }
	cmdkeys_close .cmdw
	set kept [winfo exists .cmdw]
	destroy .cmdw

	toplevel .cmdw
	cmdkeys_close .cmdw
	set gone [expr {![winfo exists .cmdw]}]

	cmdkeys_close .pw
	list $pet $::closed $kept $gone [winfo exists .] [winfo ismapped .]
} "0 1 1 1 1 1"

check "a window's Close shows ⌘W on the Mac, and what it showed elsewhere" {
	items_window
	pet_window
	set got {}
	foreach {w menu} {.items file .pet pets} {
		set m [$w cget -menu].$menu
		lappend got [$m entrycget [$m index Close] -accelerator]
		destroy $w
	}
	set got
} [expr {$::aqua ? "Command-w Command-w" : "Esc {}"}]

# With nothing chosen, w goes to the game; with Command on the Mac it goes
# nowhere, and on to the binding on `all` that closes the window.
check "the Items window's own letters let Command past on the Mac" {
	items_window
	set script [string map {%N 119 %s 8 %A w} [bind .items <Key-w>]]
	set ::acted 0
	foreach p {angband_key items_wear} {
		rename $p _${p}_was
		proc $p {args} { incr ::acted }
	}
	set code [catch {uplevel #0 $script}]
	foreach p {angband_key items_wear} {
		rename $p {}
		rename _${p}_was $p
	}
	destroy .items
	list $code $::acted
} [expr {$::aqua ? "4 0" : "3 1"}]

# Mod1 is Command on the Mac, Alt on X11 and Num Lock on Windows.  The game
# reads a command by its key alone, so a Command key it was given ran the
# letter: ⌘W was Wear/wield.
check "a Command key is never the game's on the Mac; Mod1 is Alt on X11" {
	list [angband_keymap trigger 115 0 s] [angband_keymap trigger 119 8 w]
} [dict get [list aqua [list s {}] win32 [list s w] x11 [list s "{A}w"]] \
	[tk windowingsystem]]

# --- the Flags page, before there is a character ----------------------------

# The four groups are the term screen's own and need no character, so a page
# can be laid out before there is one.
check "the flag groups are the character screen's four" {
	angband_flags categories
} {resistances abilities hindrances modifiers}

check "the grid itself refuses before there is a character" {
	set bad {}
	foreach verb {columns {rows resistances}} {
		catch {angband_flags {*}$verb} e
		if {$e ne "there is no character yet"} { lappend bad "$verb: $e" }
	}
	set bad
} ""

check "a flag group nobody has heard of is refused" {
	catch {angband_flags sideways} e
	string match "expected categories, columns or rows*" $e
} 1

check "the Flags page is one of the Character window's pages" {
	character_window
	set keys {}
	foreach page $::character(pages) { lappend keys [lindex $page 0] }
	set ::character(page) flags
	set ok [expr {![catch {character_switch}]}]
	destroy .character
	list [expr {"flags" in $keys}] $ok
} {1 1}

# What a cell says, from what angband_flags sends.  The first version of the
# page read the game's "nothing worn here" sentinel, a number near INT_MAX, as
# "has it", and drew every empty slot as a source of every property.  The
# sentinels now arrive as words; these pin what each one becomes.
check "an empty slot is empty, not a source" {
	list [flags_cell_state abil none 0] [flags_cell_state abil none 1] \
		[flags_cell_state abil unknown]
} {empty na unknown}

check "a flag cell marks presence, absence and opposition apart" {
	list [flags_cell_state abil 0] [flags_cell_state abil 1] \
		[flags_cell_state abil -1] [flags_cell_state res 3] \
		[flags_cell_state draw 1]
} {nothing has against immune drawback}

# The rule the Result column exists for: a resistance and a vulnerability
# cancel, and a timed effect on top makes it "For now".
check "a cancelled resistance is no, and a potion makes it For now" {
	list [lrange [flags_result res {both 0}] 0 1] \
		[lrange [flags_result res {both 1}] 0 1] \
		[lrange [flags_result res {1 0}] 0 1] \
		[lrange [flags_result res {-1 0}] 0 1] \
		[lrange [flags_result res {unknown 0}] 0 1]
} {{nothing no} {timed {For now}} {has Resist} {against Vulnerable} {unknown Unknown}}

# expr reads "+3" back as the number 3, which is how a sign gets lost.
check "a modifier's total keeps its sign" {
	list [lindex [flags_result mod {3 0}] 1] [lindex [flags_result mod {0 2}] 1] \
		[flags_signed -2]
} [list +3 +2 \u22122]

# --- the Spells menu, before there is a character ---------------------------

# The menu is built from angband_book, which refuses before there is anyone
# to have books, so the menu has to render that rather than raise.
# Cast lives in the generated layout, in Inventory > Magic, where the game's
# own "Cast a spell" command was. It is a cascade rather than a command now:
# the book and the spell are chosen here instead of in the game's prompts.
proc spells_menu_path {} {
	set inv [commands_menu_path Inventory]
	set magic [$inv entrycget [$inv index Magic] -menu]
	return [$magic entrycget [$magic index Cast] -menu]
}

check "Cast is a cascade in Inventory, Magic, where the command was" {
	commands_build
	set inv [commands_menu_path Inventory]
	set magic [$inv entrycget [$inv index Magic] -menu]
	list [$magic type [$magic index Cast]] \
		[expr {"Cast a spell" in $commands(instead)}]
} "cascade 1"

check "the Spells cascade says so when there are no books" {
	set m [spells_menu_path]
	spellmenu_fill $m
	list [$m index end] [$m entrycget 0 -label] [$m entrycget 0 -state]
} "0 {No spell books} disabled"

# Rebuilt on every posting, so it has to clear up after itself: entries are
# deleted and submenu widgets destroyed. Without the destroy the widgets
# accumulate one set per posting and the old ones keep their stale spells.
check "rebuilding the menu destroys the submenus it made" {
	set m [spells_menu_path]
	menu $m.stale -tearoff 0
	set before [winfo exists $m.stale]
	spellmenu_fill $m
	list $before [winfo exists $m.stale]
} "1 0"

# The two numbers a caster acts on, in the right-hand column.
check "the menu says what a spell costs and how often it fails" {
	spellmenu_numbers 3 12
} "3 mana · 12%"

# Why an entry is greyed. Inert outranks the state because it is the one a
# player cannot find out any other way: the game thinks the spell is castable.
check "an inert spell is greyed for being inert, not for its state" {
	list [spellmenu_why known 1 1] [spellmenu_why difficult 0 0] \
		[spellmenu_why known 1 0]
} {{nothing yet} difficult {}}

# --- quests and the home, before there is a character -----------------------

# Both are knowledge tabs, so both answer the table verbs, and both refuse
# before there is anyone whose quests or home they would be.
check "the quest list refuses before there is a character" {
	catch {angband_quest list} e
	set e
} "the quest list is not loaded yet"

check "the home refuses before there is a character" {
	catch {angband_home list} e
	set e
} "there is no home yet"

# Through table_verb_parse, so they inherit the verb checking the seven older
# tabs have -- including an unknown verb being named as one.
check "both new tabs take the same four verbs" {
	set bad {}
	foreach cmd {angband_quest angband_home} {
		foreach verb {max list info lore} {
			catch {$cmd $verb 1} e
			if {[string match "expected max*" $e]} { lappend bad "$cmd $verb" }
		}
		catch {$cmd sideways} e
		if {![string match "expected max*" $e]} { lappend bad "$cmd sideways: $e" }
	}
	set bad
} ""

# --- pets, before there is anyone to have them ------------------------------

# Same shape as angband_player above: the names are answerable without a
# character, because the Pets window is laid out before there is one.
check "the pet fields can be listed before there is a player" {
	set f [angband_pet fields]
	expr {"count" in $f && "free" in $f && "upkeep" in $f
			&& "charged" in $f && "effective" in $f}
} 1

check "and reading them says why it cannot" {
	catch {angband_pet} e
	set e
} "there is no character yet"

check "the pet roster says the same" {
	catch {angband_pet list} e
	set e
} "there is no character yet"

# The verb is checked before the character is, so a typo reads as a typo
# whether or not a game is running -- angband_player's rule.
check "a pet verb nobody has heard of is refused as a typo" {
	catch {angband_pet sideways} e
	string match "expected fields, list, orders*" $e
} 1

# Not the arity, here: for a verb it knows, the character is checked before
# the argument count, so before a game this says "there is no character yet"
# too. The arity complaint is asserted in the third pass, where it is
# reachable.
check "a known pet verb still needs a character" {
	catch {angband_pet list extra} e
	set e
} "there is no character yet"

# --- the character window -------------------------------------------------

# Decision 18: the windows are Tk's own widgets in Tk's classic theme, and
# nothing drawn by hand.  A widget class outside this list is a widget somebody
# invented, which is the thing the decision rules out.  Returns the theme and
# whatever did not belong.
proc stock_widgets_only {top} {
	set stock {Toplevel Menu TFrame TLabel TLabelframe TRadiobutton TEntry
	           TMenubutton TButton TScrollbar TSeparator TProgressbar
	           Treeview TSpinbox Listbox Text Canvas Label TCheckbutton
	           TNotebook TScale}
	set odd {}
	set todo $top
	while {[llength $todo]} {
		set todo [lassign $todo w]
		if {[winfo class $w] ni $stock} { lappend odd "$w [winfo class $w]" }
		lappend todo {*}[winfo children $w]
	}
	list [ttk::style theme use] $odd
}

# The first window that is not a pane.  It can be opened before there is a
# character -- the menu is always there -- and it shows em-dashes rather than
# raising an error dialog at somebody who clicked it too early.
check "the character window opens without a character" {
	character_window
	list [winfo exists .character] [set ::character(v,name)]
} "1 —"

# Not a count, for the reason the Knowledge browser's radio buttons gave:
# [llength $character(pages)] is the length of the list this iterates, so the
# number proved nothing about the widgets and broke the moment a page was
# added. What it is for is that every page in the list has a frame.
check "the character window has a page per entry" {
	set bad {}
	foreach page $::character(pages) {
		set key [lindex $page 0]
		if {![winfo exists .character.f.page.$key]} { lappend bad $key }
	}
	set bad
} ""

check "the pages switch" {
	set ::character(page) notes
	character_switch
	set a [grid info .character.f.page.notes]
	set ::character(page) info
	character_switch
	list [expr {$a ne ""}] [expr {[grid info .character.f.page.notes] eq ""}]
} "1 1"

check "it is built from stock Tk widgets in the classic theme" {
	stock_widgets_only .character
} "classic {}"

# The two things the sheet can do to the character, and both want one.
check "renaming and dumping want a character" {
	set said {}
	foreach cmd {{angband_rename Bob} {angband_dump suggest}
	             {angband_dump write /tmp/never.txt}} {
		catch $cmd e
		lappend said $e
	}
	lsort -unique $said
} "{there is no character yet}"

check "the place is a field, for the sheet's Depth" {
	expr {"place" in [angband_player fields]}
} 1

# The three per-character lists all refuse the same way before there is one.
check "virtues, mutations and the timeline want a character" {
	set said {}
	foreach cmd {angband_virtue angband_mutation angband_history} {
		catch {$cmd list} e
		lappend said $e
	}
	lsort -unique $said
} "{there is no character yet}"

check "it holds the stat rows its sections asked for" {
	set wanted 0
	foreach section $::character(sections) {
		lassign $section name title rows
		incr wanted [expr {[llength $rows] / 2}]
	}
	expr {[llength $::character(fields)] == $wanted && $wanted > 10}
} 1

# Decision 18 retired the Classical design system with its last window.  Its
# namespace and its named fonts coming back would mean somebody had brought it
# back.
check "the design system is gone, fonts and all" {
	list [namespace exists ::classical] [lsearch -all -inline [font names] cl_*]
} "0 {}"

check "closing it is just closing it" {
	destroy .character
	character_refresh
	winfo exists .character
} 0

check "and it can be opened again" {
	character_window
	set was [winfo exists .character]
	destroy .character
	set was
} 1

# --- monster knowledge ------------------------------------------------------

# Everything here reads r_info and the lore, and the front end is answering
# before init_angband has read either, so it says so rather than indexing into
# a null array.
check "the monster list says when it is not loaded" {
	catch {angband_monster max} e
	set e
} "the monster list is not loaded yet"

check "and refuses a verb it does not have" {
	catch {angband_monster sideways} e
	set e
} "the monster list is not loaded yet"

check "the object list says when it is not loaded" {
	catch {angband_object max} e
	set e
} "the object list is not loaded yet"

check "the artifact list says when it is not loaded" {
	catch {angband_artifact max} e
	set e
} "the artifact list is not loaded yet"

# Every knowledge table answers the same four verbs and refuses the same way,
# which is what lets the browser be one generic pane per category.
check "every table takes the same four verbs" {
	set bad {}
	foreach cmd {angband_monster angband_object angband_artifact angband_ego
	             angband_rune angband_feature angband_trap} {
		foreach verb {max list info lore} {
			# Before a game they all refuse; what matters is that none of them
			# refuses with "expected max, list, info or lore".
			catch {$cmd $verb 1} e
			if {[string match "expected max*" $e]} { lappend bad "$cmd $verb" }
		}
		catch {$cmd sideways} e
		if {![string match "*not loaded yet*" $e]
				&& ![string match "expected max*" $e]} {
			lappend bad "$cmd sideways: $e"
		}
	}
	set bad
} ""

check "the knowledge window opens without a character" {
	knowledge_window
	list [winfo exists .knowledge] $::knowledge(count)
} "1 {0 known}"

# Not a count. This asserted "7", which is the length of the very list it
# iterates, so it proved nothing about the widgets and broke the moment a
# category was added. What it was reaching for is that every category has a
# button and that each one is a radiobutton, which is what it now says -- and
# a missing widget is now a reported failure rather than an error inside the
# check.
check "it has a radio button per category" {
	set bad {}
	foreach c $::knowledge(categories) {
		set key [lindex $c 0]
		set w .knowledge.f.cat.$key
		if {![winfo exists $w]} {
			lappend bad "$key: no button"
		} elseif {[winfo class $w] ne "TRadiobutton"} {
			lappend bad "$key: [winfo class $w]"
		}
	}
	set bad
} ""

check "choosing a category changes the list and its facts" {
	set ::knowledge(cat) objects
	knowledge_switch
	set a [list [.knowledge.f.body.list cget -text] \
		[winfo exists .knowledge.f.body.detail.facts.vweight]]
	set ::knowledge(cat) monsters
	knowledge_switch
	lappend a [winfo exists .knowledge.f.body.detail.facts.vweight]
} "{Objects — 0 known} 1 0"

# Decision 18, as for the character window.
check "it is built from stock Tk widgets in the classic theme" {
	stock_widgets_only .knowledge
} "classic {}"

check "closing it is just closing it" {
	destroy .knowledge
	winfo exists .knowledge
} 0

# --- the items window ------------------------------------------------------

# Like the other two, it opens before there is a character and says nothing
# rather than "Your pack is empty", which would be a different claim.
check "the items window opens without a character" {
	items_window
	list [winfo exists .items] [.items.f.body.inv.list.t get 1.0 end-1c]
} "1 {}"

check "it is built from stock Tk widgets in the classic theme" {
	stock_widgets_only .items
} "classic {}"

# Every button and menu entry that acts on an item is off until one is chosen.
check "with nothing chosen, nothing can be done" {
	set off {}
	foreach b {wear takeoff drop inspect} {
		lappend off [.items.f.btns.$b instate disabled]
	}
	list [items_can] [lsort -unique $off]
} "{0 0 0 0 0} 1"

check "closing it is just closing it" {
	destroy .items
	items_refresh
	winfo exists .items
} 0

# --- the spell book ---------------------------------------------------------

check "the spell book wants a character" {
	catch {angband_book books} e
	set e
} "there is no character yet"

check "the spell book window opens without a character" {
	book_window
	list [winfo exists .book] [llength [.book.f.body.tv children {}]] \
		[stock_widgets_only .book]
} "1 0 {classic {}}"

check "and closes" {
	destroy .book
	book_refresh
	winfo exists .book
} 0

# --- the store --------------------------------------------------------------

check "the store wants a character" {
	catch {angband_store} e
	set e
} "there is no character yet"

# --- the town's buildings ---------------------------------------------------

check "a building wants a character" {
	catch {angband_service} e
	set e
} "there is no character yet"

# Opened by a building's first question, but it can be built at any time, and
# it is Tk's own widgets like the other windows.
check "the building window is stock Tk" {
	building_window
	list [winfo exists .building] [stock_widgets_only .building]
} "1 {classic {}}"

check "and closes" {
	building_close
	winfo exists .building
} 0

check "with nothing being asked there is no building window" {
	building_check
	winfo exists .building
} 0

# The game lays a menu line out in columns with spaces; the window splits it
# where there are two or more, and a last column in gold is the price.
check "a building's menu line splits into its columns" {
	list [building_row menu {0 a {Bind your wounds              120 au} 1}] \
		[building_row menu {3 d {The Grove of the Unicorn  dungeon       1755 au} 1}] \
		[building_row menu {4 q {Nothing today} 1}]
} "{0 a {Bind your wounds} 120 1} {3 d {The Grove of the Unicorn (dungeon)} 1755 1}\
 {4 q {Nothing today} {} 1}"

# --- the gear ---------------------------------------------------------------

check "the Choice pane's command wants a character" {
	catch {angband_choice} e
	set e
} "there is no character yet"

check "the gear wants a character" {
	catch {angband_gear inventory} e
	set e
} "there is no character yet"

check "and refuses a view it does not have" {
	catch {angband_gear sideways} e
	set e
} "there is no character yet"

# --- the debug console and the error sink -----------------------------------

# T3's exit criterion is that the debug loop exists before the UI does, so
# these run in the first pass, before there is a character.  That is also where
# they are worth most: the errors this front end has actually lost were all
# raised during startup, which is before anyone has opened a window.

check "the background error handler is the sink" {
	interp bgerror {}
} "::errorsink::background"

# The sink has to work with nothing on screen, because an error at startup
# happens long before a person thinks to open a window.  The records are the
# thing; the window is a view of them.
check "the sink records with no window open" {
	errorsink::clear
	errorsink::note "a line"
	list [winfo exists .errors] [errorsink::text]
} "0 {a line}"

# The one this was built for: a binding that throws is reported instead of
# vanishing.  Before the sink there was nowhere for it to go -- Tk's default
# handler puts up a modal dialog, which is unusable for something that fails
# once per redraw, and the plog in main-tcl.c goes to the stderr Tk redirects
# to /dev/null for a bundled application.
#
# Three details here are not incidental, and each was a wrong first attempt:
#
#   - The binding goes on ".", because that is what main-tcl.c generates the
#     events on.  Bound to a frame that is never packed, the binding does not
#     fire at all: Tk does not deliver a virtual event to an unmapped widget,
#     so the first version of this check passed the error nowhere and then
#     reported the empty sink as the failure.
#   - `-when tail`, because that is what main-tcl.c uses, and it is the whole
#     difference.  Generated `-when now` the script runs inside this one's call
#     stack and its error is an ordinary error, not a background one.
#   - BELL, because nothing else binds it and the game does not signal it
#     during startup, so a deliberately broken script cannot leak into the
#     checks that follow.  The binding is removed either way.
#   - The `update` before generating, because a queued virtual event aimed at a
#     window that is not realised yet is discarded rather than delivered.  The
#     front end has already done this by the time a script runs -- main.tcl
#     updates before measuring, and main-tcl.c updates again before returning
#     -- so this one is belt and braces, and costs nothing.
check "a deliberately broken script's error reaches the sink" {
	errorsink::clear
	bind . <<Angband_BELL>> { error "deliberately broken" }
	update
	event generate . <<Angband_BELL>> -when tail
	update
	bind . <<Angband_BELL>> {}
	list [errorsink::count] \
		[string match "*deliberately broken*" [errorsink::text]]
} "1 1"

# A message alone names the symptom; the trace names the line.  The 2001 window
# captured errorInfo and this would be a regression without it.
check "and brings its stack trace with it" {
	string match "*while executing*" [errorsink::text]
} 1

# The console, which is the half that answers questions rather than reporting
# them: "what does this accessor actually return" asked against the running
# game.  `fields` is used because it is the one player call that works before
# there is a character.
check "the console evaluates an accessor and returns what it returns" {
	expr {[console::eval {angband_player fields}] eq [angband_player fields]}
} 1

check "the console evaluates at the global level" {
	console::eval {llength $angband(terms)}
} 4

# An error at the console is text, not an exception -- the caller is a typist
# -- and it goes to the sink as well, so a mistake made while debugging is
# recorded next to the bug being chased.
check "a console error is returned rather than raised, and is recorded" {
	errorsink::clear
	set r [console::eval {angband_player wisdom}]
	list [console::failed] [errorsink::count] \
		[string match "no such field: wisdom*" $r]
} "1 1 1"

check "and a good result is not an error" {
	console::eval {expr {6 * 7}}
	list [console::failed] $::console::P(result)
} "0 42"

# `info complete` decides when a command has finished, so a pasted multi-line
# proc accumulates instead of failing on its first line.
check "an unfinished command is held rather than run" {
	info complete "proc p {} \{"
} 0

errorsink::clear

# --- the second pass --------------------------------------------------------

# Everything above ran while the front end was still starting.  This runs from
# the event loop, which the game only turns once it asks for input -- by which
# point textui_init has called cmd_init and filled the keymap.  It is the same
# table; if the keys are still missing here, the front end and the keyboard are
# not sharing one.
proc second_pass {} {
	check "the keys are still there once the game's UI is up" {
		set keyed 0
		foreach row [angband_commands] {
			if {[lindex $row 4] ne ""} { incr keyed }
		}
		expr {$keyed > 100}
	} 1

	# Events reaching us from the game itself, rather than ones we generated.
	check "the game signalled its own events" {
		expr {"ENTER_INIT" in $::seen && "INITSTATUS" in $::seen}
	} 1

	# The round trip.  angband_ask goes through game-input.c's get_check and
	# friends, which is to say through whatever hook is installed -- so this
	# only answers from Tcl if the override really did replace textui's.  The
	# hooks cannot be installed before this point: there would be nothing to
	# save as the original.
	angband_hook check {apply {{prompt} {list [string match "yes*" $prompt]}}}
	check "a taken-over prompt is answered from Tcl" {
		list [angband_ask check "yes please? "] [angband_ask check "no? "]
	} "1 0"

	angband_hook quantity {apply {{prompt max} {list [expr {$max - 1}]}}}
	check "and the answer reaches the game as the right type" {
		angband_ask quantity "how many? " 40
	} 39

	check "an answer outside the range is clamped, not trusted" {
		angband_hook quantity {apply {{prompt max} {list 9999}}}
		angband_ask quantity "how many? " 40
	} 40

	check "the empty list is a cancelled prompt" {
		angband_hook string {apply {{prompt current} {list}}}
		angband_ask string "name? " "Corwin"
	} ""

	check "and a list with a value in it is an answer" {
		angband_hook string {apply {{prompt current} {list "Random"}}}
		angband_ask string "name? " "Corwin"
	} "Random"

	check "a grid comes back as a grid" {
		angband_hook point {apply {{} {list {12 34}}}}
		angband_ask point
	} "12 34"

	# A dialog with a bug in it must not be able to wedge the game at a
	# prompt, so a script that fails hands the question back to textui.  There
	# is no keyboard here, so this only checks that it is reported and does not
	# return the script's non-answer.
	check "a failing script does not answer for the game" {
		angband_hook confirm_debug {apply {{} {error "deliberate"}}}
		angband_ask confirm_debug
	} 0

	# The options, now that there is a character to own them.
	check "the options are the game's own list" {
		set names {}
		foreach row [angband_option] { lappend names [lindex $row 0] }
		expr {[llength $names] > 50
				&& "use_old_target" in $names
				&& "hitpoint_warn" in $names
				&& "none" ni $names}
	} 1

	check "an option can be read, written and read back" {
		angband_option use_old_target 1
		angband_option use_old_target
	} 1

	check "a numeric setting is refused outside its range" {
		catch {angband_option hitpoint_warn 12} e
		set e
	} "hitpoint_warn runs from 0 to 9"

	check "an option nobody has heard of is refused" {
		catch {angband_option nonesuch} e
		set e
	} "no such option: nonesuch"

	# The three views of the gear, now that there is a character.
	# Answering at all is the check.  How much is in them depends on the
	# character, and at this point in the session there is barely one -- the
	# body is not assigned until birth, so equipment can legitimately be
	# empty.  The filled case is exercised against a real savefile instead.
	check "the pack, what is worn and the quiver all answer" {
		set bad {}
		foreach view {inventory equipment quiver} {
			if {[catch {angband_gear $view} e]} { lappend bad "$view: $e" }
		}
		set bad
	} ""

	# Every equipment slot is a row whether or not it holds anything: the
	# paper doll and the wear prompt both have to show what is empty.
	check "every equipment slot is a row, filled or not" {
		set named 0
		foreach row [angband_gear equipment] {
			if {[lindex $row 3] ne ""} { incr named }
		}
		expr {$named == [llength [angband_gear equipment]]}
	} 1

	# Every equipment row carries the slot's type as the game names it, which
	# is what the paper doll matches on.  The body parts are the game's
	# ("right hand"); the types are EQUIP_RING and the rest, lower-cased.
	check "an equipment row names its slot type" {
		set types {}
		foreach row [angband_gear equipment] {
			if {[lindex $row 7] ni $types} { lappend types [lindex $row 7] }
		}
		expr {"weapon" in $types || ![llength [angband_gear equipment]]}
	} 1

	# Three numbers, in tenths of a pound: what is carried, where speed starts
	# to go, and what cannot be exceeded.  The middle one is half the last,
	# which is the rule in calc_bonuses().
	check "burden comes back as three weights" {
		lassign [angband_gear burden] carried slow capacity
		list [expr {$carried >= 0}] [expr {$slow * 2 == $capacity}] \
			[expr {$capacity > 0}]
	} "1 1 1"

	# A row's tenth field is its symbol's colour, in the map's own form, or
	# empty for an empty slot; its eleventh is its tile, checked with the
	# Display page.
	check "a gear row carries its symbol's colour" {
		set bad {}
		foreach view {inventory equipment} {
			foreach row [angband_gear $view] {
				set colour [lindex $row 9]
				if {[llength $row] != 11} { lappend bad "$view: [llength $row]" }
				if {$colour ne "" && ![regexp {^#[0-9a-f]{6}$} $colour]} {
					lappend bad "$view: $colour"
				}
			}
		}
		set bad
	} ""

	# Between prompts the Choice pane shows the pack, and has nothing to
	# answer: a pick is refused rather than kept for a prompt to come.
	check "the Choice pane is idle between prompts" {
		set rows [angband_choice list]
		set nine 1
		foreach row $rows { if {[llength $row] != 9} { set nine 0 } }
		catch {angband_choice pick 0} e
		list [angband_choice] \
			[expr {[llength $rows] == [llength [angband_gear inventory]]}] \
			$nine $e
	} "{0 {} {}} 1 1 {the game is not asking for anything}"

	# An item's menu is the game's item menu: Inspect first, always, with the
	# key the game gives it; it is the window's to show, never a command.
	check "an item's menu starts with Inspect, which is not a command" {
		if {![llength [angband_gear inventory]]} {
			catch {angband_choice actions 0} e
			list skip $e
		} else {
			set first [lindex [angband_choice actions 0] 0]
			catch {angband_choice act 0 -1} e
			list $first $e
		}
	} [expr {[llength [angband_gear inventory]]
		? "{-1 Inspect I 1} {that cannot be done with it just now}"
		: "skip {nothing at inventory 0}"}]

	check "and an item that is not there has no menu" {
		catch {angband_choice actions 999} e
		set e
	} "nothing at inventory 999"

	# Pointing at an item in the pack puts it in the Recall pane, by tracking
	# it as the game's own item menu does; a row with nothing in it is refused.
	check "an item pointed at is the one the Recall pane describes" {
		catch {angband_choice recall 999} e
		list [expr {[llength [angband_gear inventory]]
			? [angband_choice recall 0] : "empty"}] $e
	} [list [expr {[llength [angband_gear inventory]] ? "" : "empty"}] \
		"no item at row 999"]

	# Not in a store, so the store is empty and its lists are refused by name;
	# and no Store window, which opens only on walking into one.
	check "outside a store there is no store" {
		catch {angband_store stock} e
		catch {angband_store price stock 0 1} p
		list [angband_store] $e $p [winfo exists .store]
	} "{} {you are not in a store} {you are not in a store} 0"

	# The Store window's totals, asked with no window there, say nothing
	# and break nothing.
	check "a running total with no store to total is empty" {
		store_total buy
		store_total sell
		list $::store(tbuy) $::store(tsell)
	} {{} {}}

	# Nor in a building: a visit is what ENTER_SERVICE and LEAVE_SERVICE
	# bracket, and none is under way.
	check "outside a building there is no visit" {
		list [angband_service] [winfo exists .building]
	} "{} 0"

	# The Progress strip: four meters, each {name value current maximum
	# colour}, in the colours the game's own display gives them.
	check "the Progress strip's meters are the game's" {
		set shape {}
		foreach row [angband_player meters] {
			lappend shape [lindex $row 0] [llength $row] \
				[string match "#??????" [lindex $row 4]] \
				[expr {[lindex $row 5] in {good fair poor {}}}]
		}
		set shape
	} "hp 6 1 1 sp 6 1 1 food 6 1 1 exp 6 1 1"

	check "and the strip is Tk's own widgets" {
		progress_refresh
		list [string is integer -strict [[progress_frame].vhp cget -text]] \
			[stock_widgets_only [progress_frame]]
	} "1 {classic {}}"

	# DEC-137: a character made now sells for gold, as in Zangband.
	check "a new character is born able to sell" {
		angband_option birth_no_selling
	} 0

	check "the pack's slots come back as used and size" {
		lassign [angband_gear slots] used size
		list [expr {$used >= 0}] [expr {$size > 0 && $used <= $size}]
	} "1 1"

	check "an item that is not there is refused" {
		catch {angband_gear info inventory 999} e
		set e
	} "nothing at inventory 999"

	check "and is not described in the Recall pane either" {
		catch {angband_gear recall inventory 999} e
		set e
	} "nothing at inventory 999"

	check "nothing fits nowhere" {
		catch {angband_gear fits inventory 999} e
		set e
	} ""

	check "and a word that is not a subcommand is refused by name" {
		catch {angband_gear sideways} e
		set e
	} "expected inventory, equipment, quiver, slots, burden, info, lore,\
 recall, fits, inscribe, wield, takeoff or drop, not: sideways"

	check "and a view that does not exist is refused by name" {
		catch {angband_gear info pockets 0} e
		set e
	} "expected inventory, equipment or quiver, not: pockets"

	foreach row [angband_hook] { angband_hook [lindex $row 0] {} }
	check "every hook can be given back" {
		set taken 0
		foreach row [angband_hook] { if {[lindex $row 1]} { incr taken } }
		set taken
	} 0

	# Character creation (T8).  Nothing is asked until the splash is past and
	# a new character has been chosen, and until then there is none at all.
	check "nothing is asked about a character before creation begins" {
		catch {angband_birth answer back} e
		list [angband_birth] [winfo exists .birth] $e
	} "{} 0 {there is no character yet}"

	birth_pass
}

# --- the third pass: making a character -------------------------------------

# Past the splash, the Choose Game window and the Birth window -- the first
# point at which this session has a character the game is really playing.  The
# runner gives the game a save directory of its own, so this is always a new
# character.
proc birth_pass {} {
	set ::birthseen {}
	set ::birthstep ""
	set ::chooses 0
	bind . <<Angband_CHOOSEGAME>> {+
		after 300 [list choose_pass [incr ::chooses]]
	}
	bind . <<Angband_BIRTHVIEW>> {+
		after cancel $::birthstep
		set ::birthstep [after 300 birth_pass_step]
	}
	bind . <<Angband_ENTER_GAME>> {+ after 300 birth_pass_done }
	set ::birthwatch [after 30000 {
		check "the character was made in the Birth window" {
			list timed out at $::birthseen
		} "made"
		finish
	}]
	if {[llength [angband_savefile]]} {
		# Already choosing: the key that follows angband_push in the first
		# pass is the one the splash took.
		after 300 [list choose_pass [incr ::chooses]]
	} else {
		angband_key 0 0 " "
	}
}

# The Choose Game window: at the start, with nothing in the save directory
# but a new character to make, and again after New Game, where the character
# just finished is among the dead and a new one is still what is offered.
proc choose_pass {n} {
	if {$n == 1} {
		check "the game starts at the Choose Game window, offering a new character" {
			list [angband_savefile] \
				[lmap row [angband_savefile list] {lindex $row 3}] \
				[.choose.f.btns.new cget -default] \
				[.choose.f.btns.open instate disabled] \
				[stock_widgets_only .choose]
		} "{0 0} new active 1 {classic {}}"
		choose_new
		return
	}

	after cancel $::deathwatch
	check "New Game goes back to the Choose Game window, the character dead" {
		set row [lsearch -inline -index 1 [angband_savefile list] Bridge]
		list [lindex $row 3] [lindex $row 9] \
			[.choose.f.list.tv selection] [.choose.f.btns.new cget -default]
	} "dead Retiring {} active"

	# The character retired with the isometric view on (death_pass).  With no
	# level in play the view draws nothing, so the text the game puts on the
	# map pane is on black as it is on the flat map, and not on paper.
	check "with no level in play the isometric view leaves the map pane black" {
		update
		set c .pw.top.map.c
		set paper 0
		foreach item [$c find withtag all] {
			if {[$c type $item] ne "image"} continue
			set img [$c itemcget $item -image]
			for {set y 30} {$y < [image height $img] - 30} {incr y 23} {
				for {set x 150} {$x < [image width $img] - 10} {incr x 31} {
					lassign [$img get $x $y -withalpha] r g b a
					if {$a == 255 && $r > 200 && $g > 200 && $b > 200} {
						incr paper
					}
				}
			}
		}
		list [angband_iso] $paper
	} "colour 0"

	# Delete, answered yes: the savefile goes from the folder and from the
	# list, and the game will not play it.
	check "Delete takes a savefile out of the save folder and the list" {
		lassign [lsearch -inline -index 1 [angband_savefile list] Bridge] \
			n file path
		.choose.f.list.tv selection set c$n
		rename tk_messageBox bridge_messageBox
		proc tk_messageBox {args} { return yes }
		catch choose_delete
		rename tk_messageBox {}
		rename bridge_messageBox tk_messageBox
		list [file exists $path] \
			[lsearch -index 1 [angband_savefile list] Bridge] \
			[.choose.f.list.tv exists c$n] \
			[catch {angband_savefile answer $n}]
	} "0 -1 0 1"
	finish
}

proc birth_pass_step {} {
	lassign [angband_birth] stage
	if {$stage eq ""} return
	lappend ::birthseen $stage

	switch -- $stage {
		race {
			check "the Birth window asks for a race, from the game's list" {
				lassign [angband_birth choices] cursor rows
				list [winfo exists .birth] [expr {[llength $rows] > 10}] \
					[lindex $rows 0 1] [stock_widgets_only .birth]
			} "1 1 Human {classic {}}"

			check "and describes it in the game's words" {
				string match "*Hit die:*XP mod:*" [angband_birth describe 0]
			} 1

			# And in words, from each data file's description: every race,
			# class and realm has one.
			check "and in prose, every race, class and realm of them" {
				set bare {}
				foreach kind {race class realm} {
					foreach name [angband_birth names $kind] {
						if {[angband_birth prose $kind $name] eq ""} {
							lappend bare "$kind $name"
						}
					}
				}
				list [string match "The human is*" [angband_birth prose race Human]] \
					[llength [angband_birth names class]] $bare
			} "1 14 {}"

			# Beside the steps, the character as its portrait will show it:
			# while a race is being chosen, the one under the cursor.
			check "the Birth window shows the race under the cursor" {
				update
				set tv .birth.f.menu.list.tv
				$tv selection set [lindex [$tv children {}] 0]
				update
				set one [birth_likeness data]
				$tv selection set [lindex [$tv children {}] 3]
				update
				set other [birth_likeness data]
				list [winfo ismapped .birth.f.head.art] \
					[image width birth_likeness] [expr {$one ne $other}]
			} "1 64 1"

			# The rest at random, as '@' does on the text screen.
			birth_answer finish
		}
		confirm {
			# What the Birth window shows at the end is what the windows will
			# show in play: the same race, class and sex, from the same rolls.
			check "the portrait at birth is the one the character will have" {
				image create photo probe_birth
				portrait_put probe_birth 64
				set same [expr {[probe_birth data] eq [birth_likeness data]}]
				image delete probe_birth
				set same
			} 1

			check "the character waits to be confirmed" {
				set c [angband_birth character]
				list [expr {[dict get $c name] ne ""}] \
					[expr {[dict get $c race] ne ""}] \
					[expr {[dict get $c hitpoints] > 0}]
			} "1 1 1"
			# Return, on the button that has the focus -- which did nothing
			# until the window pressed it.  The pass ends only if it works.
			event generate .birth.f.btns.next <Return>
		}
		default {
			# A stage the random finish should have answered; take it
			# forward so that the pass still ends.
			birth_next
		}
	}
}

proc birth_pass_done {} {
	after cancel $::birthwatch

	# The race's checks run only if the race is the first thing seen, so
	# say so when it was not, rather than passing without them.  Seen once,
	# not reproduced: the pass went straight to the confirmation.
	check "the Birth window was seen asking for the race first" {
		lindex $::birthseen 0
	} "race"
	check "the character was made in the Birth window" {
		list [winfo exists .birth] [expr {[angband_player race] ne ""}] \
			[expr {[lindex [angband_player hitpoints] 1] > 0}]
	} "0 1 1"

	# The spell book's view of the character: the books carried that can be
	# read, and a refusal by name for a pack position that is not one.
	check "the spell book lists books and refuses what is not one" {
		set books [angband_book books]
		set shapes {}
		foreach row $books { lappend shapes [llength $row] }
		catch {angband_book spells 999} e
		list [expr {[lsort -unique $shapes] in {{} 3}}] \
			[string is boolean -strict [angband_book chooses]] $e
	} "1 1 {no book at inventory 999}"

	# The options, now that the character exists: a birth option is the
	# character's, which option_set() alone does not enforce, and each row
	# says whether it can be changed so a window can grey it.
	check "a birth option is fixed once the character exists" {
		catch {angband_option birth_no_selling 1} e
		set row [lsearch -inline -index 0 [angband_option] birth_no_selling]
		list $e [lindex $row 4] \
			[lindex [lsearch -inline -index 0 [angband_option] use_old_target] 4]
	} "{birth options are fixed once a character is made} 0 1"

	check "the Options window is Tk's own widgets, birth options greyed" {
		options_window
		set dis 0
		foreach w [winfo children .options.f.nb.birth.scroll.c.in] {
			if {[$w instate disabled]} { incr dis }
		}
		set r [list [stock_widgets_only .options] [expr {$dis > 10}]]
		destroy .options
		set r
	} "{classic {}} 1"

	# The windows that show the character (OBS-46) show its portrait, which
	# is the same whether the map is drawn in tiles or in letters.  The map
	# tile is still there to fall back on, and in letters there is none.
	check "the Character window shows the portrait, in tiles and in letters" {
		image create photo probe_tile
		set ok [angband_tile player probe_tile 64]
		set big [expr {max([image width probe_tile], [image height probe_tile])}]
		character_window
		update
		set shown [.character.f.top.id.glyph itemcget tile -state]
		set was [angband_tileset]
		set text [expr {[catch {angband_tileset 0}] ? "?"
			: [angband_tile player probe_tile 64]}]
		event generate . <<TilesChanged>>
		update
		set still [.character.f.top.id.glyph itemcget tile -state]
		set letter [.character.f.top.id.glyph itemcget letter -state]
		angband_tileset $was
		event generate . <<TilesChanged>>
		update
		destroy .character
		image delete probe_tile
		list $ok $big $shown $text $still $letter \
			[image width character_tile]
	} "1 64 normal 0 normal hidden 64"

	# 784 portraits, made by scripts/portraits/build-portraits.py: one for
	# every race and class the game has, as a man and as a woman, each with a
	# figure in it -- a cell left empty would be a blank square in a window.
	# The build refuses an empty one.  Here every race is read back from each
	# sheet, in a class and a sex that walk through all of them; not the whole
	# sheet, which takes Tk some 17 seconds to load at 64.
	check "every race and class the game has, has a portrait" {
		portrait_load
		set races [angband_birth names race]
		set classes [angband_birth names class]
		set missing {}
		foreach r $races {
			if {$r ni $::portrait(races)} { lappend missing $r }
		}
		foreach c $classes {
			if {$c ni $::portrait(classes)} { lappend missing $c }
		}
		set empty 0
		set rows [expr {2 * [llength $::portrait(classes)]}]
		foreach sheet $::portrait(sheets) {
			set s [lindex $sheet 0]
			for {set col 0} {$col < [llength $::portrait(races)]} {incr col} {
				set cell [portrait_cell $sheet [expr {$col * $s}] \
					[expr {$col % $rows * $s}]]
				if {$cell eq "" || [$cell transparency get \
						[expr {$s / 2}] [expr {$s - 4}]]} {
					incr empty
				}
			}
		}
		list [llength $races] [llength $classes] [llength $::portrait(sheets)] \
			$missing $empty
	} "28 14 2 {} 0"

	# The game has no sex for a character; the portrait takes one from what
	# birth rolled, so it is the same every time.  On its class's backdrop in a
	# window, and on nothing on the tombstone.
	check "a portrait is the same every time, on its backdrop or on nothing" {
		image create photo probe_portrait
		set sex [portrait_sex]
		set drawn [portrait_put probe_portrait 64]
		set size [list [image width probe_portrait] [image height probe_portrait]]
		set row [lsearch -exact $::portrait(classes) [angband_player class]]
		set s [lindex [portrait_sheet 64] 0]
		set ground [[portrait_cell [portrait_sheet 64] [expr {$row * $s}] \
			[expr {2 * [llength $::portrait(classes)] * $s}]] get 0 0]
		set corner [probe_portrait get 0 0]
		portrait_put probe_portrait 64 0
		set bare [probe_portrait transparency get 0 0]
		# The Record's, at 32, is the smaller sheet's rather than a crop.
		portrait_put probe_portrait 32
		set small [list [image width probe_portrait] [image height probe_portrait]]
		image delete probe_portrait
		list [expr {$sex in {M F}}] [expr {[portrait_sex] eq $sex}] $drawn \
			$size [expr {$corner eq $ground}] $bare $small
	} "1 1 1 {64 64} 1 1 {32 32}"

	# The Hall of Fame is the game's table, and the character being played is
	# in it where its score would put it, as the game's own prediction does.
	check "the Hall of Fame places the character being played" {
		set mine {}
		foreach row [angband_scores] {
			if {[dict get $row you]} { set mine $row }
		}
		fame_window
		update
		set r [list [dict get $mine how] \
			[expr {[dict get $mine who] eq [angband_player name]}] \
			[expr {[llength [.fame.f.list.t tag ranges you]] > 0}] \
			[stock_widgets_only .fame]]
		destroy .fame
		set r
	} "{nobody (yet!)} 1 1 {classic {}}"

	# A notch of the wheel is a few rows.  Tk 9 reports one as 120, and the
	# page used to scroll by that many units -- to the end, at once.
	check "a notch of the wheel scrolls the Options page a little" {
		options_window interface
		update
		set c .options.f.nb.interface.scroll.c
		set before [lindex [$c yview] 0]
		event generate $c <MouseWheel> -delta -120
		update
		set after [lindex [$c yview] 0]
		destroy .options
		list $before [expr {$after > 0 && $after < 0.5}]
	} "0.0 1"

	# The underlined letters.  On the Mac, Option and a letter arrives as the
	# character it types -- Option-B is "∫" -- so the shortcut is read back from
	# the key: Carbon's code for B is 11, in the top byte of Tk's key code.
	# Elsewhere it is Alt, bound as it always was.
	check "an underlined letter chooses its tab, but not in a text field" {
		options_window interface
		update
		if {[tk windowingsystem] eq "aqua"} {
			set code [expr {(11 << 24) | 0x222B}]
			set took [accel_option .options .options.f.nb $code]
			set tab [.options.f.nb select]
			ttk::entry .options.probe
			set typing [accel_option .options .options.probe $code]
			destroy .options.probe
			set r [list $took $tab $typing]
		} else {
			uplevel #0 [bind .options <Alt-b>]
			set r [list 1 [.options.f.nb select] 0]
		}
		destroy .options
		set r
	} "1 .options.f.nb.birth 0"

	set ::waits 0
	birth_pass_ready
}

# The note on angband_push above: with a character in play the queue is
# drained, so a command pushed now is carried out.  Pushed once the game is
# waiting for a command -- the menu bar's own test, a command being enabled --
# and holding still takes a turn, which the turn counter shows.
proc birth_pass_ready {} {
	set enabled [llength [lsearch -all -index 5 [angband_commands] 1]]
	if {!$enabled && [incr ::waits] < 50} {
		after 200 birth_pass_ready
		return
	}
	set ::turn0 [angband_player turn]
	set ::pushed [catch {angband_push CMD_HOLD} ::pusherr]
	set ::waits 0
	birth_pass_held
}

proc birth_pass_held {} {
	if {[angband_player turn] == $::turn0 && [incr ::waits] < 25} {
		after 200 birth_pass_held
		return
	}
	check "a pushed command is carried out once there is a character" {
		list [expr {[angband_player turn] > $::turn0}] $::pushed $::pusherr
	} "1 0 {}"

	# --- pointing at the map ---------------------------------------------

	# Every cell of the map pane asked in turn, as a pointer passing over it
	# would.  The character's own square is the one the look command calls
	# "You are on ...", so it is found that way rather than by arithmetic
	# this file would have to keep in step with the C; and the message line
	# at the top is not map, so it says nothing.
	check "pointing at the map says what the look command would" {
		set c .pw.top.map.c
		set here {}
		set bad {}
		for {set y [expr {$::angband(cellh) / 2}]} {$y < [winfo height $c]} \
				{incr y $::angband(cellh)} {
			for {set x [expr {$::angband(cellw) / 2}]} \
					{$x < [winfo width $c]} {incr x $::angband(cellw)} {
				set s [angband_look $x $y]
				if {[string match "You are *" $s]} {
					set ::look_here [list $x $y]
					lappend here $s
				} elseif {$s ne "" && ![string match "You *" $s]} {
					lappend bad $s
				}
			}
		}
		list [llength [lsort -unique $here]] [lsort -unique $bad] \
			[angband_look 1 1]
	} {1 {} {}}

	# Through the bindings, as the pointer itself would arrive and leave.
	check "the line under the map follows the pointer and clears behind it" {
		set c .pw.top.map.c
		lassign $::look_here x y
		event generate $c <Motion> -x $x -y $y
		update
		set over [.pw.top.map.look cget -text]
		event generate $c <Leave>
		update
		list [string match "You are *" $over] [.pw.top.map.look cget -text]
	} {1 {}}

	# The roguelike keyset fires at the nearest target with Tab, which the
	# game codes as KC_TAB, above ASCII.  It came through as that byte, which
	# is not even valid UTF-8, and a menu cannot show it.  The keyset is the
	# character's, so this waits for one to be in play.
	check "a key with no character is named, not passed as a byte" {
		set was [angband_option rogue_like_commands]
		angband_option rogue_like_commands 1
		set row [lsearch -inline -index 3 [angband_commands] \
			"Fire at nearest target"]
		angband_option rogue_like_commands $was
		lindex $row 4
	} Tab

	# The Choice pane's item menu, built as clicking the first item builds
	# it.  It went missing when the menu bar's keys moved out of brackets: it
	# still called the procs that put them there, and nothing tested it.
	check "clicking an item builds its menu, with the keys in their own column" {
		set m [choice_menu_build 0]
		list [$m entrycget 2 -label] [$m entrycget 2 -accelerator]
	} [list Inspect [commands_accel I]]

	# --- ignoring and auto-inscription ---------------------------------------

	# The game's own lists, as its ignoring menu has them: a quality setting
	# for each of 26 kinds of gear, rings and amulets with only two of the
	# five, and 22 groups ignored by kind.
	check "the ignoring rules are the game's lists" {
		set q [angband_ignore quality]
		set bad {}
		foreach row $q { if {[llength $row] != 4} { lappend bad $row } }
		list [llength $q] [llength [lindex [lsearch -inline -index 1 $q Rings] 3]] \
			[llength [lindex $q 0 3]] [llength [angband_ignore groups]] $bad
	} {26 2 5 22 {}}

	check "a quality setting is set, read back and put back" {
		angband_ignore quality 1 2
		set was [lindex [angband_ignore quality] 0 2]
		angband_ignore quality 1 0
		list $was [lindex [angband_ignore quality] 0 2]
	} {2 0}

	check "a setting the game does not have is refused by name" {
		catch {angband_ignore quality 24 3} e1
		catch {angband_ignore kind 1 maybe 1} e2
		catch {angband_ignore sideways} e3
		list $e1 $e2 [string match "expected quality,*" $e3]
	} {{Rings take a setting from 0 to 1} {expected aware or unaware, not: maybe} 1}

	# The ignore menu for one item, as the game's k shows it, and in the
	# Choice pane's item menu as a submenu of its choices.
	check "an item's Ignore is a submenu of the game's choices for it" {
		set choices [angband_ignore item inventory 0]
		set m [choice_menu_build 0]
		set sub ""
		for {set e 0} {$e <= [$m index end]} {incr e} {
			if {[$m type $e] eq "cascade"} { set sub [$m entrycget $e -menu] }
		}
		list [lindex $choices 0 1] \
			[expr {$sub ne "" ? [$sub entrycget 0 -label] : "no submenu"}] \
			[expr {$sub ne "" ? [$sub index end] + 1 == [llength $choices] : 0}]
	} {{This item only} {This item only} 1}

	check "the Options window's Ignoring page is Tk's own widgets" {
		options_window ignore
		update
		set r [list [.options.f.nb.ignore.list.lb size] \
			[llength [lsearch -all [lmap w [winfo children $::ignore(inner)] \
				{winfo class $w}] TMenubutton]] \
			[stock_widgets_only .options]]
		destroy .options
		set r
	} {24 26 {classic {}}}

	# A kind the character knows, inscribed for good and then not, as the
	# knowledge screen's { and } do.
	check "an object kind is inscribed when found, and stops" {
		set k [lindex [lsearch -inline -index 3 [angband_object list] 1] 0]
		angband_object inscribe $k "=g"
		set on [dict get [angband_object info $k] inscription]
		angband_object inscribe $k ""
		list $on [dict get [angband_object info $k] inscription]
	} {=g {}}

	check "the Knowledge window offers inscriptions for objects and runes only" {
		knowledge_window
		set r {}
		foreach cat {objects runes monsters} {
			set ::knowledge(cat) $cat
			knowledge_switch
			update
			lappend r [expr {[winfo manager .knowledge.f.body.detail.insc] ne ""}]
		}
		destroy .knowledge
		set r
	} {1 1 0}

	# --- the Flags page, with a character -----------------------------------

	check "there is a column for every equipment slot, each named" {
		set bad {}
		set cols [angband_flags columns]
		if {![llength $cols]} { lappend bad "no columns at all" }
		foreach c $cols {
			if {[llength $c] != 9} { lappend bad "width [llength $c]" }
			if {[lindex $c 1] eq ""} { lappend bad "slot [lindex $c 0]: no name" }
			if {[lindex $c 6] ni {0 1}} { lappend bad "slot [lindex $c 0]: runes" }
		}
		set bad
	} ""

	# The shape that matters: one value per slot and one more for the
	# character. A grid that dropped the last column would answer "where
	# does this come from" wrongly every time the answer is "from you".
	check "every row carries one value per slot and one for the character" {
		set n [llength [angband_flags columns]]
		set bad {}
		foreach group [angband_flags categories] {
			foreach row [angband_flags rows $group] {
				lassign $row label known values auxs renderer result without curses origin
				if {[llength $row] != 10} { lappend bad "$label: width" }
				if {[llength $result] != 2} { lappend bad "$label: result" }
				if {[llength $without] != $n} { lappend bad "$label: without" }
				if {[llength $curses] != $n} { lappend bad "$label: curses" }
				if {[dict keys $origin] ne {race racelevel class classlevel shape}} {
					lappend bad "$label: origin"
				}
				if {[llength $values] != $n + 1} {
					lappend bad "$label: [llength $values] values for $n slots"
				}
				if {[llength $auxs] != $n + 1} {
					lappend bad "$label: [llength $auxs] auxs for $n slots"
				}
				if {$known ni {0 1}} { lappend bad "$label: known=$known" }
				if {$renderer eq ""} { lappend bad "$label: no renderer" }
			}
		}
		set bad
	} ""

	# Bounded at both ends. The lower bound says the grid describes
	# something; the upper one is the check that would have caught the
	# segfault. advance_ui_entry_iterator does no bounds check and never
	# returns NULL at the end, so a loop that waits for NULL walks off the
	# array -- which passed on macOS and crashed the Windows Tk build. A
	# runaway loop shows up here as far more rows than there are entries in
	# ui_entry.txt, of which there are 47 before the parameterised ones are
	# expanded.
	check "the four groups describe something, and not more than exists" {
		set n 0
		foreach group [angband_flags categories] {
			incr n [llength [angband_flags rows $group]]
		}
		list [expr {$n > 10}] [expr {$n < 200}]
	} {1 1}

	# The sentinels go out as words.  A number this large in a row is one
	# that escaped, and a script would draw it as a huge bonus.
	check "no sentinel reaches a script as a number" {
		set bad {}
		foreach group [angband_flags categories] {
			foreach row [angband_flags rows $group] {
				lassign $row label known values auxs renderer result
				foreach v [concat $values $auxs $result] {
					if {[string is integer -strict $v] && abs($v) > 1000000} {
						lappend bad "$label: $v"
					}
				}
			}
		}
		set bad
	} ""

	# describe_ui_entry_player_origin() walks the same inputs as
	# compute_ui_entry_values_for_player(), and has to be kept in step with
	# it.  A value in the character's column that it cannot attribute is the
	# sign that the two have drifted.
	check "every value in the character's column says where it comes from" {
		set bad {}
		foreach group [angband_flags categories] {
			foreach row [angband_flags rows $group] {
				lassign $row label known values auxs renderer result without curses origin
				set v [lindex $values end]
				if {![string is integer -strict $v] || $v == 0} continue
				set from 0
				foreach k {race racelevel class classlevel shape} {
					if {[dict get $origin $k]} { set from 1 }
				}
				if {!$from} { lappend bad $label }
			}
		}
		set bad
	} ""

	# The cards quote the manual's list of properties, so a row the manual
	# does not describe is a card with no description.
	check "every row has its description in the manual" {
		set missing {}
		foreach group [angband_flags categories] {
			foreach row [angband_flags rows $group] {
				if {[flags_description [lindex $row 0]] eq ""} {
					lappend missing [lindex $row 0]
				}
			}
		}
		set missing
	} ""

	# The ten this project bound in DEC-152. Asserted by name rather than
	# trusted, because a bindui: naming an entry that does not exist is
	# silently ignored -- init.c:2094 records why that cannot be caught at
	# parse time -- so a typo in one of these would lose a row with nothing
	# said anywhere.
	check "the properties bound for this game reach the grid" {
		set seen {}
		foreach group [angband_flags categories] {
			foreach row [angband_flags rows $group] {
				lappend seen [lindex $row 0]
			}
		}
		set missing {}
		foreach want {"Cut resistance" Reflection "Pass wall" "Ghoul touch"
					  "Fiery aura" "Electric aura" Luck "Anti-magic"
					  "Cannot eat" Mana} {
			if {$want ni $seen} { lappend missing $want }
		}
		set missing
	} ""

	# And the ones deliberately left out stay out: a brand belongs to a
	# weapon's blows rather than to the bearer, and the term screen has no
	# brand entry either.
	check "brands are not rows in the grid" {
		set seen {}
		foreach group [angband_flags categories] {
			foreach row [angband_flags rows $group] { lappend seen [lindex $row 0] }
		}
		set wrong {}
		foreach no {Vampiric Vorpal Chaotic} {
			if {$no in $seen} { lappend wrong $no }
		}
		set wrong
	} ""

	check "the Flags page draws for a real character" {
		character_window
		set ::character(page) flags
		character_switch
		update idletasks
		set c [flags_canvas body]
		set items [llength [$c find all]]
		set none 0
		foreach i [$c find all] {
			if {[$c type $i] eq "text" && [$c itemcget $i -text] eq "No character yet."} {
				set none 1
			}
		}
		destroy .character
		list [expr {$items > 100}] $none
	} {1 0}

	# --- the Spells menu, with a character ----------------------------------

	# The bridge takes Human and then answers the rest at random, so the
	# class may or may not be a caster. These hold either way: an empty pack
	# is as valid an answer as a full one, and what is checked is the shape
	# of whatever comes back.
	check "every book row names a realm" {
		set bad {}
		foreach row [angband_book books] {
			if {[llength $row] != 3} { lappend bad "width [llength $row]" }
			if {[lindex $row 2] eq ""} { lappend bad "[lindex $row 1]: no realm" }
		}
		set bad
	} ""

	# Ten fields now: the tenth is inert, which the Spell Book window had no
	# way to say before and so showed two dud spells as ordinary ones.
	check "every spell row carries its cost, its real failure rate and inert" {
		set bad {}
		foreach book [angband_book books] {
			foreach row [angband_book spells [lindex $book 0]] {
				lassign $row sidx name level mana fail info state castable \
					learnable inert
				if {[llength $row] != 10} { lappend bad "$name: width" }
				if {$inert ni {0 1}} { lappend bad "$name: inert=$inert" }
				if {$mana < 0} { lappend bad "$name: mana $mana" }
				if {$fail < 0 || $fail > 100} { lappend bad "$name: fail $fail" }
			}
		}
		set bad
	} ""

	check "the Spells cascade builds from whatever the character carries" {
		set m [spells_menu_path]
		spellmenu_fill $m
		expr {[$m index end] >= 0}
	} 1

	# If the character happens to carry an inert spell, the menu must refuse
	# to offer it. Written to pass when there is none to find, because the
	# class is random -- what it guards is that a found one is never enabled.
	check "an inert spell is never offered as castable" {
		set bad {}
		foreach book [angband_book books] {
			foreach row [angband_book spells [lindex $book 0]] {
				lassign $row sidx name level mana fail info state castable \
					learnable inert
				if {$inert && [spellmenu_why $state $castable $inert] eq ""} {
					lappend bad $name
				}
			}
		}
		set bad
	} ""

	# --- quests and the home, with a character ------------------------------

	# A new character has the fixed quests and nothing taken, so the list is
	# the ones the game is won by finishing.
	check "the quest list is the fixed ones and no more" {
		set rows [angband_quest list]
		set bad {}
		foreach row $rows {
			set info [angband_quest info [lindex $row 0]]
			if {![dict get $info fixed]} { lappend bad [dict get $info name] }
		}
		list [expr {[llength $rows] > 0}] $bad
	} {1 {}}

	check "every quest row carries a state and a kind" {
		set bad {}
		foreach row [angband_quest list] {
			if {[llength $row] != 5} { lappend bad "width [llength $row]" }
			if {[lindex $row 2] eq ""} { lappend bad "no state" }
			if {[lindex $row 3] eq ""} { lappend bad "no kind" }
		}
		set bad
	} ""

	# The progress columns are real: player.h called both "(unused)" and
	# quest_check counts kills into one and reads the other. A row that
	# reported nothing here would mean the tab was showing a dead field.
	check "a quest knows how much of it is left" {
		set info [angband_quest info [lindex [angband_quest list] 0 0]]
		list [expr {[dict get $info needed] > 0}] \
			[expr {[dict get $info sofar] >= 0}] \
			[expr {[dict get $info sofar] <= [dict get $info needed]}]
	} {1 1 1}

	check "a quest that is not there is refused" {
		catch {angband_quest info 9999} e
		string match "no such quest*" $e
	} 1

	# A new character's home is empty, which is the case the tab has to render
	# rather than divide by.
	check "a new character's home is empty and says so" {
		list [angband_home max] [angband_home list]
	} {0 {}}

	check "nothing at home is refused by index" {
		catch {angband_home info 0} e
		string match "nothing at home is*" $e
	} 1

	# Both tabs are in the browser and both draw, which is the half a bridge
	# check can reach without anyone looking.
	check "the browser has the two new tabs and both draw" {
		global knowledge
		knowledge_window
		set bad {}
		foreach key {quests home} {
			if {![info exists knowledge(accessor,$key)]} {
				lappend bad "$key missing"
				continue
			}
			set knowledge(cat) $key
			if {[catch {knowledge_switch} e]} { lappend bad "$key: $e" }
		}
		update
		destroy .knowledge
		set bad
	} ""

	# The right-hand heading is the category's own word. It was a fixed
	# "Kind", which the Quests tab's state column would have made untrue.
	check "the quests tab heads its right column State" {
		global knowledge
		knowledge_window
		set knowledge(cat) quests
		knowledge_switch
		set h $knowledge(header)
		set knowledge(cat) monsters
		knowledge_switch
		set d $knowledge(header)
		destroy .knowledge
		list [string match "*State*" $h] [string match "*Depth*" $d]
	} {1 1}

	# --- pets, with a character ---------------------------------------------

	# A new character has none, which is the case worth pinning: the window
	# has to say "nothing follows you" rather than divide by a count of zero.
	check "a new character has no pets and owes nothing" {
		set d [angband_pet]
		list [dict get $d count] [dict get $d upkeep] [dict get $d charged]
	} {0 0 0}

	check "but is allowed at least one for nothing" {
		expr {[dict get [angband_pet] free] >= 1}
	} 1

	check "the roster is empty rather than absent" {
		angband_pet list
	} {}

	check "there are five orders and exactly one is in force" {
		set rows [angband_pet orders]
		set on 0
		foreach row $rows { if {[lindex $row 2]} { incr on } }
		list [llength $rows] $on
	} {5 1}

	check "a pet verb with the wrong arity is an arity complaint" {
		catch {angband_pet list extra} e
		string match "wrong # args*" $e
	} 1

	check "an order nobody has heard of is refused" {
		catch {angband_pet order sideways} e
		string match "no such order: sideways*" $e
	} 1

	# Giving an order and reading it back, which is the whole of what the
	# window's radiobuttons do.
	check "an order given is an order held" {
		set was [dict get [angband_pet] order]
		angband_pet order follow
		set got [angband_pet]
		angband_pet order $was
		list [dict get $got order] [dict get $got distance]
	} {follow 6}

	# The one that matters for the window being honest. "Seek and destroy"
	# sets the leash to 255 and no pet ever wanders 255 grids: past the seek
	# distance a pet comes back whatever its leash. A window showing 255
	# would be stating a number the game never uses.
	check "seek and destroy reports the distance that applies, not 255" {
		set was [dict get [angband_pet] order]
		angband_pet order destroy
		set d [angband_pet]
		angband_pet order $was
		list [dict get $d distance] [dict get $d effective] [dict get $d seek]
	} {255 10 10}

	# A keep-away order is negative and is not clamped, so the two agree.
	check "a keep-away order is not clamped" {
		set was [dict get [angband_pet] order]
		angband_pet order away
		set d [angband_pet]
		angband_pet order $was
		expr {[dict get $d distance] == [dict get $d effective]
				&& [dict get $d distance] < 0}
	} 1

	check "the two pet toggles round-trip" {
		set bad {}
		foreach what {doors pickup} {
			set was [angband_pet $what]
			angband_pet $what 1
			if {![angband_pet $what]} { lappend bad "$what: set 1 failed" }
			angband_pet $what 0
			if {[angband_pet $what]} { lappend bad "$what: set 0 failed" }
			angband_pet $what $was
		}
		set bad
	} ""

	# The window itself, built and torn down without anyone looking at it.
	check "the Pets window opens, refreshes and closes" {
		pet_window
		set built [winfo exists .pet]
		pet_refresh
		update
		set alive [winfo exists .pet]
		destroy .pet
		list $built $alive [winfo exists .pet]
	} {1 1 0}

	set ::waits 0
	tips_pass
}

# --- the Tips window --------------------------------------------------------

# The runner's user folder is new each time, so this is a first start: the
# Tips window opens on its own once the game is under way, at the first tip.
proc tips_pass {} {
	if {![winfo exists .tips] && [incr ::waits] < 25} {
		after 200 tips_pass
		return
	}
	check "the Tips window opens when the first game starts, at the first tip" {
		list [winfo exists .tips] $::tips(at) \
			[expr {$::tips(of) eq "1/[llength $::tips(list)]"}] \
			[stock_widgets_only .tips]
	} "1 0 1 {classic {}}"

	check "there are tips, and each is a sentence or more" {
		set short {}
		foreach tip $::tips(list) {
			if {![regexp {[.!?]\)?$} $tip] || [string length $tip] < 30} {
				lappend short $tip
			}
		}
		list [expr {[llength $::tips(list)] >= 32}] $short
	} "1 {}"

	# The original's box is ten lines of text; a tip that needs scrolling
	# would have nothing to say that it did.
	check "every tip fits the window without scrolling" {
		set over {}
		set i 0
		foreach tip $::tips(list) {
			tips_show $i
			update idletasks
			if {[lindex [.tips.f.tip yview] 1] < 1.0} { lappend over [expr {$i + 1}] }
			incr i
		}
		set over
	} ""

	# Where it left off, and whether it opens at all, are the front end's
	# settings, in the user folder -- the runner's own.
	check "the tips carry on where they left off, from the settings file" {
		tips_show 4
		tips_close
		settings_load
		set last [settings_get tips,last ""]
		tips_window
		set at $::tips(at)
		tips_close
		list $last $at [expr {[file dirname $::settings(file)] eq [angband_path user]}] \
			[file exists $::settings(file)]
	} "4 5 1 1"

	check "and whether the window opens at the start is kept" {
		set ::tips(show) 0
		settings_set tips,show 0
		settings_load
		set r [settings_get tips,show 1]
		settings_set tips,show 1
		set r
	} 0

	check "the Help menu opens the tips" {
		set i [.menubar index Help]
		set m [.menubar entrycget $i -menu]
		$m invoke [$m index "Tips…"]
		set r [winfo exists .tips]
		tips_close
		set r
	} 1

	help_pass
}

# --- the Help window --------------------------------------------------------

# The manual, as scripts/build-tk-help made it from docs/: every page the
# Contents names is there, and every link in it leads to a page that is, and
# to a place on that page.  A link that does not is the builder's fault or a
# page that has gone, and either way a player would click it and get nothing.
proc help_pass {} {
	check "the Help window carries the manual's pages" {
		set missing {}
		foreach doc [help_docs] {
			if {![llength [help_page $doc]]} { lappend missing $doc }
		}
		list [expr {[llength [help_docs]] >= 25}] $missing
	} "1 {}"

	check "every link in the manual leads to a page, and a place on it" {
		set marks [dict create]
		foreach doc [help_docs] {
			foreach op [help_page $doc] {
				if {[lindex $op 0] eq "M"} { dict lappend marks $doc [lindex $op 1] }
			}
		}
		set targets {}
		foreach doc [help_docs] {
			foreach op [help_page $doc] {
				if {[lindex $op 0] eq "L"} { lappend targets $doc [lindex $op 3] }
			}
		}
		set queue [help_contents]
		while {[llength $queue]} {
			set queue [lassign $queue node]
			lappend targets "" [lindex $node 2]
			lappend queue {*}[lindex $node 3]
		}
		set broken {}
		foreach {from target} $targets {
			if {[regexp {^(https?|mailto):} $target]} continue
			set at [string first # $target]
			set doc [expr {$at < 0 ? $target : [string range $target 0 $at-1]}]
			set anchor [expr {$at < 0 ? "" : [string range $target $at+1 end]}]
			if {$doc eq ""} { set doc $from }
			if {![dict exists $marks $doc]} {
				lappend broken "$from -> $target"
			} elseif {$anchor ne "" && $anchor ni [dict get $marks $doc]} {
				lappend broken "$from -> $target"
			}
		}
		list [expr {[llength $targets] > 300}] [lrange $broken 0 4]
	} "1 {}"

	check "the Help window opens at its contents, goes to a place, and back" {
		catch {destroy .help}
		help_window
		update
		set first $::helpwin(doc)
		help_show birth#races
		update
		set t .help.f.pw.page.t
		set top [string trim [$t get @0,0 "@0,0 lineend"]]
		set at $::helpwin(doc)
		help_show attack
		help_back
		set back $::helpwin(doc)
		help_next
		list $first $at $top $back $::helpwin(doc)
	} "@contents birth Races birth attack"

	# Showing a page selects it in the Contents tree, and the tree's
	# <<TreeviewSelect>> must not show it again: it did, which selected it
	# again, and the game spun for ever the first time a chapter was opened.
	check "a page selects its Contents entry, and nothing more" {
		set ::shows 0
		trace add execution help_show enter {apply {args { incr ::shows }}}
		help_show dungeon
		set ::shows 0
		update
		update
		trace remove execution help_show enter {apply {args { incr ::shows }}}
		list $::shows [.help.f.pw.side.nb.contents.tv selection]
	} "0 t:dungeon"

	check "Search finds the pages that mention a word, most mentions first" {
		set ::helpwin(query) Wilderness
		help_search
		list [expr {[llength $::helpwin(results)] > 3}] \
			[expr {"wilderness" in [lrange $::helpwin(results) 0 2]}]
	} "1 1"

	# F1 in a window opens the manual where it covers what the window shows:
	# the Character window's page, the Spell Book's realm or, with no book,
	# the realms.
	check "each window's F1 opens its place in the manual" {
		set got {}
		set was $::book(n)
		set ::book(n) ""
		set page $::character(page)
		foreach do {items_help knowledge_help book_help} {
			$do
			lappend got [lindex $::helpwin(history) $::helpwin(at)]
		}
		foreach ::character(page) {virtues info} {
			character_help
			lappend got [lindex $::helpwin(history) $::helpwin(at)]
		}
		set ::book(n) $was
		set ::character(page) $page
		destroy .help
		set got
	} "{command inventory-commands} {command game-status-commands} {realms {}}\
 {virtues {}} {birth character-characteristics}"

	# And the rest of the windows.  Every place their F1 names has to be in
	# the manual -- help_first settles for a chapter, or the contents, when
	# it is not, which would be a renamed heading going unnoticed.
	check "every place a window's F1 names is in the manual" {
		set missing {}
		foreach t {towns#your-house dungeon#town-buildings towns#services
				dungeon#upon-death-and-dying dungeon#winning-the-game
				option#user-interface-options option#birth-options
				option#cheating-options customize#tcl-tk customize#keymaps
				birth#races birth#classes realms#choosing-them birth#stats
				birth#creating-a-character start playing#playing-the-game} {
			if {[help_first $t] ne $t} { lappend missing $t }
		}
		set missing
	} {}

	# Where they land: the shop or the home, a service, the Hall of Fame,
	# each Options tab, a stage of birth, and the main window's own F1.
	check "and the other windows' F1 open theirs" {
		set got {}
		set home $::store(home)
		foreach ::store(home) {0 1} {
			store_help
			lappend got [lindex $::helpwin(history) $::helpwin(at) 1]
		}
		set ::store(home) $home
		foreach do {building_help fame_help} {
			$do
			lappend got [lindex $::helpwin(history) $::helpwin(at) 1]
		}
		options_window
		foreach tab {interface birth cheat display sound} {
			.options.f.nb select .options.f.nb.$tab
			options_help
			lappend got [lindex $::helpwin(history) $::helpwin(at) 1]
		}
		destroy .options
		set stage $::birth(stage)
		foreach ::birth(stage) {race realm roller name} {
			birth_help
			lappend got [lindex $::helpwin(history) $::helpwin(at) 1]
		}
		set ::birth(stage) $stage
		catch {uplevel #0 [bind . <F1>]}
		lappend got [lindex $::helpwin(history) $::helpwin(at)]
		destroy .help
		set got
	} "town-buildings your-house services upon-death-and-dying\
 user-interface-options birth-options cheating-options tcl-tk tcl-tk\
 races choosing-them stats creating-a-character {playing playing-the-game}"

	check "Help ▸ Help opens the Help window" {
		destroy .help
		.menubar.about invoke 0
		set r [winfo exists .help]
		destroy .help
		set r
	} 1

	# The original's ? opened its help browser, and so does this one's:
	# do_cmd_help asks the front end through help_view_hook.
	angband_key 63 0 ?
	set ::waits 0
	help_key_wait
}

proc help_key_wait {} {
	if {![winfo exists .help] && [incr ::waits] < 25} {
		after 200 help_key_wait
		return
	}
	check "the game's ? opens the Help window" {
		set r [winfo exists .help]
		catch {destroy .help}
		set r
	} 1
	display_pass
}

# --- the Display page -------------------------------------------------------

# The front end's own options: the tile size, the panes' fonts and the
# colours, each kept in the settings.  With a character in play, so that what
# each asks of the game -- a redraw -- is the real thing.
proc display_pass {} {
	check "the tile size changes, and is kept" {
		set was [angband_tilescale]
		display_tilescale 2
		set now [angband_tilescale]
		settings_load
		set kept [settings_get display,tilescale 1]
		display_tilescale $was
		catch {angband_tilescale 9} e
		list $now $kept $e
	} "2 2 {the tile scale runs from 1 to 4}"

	# A pane's cell is its font's: the second cell of the messages pane sits
	# one character of the new font along, which it does only if the pane was
	# measured again.
	check "a pane's font measures the pane again" {
		set c [lindex $::angband(terms) 1 0]
		lassign [font configure panefont -family] family
		set size [font configure panefont -size]
		display_font panes $family 17
		update
		set at [lindex [$c coords [lindex [$c find all] 2]] 0]
		set want [font measure panefont W]
		set kept [lindex [settings_get display,font,panes {}] 1]
		display_font panes $family $size
		update
		list [expr {$at == $want}] $kept \
			[expr {[lindex [$c coords [lindex [$c find all] 2]] 0]
				== [font measure panefont W]}]
	} "1 17 1"

	# The windows' text is one size, which every window's fonts follow -- and
	# Tk's own, and the height of a list's rows -- and which is kept.
	check "the window text sets every window's fonts, and is kept" {
		set was $::display(uisize)
		set body [uifont 12]
		ui_treeview Probe.Treeview $body
		set rows [ttk::style lookup Probe.Treeview -rowheight]
		set tk [font configure TkDefaultFont -size]
		display_uisize 17
		set got [list [font configure $body -size] \
			[font configure helpbody -size] \
			[expr {[ttk::style lookup Probe.Treeview -rowheight] > $rows}] \
			[expr {[font configure TkDefaultFont -size] > $tk}] \
			[settings_get display,font,windows {}]]
		catch {display_uisize 40} e
		display_uisize $was
		lappend got [font configure $body -size] $e
	} "16 17 1 1 17 12 {a size from 9 to 24}"

	# And none of them names a size of its own, which would not follow it.
	check "no window's script names a font size outright" {
		set named {}
		foreach f [glob -directory $::display(dir) *.tcl] {
			set h [open $f]
			set text [read $h]
			close $h
			if {[regexp {\{(Helvetica|Courier|Times) [0-9]} $text]} {
				lappend named [file tail $f]
			}
		}
		set named
	} {}

	check "a palette changes the game's colours, and the game's come back" {
		display_palette colourblind
		update
		set cb [dict get [concat {*}[angband_palette]] "Light Green"]
		set bar [ttk::style configure Progresssp.Horizontal.TProgressbar \
			-background]
		set kept [settings_get display,palette game]
		display_palette game
		update
		list $cb [expr {$bar eq [dict get [lindex [dict get \
			[display_palettes] colourblind] 2] mana]}] $kept \
			[dict get [concat {*}[angband_palette]] "Light Green"]
	} "{#88f8e0} 1 colourblind #00ff00"

	# A palette cannot recolour a tile, so with Neon on the map the colour-blind
	# palette brings Neon's colour-blind sheet (mode 8), and leaving it brings
	# Neon back.  A sheet chosen by hand is left alone: here 8 itself, which
	# stays when the palette goes.
	check "the colour-blind palette brings Neon's colour-blind tiles" {
		set was [angband_tileset]
		angband_choose_tileset 7
		set said [display_palette colourblind]
		set with [angband_tileset]
		set custom [display_palette custom]
		set custom [list $custom [angband_tileset]]
		display_palette game
		set back [angband_tileset]
		angband_choose_tileset 8
		display_palette colourblind
		display_palette game
		set own [angband_tileset]
		angband_choose_tileset $was
		list $with [string match "*colour-blind*" $said] $custom $back $own
	} "8 1 {{} 8} 7 8"

	icons_checks
	iso_pass
}

# The original's "Show icons in inventory/store list" (display.tcl): an item's
# row carries its tile, which angband_tile icon draws, and every window that
# names an item shows it where it showed the letter -- unless the option is
# off, or the map is drawn in letters.  Neon (7) has a tile for every item.
proc icons_checks {} {
	check "an item's row carries its tile, and in letters it has none" {
		set was [angband_tileset]
		angband_choose_tileset 7
		set tile [lindex [angband_gear inventory] 0 10]
		image create photo probe_icon
		set ok [angband_tile icon $tile probe_icon 32 #000000]
		set size [list [image width probe_icon] [image height probe_icon]]
		set cell [angband_tile size]
		angband_choose_tileset 0
		set none [lindex [angband_gear inventory] 0 10]
		set text [angband_tile icon $tile probe_icon 32]
		set nocell [angband_tile size]
		set empty [angband_tile icon {} probe_icon 32]
		angband_choose_tileset $was
		image delete probe_icon
		list [llength $tile] $ok $size $cell $none $text $nocell $empty
	} "2 1 {32 32} {32 32} {} 0 {} 0"

	# Over black for a list, as the map lays a tile on the floor, and with the
	# sheet's own transparency without a ground.
	check "an icon is laid over its ground, and keeps its transparency without" {
		set was [angband_tileset]
		angband_choose_tileset 7
		set tile [lindex [angband_gear inventory] 0 10]
		image create photo probe_icon
		angband_tile icon $tile probe_icon 32
		set bare [probe_icon transparency get 0 0]
		angband_tile icon $tile probe_icon 32 #000000
		set laid [list [probe_icon transparency get 0 0] [probe_icon get 0 0]]
		catch {angband_tile icon $tile probe_icon 32 black} e
		catch {angband_tile icon {1 2 3} probe_icon 32} e2
		angband_choose_tileset $was
		image delete probe_icon
		list $bare $laid $e $e2
	} "1 {0 {0 0 0}} {expected a colour as #rrggbb, not: black}\
		{expected a tile as {attr char}, not: 1 2 3}"

	# Whole steps, because the sheets are pixel art: up where the space has
	# room for two or more, down by halves and quarters where it has not.
	check "an icon is drawn at a whole multiple or fraction of its tile" {
		lmap {n fit} {32 17 32 32 16 40 8 17 32 20 32 10 8 4} {
			icon_step $n $fit
		}
	} "16 32 32 16 16 8 4"

	check "a list's icons are never smaller than the tile set's own" {
		set was [angband_tileset]
		angband_choose_tileset 7
		set got [list [icon_row 17] [icon_row 70] [icon_fit 20]]
		settings_set display,itemicons 0
		lappend got [icon_row 17] [icon_fit 20]
		settings_set display,itemicons 1
		angband_choose_tileset $was
		set got
	} "32 64 16 0 0"

	check "the Items window shows the tiles, and the letters with the option off" {
		set was [angband_tileset]
		angband_choose_tileset 7
		items_window
		update
		set t [items_pack_text]
		set c [items_doll_canvas]
		set worn {}
		foreach row [angband_gear equipment] {
			if {[lindex $row 2] ne ""} { lappend worn [lindex $row 0] }
		}
		set pack [llength [angband_gear inventory]]
		set on [list [expr {[llength [$t image names]] == $pack}]]
		# And each name starts clear of its icon, which is wider than the
		# letter's cell: the image, the tab after it, then the name.
		set clear 1
		foreach {key value index} [$t dump -image 1.0 end] {
			lassign [$t bbox $index] ix iy iw ih
			set nx [lindex [$t bbox "$index + 2c"] 0]
			if {$nx eq "" || $nx < $ix + $iw} { set clear 0 }
		}
		lappend on $clear
		set bad 0
		foreach slot $worn {
			if {[$c itemcget i$slot -image] eq ""
					|| [$c itemcget g$slot -text] ne ""} { incr bad }
		}
		lappend on $bad
		settings_set display,itemicons 0
		event generate . <<TilesChanged>>
		update
		set off [list [llength [$t image names]] \
			[expr {[llength [$t tag ranges glyph]] / 2 == $pack}]]
		set bad 0
		foreach slot $worn {
			if {[$c itemcget i$slot -image] ne ""
					|| [$c itemcget g$slot -text] eq ""} { incr bad }
		}
		lappend off $bad
		settings_set display,itemicons 1
		event generate . <<TilesChanged>>
		update
		destroy .items
		angband_choose_tileset $was
		list $on $off
	} "{1 1 0} {0 1 0}"

	check "the item prompt's pane shows the tiles, and the letters in letters" {
		set was [angband_tileset]
		angband_choose_tileset 7
		update
		set n [llength [[choice_text] image names]]
		angband_choose_tileset 0
		update
		set m [llength [[choice_text] image names]]
		angband_choose_tileset $was
		update
		list [expr {$n == [llength [angband_gear inventory]]}] $m
	} "1 0"

	# The Store window opens only on walking into a shop, which this test does
	# not, so its two procs are given a table of their own and the pack's rows
	# in the shape of a shelf's.
	check "a shop's list shows each item's tile in a column of its own" {
		set was [angband_tileset]
		angband_choose_tileset 7
		# The new set's <<TilesChanged>> forgets every icon, and this table is
		# not the Store window, which would draw itself again: so before it.
		update
		set rows {}
		foreach row [angband_gear inventory] {
			lassign $row n label name mention number weight glyph type part \
				colour tile
			lappend rows [list $n $name $number $weight 10 $glyph $colour 1 \
				$tile]
		}
		toplevel .probestore
		ui_treeview Store.Treeview [uifont 12]
		ttk::treeview .probestore.tv -style Store.Treeview \
			-columns {item weight price}
		pack .probestore.tv
		store_icons .probestore.tv
		store_fill .probestore.tv $rows stock
		update
		set first [lindex [.probestore.tv children {}] 0]
		# The icon's whole width inside its column: with Tk's own row layout
		# the room for an expand arrow pushed it half out.
		lassign [.probestore.tv bbox $first #0] x y w h
		set mid [expr {$y + $h / 2}]
		set inside [expr {[.probestore.tv identify element [expr {$x + 2}] $mid]
			eq "image" && [.probestore.tv identify element \
				[expr {$x + $::store(icon) - 2}] $mid] eq "image"}]
		set got [list [.probestore.tv cget -show] \
			[expr {[.probestore.tv item $first -image] ne ""}] \
			[expr {[ttk::style lookup Store.Treeview -rowheight] >= 36}] $inside]
		settings_set display,itemicons 0
		store_icons .probestore.tv
		store_fill .probestore.tv $rows stock
		lappend got [.probestore.tv cget -show] \
			[.probestore.tv item $first -image] \
			[expr {[ttk::style lookup Store.Treeview -rowheight]
				== [font metrics [uifont 12] -linespace] + 6}]
		settings_set display,itemicons 1
		destroy .probestore
		angband_choose_tileset $was
		set got
	} "{tree headings} 1 1 1 headings {} 1"

	check "the Flags page's columns and the Knowledge window show tiles" {
		set was [angband_tileset]
		angband_choose_tileset 7
		character_window
		set ::character(page) flags
		character_switch
		update
		set c [flags_canvas head]
		set worn 0
		foreach col [angband_flags columns] {
			if {[lindex $col 2] ne ""} { incr worn }
		}
		set shown 0
		foreach i [$c find all] {
			if {[$c type $i] eq "image" && [$c itemcget $i -image] ne ""} {
				incr shown
			}
		}
		destroy .character
		knowledge_window
		set ::knowledge(cat) objects
		knowledge_switch
		update
		set lb .knowledge.f.body.list.lb
		set kn [list]
		if {[$lb size]} {
			knowledge_select 0
			set g .knowledge.f.body.detail.head.glyph
			lappend kn [expr {[$g itemcget tile -image] ne ""}] \
				[$g itemcget glyph -text]
		} else {
			lappend kn 1 {}
		}
		destroy .knowledge
		angband_choose_tileset $was
		list [expr {$shown == $worn}] $kn
	} "1 {1 {}}"
}

# --- the isometric view -------------------------------------------------------

# The map pane drawn isometrically (tcl/iso.c): each style turns on and off,
# the pointer finds the character's square in it -- one diamond, a square of
# the view across -- and the ASCII style, which stands the text map up, takes
# the text tile set and gives the other back.  As the pointing check above
# does, the character is found by asking, not by arithmetic kept in step
# with the C.

# The points of the map pane, every few pixels, that the look command says
# are the character's own square.
proc iso_here {} {
	set c .pw.top.map.c
	set here {}
	for {set y 2} {$y < [winfo height $c]} {incr y 4} {
		for {set x 2} {$x < [winfo width $c]} {incr x 4} {
			if {[string match "You are *" [angband_look $x $y]]} {
				lappend here [list $x $y]
			}
		}
	}
	return $here
}

# Text items showing the given character anywhere on the map pane.
proc iso_showing {ch} {
	set c .pw.top.map.c
	set n 0
	foreach item [$c find withtag all] {
		if {[$c type $item] eq "text" && [$c itemcget $item -state] ne "hidden"
				&& [$c itemcget $item -text] eq $ch} {
			incr n
		}
	}
	return $n
}

proc iso_pass {} {
	check "the isometric view draws in each style, and stops" {
		set got {}
		foreach style {ink blue colour} {
			lappend got [catch {angband_iso $style}] [angband_iso]
		}
		angband_iso off
		lappend got [angband_iso]
	} "0 ink 0 blue 0 colour off"

	# A diamond is twice as wide as it is high; found every four pixels, the
	# character's is some 64 by 32 in the drawn styles.
	check "pointing at the isometric view finds the character's square" {
		angband_iso colour
		update
		set here [iso_here]
		angband_iso off
		update
		set xs [lmap p $here {lindex $p 0}]
		set ys [lmap p $here {lindex $p 1}]
		set w [expr {[tcl::mathfunc::max {*}$xs] - [tcl::mathfunc::min {*}$xs]}]
		set h [expr {[tcl::mathfunc::max {*}$ys] - [tcl::mathfunc::min {*}$ys]}]
		list [expr {[llength $here] > 20}] [expr {$w > 48 && $w < 72}] \
			[expr {$h > 20 && $h < 40}] [expr {$w > $h}]
	} "1 1 1 1"

	check "the ASCII view is refused while the game draws tiles" {
		set set [angband_tileset]
		list [expr {$set != 0}] [catch {angband_iso ascii} e] $e [angband_iso]
	} "1 1 {the ASCII view needs the text tile set (None)} off"

	# Through the Display page, as a player chooses it.
	check "the ASCII view takes the text tile set, and gives the other back" {
		set was [angband_tileset]
		display_iso_chosen ascii
		update
		set in [list [angband_tileset] [angband_iso]]
		display_iso_chosen off
		list $in [expr {[angband_tileset] == $was}] [angband_iso]
	} "{0 ascii} 1 off"

	# The ASCII view's characters are text items in the map's own font, which
	# the screen draws at its own resolution, with the term's picture hidden
	# under them; when the view goes, so do they, and the picture is back.
	check "the ASCII view stands the map up in the map's font" {
		set c .pw.top.map.c
		set img [lindex [lmap it [$c find withtag all] \
			{if {[$c type $it] eq "image"} {set it} else continue}] 0]
		display_iso_chosen ascii
		update
		set at {}
		foreach it [$c find withtag isotext] {
			if {[$c itemcget $it -state] ne "hidden"
					&& [$c itemcget $it -text] eq "@"} {
				lappend at [$c itemcget $it -font]
			}
		}
		set hidden [$c itemcget $img -state]
		display_iso_chosen off
		update
		list $at $hidden [llength [$c find withtag isotext]] \
			[$c itemcget $img -state]
	} "termfont hidden 0 normal"

	# With text the whole map is text items; the view draws it, so the term's
	# copies are put away -- the @ is not left at the flat map's place for it
	# -- and come back when the view goes.
	check "the view puts the map's text away, and gives it back" {
		set was [angband_tileset]
		angband_choose_tileset 0
		update
		set flat [iso_showing @]
		angband_iso colour
		update
		set view [iso_showing @]
		angband_iso off
		update
		set back [iso_showing @]
		angband_choose_tileset $was
		update
		list $flat $view $back
	} "1 0 1"

	sound_pass
}

# --- sound --------------------------------------------------------------------

# The game plays its own sounds when the character's use_sound is on; the
# front end starts the module (on the Mac, snd-cocoa.m), keeps the volume and
# shows the switch.  Whether anything is audible no check can say: what they
# read is the message whose sound the game asked for.
#
# On the Mac the module is snd-cocoa.m; on Windows and Linux it is SDL2's,
# snd-sdl.c, which CI runs on SDL's dummy audio driver, since a runner has no
# sound card -- the sounds load and play, silently.
proc sound_pass {} {
	check "the game's sounds are loaded" {
		angband_sound ready
	} 1

	check "the volume is set, and runs from 0 to 100" {
		set was [angband_sound volume]
		set v [angband_sound volume 40]
		catch {angband_sound volume 101} e
		angband_sound volume $was
		list $v $e
	} "40 {the volume runs from 0 to 100}"

	# The player's own music.  Whether anything is heard depends on the
	# machine having an output, which a CI runner may not, so the playlist is
	# checked against a stand-in for music.m: the folder and the folders in
	# it read, what is not music left out, each track played in a shuffled
	# order, one that will not play passed over, and the next begun when one
	# ends.
	check "music plays a folder of the player's own, in turn" {
		set dir [file join [angband_path user] music-probe]
		file delete -force $dir
		file mkdir [file join $dir inner]
		foreach f {a.mp3 b.ogg inner/c.flac bad.mp3 notes.txt} {
			close [open [file join $dir $f] w]
		}
		rename angband_music real_angband_music
		set ::probe_played {}
		set ::probe_state stopped
		proc angband_music {what args} {
			switch -- $what {
				here { return 1 }
				play {
					set f [file tail [lindex $args 0]]
					if {$f eq "bad.mp3"} { return 0 }
					lappend ::probe_played $f
					set ::probe_state playing
					return 1
				}
				state { return [list $::probe_state 1.0 2.0] }
				stop { set ::probe_state stopped }
				default { return }
			}
		}
		set was [list $::music(on) $::music(dir)]
		set ::music(on) 1
		set ::music(dir) $dir
		music_start
		set found [lsort [lmap f $::music(list) {file tail $f}]]
		music_next
		music_next
		music_next
		set before [llength $::probe_played]
		set ::probe_state ended
		music_tick
		set advanced [expr {[llength $::probe_played] == $before + 1}]
		music_stop
		lassign $was ::music(on) ::music(dir)
		rename angband_music {}
		rename real_angband_music angband_music
		file delete -force $dir
		list $found [llength [lsort -unique $::probe_played]] \
			[expr {"bad.mp3" in $::probe_played}] $advanced
	} "{a.mp3 b.ogg bad.mp3 c.flac} 3 0 1"

	# And the real player, where a runner can run it: SDL_mixer, on Windows
	# and Linux, through SDL's dummy driver -- one of the game's own sounds
	# as the track, at no volume, played, paused and stopped.  The Mac's
	# AVAudioEngine wants an output a runner may not have, so there the
	# stand-in above is the whole of it.
	check "music plays a real track, pauses and stops, off the Mac" {
		if {[tk windowingsystem] eq "aqua"} {
			set r skipped
		} else {
			set sounds [file join [file dirname $::display(dir)] sounds]
			set track [lindex [lsort [glob -directory $sounds *.mp3]] 0]
			set played [angband_music play $track 0]
			set a [lindex [angband_music state] 0]
			angband_music pause
			set b [lindex [angband_music state] 0]
			angband_music resume
			angband_music stop
			set r [list $played $a $b [lindex [angband_music state] 0]]
		}
		set r
	} [expr {[tk windowingsystem] eq "aqua" ? "skipped" : "1 playing paused stopped"}]

	check "Try plays a sound with the game's sound off" {
		angband_option use_sound 0
		angband_sound play LEVEL
		angband_sound last
	} LEVEL

	# The tick in Other is the option: the menu shows it as it is when
	# opened, and choosing it changes the character's.
	check "Other > Use Sound is the character's use_sound" {
		set m [commands_menu_path Other]
		angband_option use_sound 1
		commands_refresh $m
		set shown $::options(o,use_sound)
		$m invoke [$m index "Use Sound"]
		list $shown [lindex [lsearch -inline -index 0 [angband_option] \
			use_sound] 3]
	} "1 0"

	# Opening where there is nothing to open says so, with a sound: asked
	# for only when use_sound is on.
	set ::sound_quiet [angband_sound last]
	angband_key 111 0 o
	angband_key 52 0 4
	after 800 sound_pass_on
}

proc sound_pass_on {} {
	set ::sound_after_off [angband_sound last]
	angband_key 0xff1b 0 "\x1b"
	angband_option use_sound 1
	angband_key 111 0 o
	angband_key 52 0 4
	after 800 sound_pass_done
}

proc sound_pass_done {} {
	set heard [angband_sound last]
	angband_key 0xff1b 0 "\x1b"
	angband_option use_sound 0
	check "a game action is heard only with use_sound on" {
		list [expr {$::sound_after_off eq $::sound_quiet}] $heard
	} "1 NOTHING_TO_OPEN"
	after 500 keymap_pass
}

# --- keymaps --------------------------------------------------------------------

# The Keymaps window binds a key the way typing it is read -- tk_keypress(),
# shared with angband_key -- and keeps what is bound in 4.2's own form, in the
# user folder's user.prf, which every character loads.
#
# The keycaps come from the keyboard layout itself: keyboard.c through Carbon on
# the Mac, keyboard-pc.c through Windows or XKB elsewhere, by macOS's key codes
# on all three.
proc keymap_pass {} {
	check "the keyboard's own keycaps, and its shape" {
		list [expr {[angband_keyboard type] in {ansi iso jis}}] \
			[expr {[string tolower [angband_keyboard char 0 0]] eq "a"}]
	} "1 1"

	# Every key of the main block, plain and shifted, read off the system.  A
	# key that reads as nothing is a reader that does not work, whatever the
	# layout.  The full comparison is made where the layout is a US one, as a
	# CI runner's is, so that a player's German or French keyboard does not
	# fail it; on any other it is skipped.  The section key, 0x0A, is ISO's.
	check "every keycap is read, and on a US layout is a US keyboard's" {
		set r {}
		foreach {vk caps} $::keymap(us) {
			if {$vk == 0x0A} continue
			set got [list [angband_keyboard char $vk 0] [angband_keyboard char $vk 1]]
			if {[lindex $got 0] eq ""} { lappend r "$vk: nothing" }
			set us($vk) [expr {[lindex $got 0] eq [lindex $caps 0]
				&& [lindex $got 1] eq [lindex $caps 1]}]
		}
		set layout_is_us [expr {$us(0x06) && $us(0x10) && $us(0x0C)
			&& [angband_keyboard type] eq "ansi"}]
		if {$r eq "" && $layout_is_us} {
			foreach {vk caps} $::keymap(us) {
				if {$vk != 0x0A && !$us($vk)} { lappend r "$vk: not US" }
			}
		}
		set r
	} ""

	# And a layout that is not US, on Windows, which can read the keys as any
	# of its layouts has them: German, a QWERTZ ISO keyboard with umlauts and
	# a dead accent key.  Y and Z change places, ö is beside L, the key left
	# of Backspace is the accent, and the key beside the left Shift is < --
	# and the shape is ISO.  The Mac and X11 cannot be asked this way, so
	# there it is skipped.
	check "a German layout's keycaps, on Windows" {
		if {[tk windowingsystem] ne "win32"} {
			set r skipped
		} elseif {![angband_keyboard layout 00000407]} {
			set r "Windows would not load the German layout"
		} else {
			set type [angband_keyboard type]
			set r [list $type]
			foreach vk {0x10 0x06 0x29 0x18 0x32} {
				lappend r [angband_keyboard char $vk 0]
			}
			angband_keyboard layout ""
			angband_keyboard type
		}
		set r
	} [expr {[tk windowingsystem] eq "win32" ? [list iso z y ö ´ <] : "skipped"}]

	# Num Lock is drawn on a PC's keypad and is no key of the game's; Delete
	# is.  The Tk front end had them the wrong way round, sending Delete for
	# Num Lock, since T1.
	check "Num Lock is not a game key, and Delete is Delete" {
		list [angband_keymap trigger [expr 0xFF7F] 0 ""] \
			[angband_keymap trigger [expr 0xFFFF] 0 ""]
	} [list "" {[Delete]}]

	check "a key is bound as typing it is read" {
		list [angband_keymap trigger 113 0 q] [angband_keymap trigger 102 4 ""] \
			[angband_keymap trigger 65289 1 ""] \
			[angband_keymap trigger 65505 1 ""] \
			[angband_keymap command q]
	} "q ^f {{S}\[Tab\]} {} {Quaff a potion}"

	# The function keys and the keypad are game keys: the keypad marked as
	# such, as pref.prf's walking keymaps want it, Shift and Control kept on
	# it, and F1 the main window's manual until the player binds it.
	check "the function keys and the keypad reach the game" {
		list [angband_keymap trigger [expr 0xFFC2] 0 ""] \
			[angband_keymap trigger [expr 0xFFB1] 0 1] \
			[angband_keymap trigger [expr 0xFFB1] 1 1] \
			[angband_keymap trigger [expr 0xFF8D] 0 ""] \
			[lindex [lsearch -exact -inline -index 0 [angband_keymap list] \
				"{K}1"] 1]
	} {{[F5]} {{K}1} {{SK}1} {{K}[Enter]} {;1}}

	# Windows reports the keypad, with Num Lock on, as the characters it types;
	# key_sym puts the keypad back from Windows' key code, and on the other two
	# passes a keysym through untouched.  A keypad 1 and a keypad *, then the
	# 1 above the letters.
	check "the keypad is the keypad on Windows too" {
		list [key_sym 49 0x61] [key_sym 42 0x6A] [key_sym 49 0x31]
	} [expr {[tk windowingsystem] eq "win32" ? "65457 65450 49" : "49 42 49"}]

	check "F1 is the manual's until the player binds it" {
		set before [main_f1_bound [expr 0xFFBE] 0 ""]
		angband_keymap set {[F1]} C
		set bound [main_f1_bound [expr 0xFFBE] 0 ""]
		set shifted [main_f1_bound [expr 0xFFBE] 1 ""]
		angband_keymap remove {[F1]}
		list $before $bound $shifted [main_f1_bound [expr 0xFFBE] 0 ""]
	} "0 1 0 0"

	check "Other > Preferences > Keymaps is the Keymaps window" {
		set m [commands_menu_path Other]
		set i [$m.m1 index Keymaps]
		$m.m1 invoke $i
		update
		set ok [winfo exists .keymap]
		list $ok {*}[stock_widgets_only .keymap]
	} "1 classic {}"

	# Bound through the window as a player would: choose the key by pressing
	# it, choose a command, Bind -- and it is in user.prf; Remove, and it is
	# gone from both.  The key goes to the window's own handler, as its
	# <KeyPress> binding passes it, rather than through event generate: a
	# generated key goes where the focus is, which a script cannot count on
	# while somebody else is using the machine.
	check "a key bound in the window is the game's keymap, and kept" {
		# Caught: it ends in break, which is how a binding stops there.
		catch {keymap_key .keymap.f.kb 70 1 F}
		set ::keymap(filter) "Rest for a while"
		keymap_fill_commands
		.keymap.f.lower.sel.cmds selection set 0
		keymap_command_chosen
		keymap_bind
		set bound [lindex [lsearch -inline -index 0 [angband_keymap list] F] 1]
		set prf [file join [angband_path user] user.prf]
		set f [open $prf]
		set kept [string match "*keymap-act:R\nkeymap-input:0:F*" [read $f]]
		close $f
		keymap_remove
		set f [open $prf]
		set gone [expr {![string match "*keymap-input:0:F*" [read $f]]}]
		close $f
		destroy .keymap
		list $bound $kept $gone [lsearch -index 0 [angband_keymap list] F]
	} "R 1 1 -1"

	after 300 door_pass
}

# --- a door in the command menus --------------------------------------------

# "Debug mode commands" is no command but the door ^A opens, and clicking it
# did nothing: it has neither a hook nor a command to push.  It presses the key
# now, and the game puts up the prompt the key does, "Debug Command:" -- whose
# own confirmation comes later, when a debug command is chosen.  Escaped here,
# so the character is not marked.
proc door_pass {} {
	set row [lsearch -inline -index 3 [angband_commands] "Debug mode commands"]
	angband_command [lindex $row 0] [lindex $row 2]
	set ::waits 0
	door_wait
}

# The main screen's top line, where the game puts its prompts.
proc door_top_line {} {
	set c [lindex $::angband(terms) 0 0]
	set cells {}
	foreach id [$c find all] {
		if {[$c type $id] ne "text"} continue
		lassign [$c coords $id] x y
		if {int($y / $::angband(cellh)) != 0} continue
		dict set cells [expr {int($x / $::angband(cellw))}] [$c itemcget $id -text]
	}
	set line ""
	foreach col [lsort -integer [dict keys $cells]] {
		while {[string length $line] < $col} { append line " " }
		append line [dict get $cells $col]
	}
	string trim $line
}

proc door_wait {} {
	set top [door_top_line]
	if {![string match "Debug Command*" $top] && [incr ::waits] < 25} {
		after 200 door_wait
		return
	}
	check "the Debug mode commands entry opens what ^A opens" {
		lassign [angband_option scoring] cheated wizard eligible
		list [string match "Debug Command*" $top] $wizard $eligible
	} "1 0 1"
	angband_key 0xff1b 0 "\x1b"
	after 500 ctrl_pass
}

# The same door from the keyboard, with Control and a letter as Tk on the Mac
# reports them: the letter's keysym, the Control bit, and no character at all.
# Taken for a bare modifier and dropped until 12 October 2026, so none of the
# game's ^ commands could be typed -- reported as ^F, Feeling, doing nothing.
proc ctrl_pass {} {
	set ::ctrlbefore [door_top_line]
	angband_key 97 4 ""
	set ::waits 0
	ctrl_wait
}

proc ctrl_wait {} {
	set top [door_top_line]
	if {![string match "Debug Command*" $top] && [incr ::waits] < 25} {
		after 200 ctrl_wait
		return
	}
	check "Control-A, as the Mac's Tk reports it, is the game's ^A" {
		list [string match "Debug Command*" $::ctrlbefore] \
			[string match "Debug Command*" $top]
	} "0 1"
	angband_key 0xff1b 0 "\x1b"
	set ::waits 0
	after 500 walk_pass
}

# --- clicking on the map -----------------------------------------------------

# A click on the map is a step the way of the pointer.  The character's own
# square and the message line are nowhere to go, and a square there is no way
# to says so.  Then one step for real, through the binding: the first of east,
# west, south and north whose square is open ground, clicked well beyond it
# where the map reaches that far, so that it is the way that counts and not
# the square.  The town is a new
# character's and different every run, so nothing here assumes what is in it.
proc walk_pass {} {
	set enabled [llength [lsearch -all -index 5 [angband_commands] 1]]
	if {!$enabled && [incr ::waits] < 25} {
		after 200 walk_pass
		return
	}

	set c .pw.top.map.c
	set cw $::angband(cellw)
	set ch $::angband(cellh)
	set me ""
	set walls {}
	for {set y [expr {$ch / 2}]} {$y < [winfo height $c]} {incr y $ch} {
		for {set x [expr {$cw / 2}]} {$x < [winfo width $c]} {incr x $cw} {
			set s [angband_look $x $y]
			if {$me eq "" && [string match "You are *" $s]} {
				set me [list $x $y]
			} elseif {[string match "*permanent wall" $s]} {
				lappend walls [list $x $y]
			}
		}
	}
	lassign $me mx my

	check "a click on the character's own square, or the message line, does nothing" {
		list [angband_walk $mx $my] [angband_walk $mx $my travel] \
			[angband_walk 1 1]
	} {{} {} {}}
	check "angband_walk names the ways it takes" {
		list [catch {angband_walk 1 1 fly} e] $e
	} {1 {bad way "fly": must be step, run, travel, or hold}}
	check "a held button over the character's own square, or the message line, waits" {
		list [angband_walk $mx $my hold] [angband_walk 1 1 hold]
	} {wait wait}
	# The one thing a held walk stops for, by the hit points walk.tcl reads
	# changed under it: a step that cost 10 per cent walks on, one that cost
	# 20 stops and says so.  The pointer is on the message line, where a held
	# button only waits, so nothing really walks.
	check "a held walk stops after a step that cost more than 15 per cent of hit points" {
		set r [expr {[walk_hp] > 0}]
		rename walk_hp _walk_hp_was
		foreach hp {90 80} {
			proc walk_hp {} [list return $hp]
			array set ::walk {held 1 hp 100 x 1 y 1}
			walk_on
			lappend r $::walk(held)
			walk_release
		}
		rename walk_hp {}
		rename _walk_hp_was walk_hp
		lappend r [.pw.top.map.look cget -text]
	} {1 1 0 {You stop: that last step hurt.}}

	if {[llength $walls]} {
		check "a double click on a wall says there is no way there" {
			set far {}
			foreach w $walls {
				lassign $w x y
				lappend far [list [expr {hypot($x - $mx, $y - $my)}] $x $y]
			}
			lassign [lindex [lsort -real -decreasing -index 0 $far] 0] d x y
			walk_click $x $y travel
			.pw.top.map.look cget -text
		} "You know of no way there."
	} else {
		say "skip a double click on a wall: no permanent wall in view"
	}

	set ::walk_dir ""
	foreach {dx dy key} {1 0 6 -1 0 4 0 1 2 0 -1 8} {
		set x $mx
		set y $my
		while {[string match "You are *" [angband_look $x $y]]} {
			incr x [expr {$dx * $cw}]
			incr y [expr {$dy * $ch}]
		}
		set s [angband_look $x $y]
		if {[regexp {^You (see|recall) (an? |the )?(open floor|grass|bare earth|sand|road)$} $s]} {
			set ::walk_dir [list $dx $dy $key]
			set fx [expr {$x + 6 * $dx * $cw}]
			set fy [expr {$y + 6 * $dy * $ch}]
			if {[angband_look $fx $fy] eq ""} { lassign [list $x $y] fx fy }
			set ::walk_at [list $fx $fy]
			break
		}
	}
	if {$::walk_dir eq ""} {
		say "skip a click steps that way: no open ground beside the character"
		after 500 death_pass
		return
	}
	set ::walk_from [angband_player position]
	set ::walk_turn [angband_player turn]
	lassign $::walk_at x y
	event generate $c <ButtonPress-1> -x $x -y $y
	event generate $c <ButtonRelease-1> -x $x -y $y
	set ::waits 0
	walk_wait
}

proc walk_wait {} {
	if {[angband_player turn] == $::walk_turn && [incr ::waits] < 25} {
		after 200 walk_wait
		return
	}
	check "a click off to one side steps one square that way" {
		lassign $::walk_from x0 y0
		lassign [angband_player position] x1 y1
		lassign $::walk_dir dx dy
		list [expr {$x1 - $x0}] [expr {$y1 - $y0}]
	} [lrange $::walk_dir 0 1]
	set ::waits 0
	after 500 hold_pass
}

# --- holding the button down -------------------------------------------------

# The points of the map pane the look command says are the character's own
# square: the middle of its top left cell, and its size in cells, which is
# more than one each way in a tile set bigger than the font.
proc walk_me {} {
	set c .pw.top.map.c
	set cw $::angband(cellw)
	set ch $::angband(cellh)
	for {set y [expr {$ch / 2}]} {$y < [winfo height $c]} {incr y $ch} {
		for {set x [expr {$cw / 2}]} {$x < [winfo width $c]} {incr x $cw} {
			if {![string match "You are *" [angband_look $x $y]]} continue
			set kx 1
			while {[string match "You are *" \
					[angband_look [expr {$x + $kx * $cw}] $y]]} {
				incr kx
			}
			set ky 1
			while {[string match "You are *" \
					[angband_look $x [expr {$y + $ky * $ch}]]]} {
				incr ky
			}
			return [list $x $y $kx $ky]
		}
	}
	return {}
}

# Holding the button walks on.  Down over the far end of the longest stretch
# of open ground straight out from the character, up to five squares, and
# held: the character walks the stretch and stops on the pointer's square,
# where a click would have taken one step.  Then up, and the pointer moved
# back to where the character began: with the button up, nothing follows it.
proc hold_pass {} {
	set c .pw.top.map.c
	set cw $::angband(cellw)
	set ch $::angband(cellh)
	set me [walk_me]
	if {$me eq ""} {
		say "skip holding the button: the character is not on the map"
		after 500 death_pass
		return
	}
	lassign $me mx my kx ky
	set ::hold_back [list $mx $my]

	set best 0
	foreach {dx dy} {1 0 -1 0 0 1 0 -1} {
		set n 0
		while {$n < 5} {
			set x [expr {$mx + ($n + 1) * $dx * $kx * $cw}]
			set y [expr {$my + ($n + 1) * $dy * $ky * $ch}]
			if {![regexp {^You (see|recall) (an? |the )?(open floor|grass|bare earth|sand|road)$} \
					[angband_look $x $y]]} break
			incr n
		}
		if {$n > $best} {
			set best $n
			set ::hold_dir [list $dx $dy]
			set ::hold_at [list [expr {$mx + $n * $dx * $kx * $cw}] \
				[expr {$my + $n * $dy * $ky * $ch}]]
		}
	}
	if {$best < 3} {
		say "skip holding the button: no three squares of open ground in a line"
		after 500 death_pass
		return
	}
	set ::hold_n $best
	set ::hold_from [angband_player position]
	lassign $::hold_at x y
	event generate $c <ButtonPress-1> -x $x -y $y
	set ::waits 0
	hold_wait
}

proc hold_wait {} {
	lassign $::hold_from x0 y0
	lassign [angband_player position] x1 y1
	lassign $::hold_dir dx dy
	if {($x1 - $x0) * $dx + ($y1 - $y0) * $dy < $::hold_n
			&& [incr ::waits] < 25} {
		after 200 hold_wait
		return
	}
	# Held a while longer on the square, to see that it stays there.
	after 600 hold_release
}

proc hold_release {} {
	set c .pw.top.map.c
	lassign $::hold_at x y
	event generate $c <ButtonRelease-1> -x $x -y $y
	check "holding the button walks to the pointer's square and stops there" {
		lassign $::hold_from x0 y0
		lassign [angband_player position] x1 y1
		list [expr {$x1 - $x0}] [expr {$y1 - $y0}]
	} [lmap d $::hold_dir {expr {$d * $::hold_n}}]
	set ::hold_after [angband_player position]
	lassign $::hold_back x y
	event generate $c <Motion> -x $x -y $y
	after 800 hold_up
}

proc hold_up {} {
	check "with the button up, the character does not follow the pointer" {
		expr {[angband_player position] eq $::hold_after}
	} 1
	after 300 wall_pass
}

# Held towards a wall, the character walks up to it and waits there, where a
# step into it would say "There is a wall in the way!" again with every step.
# The wall is the nearest one straight out from the character with nothing but
# open ground between, so that nothing on the way is a shop door, and the
# button goes down over the wall itself, and stays down a second after the
# character is beside it.
proc wall_pass {} {
	set c .pw.top.map.c
	set cw $::angband(cellw)
	set ch $::angband(cellh)
	set me [walk_me]
	if {$me eq ""} {
		say "skip holding towards a wall: the character is not on the map"
		after 500 death_pass
		return
	}
	lassign $me mx my kx ky

	set best 0
	foreach {dx dy} {1 0 -1 0 0 1 0 -1} {
		for {set n 1} {$n <= 15} {incr n} {
			set x [expr {$mx + $n * $dx * $kx * $cw}]
			set y [expr {$my + $n * $dy * $ky * $ch}]
			set s [angband_look $x $y]
			if {[regexp {^You (see|recall) (an? |the )?(open floor|grass|bare earth|sand|road)$} $s]} continue
			if {$n >= 3 && [string match "You * wall" $s]
					&& (!$best || $n < $best)} {
				set best $n
				set ::wall_dir [list $dx $dy]
				set ::wall_at [list $x $y]
			}
			break
		}
	}
	if {!$best} {
		say "skip holding towards a wall: none straight out across open ground"
		after 500 death_pass
		return
	}
	set ::wall_n [expr {$best - 1}]
	set ::wall_from [angband_player position]
	set ::wall_said [wall_said]
	lassign $::wall_at x y
	event generate $c <ButtonPress-1> -x $x -y $y
	set ::waits 0
	wall_wait
}

# What the game has said lately of walls in the way, with its counts of how
# many times over.
proc wall_said {} {
	lsearch -all -inline -regexp [angband_messages 50] \
		{in the way!|blocking your way}
}

proc wall_went {} {
	lassign $::wall_from x0 y0
	lassign [angband_player position] x1 y1
	lassign $::wall_dir dx dy
	expr {($x1 - $x0) * $dx + ($y1 - $y0) * $dy}
}

proc wall_wait {} {
	if {[wall_went] < $::wall_n && [incr ::waits] < 25} {
		after 200 wall_wait
		return
	}
	after 1000 wall_release
}

proc wall_release {} {
	set c .pw.top.map.c
	lassign $::wall_at x y
	event generate $c <ButtonRelease-1> -x $x -y $y
	check "held towards a wall, the character walks up to it and stops there" {
		list [wall_went] [expr {[wall_said] eq $::wall_said}]
	} [list $::wall_n 1]
	after 500 death_pass
}

# --- the fourth pass: the end of a character --------------------------------

# Retired from the menu, as a player would: the death screen asks the Tomb
# window, which shows the game's own tombstone with the game's menu beside it,
# and New Game there goes back to the Choose Game window.
proc death_pass {} {
	bind . <<Angband_CHOOSE>> {+
		if {![catch {angband_choice} state]} {
			lassign $state open prompt kind
			if {$open && $kind eq "check" && [string match "*retire*" $prompt]} {
				after 300 { angband_choice pick 0; after 500 { angband_key 0 0 @ } }
			}
		}
	}
	bind . <<Angband_DEATHVIEW>> {+ after 500 death_pass_tomb }
	set ::deathwatch [after 20000 {
		check "the character retired to the Tomb window" {
			list timed out: dead [angband_player is_dead] tomb [winfo exists .tomb]
		} "retired"
		finish
	}]
	# Retired with the isometric view on, which choose_pass looks at after
	# New Game.
	angband_iso colour
	set row [lsearch -inline -index 3 [angband_commands] "Retire*"]
	angband_command [lindex $row 0] [lindex $row 2]
	death_pass_more
}

# Past the -more- that retiring ends with.
proc death_pass_more {} {
	if {![catch {angband_player is_dead} dead] && $dead} {
		angband_key 0 0 " "
		return
	}
	after 200 death_pass_more
}

proc death_pass_tomb {} {
	check "the death screen asks the Tomb window, with the game's menu" {
		lassign [angband_death] how actions
		list $how [join [lmap a $actions {lindex $a 0}] ""] \
			[winfo exists .tomb] [stock_widgets_only .tomb]
	} "retired imfvxhsnq 1 {classic {}}"

	check "the tombstone carries the character's portrait" {
		llength [.tomb.f.top.c find withtag portrait]
	} 1

	# A retirement is not scored, so there is nothing to keep a record
	# against -- but a record kept for a game that was is its dump, its
	# messages and a photo of the last thing seen, found again by its score.
	check "a retired character is not scored, and offered no record" {
		dict get [angband_death entry] scored
	} 0

	check "a Character Record keeps what it is asked to, and finds its score" {
		set entry [dict replace [angband_death entry] scored 1]
		if {"record_last_sight" ni [image names]} {
			image create photo record_last_sight
		}
		set ::record(hasphoto) [angband_death photo record_last_sight]
		set ::record(dump) 1
		set ::record(messages) 1
		set ::record(photo) 1
		record_keep $entry
		set dir [record_for $entry]
		list [expr {$dir ne ""}] [lsort [record_contents $dir]] \
			[expr {[file size [file join $dir dump.txt]] > 1000}]
	} "1 {{character dump} {message log} photo} 1"

	check "the tombstone is the one the game drew" {
		set tomb [angband_death tomb]
		list [expr {[lsearch -glob $tomb "*[angband_player name]*"] >= 0}] \
			[expr {[lsearch -glob $tomb "*Retired on Level*"] >= 0}]
	} "1 1"

	# The game is waiting on the window and nothing else, so a dump is safe.
	check "the character can be dumped from the death screen" {
		set fd [file tempfile path]
		close $fd
		set r [list [catch {angband_dump write $path} e] $e \
			[expr {[file size $path] > 1000}]]
		file delete $path
		set r
	} "0 {} 1"

	# New Game, confirmed as the window confirms it.
	proc ::tk_messageBox {args} { return yes }
	tomb_act n
}

# A layout of the session's own for the runner's second session to find: every
# divider twenty pixels up or left of where it is, and the window ten smaller.
# The Progress strip's divider is among them, so it is not where the strip
# would put it on a first start, which the second session can tell apart.
proc leave_a_layout {} {
	lassign [list [winfo width .] [winfo height .]] w h
	wm geometry . [expr {$w - 10}]x[expr {$h - 10}]
	update
	foreach pw $::layout(panes) {
		for {set i 0} {$i < [llength [$pw panes]] - 1} {incr i} {
			set at [$pw sashpos $i]
			if {$at > 60} { $pw sashpos $i [expr {$at - 20}] }
		}
		update idletasks
	}
	layout_save
}

proc finish {} {
	global failures log
	if {[catch leave_a_layout err]} {
		say "FAIL leaving a layout for the second session: $err"
		incr failures
	}
	set f [open $::env(ZANGBAND_TCL_RESULT) w]
	puts $f $failures
	foreach line $log { puts $f $line }
	close $f
	exit [expr {$failures ? 1 : 0}]
}

foreach name {ENTER_INIT INITSTATUS} {
	bind . <<Angband_$name>> [list lappend ::seen $name]
}

# Two seconds is generous: the data files load in well under one.  A session
# that never gets here has hung, and leaves no result behind -- which is what
# the runner reports rather than passing by default.
after 2000 second_pass
