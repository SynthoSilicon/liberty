# AGENTS.md

Instructions for AI coding agents working on `liberty`, a Layout Engine
extension. `CLAUDE.md` points here.

<!-- le:sdk 0.3.1 begin -->
## Layout Engine extension SDK (Layout Engine 0.3.1)

`le` writes this section, between the `le:sdk` markers, and rewrites it
when the project moves to another Layout Engine version. Don't edit it:
put what you learn about this extension under "This extension" at the end,
which `le` never touches.

### What this is

Layout Engine is a C++23 EDA layout tool: it reads LEF/DEF and
SystemVerilog into an in-memory database, draws it in a Dear ImGui window
and edits it from a Tcl shell, `le_shell`. An extension adds its own C++,
database classes, Tcl commands, GUI, design-view overlays and data files,
kept in its own directory and built into Layout Engine: there is no
binary plugin interface.

- **Script extension:** Tcl procs and data files only; needs no compiler.
- **Compiled extension:** C++ too. Its manifest's `[contents]` has `cmake`
  (and `schema` if it adds database classes). Without `schema` it builds
  against a release's prebuilt SDK: only the extensions compile, then
  `le_shell` relinks. With `schema` Layout Engine is rebuilt from source
  with it, which takes far longer: add database classes only when the
  task needs data saved in the design.

This SDK supports every feature below in every extension, whatever it
started from. Add what the task needs.

### Before changing anything

1. Read `le_extension.toml`: the name, prefix, versions, and in
   `[contents]` what the extension has (`cmake`, `schema`, `migrations`,
   `tcl_procs`, `tcl_tests`, `resources`). If there's a `cmake` file, read
   its `le_add_extension()` call for the C++, Tcl and GUI sources.
2. Read the existing sources and tests before adding to them, and follow
   their patterns.
3. Read the full SDK reference's section for the feature you're adding
   (below). Don't guess an API: check the header.

### References

- **The full SDK reference:** `docs/EXTENSION_SDK.md` for Layout Engine
  0.3.1. It's in the project's Layout Engine: the `[layout_engine]`
  `path` in `le_project.toml`, `.le/src/layout_engine/` when it's built
  from GitHub, or `.le/sdk/` when the project builds on the prebuilt SDK
  (whose headers are under `.le/sdk/include/`, the same paths as below).
  Online:
  https://github.com/SynthoSilicon/layout_engine/blob/v0.3.1/docs/EXTENSION_SDK.md
- **The public headers**, in that source's `src/extension/le/`:
  `extension.hpp` (registry, `ExtensionContext`, views),
  `extension_tcl.hpp`, `extension_gui.hpp`, `extension_overlay.hpp`; and
  `src/api/views.hpp` for every `ReadView`/`WriteView` member. Only what
  the reference's "What's public" lists is the SDK; anything else in
  Layout Engine can change in any release.
- **Working examples of every feature:**
  `le new-extension liberty_example --template full --directory <a scratch directory>`
  writes an extension with one of everything, each part explained in
  comments: a database class drawn in the layout, undoable edits, Tcl
  commands, a GUI window, menu item, toolbar button, shortcut, settings,
  a mode with its own icon, an overlay, a mutation listener, a resource, and C++ and Tcl tests. Copy
  its patterns, renamed to `liberty`/`Liberty`; never add the scratch copy
  to the project.
- **Tcl commands:** `help` and `man <command>` in `le_shell`, and
  `docs/TCL_COMMANDS.md` beside the SDK reference.

### Commands

`le` works in a project: a directory whose `le_project.toml` names a
Layout Engine and its extensions. Run these there, with this extension
added (`le add liberty --path <this directory>`).

| Command | Does |
|---|---|
| `le test liberty` | Builds what changed, then runs this extension's C++, generated and Tcl tests. Run it after every change. |
| `le shell` | Rebuilds if anything changed, then runs `le_shell` with the extension loaded. |
| `le makemigration liberty --name <what_changed>` | Drafts the next schema migration (see Database classes). Add `--non-interactive` to leave renames as TODOs instead of asking. |
| `le check <file.led>` | Whether a saved design opens with this build. |
| `le doctor` | What this machine lacks to build the project. |

