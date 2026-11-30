// STAB-032 / protocol v3: ownership epochs on DrawWeaponRequest and RequestActionEvents are optional trailing fields.
// A peer without them decodes as epoch 0 ("not provided"); the server then only checks the owner.
#include <TiltedCore/Stl.hpp>
#include <TiltedCore/Allocator.hpp>
#include <TiltedCore/Buffer.hpp>
#include <TiltedCore/ViewBuffer.hpp>
#include <TiltedCore/Serialization.hpp>

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

#include <catch2/catch.hpp>

#include <Messages/ClientMessageFactory.h>
#include <Messages/DrawWeaponRequest.h>
#include <Messages/RequestActionEvents.h>
#include <Protocol.h>

using namespace TiltedPhoques;

namespace
{
template <typename T> UniquePtr<T> Decode(const Buffer& aBuffer, size_t aBytes)
{
    ViewBuffer packet(const_cast<uint8_t*>(aBuffer.GetData()), aBytes);
    Buffer::Reader reader(&packet);
    const ClientMessageFactory factory;
    auto decoded = factory.Extract(reader);
    if (!decoded)
        return nullptr;
    return CastUnique<T>(std::move(decoded));
}
} // namespace

TEST_CASE("protocol v3 advertises the ownership epoch capability", "[protocol.epoch]")
{
    CHECK(kProtocolVersion >= 3);
    CHECK((kProtocolCapabilities & kCapOwnershipEpochEvents) != 0);
    CHECK((kProtocolCapabilities & kCapServerShutdownNotice) != 0);
}

TEST_CASE("DrawWeaponRequest carries the ownership epoch and tolerates its absence", "[protocol.epoch]")
{
    DrawWeaponRequest request;
    request.Id = 0x300046;
    request.IsWeaponDrawn = true;
    request.OwnershipEpoch = 5;

    Buffer buffer(256);
    Buffer::Writer writer(&buffer);
    request.Serialize(writer);
    const size_t bytes = (writer.GetBitPosition() + 7) / 8;

    SECTION("current format round-trips every field")
    {
        auto decoded = Decode<DrawWeaponRequest>(buffer, bytes);
        REQUIRE(decoded);
        CHECK(decoded->Id == 0x300046);
        CHECK(decoded->IsWeaponDrawn);
        CHECK(decoded->OwnershipEpoch == 5);
    }

    SECTION("legacy format (no trailing epoch) decodes as epoch 0")
    {
        auto decoded = Decode<DrawWeaponRequest>(buffer, bytes - 1);
        REQUIRE(decoded);
        CHECK(decoded->Id == 0x300046);
        CHECK(decoded->IsWeaponDrawn);
        CHECK(decoded->OwnershipEpoch == 0);
        CHECK_FALSE(decoded->HasOwnershipEpoch); // absent, not a numeric zero
    }

    SECTION("a numeric zero epoch is distinct from an absent one")
    {
        DrawWeaponRequest zero = request;
        zero.OwnershipEpoch = 0;
        Buffer b0(256);
        Buffer::Writer w0(&b0);
        zero.Serialize(w0);
        auto decoded = Decode<DrawWeaponRequest>(b0, (w0.GetBitPosition() + 7) / 8);
        REQUIRE(decoded);
        CHECK(decoded->HasOwnershipEpoch);
        CHECK(decoded->OwnershipEpoch == 0);
    }

    SECTION("a sender that omits the field encodes shorter and decodes as absent")
    {
        DrawWeaponRequest omitted = request;
        omitted.HasOwnershipEpoch = false;
        Buffer b0(256);
        Buffer::Writer w0(&b0);
        omitted.Serialize(w0);
        const size_t omittedBytes = (w0.GetBitPosition() + 7) / 8;
        CHECK(omittedBytes < bytes);
        auto decoded = Decode<DrawWeaponRequest>(b0, omittedBytes);
        REQUIRE(decoded);
        CHECK_FALSE(decoded->HasOwnershipEpoch);
    }

    SECTION("a duplicated message decodes to an identical message")
    {
        auto first = Decode<DrawWeaponRequest>(buffer, bytes);
        auto second = Decode<DrawWeaponRequest>(buffer, bytes);
        REQUIRE(first);
        REQUIRE(second);
        CHECK(*first == *second);
    }

    SECTION("a stale epoch is distinguishable from the current one")
    {
        DrawWeaponRequest stale = request;
        stale.OwnershipEpoch = 4;
        CHECK_FALSE(stale == request);
    }
}

