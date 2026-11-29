# The main window's layout, kept from one session to the next.
#
# The panes are four ttk::panedwindows inside one another (main.tcl), and how
# big each pane is comes down to where five sashes sit.  A sash's position is
# a count of pixels inside a window of some size, so the window's size is kept
# with them: put back into a window of another size they would cut it
# somewhere else.  Its place on the screen is not kept, since a screen that
# has since gone would put the window where nobody can see it.
#
# All of it is one setting, layout,main, in tk-settings.txt (settings.tcl): a
# dict of the window's size and each paned window's sash positions, by path.
# It is written half a second after the panes stop changing, so a drag is
# saved once, at its end, and a window being resized once, when it stops; and
# closing the window writes anything still waiting.  It is put back once, at
# the start, before the game measures its terms (main-tcl.c), so the terms are
# made at the kept sizes rather than made and then resized.

set layout(panes) {.pw .pw.top .pw.top.side .pw.bottom}
set layout(pending) ""
set layout(restored) 0

# The window's size, and the sashes of every paned window, outermost first.
proc layout_capture {} {
    global layout
    set d [dict create size [list [winfo width .] [winfo height .]]]
    foreach pw $layout(panes) {
        set sashes {}
        for {set i 0} {$i < [llength [$pw panes]] - 1} {incr i} {
            lappend sashes [$pw sashpos $i]
        }
        dict set d $pw $sashes
    }
    return $d
}

proc layout_save {} {
    global layout
    after cancel $layout(pending)
    set layout(pending) ""
    set now [layout_capture]
    if {$now ne [settings_get layout,main ""]} {
        settings_set layout,main $now
    }
}

proc layout_save_soon {} {
    global layout
    after cancel $layout(pending)
    set layout(pending) [after 500 layout_save]
}

# Whatever is still waiting to be written, now.
proc layout_flush {} {
    global layout
    if {$layout(pending) ne ""} layout_save
}

# Put the kept layout back.  1 if there was one to put back.
#
# The window first, and all the way: a paned window that is resized shares
# the difference out by weight, which would move every sash already placed.
# Then the sashes, outermost first, because an inner paned window's size is
# where its outer one's sash left it.  A paned window whose kept sashes do not
# match its panes -- a layout from a version with other panes -- is left as
# it starts.
#
# A size kept on a bigger screen is cut down to this one, but never below the
# size the window asks for at the start: on a screen too small for the panes
# the window starts bigger than the screen anyway, and cutting a kept size to
# the screen would make it smaller than it was left (3.146.2).
#
# Everything already asked of the window is let happen first.  On Windows the
# menu bar's entries go into the native menu at idle (tkWinMenu.c), and when
# they are drawn the bar takes its height out of the window, and Tk records
# the smaller window as if the player had made it so (ConfigureTopLevel in
# tkWinWm.c).  A size set in the same idle pass came back 20 pixels short.
# Set after the bar is drawn, Tk sizes the frame around it (3.146.4).
proc layout_restore {} {
    global layout
    update idletasks
    update
    set kept [settings_get layout,main ""]
    if {[catch {dict exists $kept size} has] || !$has} { return 0 }
    lassign [dict get $kept size] w h
    if {![string is integer -strict $w] || ![string is integer -strict $h]
            || $w <= 0 || $h <= 0} {
        return 0
    }
    set w [expr {min($w, max([winfo screenwidth .], [winfo reqwidth .]))}]
    set h [expr {min($h, max([winfo screenheight .], [winfo reqheight .]))}]
    wm geometry . ${w}x$h
    update idletasks
    update
    foreach pw $layout(panes) {
        if {![dict exists $kept $pw]} continue
        set sashes [dict get $kept $pw]
        if {[llength $sashes] != [llength [$pw panes]] - 1} continue
        set i 0
        foreach pos $sashes {
            if {[string is integer -strict $pos] && $pos >= 0} {
                $pw sashpos $i $pos
            }
            incr i
        }
        update idletasks
    }
    return 1
}

# Every pane that changes size, and the window itself, report it here: the
# main window's own bindings see every widget in it.
bind . <Configure> {+ layout_save_soon }
