---
paths:
  - "include/liberty/{function,parser}.hpp"
  - "tests/unit/*{parser,sequential}*"
---

# Functions and sequentials

The parser and the Boolean functions are Layout Engine's (`<le/liberty.hpp>`,
`src/io/liberty_{parser,function}.*` there): change and test them there, then
move the pin in `le_project.toml`. `include/liberty/{parser,function}.hpp` and
`util/{error,sha256}.hpp` give them this extension's names. The parser hands a
`liberty::Visitor` views that are valid until the call returns, so copy what
you keep; errors come back in the `ParseResult` (LIB-001…006).
`LibertyParser.BenchNangate45Ccs` needs
`LIBERTY_BENCH_DATA=<layout_engine>/test_data/ISPD22__final_benchmarks`.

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