TEST_CASE("RequestActionEvents carries per-actor ownership epochs and tolerates their absence", "[protocol.epoch]")
{
    RequestActionEvents request;
    request.Actions[5] = {};
    request.OwnershipEpochs[5] = 3;

    Buffer buffer(512);
    Buffer::Writer writer(&buffer);
    request.Serialize(writer);
    const size_t bytes = (writer.GetBitPosition() + 7) / 8;

    SECTION("current format round-trips the epochs")
    {
        auto decoded = Decode<RequestActionEvents>(buffer, bytes);
        REQUIRE(decoded);
        REQUIRE(decoded->OwnershipEpochs.count(5) == 1);
        CHECK(decoded->OwnershipEpochs.at(5) == 3);
        CHECK(decoded->Actions.count(5) == 1);
    }

    SECTION("legacy format (no trailing section) decodes with no epochs")
    {
        // The trailing section is: count (1 byte) + server id (1 byte) + epoch (1 byte).
        auto decoded = Decode<RequestActionEvents>(buffer, bytes - 3);
        REQUIRE(decoded);
        CHECK(decoded->Actions.count(5) == 1);
        CHECK(decoded->OwnershipEpochs.empty());
        CHECK_FALSE(decoded->HasOwnershipEpochs);
    }

    SECTION("two actors keep independent epochs")
    {
        RequestActionEvents two;
        two.Actions[5] = {};
        two.Actions[9] = {};
        two.OwnershipEpochs[5] = 3;
        two.OwnershipEpochs[9] = 7;

        Buffer b2(512);
        Buffer::Writer w2(&b2);
        two.Serialize(w2);
        auto decoded = Decode<RequestActionEvents>(b2, (w2.GetBitPosition() + 7) / 8);
        REQUIRE(decoded);
        CHECK(decoded->OwnershipEpochs.at(5) == 3);
        CHECK(decoded->OwnershipEpochs.at(9) == 7);
    }
}

TEST_CASE("truncated epoch fields fail closed", "[protocol.epoch]")
{
    // EVB-NET-01 N2 (generic truncation acceptance) cannot be detected from outside the TiltedCore reader, which has no
    // failure flag. These checks pin that the NEW epoch fields never turn a truncated message into a valid epoch.
    SECTION("DrawWeaponRequest cut inside the epoch decodes as absent, which a v3 server rejects")
    {
        DrawWeaponRequest request;
        request.Id = 0x300046;
        request.IsWeaponDrawn = true;
        request.OwnershipEpoch = 9;
        Buffer buffer(256);
        Buffer::Writer writer(&buffer);
        request.Serialize(writer);
        const size_t bytes = (writer.GetBitPosition() + 7) / 8;
        auto decoded = Decode<DrawWeaponRequest>(buffer, bytes - 1);
        REQUIRE(decoded);
        CHECK_FALSE(decoded->HasOwnershipEpoch);
        CHECK(decoded->OwnershipEpoch != 9);
    }

    SECTION("RequestActionEvents cut inside the epoch section never yields the original epoch")
    {
        RequestActionEvents request;
        request.Actions[5] = {};
        request.OwnershipEpochs[5] = 3;
        Buffer buffer(512);
        Buffer::Writer writer(&buffer);
        request.Serialize(writer);
        const size_t bytes = (writer.GetBitPosition() + 7) / 8;
        for (size_t cut = 1; cut <= 2; ++cut) // drop the epoch, then the server id too
        {
            auto decoded = Decode<RequestActionEvents>(buffer, bytes - cut);
            if (!decoded)
                continue; // rejected outright is also fine
            const auto it = decoded->OwnershipEpochs.find(5);
            const bool usableEpoch = it != decoded->OwnershipEpochs.end() && it->second == 3;
            CHECK_FALSE(usableEpoch);
        }
    }
}
