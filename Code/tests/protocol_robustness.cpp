// EVB-NET-01 / ADR-0012: offline robustness checks of the real ClientMessageFactory. No game, no network.
#include <TiltedCore/Stl.hpp>
#include <TiltedCore/Allocator.hpp>
#include <TiltedCore/Buffer.hpp>
#include <TiltedCore/ViewBuffer.hpp>
#include <TiltedCore/Serialization.hpp>

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

#include <catch2/catch.hpp>

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <type_traits>

#include <Messages/ClientMessageFactory.h>
#include <Messages/ServerMessageFactory.h>
#include <Messages/ActivateRequest.h>
#include <ReadCount.h>
#include <Protocol.h>

using namespace TiltedPhoques;

namespace
{
uint64_t EnvNumber(const char* aName, uint64_t aDefault)
{
    const char* value = std::getenv(aName);
    return value ? std::strtoull(value, nullptr, 0) : aDefault;
}

template <class Factory, uint8_t OpcodeMax>
void FuzzFactory(const char* aLabel)
{
    // Seeded so a failure is reproducible: EVB_FUZZ_SEED / EVB_FUZZ_ROUNDS widen the campaign.
    std::mt19937_64 rng(EnvNumber("EVB_FUZZ_SEED", 0xE7B0u));
    const uint64_t rounds = EnvNumber("EVB_FUZZ_ROUNDS", 400);
    const Factory factory;
    uint64_t parsed = 0, rejected = 0;

    for (uint64_t round = 0; round < rounds; ++round)
    {
        for (uint8_t opcode = 0; opcode < OpcodeMax; ++opcode)
        {
            const size_t payload = rng() % 193;
            Vector<uint8_t> bytes(1 + payload);
            bytes[0] = opcode;
            for (size_t i = 1; i < bytes.size(); ++i)
                bytes[i] = static_cast<uint8_t>(rng());

            if (std::getenv("EVB_FUZZ_TRACE"))
            {
                std::fprintf(stderr, "%s op=%u len=%zu round=%llu:", aLabel, opcode, bytes.size(), static_cast<unsigned long long>(round));
                for (auto b : bytes)
                    std::fprintf(stderr, "%02x", b);
                std::fputc('\n', stderr);
                std::fflush(stderr);
            }
            ViewBuffer view(bytes.data(), bytes.size());
            Buffer::Reader reader(&view);
            auto message = factory.Extract(reader);
            (message ? parsed : rejected)++;
        }
    }
    // Reaching this line means no crash, no hang and no unbounded allocation.
    INFO(aLabel << " parsed=" << parsed << " rejected=" << rejected);
    REQUIRE(parsed + rejected == rounds * OpcodeMax);
}
} // namespace

TEST_CASE("Client factory survives random packets", "[protocol.robustness]")
{
    FuzzFactory<ClientMessageFactory, kClientOpcodeMax>("client");
}

TEST_CASE("Server factory survives random packets", "[protocol.robustness]")
{
    FuzzFactory<ServerMessageFactory, kServerOpcodeMax>("server");
}

TEST_CASE("Truncated packet is rejected", "[protocol.robustness][!mayfail]")
{
    // EVB-NET-01 N2: DeserializeRaw ignores ReadBits results, so a short packet is accepted with zeroed fields.
    // This test states the desired behaviour and is allowed to fail until ADR-0012 validation exists.
    ActivateRequest request;
    request.Id = GameId(0x100, 0x2000);
    request.CellId = GameId(0x100, 0x3000);
    request.ActivatorId = 0x1234;
    request.PreActivationOpenState = 3;

    Buffer full(256);
    Buffer::Writer writer(&full);
    request.Serialize(writer);
    const size_t total = writer.GetBytePosition() + (writer.GetBitPosition() % 8 ? 1 : 0);
    REQUIRE(total > 2);

    const ClientMessageFactory factory;
    size_t acceptedTruncations = 0;
    for (size_t cut = 1; cut < total; ++cut)
    {
        ViewBuffer view(const_cast<uint8_t*>(full.GetData()), cut);
        Buffer::Reader reader(&view);
        if (factory.Extract(reader))
            ++acceptedTruncations;
    }
    INFO("accepted " << acceptedTruncations << " of " << total - 1 << " truncations");
    REQUIRE(acceptedTruncations == 0);
}

