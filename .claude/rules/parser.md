---
paths:
  - "{src,include/liberty}/parser.*"
  - "tests/unit/*parser*"
---

# Parser

Liberty parsing is `liberty::parse_file`/`parse_text` with a
`liberty::Visitor` (`include/liberty/parser.hpp`): streaming, no syntax tree;
views stay valid until the call returns, so copy what you keep. Errors come
back in the `ParseResult` (ids LIB-001…006) for the caller to report,
with the SHA-256 of what was read, worked out while it is parsed. Use `parse_numbers` for `values`/`index_*` lists. The Nangate45 benchmark
runs with `LIBERTY_BENCH_DATA=<layout_engine>/test_data/ISPD22__final_benchmarks`
(not in CI); record new measurements in the PR.
