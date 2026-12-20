#pragma once
// The extension's error value: returned in std::expected, never thrown.

#include <expected>
#include <string>
#include <utility>

namespace liberty
{
    struct Error
    {
        /// @brief The message id (`LIB-012`).
        std::string id;
        std::string text;
    };

    template <class T>
    using Result = std::expected<T, Error>;

    /// @brief `return fail("LIB-001", "...")` from a function returning Result<T>.
    inline std::unexpected<Error> fail(std::string id, std::string text)
    {
        return std::unexpected(Error{std::move(id), std::move(text)});
    }
}
