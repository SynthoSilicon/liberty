---
paths:
  - "schema_ext.py"
  - "{src,include/liberty}/{builder,compiled,store,session,report}.*"
  - "docs/OBJECTS.md"
  - "tests/gen/**"
  - "tests/unit/{builder,ccs,mv,noise,ocv,store}_test.cpp"
---

# Building and compiling libraries

Libraries: `liberty::build_file`/`build_text`
(`include/liberty/builder.hpp`) turn a file into `LibraryBuild` lists of LE data
structs without touching a session (safe to run in parallel);
`liberty::create_library(view, build)` creates the `LibertyLibrary` and one batch per
class. Library classes are `imported_class`: not undoable, so `view.fail()`
doesn't remove them; delete a half-made library yourself. Values are SI doubles
(library value × unit, so tests can compare exactly); equal arrays are shared.
To support a new Liberty group or attribute, handle it in the builder (else it
is counted in `unsupported_attributes`), add its field in `schema_ext.py`
(session-only: no schema version bump) and its row in `docs/OBJECTS.md`. The
engine's `libraries(root)` gives the immutable `CompiledLibraries`, recompiled
only after the listener reports a library class changed; read tables through
`CompiledTable::lookup(TableArgs)`, which follows the template's index order.

CCS: `LibertyTable` has three parents, exactly one set:
an arc (timing tables, CCS output current, arc receiver capacitance), a pin
(its `receiver_capacitance` groups, each table keeping the group's `when`) or
the library (`normalized_driver_waveform`, named by `driver_waveform_name`).
Output current `vector`s are packed into one table on their (slew, load) grid:
`reference_times`, `vector_offsets` (n + 1 entries), `times`, `currents`; read a
vector with `CompiledTable::vector(i, j)`. `BuildOptions::skip_ccs` leaves all
CCS data out and lists `ccs` in `LibertyLibrary.skipped` (`liberty_read -skip
ccs`). The synthetic `sta_tt_0p9v_ccs.lib` has the NLDM library's
tables plus CCS data whose vectors are triangles of charge exactly C·V;
`LibertyCcs.BenchNangate45Ccs` measures Nangate45's CCS data.

LVF and AOCV: an LVF table keeps its base kind with a
`statistic` (`ocv_sigma_cell_fall` is CELL_FALL, SIGMA) and a `sigma_type`;
`CompiledArc::table(kind)` is always the nominal one, `variation(kind,
statistic, late)` the LVF one. `ocv_derate` groups are `LibertyOcvDerate` under
the library or a cell (no name index: two parents); their factor tables are
LibertyTable of kind OCV_DERATE_FACTORS. `CompiledCell::ocv_derate` and
`ocv_derate_distance` are the resolved groups (indices into
`CompiledLibrary::ocv_derates()`), `CompiledOcvDerate::factor` the clamped,
most specific lookup, and `CompiledArc::ocv_arc_depth` the resolved depth. Test
data: `sta_tt_0p9v_ocv.lib`.

Noise: CCS noise groups (`ccsn_first_stage`,
`ccsn_last_stage`, `input_ccb`, `output_ccb`) are `LibertyCcsnStage` under a pin
or an arc, with LibertyTable children: `DC_CURRENT` (2-D) and the vector kinds
`OUTPUT_VOLTAGE_*` and `PROPAGATED_NOISE_*`, packed like CCS output current
but into `voltages`; `make_ccs_table` packs grids of one to three axes
(propagated noise is height × width × load, times in `index_4`), so `Template`
holds four variables. Legacy noise tables (noise immunity, propagated noise
height/width, steady-state current) are arc tables; `steady_state_resistance_*`,
`tied_off` and the CCB references are arc fields, `hyperbolic_noise_*` pin
fields. `BuildOptions::skip_noise` leaves all of it out (`noise` in `skipped`).
Read it compiled through `CompiledPin`/`CompiledArc::ccsn_stages`,
`CompiledPin::ccb(name)` and `CompiledTable::vector(i, j, k)`. Test data:
`sta_tt_0p9v_noise.lib`. Nangate45 has no noise data.

Multi-voltage: `voltage_map` entries are
`LibertyVoltage` objects; `pg_type` is an enum and a pg_pin's `voltage` comes
from its `voltage_name`. Each pin's `power_pin`/`ground_pin` reference its
pg_pins (`related_power_pin`/`related_ground_pin`, else the cell's only
primary power/ground pg_pin), so `create_library` makes pg_pins before pins.
Names a pin or pg_pin gives (rails, bias pins, voltage names, signal levels)
are checked once the cell (or, for voltages, the library) ends. Compiled:
`CompiledCell::pg_pins`, `rail_voltage(pin, power)`, the cell flags, and
`CompiledLibrary::voltage(name)`. The variant `sta_tt_0p9v_mv.lib` adds the
cells of `mv_cells()` (level shifters, isolation, header switch, retention,
always-on, back-bias) on two supplies.

Library store: `liberty::build_files(paths, options)` (`include/liberty/store.hpp`) builds files in parallel (oneTBB), one task each,
results in file order; `load_libraries(view, builds, paths)` checks every build
(all errors together, a name twice is LIB-011), deletes loaded libraries of
the same names and creates the new ones in file order. `liberty_read` uses
both and reports LIB-017 (and, with `-verbose`, LIB-018 per unmodelled
attribute). `liberty::report_library` is
`liberty_report`'s text. `BuildOptions::skip_lvf` drops LVF tables.