TEST_CASE("Bounded string reader matches the library wire format", "[protocol.robustness]")
{
    for (const char* text : {"", "a", "Hello", "a longer string with spaces and 123"})
    for (const size_t prefixBits : {0u, 1u, 3u, 7u}) // the string may start at any bit offset
    {
        Buffer buff(256);
        Buffer::Writer writer(&buff);
        if (prefixBits)
            writer.WriteBits(0x55, prefixBits);
        Serialization::WriteString(writer, String(text));
        Serialization::WriteVarInt(writer, 0x1234); // sentinel after the string

        Buffer::Reader viaLibrary(&buff);
        uint64_t skip = 0;
        if (prefixBits)
            viaLibrary.ReadBits(skip, prefixBits);
        const String expected = Serialization::ReadString(viaLibrary);
        Buffer::Reader viaBounded(&buff);
        if (prefixBits)
            viaBounded.ReadBits(skip, prefixBits);
        const String actual = ReadBoundedString(viaBounded);

        INFO("text='" << text << "' lib='" << expected.c_str() << "' bounded='" << actual.c_str() << "'");
        REQUIRE(actual == expected);
        REQUIRE(viaBounded.GetBitPosition() == viaLibrary.GetBitPosition());
        REQUIRE(Serialization::ReadVarInt(viaBounded) == 0x1234);
    }
}

namespace
{
// Re-serializes messages the factory accepted (structurally valid by construction), then mutates the bytes with
// varint extremes, bit flips, truncation and duplication, and decodes again. Catches forged-count/length defects that
// pure random data rarely reaches because the opcode-specific prefix has to be valid first.
template <class Factory, class Message, uint8_t OpcodeMax>
void MutateFactory(const char* aLabel)
{
    std::mt19937_64 rng(EnvNumber("EVB_FUZZ_SEED", 0xE7B1u));
    const uint64_t rounds = EnvNumber("EVB_FUZZ_ROUNDS", 200);
    const Factory factory;
    static constexpr uint8_t kExtremes[] = {0x00, 0x01, 0x7F, 0x80, 0xFF, 0xFE, 0x0F, 0xF0};
    uint64_t seeds = 0, decoded = 0;

    for (uint64_t round = 0; round < rounds; ++round)
    {
        for (uint8_t opcode = 0; opcode < OpcodeMax; ++opcode)
        {
            Vector<uint8_t> bytes(1 + rng() % 96);
            bytes[0] = opcode;
            for (size_t i = 1; i < bytes.size(); ++i)
                bytes[i] = static_cast<uint8_t>(rng());

            ViewBuffer view(bytes.data(), bytes.size());
            Buffer::Reader reader(&view);
            auto message = factory.Extract(reader);
            if (!message)
                continue;

            Buffer out(2048);
            Buffer::Writer writer(&out);
            message->Serialize(writer);
            const size_t written = writer.GetBytePosition() + (writer.GetBitPosition() % 8 ? 1 : 0);
            if (written == 0 || written > out.GetSize())
                continue;
            ++seeds;

            for (int variant = 0; variant < 24; ++variant)
            {
                Vector<uint8_t> mutated(out.GetData(), out.GetData() + written);
                switch (rng() % 5)
                {
                case 0: // overwrite a run with varint extremes
                {
                    const size_t start = 1 + rng() % (mutated.size() > 1 ? mutated.size() - 1 : 1);
                    for (size_t i = start; i < mutated.size() && i < start + 1 + rng() % 6; ++i)
                        mutated[i] = kExtremes[rng() % sizeof(kExtremes)];
                    break;
                }
                case 1: // flip bits
                    for (int n = 0; n < 1 + static_cast<int>(rng() % 4); ++n)
                        mutated[1 + rng() % (mutated.size() > 1 ? mutated.size() - 1 : 1)] ^= static_cast<uint8_t>(1u << (rng() % 8));
                    break;
                case 2: // truncate
                    mutated.resize(1 + rng() % mutated.size());
                    break;
                case 3: // duplicate the tail
                    mutated.insert(mutated.end(), mutated.begin() + mutated.size() / 2, mutated.end());
                    break;
                default: // forge a 5-byte varint (~2^35) at a random offset
                {
                    const size_t at = 1 + rng() % (mutated.size() > 1 ? mutated.size() - 1 : 1);
                    for (size_t i = 0; i < 4 && at + i < mutated.size(); ++i)
                        mutated[at + i] = 0xFF;
                    if (at + 4 < mutated.size())
                        mutated[at + 4] = 0x7F;
                    break;
                }
                }

                if (std::getenv("EVB_FUZZ_TRACE"))
                {
                    std::fprintf(stderr, "%s-mut op=%u:", aLabel, opcode);
                    for (auto b : mutated)
                        std::fprintf(stderr, "%02x", b);
                    std::fputc('\n', stderr);
                    std::fflush(stderr);
                }
                ViewBuffer mview(mutated.data(), mutated.size());
                Buffer::Reader mreader(&mview);
                if (factory.Extract(mreader))
                    ++decoded;
            }
        }
    }
    INFO(aLabel << " seeds=" << seeds << " decoded=" << decoded);
    REQUIRE(seeds > 0);
}
} // namespace

