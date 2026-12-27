#include "crkwshout/ConnectionFactory.h"

#include "crkwshout/ShoutConnection.h"
#include "crkwshout/WebConnection.h"

namespace crkwshout {

std::unique_ptr<IConnection> createConnection(const Settings& settings)
{
    if (settings.protocol == Protocol::Web) return std::make_unique<WebConnection>();
    return std::make_unique<ShoutConnection>();
}

} // namespace crkwshout
