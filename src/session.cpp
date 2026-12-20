#include "liberty/session.hpp"

namespace liberty
{
    namespace
    {
        // data<T>() slot: the compiled libraries and what changed since.
        struct Cache
        {
            std::shared_ptr<const CompiledLibraries> compiled;
            bool dirty = true;
            // A library object was updated in place (not created or deleted):
            // no compiled library can be reused.
            bool updated = false;
        };
    }

    bool is_library_class(le::ChangeKlass klass)
    {
        using K = le::ChangeKlass;
        switch (klass)
        {
        case K::LibertyLibrary:
        case K::LibertyOperatingConditions:
        case K::LibertyWireLoad:
        case K::LibertyWireLoadSelection:
        case K::LibertyCell:
        case K::LibertyPin:
        case K::LibertyPinGroup:
        case K::LibertyPgPin:
        case K::LibertyArc:
        case K::LibertyTable:
        case K::LibertySequential:
        case K::LibertyMode:
        case K::LibertyOcvDerate:
        case K::LibertyCcsnStage:
        case K::LibertyVoltage:
            return true;
        default:
            return false;
        }
    }

    void note_changes(le::ext::ExtensionContext &ctx, const le::ext::MutationEvent &event)
    {
        bool library = event.everything, updated = event.everything;
        for (const le::ChangeLogEntry &change : event.changes)
            if (is_library_class(change.klass))
            {
                library = true;
                if (change.op == le::ChangeOp::UPDATE || change.op == le::ChangeOp::NOTE)
                    updated = true;
            }
        if (!library)
            return;
        ctx.with_data<Cache>(
            [&](Cache &cache)
            {
                cache.dirty = true;
                cache.updated = cache.updated || updated;
            });
    }

    std::shared_ptr<const CompiledLibraries> libraries(le::ext::ExtensionContext &ctx, const le::Root &root)
    {
        return ctx.with_data<Cache>(
            [&](Cache &cache)
            {
                if (cache.dirty || !cache.compiled)
                {
                    cache.compiled = CompiledLibraries::compile(root, cache.compiled.get(), cache.updated);
                    cache.dirty = false;
                    cache.updated = false;
                }
                return cache.compiled;
            });
    }
}
