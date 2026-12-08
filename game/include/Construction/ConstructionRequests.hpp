#pragma once

#include <Canis/NetworkRequest.hpp>

namespace ConstructionRequests
{
    inline constexpr Canis::NetworkRequest<int> select{"building"};
    inline constexpr Canis::NetworkRequest<int> scroll{"scroll"};
    inline constexpr Canis::NetworkRequest<int> rotate{"rotate"};
    inline constexpr Canis::NetworkRequest<Canis::EmptyNetworkRequest> place{"place"};
}
