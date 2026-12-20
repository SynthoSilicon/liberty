#pragma once
// The library store: building Liberty files in parallel and
// loading them into the session in file order, replacing libraries of the
// same name.

#include "liberty/builder.hpp"
#include "liberty/util/error.hpp"

#include <le/extension.hpp>

#include <expected>
#include <string>
#include <vector>

namespace liberty
{
    /// @brief Builds each of `paths` in parallel (oneTBB, so Layout Engine's
    /// max_concurrency caps it), one task per file. The results are in file
    /// order and the same for any thread count: each file is built by
    /// itself, touching no session.
    std::vector<Result<BuildResult>> build_files(const std::vector<std::string> &paths, const BuildOptions &options = {});

    struct LoadResult
    {
        /// @brief The libraries made, in file order.
        std::vector<le::LibertyLibraryId> libraries;
        /// @brief The names of those that replaced a loaded library.
        std::vector<std::string> replaced;
    };

    /// @brief Loads built files into the session. First checks them all:
    /// every file's errors, a file with no library group (LIB-012) and a
    /// library name given twice (LIB-011) are returned together and
    /// nothing changes. Then deletes each loaded library of the same name as
    /// a new one and creates the new ones in file order.
    std::expected<LoadResult, std::vector<Error>> load_libraries(le::ext::WriteView &view, std::vector<Result<BuildResult>> builds,
                                                                 const std::vector<std::string> &paths);
}
