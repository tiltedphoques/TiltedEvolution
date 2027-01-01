#pragma once

#include <Structs/GameId.h>
#include <TiltedCore/Buffer.hpp>
#include <TiltedCore/Stl.hpp>

struct TradeOfferItem
{
    GameId BaseId{};
    int32_t Count{1};
    TiltedPhoques::String Name{};
    TiltedPhoques::String Category{};

    void Serialize(TiltedPhoques::Buffer::Writer& aWriter) const noexcept;
    void Deserialize(TiltedPhoques::Buffer::Reader& aReader) noexcept;

    bool operator==(const TradeOfferItem& acRhs) const noexcept
    {
        return BaseId == acRhs.BaseId && Count == acRhs.Count && Name == acRhs.Name && Category == acRhs.Category;
    }
};
