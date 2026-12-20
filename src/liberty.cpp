// The liberty extension: Liberty libraries read into session-only database
// classes, compiled once per change for every extension that reads them.

#include "liberty/session.hpp"

#include <le/extension.hpp>

static_assert(LE_EXTENSION_API_VERSION == 1, "liberty targets extension API v1");

namespace
{
    void on_mutation(le::ext::ExtensionContext &ctx, const le::ext::MutationEvent &event) { liberty::note_changes(ctx, event); }
}

void le_ext_liberty_register(le::ext::Registry &registry)
{
    registry.add_mutation_listener(&on_mutation);
}
