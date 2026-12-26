# liberty messages

Every diagnostic the liberty extension reports has an id `LIB-<nnn>` and a
severity, and is listed here with what it means and what to do about it. Errors
are raised as Tcl errors (`[LIB-012] file.lib:7: text`); warnings and info
messages are printed as `[LIB-017] Warning: text`.

## Liberty files

| Id | Severity | Meaning | What to do |
|---|---|---|---|
| `LIB-001` | error | A syntax error: a missing value, a missing `:` or `(`, an unexpected token, an unbalanced `}`, or the end of the file inside a group. The parser skips to the next `;` or `}` and goes on. | Fix the file at the line given. |
| `LIB-002` | error | A string or `/* */` comment isn't closed before the end of the file. | Close it; the line given is where it starts. |
| `LIB-003` | error | A Liberty file can't be read (missing, not a regular file, or a `.gz` file in a build without zlib). | Check the path. |
| `LIB-004` | error | Parsing stopped after too many errors (100). | Fix the first errors; later ones are often caused by them. |
| `LIB-005` | error | An `include_file` can't be followed: wrong argument count, a file that can't be read (paths are relative to the including file), or nesting deeper than 16. | Fix the path or the nesting. |
| `LIB-006` | error | `define` doesn't have 3 arguments, or `define_group` doesn't have 2. | Fix the definition. |
| `LIB-007` | error | A table names a template that isn't defined before it, or one with a variable the extension doesn't support (power, routing or DFM variables); or a `vector`'s template (CCS output current, CCSN output voltage or propagated noise) has no `time` variable, or not one to three others; or an ordinary table's template has four variables; or an `ocv_derate_factors` template has an axis other than `path_depth` and `path_distance` (or both the same), or a distance group's tables aren't indexed by `path_distance` alone. | Define the template before the cells, or remove the table. |
| `LIB-008` | error | A table's values don't match its indexes: the wrong number of values, an index missing, or an index that isn't strictly increasing. For vector tables (CCS output current, CCSN output voltage and propagated noise): a table with no vectors, vectors with different templates, an output current vector without `reference_time`, with more than one input transition or load value, with times not strictly increasing or a different number of values, or two vectors at the same grid point. Two `normalized_driver_waveform`s with the same `driver_waveform_name` (or both without one). Two LVF tables of the same kind, statistic and `sigma_type` in a timing group. | Fix the table's `index_*` or `values`. |
| `LIB-009` | error | A unit attribute (`time_unit`, `capacitive_load_unit`, `voltage_unit`, `current_unit`, `pulling_resistance_unit`, `leakage_power_unit`, `distance_unit`) isn't a unit of its quantity. | Use a unit such as `1ns`, `(1, pf)`, `1V`, `1mA`, `1kohm`, `1nW` or `1um`. |
| `LIB-010` | error | A `related_pin`, `related_bus_pins` or `related_output_pin` names no pin, bus or bundle of the cell, or a pin group in a bus names no bit of it. | Fix the pin name. |
| `LIB-011` | error | One `liberty_read` call reads two libraries of the same name (the same file twice, or two files with the same library name). A library already loaded isn't an error: the new one replaces it (`LIB-017`). | Read one of them. |
| `LIB-012` | error | A value is of the wrong kind: not a number, not `true`/`false`, an unknown `direction`, `timing_type` or `timing_sense`, a bus with an unknown `bus_type`, or a file with no `library` group; an unknown `sigma_type`, `rf_type`, `derate_type` or `path_type`; an `ocv_derate_factors` without all three of those; or an `ocv_derate` with no `ocv_derate_factors`; a CCS noise stage with `is_needed` true and no `is_inverting`, an unknown `stage_type`, an `input_ccb` or `output_ccb` without a name, or a first stage (or input CCB) on an output pin or a last stage (or output CCB) on an input pin; a `hyperbolic_noise_*` group without all three coefficients; or a `tied_off` timing group with the I-V curve of the other level, or with noise immunity or propagation tables; a `voltage_map` without a name and voltage, or given twice; an unknown `pg_type`, `level_shifter_type` or `switch_cell_type`; a voltage range without two numbers; a `retention_pin` with an unknown class or a disable value other than 0 or 1; or a `related_bias_pin` that isn't a well pg_pin. | Fix the value at the line given. |
| `LIB-013` | error | Layout Engine refused one of a library's objects while it was being made (an internal error). Nothing is made. | Report it with the library file. |
| `LIB-014` | error | A Boolean expression (`function`, `three_state`, `state_function`, `power_down_function`, `when`, or an ff, latch or bank attribute) doesn't parse, or is nested more than 1000 deep. | Fix the expression at the line given; names starting with a digit must be quoted. |
| `LIB-015` | error | An expression names something that isn't a pin, state variable or internal node of the cell (a pg pin, for `power_down_function`), or names a whole bus where one bit is meant; or a statetable input node isn't one; or a pin's `driver_waveform*` names a `normalized_driver_waveform` the library doesn't define; or `ocv_derate_group`, `ocv_derate_distance_group` or their library defaults name no `ocv_derate` group of the cell or library; or `active_input_ccb`, `active_output_ccb` or `propagating_ccb` names no `input_ccb` or `output_ccb` of the cell; or a `voltage_name` or signal level isn't in the library's `voltage_map`; or `related_power_pin`, `related_ground_pin` or `related_bias_pin` names no pg_pin of the cell. | Fix the name. |
| `LIB-016` | error | An `ff`, `latch`, `ff_bank`, `latch_bank` or `statetable` group is incomplete or malformed: an ff without `clocked_on` and `next_state`, a latch without `enable`, `clear` or `preset`, a bad bank width or `clear_preset_var`, or a statetable row with the wrong number of values. | Fix the group. |
| `LIB-017` | warning | A library read by `liberty_read` has the name of one already loaded; the loaded one is deleted and replaced, and everything bound to it is recomputed. | None, if you meant to reread it. |
| `LIB-018` | info | `liberty_read -verbose`: a library read has an attribute the extension doesn't model (named `parent/name`, with its count); it is ignored. | None; `liberty_report -unsupported` lists them later. |

## General

| Id | Severity | Meaning | What to do |
|---|---|---|---|

