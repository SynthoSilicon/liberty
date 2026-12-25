#pragma once
// The session's compiled libraries, shared by every extension that reads
// them: compiled once per change, reached through liberty's context.

#include "liberty/compiled.hpp"

#include <le/extension.hpp>

#include <memory>

namespace liberty
{
    /// @brief Whether a change-log entry's class is one of the library classes.
    bool is_library_class(le::ChangeKlass klass);

    /// @brief The loaded libraries, compiled: recompiled from `root` only when
    /// a library object changed since the last call (the extension's mutation
    /// listener tracks it), reusing each unchanged library. `ctx` is liberty's
    /// context for the session: `ExtensionContext(handle, "liberty")`, or
    /// `ctx.other("liberty")` from a dependent. Call it with a view open, one
    /// from an `ExtensionContext`: opening that has the listener told of every
    /// edit so far, even in the middle of a typed line. The result stays valid
    /// after the view closes. Thread-safe.
    std::shared_ptr<const CompiledLibraries> libraries(le::ext::ExtensionContext &ctx, const le::Root &root);

    /// @brief Records a change for libraries(); the extension's mutation
    /// listener calls it.
    void note_changes(le::ext::ExtensionContext &ctx, const le::ext::MutationEvent &event);
}
