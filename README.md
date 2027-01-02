# liberty

> **This extension is part of Layout Engine now, and this repository is no
> longer developed.** Use a
> [Layout Engine](https://github.com/SynthoSilicon/layout_engine) newer than
> 0.3.1 (until that is released, its `main` branch), without this extension:
>
> - `read_liberty` replaces `liberty_read`. With `-symbols` it reads only what
>   the schematic view needs.
> - In C++, include `<le/liberty.hpp>` and use the namespace `le::liberty`.
> - Take `liberty` out of your extension's `[dependencies]` and out of
>   `le_project.toml`.
>
> The commands, objects and messages are in Layout Engine's
> [`docs/LIBERTY.md`](https://github.com/SynthoSilicon/layout_engine/blob/main/docs/LIBERTY.md),
> and new issues belong in its repository. What follows describes the extension
> as it was.

[![CI](https://github.com/SynthoSilicon/liberty/actions/workflows/ci.yml/badge.svg)](https://github.com/SynthoSilicon/liberty/actions/workflows/ci.yml)

Liberty libraries for [Layout Engine](https://github.com/SynthoSilicon/layout_engine):
a streaming parser, the libraries as Layout Engine database classes
(`LibertyLibrary`, `LibertyCell`, `LibertyPin`, `LibertyArc`, `LibertyTable`
and the rest), and a compiled, immutable model for tools to read. It covers
NLDM, CCS timing, LVF and AOCV, CCS noise and legacy noise data, and
multi-voltage attributes.

Other extensions depend on it rather than reading Liberty themselves: the
[`sta`](https://github.com/SynthoSilicon/sta) static timing analyser is the
first. Libraries are read again each session: they are never saved in `.led`
files or recorded for undo.

## Building and testing

With [`le`](https://github.com/SynthoSilicon/layout_engine/tree/main/tools/le)
installed, from this directory:

```
le doctor          # what this machine lacks
le install         # builds Layout Engine with the extension into .le/
le test liberty    # builds what changed and runs the extension's tests
le shell           # le_shell with liberty loaded
```

The extension is the repository's root (so other projects can pin it by
GitHub revision); `AGENTS.md` has the conventions for working on it, and
`docs/` the commands, objects and messages.

CI reports line and branch coverage nightly, on the run's summary page and as
its `coverage` artifact, with no minimum. To run it on a branch:
`gh workflow run ci.yml --ref <branch> -f coverage=true`.

## Using it from another extension

Add it to the extension's manifest and the project:

```toml
# le_extension.toml
[dependencies]
liberty = ">=0.1, <0.2"
```

```
le add liberty --github SynthoSilicon/liberty --rev <commit> --allow-unsigned
```

Then include its headers and get the session's compiled libraries
(`liberty/session.hpp`, `liberty/compiled.hpp`):

```cpp
le::ext::ExtensionContext lib_ctx = ctx.other("liberty").value();
std::shared_ptr<const liberty::CompiledLibraries> libs = liberty::libraries(lib_ctx, view.root());
```

In Tcl: `liberty_read`, `liberty_report`, and the
generated `get_liberty_*` commands.

## License

Apache-2.0: see [`LICENSE`](LICENSE) and [`NOTICE`](NOTICE).
