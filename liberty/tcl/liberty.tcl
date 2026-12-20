# liberty's user-facing commands: each parses its flags, calls the SWIG
# function, raises its error, and registers its help.

namespace eval liberty {
    # This extension's directory: tcl/.. of this file.
    variable directory [file dirname [file dirname [file normalize [info script]]]]
}

# Raises the error a SWIG command recorded when it returned non-zero.
proc liberty::_check {command status} {
    if {$status != 0} {
        error "$command: [liberty_last_error_cmd]"
    }
}

# The extension's directory, where its files are.
proc liberty::directory {} {
    variable directory
    return $directory
}

# The synthetic test libraries and their cells.v (tests/data/liberty in the
# extension's source), for this extension's tests and its dependents'. In a
# project build (le test), not in a bundle.
proc liberty::test_data {} {
    variable directory
    return [file join $directory tests data liberty]
}

proc liberty_read {args} {
    if {[lsearch -exact $args "-help"] >= 0} {
        return "liberty_read \[-help\] \[-skip kinds\] \[-verbose\] files... - Reads Liberty libraries"
    }
    set skip {}
    set verbose 0
    set files {}
    for {set i 0} {$i < [llength $args]} {incr i} {
        set arg [lindex $args $i]
        if {$arg eq "-skip"} {
            if {$i + 1 >= [llength $args]} {
                error "liberty_read: -skip needs a list of kinds (ccs, noise, lvf)"
            }
            set skip [lindex $args [incr i]]
        } elseif {$arg eq "-verbose"} {
            set verbose 1
        } elseif {[string match -* $arg] && ![file exists $arg]} {
            error "liberty_read: unknown option $arg"
        } else {
            lappend files $arg
        }
    }
    if {[llength $files] == 0} {
        error "liberty_read: expected one or more Liberty files"
    }
    set status [liberty_read_cmd $files $skip $verbose]
    liberty::_check liberty_read $status
    puts -nonewline [liberty_last_messages_cmd]
    return [liberty_last_result_cmd]
}
register_command_help liberty_read \
    "liberty_read \[-help\] \[-skip kinds\] \[-verbose\] files..." \
    "Reads Liberty libraries (.lib, or .lib.gz) into LibertyLibrary objects and their cells, pins, arcs and tables, and returns their liberty_library tokens in file order. Files are parsed in parallel (max_concurrency threads), one per thread; the result doesn't depend on the thread count. Every file is read before anything is made, so an error in one reads none. A library whose name is already loaded replaces the loaded one (warning LIB-017). Libraries are read again each session: they aren't saved with the design or undoable; delete_liberty_library removes one. Browse them with get_liberty_cells, get_liberty_pins and get_properties, or liberty_report. Docs: OBJECTS.md." \
    {
        {<files> {type str required 1 description {Liberty files}}}
        {-skip {type str required 0 description {Data to leave out, to save memory: a list of ccs (output current, receiver capacitance, driver waveforms), noise (CCS noise and legacy noise data) and lvf (LVF statistical tables); LibertyLibrary.skipped lists them}}}
        {-verbose {type flag required 0 description {Report each attribute the extension doesn't model, per library, with how often it occurs (info LIB-018)}}}
        {-help {type flag required 0 description {Show this usage message and return immediately}}}
    }

proc liberty_report {args} {
    if {[lsearch -exact $args "-help"] >= 0} {
        return "liberty_report \[-help\] \[-cells pattern\] \[-unsupported\] library - Prints a summary of a library"
    }
    set cells ""
    set unsupported 0
    set rest {}
    for {set i 0} {$i < [llength $args]} {incr i} {
        set arg [lindex $args $i]
        switch -- $arg {
            -cells {
                if {$i + 1 >= [llength $args]} {
                    error "liberty_report: -cells needs a pattern"
                }
                set cells [lindex $args [incr i]]
            }
            -unsupported { set unsupported 1 }
            default {
                if {[string match -* $arg]} {
                    error "liberty_report: unknown option $arg"
                }
                lappend rest $arg
            }
        }
    }
    if {[llength $rest] != 1} {
        error "liberty_report: expected one library"
    }
    liberty::_check liberty_report [liberty_report_cmd [lindex $rest 0] $cells $unsupported]
    puts -nonewline [liberty_last_result_cmd]
    return
}
register_command_help liberty_report \
    "liberty_report \[-help\] \[-cells pattern\] \[-unsupported\] library" \
    "Prints a summary of a loaded library: its file, units, nominal conditions, thresholds and supplies; how many cells, pins, arcs and tables it has and its CCS, LVF, AOCV and noise data; what was skipped when it was read; and how many attributes the extension doesn't model. Values are in SI units, named as printed. Docs: COMMANDS.md." \
    {
        {<library> {type str required 1 description {The library, as liberty_library:NAME}}}
        {-cells {type str required 0 description {Also list the cells whose names match this pattern (a glob), one row each: area, pins, arcs and kind}}}
        {-unsupported {type flag required 0 description {Also list each attribute the extension doesn't model and how often it occurs}}}
        {-help {type flag required 0 description {Show this usage message and return immediately}}}
    }
