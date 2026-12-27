#pragma once

#include "crkwshout/IHttpClient.h"

#include <memory>

namespace crkwshout {

/// Creates a client that uses the web library of the system and its certificates.
std::unique_ptr<IHttpClient> createHttpClient();

} // namespace crkwshout
