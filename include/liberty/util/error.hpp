#pragma once
// The extension's error value: returned in std::expected, never thrown. It is
// Layout Engine's, whose parser returns it too.

#include <le/liberty.hpp>

namespace liberty
{
    using le::liberty::Error;
    using le::liberty::fail;
    using le::liberty::Result;
}