The build tree is `.le/build` (`compile_commands.json` is there). With no
project yet: `le init --layout-engine-path <a Layout Engine checkout>`
(or plain `le init` for a signed Layout Engine release), then `le add`.

### Rules

- **Names.** Every database class, purpose name and label starts with the
  prefix (`LibertyMarker`, `LIBERTY_MARKER`, `libertyMarker`); every Tcl command
  starts with its snake_case form (`liberty_...`). C++ symbols, targets and the
  install directory use the name: `le_ext_liberty_register`,
  `liberty_core`, `ext/liberty/`. Never redefine a Layout Engine command.
- **State** lives in `ExtensionContext::data<T>()` (per session, per
  extension and type), never in globals or statics: `le_shell` and the
  `le_tcl` module each link their own copy of the extension. State that
  more than one thread uses (overlays on the render thread, GUI callbacks
  on the GUI thread, Tcl commands, settings and listeners on the console
  thread) goes through `with_data<T>()` everywhere.
- **Edits** go through a `WriteView`'s generated `create_<type>`,
  `update_<type>` and `delete_<type>` (validated, recorded for undo,
  reported to listeners) inside `ctx.write(label)` or
  `ctx.transaction(label)`, one undo step per user action. Call
  `view.fail()` when the operation fails: its edits roll back.
  `unrecorded_root()` is for bulk imports only (not validated, not
  undoable).
- **Locks.** A view holds the session lock. Never open a second view, or
  call `ctx.current_*()`, `ctx.write(label)` or `ctx.transaction()`, while
  one is open on the same thread: it deadlocks (a debug build aborts). Use
  the open view's members, and keep views short.
- **Errors** are values: `std::expected<T, std::string>`, `std::optional`
  or a null pointer from a lookup (`root.get_<type>(id)` returns `T*`). Don't
  throw for expected failures.
- **Units.** The database stores lengths in dbu. Convert with
  `view.units()` (`to_dbu`, `to_um`; an error until a Technology is read),
  and build shapes in microns with `view.build_shape(owner)`. Tcl commands
  take lengths in microns. Fields of type `time`, `capacitance`,
  `resistance`, `voltage`, `current`, `power` and `frequency` are SI
  doubles in C++ (and in a field's `example`), but Tcl, `-filter` and
  `get_properties` use the session's user units (ns, pF, kohm, V, mA, mW,
  MHz by default; `view.set_user_units`, Tcl `set_user_units`,
  `report_units`). They must be on a pooled class; a list of one (also a
  `shared_array`) converts every element.
- **Bool fields in `-filter`** compare with `== true` or `== false`
  (`1`/`0`, any case; another literal or operator is an error), or stand
  alone: `{.flag}` means `== true`, `{!.flag}` the opposite. Through a
  list, `.pins.flag` holds if any pin's does, so `!.pins.flag` means no
  pin's does. `get_properties` prints them as `1`/`0`.
- **Unset optional fields** read as `{}` in `get_properties`, not 0,
  and in `-filter` equal only `{}` (`.load == {}`; `!=` a value matches
  them, `<`/`>` never do). In C++ their `PropertyValue` is
  `Type::NONE` (`has_value()` is false). `update_<type> -<field> {}`
  unsets one (C++: `<Type>Changes{.clear_<field> = true}`).
