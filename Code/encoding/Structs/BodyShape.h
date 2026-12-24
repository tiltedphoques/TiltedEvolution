#pragma once

#include <TiltedCore/Buffer.hpp>

#include <array>

/**
 * @brief The body sliders of one actor.
 *
 * Only the client knows which slider each value belongs to. Schema identifies that list, so clients with another list ignore the values.
 */
struct BodyShape
{
    BodyShape() = default;
    ~BodyShape() = default;

    bool operator==(const BodyShape& acRhs) const noexcept = default;
    bool operator!=(const BodyShape& acRhs) const noexcept = default;

    void Serialize(TiltedPhoques::Buffer::Writer& aWriter) const noexcept;
    void Deserialize(TiltedPhoques::Buffer::Reader& aReader) noexcept;

    uint32_t Schema{};
    std::array<int16_t, 238> Values{};
};
