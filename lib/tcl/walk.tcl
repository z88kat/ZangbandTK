# Clicking on the map: interface.html's first mouse rules.
#
# A click takes one step the way of the pointer: the eighth of the compass it
# is in, seen from the character, wherever on the map it is.  Shift and a click
# runs that way.  A double click goes to the square itself by the game's own
# pathfinder, from wherever the first click's step left the character.  A click
# while running, resting or repeating a command stops it, and one at -more-
# goes on to the next message, as a key would.
#
# angband_walk does all of it, and nothing in a prompt or with the option
# "Allow mouse clicks to move the player" off.  When there is no way to the
# square at all, the line under the map says so until the pointer moves.

proc walk_click {x y how} {
    set c [look_canvas]
    set did [angband_walk [$c canvasx $x] [$c canvasy $y] $how]
    if {$did eq "nowhere"} {
        look_say "You know of no way there."
    }
    return $did
}

# Holding the button down walks on: the rest of the first rule, "hold to walk
# continuously".  After the click's own step and a pause longer than a click,
# the character steps the way of the pointer each time the game is ready for
# a command, but no more often than walk(pace) milliseconds, following the
# pointer as it moves, until the button comes up.  On the character's own
# square, off the map, at a -more- or in a prompt it waits; past a wall the
# character knows about it goes along it or waits; see angband_walk's hold.
#
# It is a walk and not a run: a run stops at every turning and doorway and for
# every monster that moves in view, which in a town is every step, and holding
# a button is the player saying when to stop.  What it does stop for is the
# original's one exception, a step after which the character has lost more
# than 15 per cent of the hit points it had; the button has to come up and go
# down again to walk on.  A click that stopped a run or answered a -more- is
# not a walk at all, so holding it does nothing.

set walk(held) 0
set walk(x) 0
set walk(y) 0
set walk(after) ""
set walk(hp) 0
set walk(pause) 200
set walk(pace) 100
set walk(poll) 50

proc walk_hp {} {
    if {[catch {angband_player meters} meters]} { return 0 }
    foreach m $meters {
        if {[lindex $m 0] eq "hp"} { return [lindex $m 2] }
    }
    return 0
}

proc walk_press {x y} {
    global walk
    walk_release
    if {[walk_click $x $y step] in {more stop}} return
    set walk(held) 1
    set walk(x) $x
    set walk(y) $y
    set walk(hp) [walk_hp]
    set walk(after) [after $walk(pause) walk_on]
}

proc walk_motion {x y} {
    global walk
    if {$walk(held)} {
        set walk(x) $x
        set walk(y) $y
    }
}

proc walk_release {} {
    global walk
    set walk(held) 0
    after cancel $walk(after)
    set walk(after) ""
}

proc walk_on {} {
    global walk
    set walk(after) ""
    if {!$walk(held)} return

    set hp [walk_hp]
    if {$hp < $walk(hp) * 0.85} {
        walk_release
        look_say "You stop: that last step hurt."
        return
    }

    set c [look_canvas]
    set did [angband_walk [$c canvasx $walk(x)] [$c canvasy $walk(y)] hold]
    if {$did eq ""} {
        walk_release
    } elseif {$did eq "wait"} {
        set walk(after) [after $walk(poll) walk_on]
    } else {
        set walk(hp) $hp
        set walk(after) [after $walk(pace) walk_on]
    }
}

bind [look_canvas] <ButtonPress-1> {+ walk_press %x %y}
bind [look_canvas] <Motion> {+ walk_motion %x %y}
bind [look_canvas] <ButtonRelease-1> {+ walk_release}
bind [look_canvas] <Shift-ButtonPress-1> {+ walk_click %x %y run}
bind [look_canvas] <Double-ButtonPress-1> {+ walk_click %x %y travel}