- **Core classes are read-only to an extension.** To attach data to a
  Layer, Net, Placement and so on, make a class of your own with `parent=`
  on theirs.
  Parasitics live in the core `RcCorner` and `NetParasitics` classes
  (Layout Engine's `docs/PARASITICS.md`), which extractors write and
  timers read: don't define your own. Build one with `<le/parasitics.hpp>`'s
  `le::ext::ParasiticsBuilder` (`add_node`, `add_pin`/`add_port`,
  `add_resistor`, `add_capacitor`, `add_coupling`, then `create(view, ...)`
  or `data(...)` for a batch).
- **Compile options.** Every target compiles with `-Werror=return-type`.
  The core library (`CORE_SOURCES`) must not depend on Tcl or the GUI.
- **Tests** are written with the code they cover, not after, and
  `le test liberty` passes before you finish.
- **The API version.** The register function's
  `static_assert(LE_EXTENSION_API_VERSION == N, ...)` and the manifest's
  `[compatibility] extension_api` must both be the version you write
  against; `layout_engine` in `[compatibility]` should cover the version
  you build with.

### Adding a feature

Each entry says what to add where; the full reference has the details.

**C++ (making a script extension compiled).** Add `cmake =
"le_extension.cmake"` to `[contents]` and a `le_extension.cmake` calling
`le_add_extension(liberty CORE_SOURCES src/liberty.cpp CORE_INCLUDE include
TESTS tests/liberty_test.cpp)`, all paths inside this directory. A core
source defines `void le_ext_liberty_register(le::ext::Registry &registry)`
with the `static_assert` above, and registers overlays, settings and
mutation listeners. Third-party libraries go in `LINK`. Public headers go under
`include/liberty/`.

**Parallelism.** Use oneTBB (`#include <oneapi/tbb/parallel_for.h>`)
through `LINK le::tbb`, not your own threads: it is the TBB Layout Engine
runs on, so `set_max_concurrency` caps your loops too.

**Database classes.** `schema_ext.py` (`schema = "schema_ext.py"` in
`[contents]`) defines `VERSION = "0.1.0"` and `extend(schema)`, appending
`codegen.schema.Klass`es with `Field`s. Every field `create_<type>` takes
needs an `example` that differs from its default (the build fails
without). `default=` (a str, bool, number, physical quantity in SI or enum
value name; not on a `dbu` field) is what an omitted `create_<type>` flag
gives, and makes the flag optional; an `is_optional=True` field without
one is left unset, so read it with `value_or`. `index=True` on a `str` field makes it a name, unique in the
database and the object's Tcl id; with `unique_per_parent=True` too, it's
unique among its parent's children instead, and the id is `liberty_item:NAME`
in the current Layout/Abstract/Schematic, else `liberty_item:PARENT/NAME`
under any named parent (nesting: `liberty_item:LIB/GROUP/NAME`).
`has_current_access=True` on a class gives it `current_<type>` and lets
its children's `liberty_item:NAME` resolve within the current one (and their
`get_<type>s` default to its children); on a root-level class (no parent)
its own `get_<type>s` still lists every object. Each class gets `<Type>Id`/`<Type>Data`/
`<Type>Changes`, parent/child navigation, delete cascades, undo, `.led`
storage, the Properties panel, generated Tcl `get_`/`create_`/`update_`/
`delete_<type>` commands, and generated tests. `persistent=False` keeps a
class out of `.led` files (session only, no version bump). For imported
or computed data, `undoable=False` keeps a class out of undo history
(validated and reported to listeners, unlike `unrecorded_root()`; its
parents and children must match), `tcl_create`/`tcl_update`/`tcl_delete
= False` drop a generated Tcl command, `read_only=True` drops a field's
update flag, `registry.add_create_check<Data>`/`add_update_check`/
`add_delete_check` add your own validation, and
`view.create_<type>_batch(items)` makes many objects as one edit (one
`ChangeOp::BULK` change-log entry).
`shared_array=True` on a list of float/double/unsigned int/dbu (or a
physical quantity type) stores an
immutable, reference-counted `le::SharedArray<T>`: copies share it, a copy
kept after the view closes is safe to read without the lock and never
changes (an update stores a new array). Use it when many objects hold the
same values (a lookup table used by every cell), when code keeps the array
after its view closes, or for write-once, read-many data. Sharing, not
length, gives the gain: it isn't automatic, so build one
`le::SharedArray<T>` and pass that same value to every `create_<type>`
(each `std::vector` or Tcl list makes its own copy). Each object holding
its own array saves only ~8 bytes over a plain list and builds ~5% slower;
1M objects sharing 1000 tables of 32 doubles take 8 bytes each instead of
280 and copy 20x faster. Changing one element copies the whole array, so
keep plain lists for data edited element by element. After adding,
changing or removing a persistent class or field:
- before the version's snapshot is committed or released: delete
  `schema_history/<VERSION>.json` and rebuild to re-record it;
