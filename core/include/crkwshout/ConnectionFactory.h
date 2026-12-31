#pragma once

#include "crkwshout/IConnection.h"

#include <memory>

namespace crkwshout {

/// Creates the connection for the protocol of the settings.
std::unique_ptr<IConnection> createConnection(const Settings& settings);

} // namespace crkwshout
