#include "liberty/store.hpp"

#include <oneapi/tbb/blocked_range.h>
#include <oneapi/tbb/parallel_for.h>

#include <format>
#include <set>

namespace liberty
{
    std::vector<Result<BuildResult>> build_files(const std::vector<std::string> &paths, const BuildOptions &options)
    {
        std::vector<Result<BuildResult>> results(paths.size(), fail("LIB-003", "not built"));
        oneapi::tbb::parallel_for(oneapi::tbb::blocked_range<std::size_t>(0, paths.size(), 1),
                                  [&](const oneapi::tbb::blocked_range<std::size_t> &range)
                                  {
                                      for (std::size_t i = range.begin(); i < range.end(); ++i)
                                          results[i] = build_file(paths[i], options);
                                  });
        return results;
    }

    std::expected<LoadResult, std::vector<Error>> load_libraries(le::ext::WriteView &view, std::vector<Result<BuildResult>> builds,
                                                                 const std::vector<std::string> &paths)
    {
        std::vector<Error> errors;
        std::set<std::string> names;
        for (std::size_t i = 0; i < builds.size(); ++i)
        {
            if (!builds[i])
            {
                errors.push_back(builds[i].error());
                continue;
            }
            const BuildResult &built = *builds[i];
            errors.insert(errors.end(), built.errors.begin(), built.errors.end());
            if (built.libraries.empty())
                errors.push_back(Error{"LIB-012", std::format("{}: has no library group", i < paths.size() ? paths[i] : "")});
            for (const LibraryBuild &library : built.libraries)
                if (!names.insert(library.data.name).second)
                    errors.push_back(Error{"LIB-011", std::format("library {} is read twice", library.data.name)});
        }
        if (!errors.empty())
            return std::unexpected(std::move(errors));

        LoadResult result;
        const le::Root &root = view.root();
        std::vector<std::string> in_order;
        for (const auto &built : builds)
            for (const LibraryBuild &library : built->libraries)
                in_order.push_back(library.data.name);
        for (const std::string &name : in_order)
        {
            const le::LibertyLibraryId old = root.get_liberty_library_by_name(name);
            if (!root.get_liberty_library(old))
                continue;
            if (!view.delete_liberty_library(old))
                return std::unexpected(std::vector<Error>{{"LIB-013", std::format("library {} couldn't be deleted", name)}});
            result.replaced.push_back(name);
        }
        for (auto &built : builds)
            for (LibraryBuild &library : built->libraries)
            {
                auto id = create_library(view, std::move(library));
                if (!id)
                {
                    // Libraries aren't undoable: remove those this call made.
                    for (le::LibertyLibraryId made : result.libraries)
                        (void)view.delete_liberty_library(made);
                    return std::unexpected(std::vector<Error>{id.error()});
                }
                result.libraries.push_back(*id);
            }
        return result;
    }
}