- after: bump `VERSION`, run `le makemigration`, review the migration in
  `migrations/`, rebuild, and commit `schema_ext.py`, the new
  `schema_history/` snapshot and the migration together. Add a golden
  `.led` file for the new version (the full template's
  `WriteGoldenFileForThisSchemaVersion` and
  `EverySchemaVersionsGoldenFileStillLoads` tests show how).

**Geometry, and drawing it.** A class owns Shapes with `Field(name="shapes",
type="Shape", is_list=True, is_child=True, owner=True)`; create them with
`view.build_shape(le::ShapeOwner::liberty_marker(id))` or `create_shape
-liberty_marker <token>`. Give a class with a `Layout` parent `render=Render(
purpose=Purpose(name="LIBERTY_MARKER", label="libertyMarker", description=...,
has_selectable_objects=True))` to draw its shapes in the Layout view on
its own Layers-panel row; `tiled=True` for many objects per layout,
`per_layer=True` to draw by layer, `label_field="name"`, and
`outline_color`/`fill_color`/`fill_pattern` for its look. A click selects
the object whole (`le::RenderedObject`); Edit mode's Move and Delete act
on it. `render=` needs no schema version bump.

**Tcl commands.** Three layers, all named `liberty_...`:
1. C++ in `TCL_SOURCES`, taking and returning plain C types (`int`,
   `double`, `bool`, `const char *`) and status codes, never throwing; get
   the session with `le::ext::tcl_session()` (`<le/extension_tcl.hpp>`).
2. SWIG declarations in `TCL_SWIG` (`tcl/liberty.i`).
3. A proc in a `tcl_procs` file that parses flags, calls the C++, raises
   Tcl errors, and right after its definition calls
   `register_command_help <name> <usage> <description> <options>`, which
   gives it `help`, `man`, completion, and all-or-nothing rollback when it
   fails.

Take objects as core-style tokens (`layer:M1`, `net:VDD`, `liberty_marker:a`)
and resolve them with `view.resolve_token<le::NetId>(token)`. A netlist
token below the current Schematic names one placement (`pin:u2/u1/A`):
when that matters (timing, per-placement results), resolve it with
`view.resolve_occurrence_token(token)`, which also gives the
`le::Occurrence` (the Instances walked), and pass that occurrence to
`view.properties`/`view.property`/`view.format_token` so what it
references is named in the same placement. Netlist objects have a
`full_name` (`u2/u1/A`), filterable per placement
(`get_instances ** -filter {.full_name =~ */ICG*}`). To store a
per-placement reference, give the field `occurrence=True` (a netlist
class; stored as `le::OccurrenceOf<le::PinId>`, read back as the token it
was set with); `is_list=True` on a reference field stores a list of them
(Tcl takes a list of tokens). Both are `-filter`/property-path hops
(what a path reaches past one is named in the occurrence it stores:
`.pins.instance.full_name`) and `-of` axes (`get_liberty_probes -of
pin:u2/u1/A`), and are saved in `.led` files. A command
SWIG can't express goes in `le_ext_liberty_init_tcl(Tcl_Interp *)` with
`TCL_INIT`. A script extension writes only the proc layer, calling
existing Tcl commands.

**GUI.** `GUI_SOURCES` define `void le_ext_liberty_register_gui(
le::ext::GuiRegistry &registry)`, drawing with Dear ImGui: `add_window`
(dock `LEFT`/`RIGHT`/`BOTTOM`/`CENTER`), `add_menu_item` (Extensions →
liberty), `add_toolbar_button` (per interaction mode, with a `le::Icon`),
`add_key_binding` (keys Layout Engine uses are refused), `add_font`, and
`add_settings_panel`. An `ExtGuiContext` is valid for one call: `read()`
never waits (an invalid view while an edit runs, so draw from
`data<T>()`), and changes go through `ctx.run_tcl_command("liberty_...")`, so
they're in the console history and one undo step.

