#pragma once

#include <Canis/Components.hpp>

#include <string>

namespace SuperPupUtilities
{
    class I_Pickup
    {
    public:
        virtual ~I_Pickup() = default;
        virtual std::string GetPickupName() const = 0;
        virtual bool Collect(Canis::Entity& _collector) = 0;
    };
}
