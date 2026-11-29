# The second session of scripts/run-tcl-bridge-test: the game started again,
# in the user folder the first session (bridge.tcl) left behind.
#
# What it checks is what only a second start can: that the window and its
# panes come back as the last session left them (lib/tcl/layout.tcl).  The
# first session moved every divider before it finished, the Progress strip's
# among them, so a layout that was not put back, or was put back and then
# moved by the strip's own first-start fitting, shows up here.

set failures 0
set log {}

proc say {line} {
	lappend ::log $line
}

proc check {what script expected} {
	global failures
	if {[catch {uplevel #0 $script} got]} {
		say "FAIL $what: error: $got"
		incr failures
		return
	}
	if {$got ne $expected} {
		say "FAIL $what: got '$got', wanted '$expected'"
		incr failures
		return
	}
	say "ok   $what ($got)"
}

proc finish {} {
	global failures log
	set f [open $::env(ZANGBAND_TCL_RESULT) w]
	puts $f $failures
	foreach line $log { puts $f $line }
	close $f
	exit [expr {$failures ? 1 : 0}]
}

# Read now, before anything this session does is saved over it: the save
# waits half a second, and nothing has run the event loop yet.
set kept [settings_get layout,main ""]

proc restart_pass {} {
	check "the first session left a layout" {expr {$::kept ne ""}} 1
	if {$::kept eq ""} { finish }
	check "and this session put it back" {set ::layout(restored)} 1
	check "the window is the size it was" {
		list [winfo width .] [winfo height .]
	} [dict get $::kept size]
	foreach pw $::layout(panes) {
		check "the dividers of $pw are where they were" \
			[list apply {{pw} {
				set at {}
				for {set i 0} {$i < [llength [$pw panes]] - 1} {incr i} {
					lappend at [$pw sashpos $i]
				}
				set at
			}} $pw] [dict get $::kept $pw]
	}
	finish
}

# Long enough for anything put off to idle at the start -- the Progress
# strip's fitting is -- to have had its turn.
after 1000 restart_pass