**Computed properties.** A value that changes too often to store is
computed when read: `registry.add_property<le::InstanceId>({.name =
"liberty_...", .unit, .description}, [](const le::ext::ReadView &view,
le::InstanceId id) -> le::ext::ComputedValue {...})` in the register
function. `get_properties`, `report_properties`, the Properties panel and
`-filter {.liberty_... > 2}` show it (on the object itself, not after a hop).
Return `std::monostate{}` for no value. The name starts with `liberty_` on a
class you don't own (refused otherwise). The getter runs on every read,
on the reading thread under its lock: only read, keep it cheap, and cache
expensive results in `data<T>()` (updated by a mutation listener).

**Modes.** An interactive tool (drag a region, click to place) is a mode:
`Registry::add_mode({.name = "liberty_...", .description})` in the core sources
names it for `set_mode`/`get_mode`, and `GuiRegistry::add_mode` with the
same name adds its button in the mode column and `on_press`/`on_drag`/
`on_release`/`on_cancel`/`on_hover` handlers, each given a `ModeEvent`
(dbu and micron points, the press's start, `is_click`, modifiers), and a
`.cursor` (`ImGuiMouseCursor`; a handler changes it with
`context.set_cursor`/`reset_cursor`). While
it's current the core leaves the view's left button to you; edit through
`run_tcl_command`, preview through an overlay over `with_data<T>()`, and
land a Placement where core Move would with
`read().snap_placement(id, wanted)`.
Toolbar buttons and key bindings take `.mode = "liberty_..."` to appear only
in it. Your own icons: `GUI_ICONS gui/icons.svg` in `le_extension.cmake`
(`<symbol id="cad-name">` paths, like the core sheet) generates
`liberty/icons.hpp`; `liberty::icons::icon(Icon::Name)` goes wherever an
icon is taken.

**Overlays.** `registry.add_overlay(draw)` from the core sources, with
`<le/extension_overlay.hpp>`: Blend2D drawing on the design view through
`OverlayContext` (`canvas()`, `to_pixel()` for every point, `scale()`,
`visible_area()`, `root()`). It runs on the render thread under a shared
lock on every mouse move: read only, quickly, no `read()`/`write()`. When
only your own state changed, call `request_redraw()` on an
`ExtensionContext` or `ExtGuiContext` to redraw.

**Settings.** `registry.add_settings({...})`: a format `version` and
`save`/`load` callbacks over `nlohmann::json`, kept in `settings.json`
under `"extensions": {"liberty": ...}`; `load` gets the version it was
saved at, so migrate older ones there. Edit them in a
`GuiRegistry::add_settings_panel` section.

**Reacting to changes.** `registry.add_mutation_listener(fn)` is called
after every database change (Tcl, GUI, another extension, undo), with no
lock held: `event.changes` (`le::ChangeLogEntry`s) or `event.everything`.
Edits made in it join the change's undo step. With `event.replay` (undo
or redo), update only your `data<T>()` state; don't edit.

**Selection, the view, files and reports.** The views also select and
deselect, open and fit views, add rulers, read and write LEF/DEF/Verilog/
`.led` files, and create report tables (`le::ReportTable`, for the
Reports panel and CSV, session only) for a check's results.

**Resources.** Data files listed in `resources` install under
`ext/liberty/` in a bundle, at the same relative paths.

**Dependencies.** Another extension goes in `[dependencies]` with a
version constraint; it loads first and must be in the same project. Its
core library is linked into yours for you (no `LINK`): include its public
headers (`#include <dep_ext/...>`, from its `CORE_INCLUDE`) and call its
C++ API. Reach its per-session state with `ctx.other("dep_ext")` (an
`std::expected` context on the same session: `->with_data<T>(...)`),
preferably through that API; its thread rules for that state still apply.
Two extensions can't depend on each other.

### Tests

- C++: GoogleTest in `TESTS`, built as `liberty_tests` and reported as
  `liberty.<Suite>.<Test>`. Make sessions with `le::Session`, call
  `le::ext::register_all()` before testing anything registered, and use
  `le::ext::ExtensionContext(session.handle(), "liberty")`.
- Generated: database classes get `liberty_generated_tests` from their
  fields' examples (create/delete/undo/redo, and each field's update).
- Tcl: each `tcl_tests` script runs through `le_shell` with every
  extension loaded; it passes if it finishes and fails on an error.
- Scratch files must be unique to the test process (put the process id in
  the name): tests run in parallel, and other builds may run them at the
  same time.
