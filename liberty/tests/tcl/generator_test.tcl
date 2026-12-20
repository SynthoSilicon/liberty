# The test data: the generator is deterministic (running it again reproduces
# the committed files in tests/data/liberty byte for byte), cells.v reads as
# Verilog stubs of every cell, and tests/data/util/tcl_lists.txt still matches
# this Tcl. Any error fails it.

proc expect {what actual expected} {
    if {$actual ne $expected} {
        error "$what: expected \"$expected\", got \"$actual\""
    }
}

set data [file normalize [file join [file dirname [file normalize [info script]]] .. data]]
expect "test_data finds them" [file normalize [liberty::test_data]] [file join $data liberty]

# cells.v defines every cell of the NLDM library.
set cells {}
set f [open [file join $data liberty cells.v] r]
foreach line [split [read $f] "\n"] {
    if {[regexp {^module (\S+) } $line -> name]} {
        lappend cells $name
    }
}
close $f
expect "cell count" [llength $cells] 20
liberty_read [file join $data liberty sta_tt_0p9v_nldm.lib]
expect "the same cells" [lsort $cells] [lsort [get_properties [get_liberty_cells -of liberty_library:sta_tt_0p9v] .name]]

# tests/data/util/tcl_lists.txt was captured from real Tcl; the C++ codec is
# tested against it (tcl_list_test.cpp). Check the capture against this Tcl.
set f [open [file join $data util tcl_lists.txt] r]
fconfigure $f -encoding utf-8
set n 0
while {[gets $f line] >= 0} {
    lassign [split $line "\t"] input canonical count
    set input [string map [list "\\\\" "\\" "\\n" "\n" "\\t" "\t"] $input]
    set canonical [string map [list "\\\\" "\\" "\\n" "\n" "\\t" "\t"] $canonical]
    expect "canonical form of {$input}" [list {*}$input] $canonical
    expect "length of {$input}" [llength $input] $count
    incr n
}
close $f
if {$n < 60} {
    error "only $n Tcl-list cases"
}

# Skipped (with a note) where python3 isn't installed.
if {[auto_execok python3] ne ""} {
    set out [file join [expr {[info exists ::env(TMPDIR)] ? $::env(TMPDIR) : "/tmp"}] "liberty_[pid]_gen"]
    file mkdir $out
    exec python3 [file join $data .. gen gen_liberty.py] --out $out
    foreach generated [lsort [glob -directory $out *]] {
        set committed [file join $data liberty [file tail $generated]]
        set a [open $generated r]; set b [open $committed r]
        set same [expr {[read $a] eq [read $b]}]
        close $a; close $b
        if {!$same} {
            file delete -force $out
            error "[file tail $generated] differs from the generator's output: run tests/gen/gen_liberty.py and commit the result"
        }
    }
    file delete -force $out
} else {
    puts "python3 not found: skipping the generator determinism check"
}
