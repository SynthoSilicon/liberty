// SWIG-facing C functions: reading and reporting libraries. Built into the
// le_tcl module only.

#include "liberty/report.hpp"
#include "liberty/store.hpp"
#include "liberty/util/tcl_list.hpp"
#include "liberty_tcl_common.hpp"

#include <algorithm>
#include <format>
#include <string>
#include <vector>

namespace
{
    std::string describe(const liberty::Error &error) { return "[" + error.id + "] " + error.text; }
}

int liberty_read_cmd(const char *files, const char *skip, int verbose)
{
    le::ext::ExtensionContext ctx = liberty::tcl::context();
    ctx.data<liberty::tcl::Buffers>().messages.clear();
    const auto paths = liberty::util::split_tcl_list(files);
    if (!paths)
        return liberty::tcl::error(ctx, "malformed list of files");
    const auto kinds = liberty::util::split_tcl_list(skip);
    if (!kinds)
        return liberty::tcl::error(ctx, "malformed -skip list");
    liberty::BuildOptions options;
    for (const std::string &kind : *kinds)
    {
        if (kind == "ccs")
            options.skip_ccs = true;
        else if (kind == "noise")
            options.skip_noise = true;
        else if (kind == "lvf")
            options.skip_lvf = true;
        else
            return liberty::tcl::error(ctx, std::format("-skip takes ccs, noise and lvf, not '{}'", kind));
    }

    // Every file is built first, in parallel, so a bad one creates nothing.
    auto builds = liberty::build_files(*paths, options);

    std::vector<std::string> tokens, messages;
    {
        le::ext::WriteView view = ctx.write(std::string("liberty_read ") + files);
        auto loaded = liberty::load_libraries(view, std::move(builds), *paths);
        if (!loaded)
        {
            view.fail();
            std::string errors;
            for (const liberty::Error &error : loaded.error())
                errors += (errors.empty() ? "" : "\n") + describe(error);
            return liberty::tcl::error(ctx, errors);
        }
        for (const std::string &name : loaded->replaced)
            messages.push_back(std::format("[LIB-017] Warning: library {} was loaded already; the one read now replaces it", name));
        const le::Root &root = view.root();
        for (le::LibertyLibraryId id : loaded->libraries)
        {
            tokens.push_back(view.format_token(le::ObjectId(id)));
            if (!verbose)
                continue;
            // -verbose: one line per attribute the extension doesn't model.
            const le::LibertyLibraryData *lib = root.get_liberty_library(id);
            std::vector<std::pair<std::string, int>> rows;
            for (std::size_t i = 0; i < lib->unsupported_attributes.size(); ++i)
                rows.emplace_back(lib->unsupported_attributes[i], i < lib->unsupported_counts.size() ? lib->unsupported_counts[i] : 0);
            std::ranges::sort(rows);
            for (const auto &[name, count] : rows)
                messages.push_back(std::format("[LIB-018] Info: library {}: {} isn't modelled ({} {})", lib->name, name, count,
                                               count == 1 ? "time" : "times"));
        }
    }
    std::string text;
    for (const std::string &line : messages)
        text += line + "\n";
    ctx.data<liberty::tcl::Buffers>().messages = std::move(text);
    liberty::tcl::result(ctx, liberty::util::join_tcl_list(tokens));
    return 0;
}

int liberty_report_cmd(const char *library, const char *cells, int unsupported)
{
    le::ext::ExtensionContext ctx = liberty::tcl::context();
    le::ext::ReadView view = ctx.read();
    auto id = view.resolve_token<le::LibertyLibraryId>(library);
    if (!id || !view.root().get_liberty_library(*id))
        return liberty::tcl::error(ctx, std::format("'{}' isn't a loaded library (liberty_library:NAME)", library));
    liberty::LibraryReportOptions options;
    options.cells = cells;
    options.unsupported = unsupported != 0;
    liberty::tcl::result(ctx, liberty::report_library(view.root(), *id, options));
    return 0;
}

const char *liberty_last_error_cmd()
{
    le::ext::ExtensionContext ctx = liberty::tcl::context();
    return ctx.data<liberty::tcl::Buffers>().last_error.c_str();
}

const char *liberty_last_result_cmd()
{
    le::ext::ExtensionContext ctx = liberty::tcl::context();
    return ctx.data<liberty::tcl::Buffers>().result.c_str();
}

const char *liberty_last_messages_cmd()
{
    le::ext::ExtensionContext ctx = liberty::tcl::context();
    return ctx.data<liberty::tcl::Buffers>().messages.c_str();
}