<!-- le:sdk end -->

## This extension

What it's for, its own conventions, and decisions worth remembering, for
the next agent. `le` never changes this section.

`liberty` reads Liberty libraries (NLDM, CCS timing, LVF and AOCV, CCS noise and
legacy noise, multi-voltage attributes) into session-only database classes
(`Liberty*`), and compiles them into an immutable model other extensions read:
`liberty::libraries(ctx, root)` (`include/liberty/session.hpp`) is the session's
compiled libraries, recompiled only after the mutation listener saw a library
class change. `sta` (SynthoSilicon/sta) is the first dependent; its plan
(§5.1) has the design this code follows.

Conventions:
- **Layout**: the public C++ API is `include/liberty/` (dependents include
  `"liberty/compiled.hpp"` and so on); `src/` has the sources; `include/liberty/util/`
  the small utilities it needs (errors, units, globs, Tcl lists, interpolation),
  namespace `liberty::util`. List every new source in `le_extension.cmake`.
- **Errors** are `liberty::Result<T>` (`std::expected<T, liberty::Error>`) with
  ids `LIB-nnn`, each listed in `docs/MESSAGES.md`.
- **Classes** are imported data (`schema_ext.py`'s `imported_class`):
  session-only, not undoable, no Tcl create or update; only a whole library is
  deleted. Document each in `docs/OBJECTS.md`; commands in `docs/COMMANDS.md`.
- **Parallelism** is oneTBB (`LINK le::tbb`), so `max_concurrency` caps it;
  results never depend on the thread count.
- **Tcl**: SWIG functions return 0 or 1 with the reason in
  `liberty_last_error_cmd`; the proc calls `liberty::_check`. A command's
  warnings and info lines are kept in `liberty_last_messages_cmd` and printed by
  the proc.
- **Format sources**: public specifications and open-source tools only; never
  copy specification text, tables or examples, and write our own test data.
- **Tests** are written with the code; `le test liberty` passes before you finish.

Test data: `tests/gen/gen_liberty.py` writes
`tests/data/liberty/` (`sta_tt_0p9v_nldm.lib` and its CCS, OCV and noise variants `sta_tt_0p9v_ccs.lib`, `sta_tt_0p9v_ocv.lib`, `sta_tt_0p9v_noise.lib` and `sta_tt_0p9v_mv.lib`, each with its coefficients as `.json`,
and `cells.v`, Verilog stubs of every cell). Every table is
`a + b*index_1 + c*index_2` (ns, pF), so tests compute expected values from
the `.json`, within 1e-9. Never edit the output: change the generator, run
it, and commit both; `generator_test.tcl` fails if they disagree. Add variants
as new `Variant`s, never by changing an existing library's values. Dependents read them too
(`liberty::test_data`, and the `LIBERTY_TEST_DATA_DIR` property of `liberty_core`):
keep the file and library names stable.

Liberty parsing is `liberty::parse_file`/`parse_text` with a
`liberty::Visitor` (`include/liberty/parser.hpp`): streaming, no syntax tree;
views stay valid until the call returns, so copy what you keep. Errors come
back in the `ParseResult` (ids LIB-001…006) for the caller to report;
use `parse_numbers` for `values`/`index_*` lists. The Nangate45 benchmark
runs with `LIBERTY_BENCH_DATA=<layout_engine>/test_data/ISPD22__final_benchmarks`
(not in CI); record new measurements in the PR.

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

Functions and sequentials: `liberty::Function`
(`include/liberty/function.hpp`) parses Liberty Boolean expressions into a DAG
(`unateness`, `unateness(name, when)`, three-valued `evaluate` for case
analysis, `rename`, canonical `to_string`) and `TruthTable::of` enumerates up to
20 variables (compiled pins keep tables up to 16). The builder checks every
expression's names once the cell is complete, expands banks to one
`LibertySequential` per bit (renaming bus, bundle and bank names to the bit),
derives pin roles and `register_class`, and infers a missing combinational
`timing_sense` with `liberty::arc_timing_sense`. The Nangate45 bench
(`LibertySequential.BenchNangate45Unateness`) checks inference against every
declared sense; run it after changing either.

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