TEST_CASE("Client factory survives mutated valid packets", "[protocol.robustness]")
{
    MutateFactory<ClientMessageFactory, ClientMessage, kClientOpcodeMax>("client");
}

TEST_CASE("Server factory survives mutated valid packets", "[protocol.robustness]")
{
    MutateFactory<ServerMessageFactory, ServerMessage, kServerOpcodeMax>("server");
}

TEST_CASE("Handshake carries protocol version and tolerates legacy peers", "[protocol.version]")
{
    AuthenticationRequest request;
    request.Token = "pw";
    request.Version = "abc123";
    request.Username = "tester";
    request.Level = 7;
    REQUIRE(request.ProtocolVersion == kProtocolVersion);

    Buffer full(512);
    Buffer::Writer writer(&full);
    request.Serialize(writer);
    const size_t total = writer.GetBytePosition() + (writer.GetBitPosition() % 8 ? 1 : 0);

    const ClientMessageFactory factory;

    SECTION("new format round-trips the version fields")
    {
        ViewBuffer view(const_cast<uint8_t*>(full.GetData()), total);
        Buffer::Reader reader(&view);
        auto decoded = CastUnique<AuthenticationRequest>(factory.Extract(reader));
        REQUIRE(decoded);
        CHECK(decoded->ProtocolVersion == kProtocolVersion);
        CHECK(decoded->Capabilities == kProtocolCapabilities);
        CHECK(decoded->Username == "tester");
        CHECK(decoded->Level == 7);
    }

    SECTION("legacy packet (the two trailing varints removed) decodes as protocol 0")
    {
        ViewBuffer view(const_cast<uint8_t*>(full.GetData()), total - 2);
        Buffer::Reader reader(&view);
        auto decoded = CastUnique<AuthenticationRequest>(factory.Extract(reader));
        REQUIRE(decoded);
        CHECK(decoded->ProtocolVersion == 0);
        CHECK(decoded->Capabilities == 0);
        CHECK(decoded->Username == "tester");
        CHECK(decoded->Version == "abc123");
        CHECK(decoded->Level == 7);
    }
}

TEST_CASE("NotifyServerShutdown round-trips and is gated by capability", "[protocol.shutdown]")
{
    NotifyServerShutdown notice;
    notice.GraceMs = 500;

    Buffer buff(64);
    Buffer::Writer writer(&buff);
    notice.Serialize(writer);

    Buffer::Reader reader(&buff);
    const ServerMessageFactory factory;
    auto decoded = factory.Extract(reader);
    REQUIRE(decoded);
    REQUIRE(decoded->GetOpcode() == kNotifyServerShutdown);
    CHECK(static_cast<NotifyServerShutdown*>(decoded.get())->GraceMs == 500);

    // The advertised bit is what lets a sender use the message; a legacy peer (capabilities 0) never gets it.
    CHECK((kProtocolCapabilities & kCapServerShutdownNotice) != 0);
    CHECK((uint64_t(0) & kProtocolCapabilities & kCapServerShutdownNotice) == 0);
}

TEST_CASE("Protagonist mode survives login and live settings changes", "[protocol.protagonist]")
{
    const ServerMessageFactory factory;
    const auto checkSettings = [&](auto& message)
    {
        for (bool enabled : {false, true})
        {
            message.Settings.ProtagonistMode = enabled;
            Buffer buffer(512);
            Buffer::Writer writer(&buffer);
            message.Serialize(writer);
            const size_t bytes = (writer.GetBitPosition() + 7) / 8;
            REQUIRE(bytes > 1);

            for (bool legacy : {false, true})
            {
                // Both predecessors end immediately before the one-byte mode field.
                ViewBuffer packet(const_cast<uint8_t*>(buffer.GetData()), bytes - (legacy ? 1 : 0));
                Buffer::Reader reader(&packet);
                auto decoded = factory.Extract(reader);
                REQUIRE(decoded);
                REQUIRE(decoded->GetOpcode() == message.GetOpcode());
                using MessageType = std::remove_reference_t<decltype(message)>;
                const auto& result = *static_cast<const MessageType*>(decoded.get());
                CHECK(result.Settings.ProtagonistMode == (enabled && !legacy));
                CHECK(result.Settings.Difficulty == 4);
                if constexpr (std::is_same_v<MessageType, AuthenticationResponse>)
                {
                    CHECK(result.PlayerId == 300);
                    CHECK(result.Capabilities == kProtocolCapabilities);
                }
            }
        }
    };

    AuthenticationResponse login;
    login.Type = AuthenticationResponse::ResponseType::kAccepted;
    login.PlayerId = 300;
    login.Settings.Difficulty = 4;
    checkSettings(login);

    NotifySettingsChange update;
    update.Settings.Difficulty = 4;
    checkSettings(update);
}
