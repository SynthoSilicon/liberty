# liberty command reference

The liberty extension's Tcl commands. Its objects are read with Layout Engine's
generated commands (`get_liberty_<type>s`, `get_properties`,
`report_properties`, `delete_liberty_library`); those are documented in
`OBJECTS.md`.

### liberty_read

```
liberty_read [-help] [-skip kinds] [-verbose] files...
```

Reads Liberty libraries (`.lib`, or `.lib.gz` when built with zlib) into
`LibertyLibrary` objects with their cells, pins, arcs and tables (`OBJECTS.md`), and
returns their `liberty_library:` tokens in file order. Files are parsed in parallel,
one per thread (up to `max_concurrency`); the objects, their order and their
tokens are the same for any thread count. Every file is read before anything is
made, so an error anywhere (`LIB-001`…`016`, each with `file:line`) makes
nothing, and every file's errors are reported together.

A library whose name is already loaded replaces the loaded one (warning
`LIB-017`); the same library name twice in one call is an error
(`LIB-011`). Attributes the extension doesn't model are counted and otherwise ignored;
`-verbose` reports them, and `liberty_report -unsupported` lists them later.
Libraries aren't saved
with the design or undoable: read them again in each session.

Warnings and info messages are printed after the libraries are read, one per line
(`[LIB-017] Warning: text`); `liberty_last_messages_cmd` returns the last call's.

| Option | |
|---|---|
| `-skip kinds` | Leave data out to save memory, a list of: `ccs` (output current, receiver capacitance, driver waveforms), `noise` (CCS noise stages and the legacy noise data), `lvf` (LVF statistical tables; AOCV `ocv_derate` groups are kept). `LibertyLibrary.skipped` lists what was left out. |
| `-verbose` | Report each attribute the extension doesn't model, per library, with how often it occurs: one info message `LIB-018` each, sorted by name (`parent/name`, e.g. `library/revision`). |


### liberty_report

```
liberty_report [-help] [-cells pattern] [-unsupported] library
```

Prints a summary of a loaded library (`liberty_library:NAME`): its file, units,
nominal conditions, thresholds and supplies (`voltage_map`); how many cells,
pins, arcs and tables it has, and its CCS, LVF, AOCV and noise data; what was
skipped when it was read; and how many attributes the extension doesn't model. Values are
in SI units, named as printed.

| Option | |
|---|---|
| `-cells pattern` | Also list the cells whose names match the glob, one row each: area, pins, arcs and kind (register class, clock gate, level shifter, isolation, switch, retention, always on, dont_use). |
| `-unsupported` | Also list each attribute the extension doesn't model (`parent/name`) and how often it occurs. |

### liberty::test_data

```
liberty::test_data
```

The directory of the synthetic test libraries (`sta_tt_0p9v_nldm.lib` and its CCS,
OCV, noise and multi-voltage variants, each with its coefficients as `.json`) and
`cells.v`, Verilog stubs of every cell, written by `tests/gen/gen_liberty.py`.
For this extension's tests and its dependents', in a project build (`le test`);
a bundle doesn't install them.
