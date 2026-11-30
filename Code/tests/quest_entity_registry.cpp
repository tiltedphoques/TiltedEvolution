// QER pilot: the verified MQ104 alias table and the optional quest-provenance section of AssignCharacterRequest.
#include <TiltedCore/Stl.hpp>
#include <TiltedCore/Allocator.hpp>
#include <TiltedCore/Buffer.hpp>
#include <TiltedCore/ViewBuffer.hpp>
#include <TiltedCore/Serialization.hpp>

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

#include <catch2/catch.hpp>

#include <set>

#include <Messages/AssignCharacterRequest.h>
#include <Messages/ClientMessageFactory.h>
#include <QuestEntityRegistry.h>

using namespace TiltedPhoques;

TEST_CASE("QER pilot table only lists verified MQ104 actor aliases", "[qer]")
{
    std::set<uint32_t> ids;
    for (const auto& alias : QuestEntityRegistry::kPilotAliases)
    {
        CHECK(alias.QuestFormId == QuestEntityRegistry::kMq104QuestFormId);
        CHECK(alias.BaseNpcId != 0);
        CHECK(ids.insert(alias.AliasId).second); // alias ids are unique
    }

    // Soldier1/6 share a base and Soldier2/5 share another: the table must keep them as different aliases.
    const auto* soldier1 = QuestEntityRegistry::FindPilotAlias(QuestEntityRegistry::kMq104QuestFormId, 25);
    const auto* soldier6 = QuestEntityRegistry::FindPilotAlias(QuestEntityRegistry::kMq104QuestFormId, 44);
    REQUIRE(soldier1);
    REQUIRE(soldier6);
    CHECK(soldier1->BaseNpcId == soldier6->BaseNpcId);
    CHECK(soldier1->AliasId != soldier6->AliasId);

    // Persistent aliases (unique actors, the dragon), the item alias JarlWeapon and unknown ids are not canonicalised here.
    CHECK(QuestEntityRegistry::FindPilotAlias(QuestEntityRegistry::kMq104QuestFormId, 34) == nullptr);  // Irileth
    CHECK(QuestEntityRegistry::FindPilotAlias(QuestEntityRegistry::kMq104QuestFormId, 24) == nullptr);  // dragon
    CHECK(QuestEntityRegistry::FindPilotAlias(QuestEntityRegistry::kMq104QuestFormId, 59) == nullptr);  // JarlWeapon (item)
    CHECK(QuestEntityRegistry::FindPilotAlias(QuestEntityRegistry::kMq104QuestFormId, 999) == nullptr); // forged
    CHECK(QuestEntityRegistry::FindPilotAlias(0xDEAD, 25) == nullptr);                                  // other quest
    CHECK(QuestEntityRegistry::FindPilotAlias(GameId{3, QuestEntityRegistry::kMq104QuestFormId}, 25) == nullptr); // not Skyrim.esm
}

TEST_CASE("AssignCharacterRequest carries quest provenance and tolerates its absence", "[qer]")
{
    AssignCharacterRequest request;
    request.Cookie = 7;
    request.ReferenceId = GameId{0xFFFFFFFFu, 0xEF0};
    request.FormId = GameId{0, 0xA27CC};
    request.QuestId = GameId{0, QuestEntityRegistry::kMq104QuestFormId};
    request.QuestAliasId = 25;

    Buffer buffer(2048);
    Buffer::Writer writer(&buffer);
    request.Serialize(writer);
    const size_t bytes = (writer.GetBitPosition() + 7) / 8;

    const auto decode = [&](const Buffer& aBuffer, size_t aBytes)
    {
        ViewBuffer packet(const_cast<uint8_t*>(aBuffer.GetData()), aBytes);
        Buffer::Reader reader(&packet);
        const ClientMessageFactory factory;
        auto message = factory.Extract(reader);
        REQUIRE(message);
        return CastUnique<AssignCharacterRequest>(std::move(message));
    };

    SECTION("current format round-trips the provenance")
    {
        auto decoded = decode(buffer, bytes);
        CHECK(decoded->QuestId == request.QuestId);
        CHECK(decoded->QuestAliasId == 25);
        CHECK(decoded->ReferenceId == request.ReferenceId);
    }

    SECTION("a request without the section decodes as having no provenance")
    {
        AssignCharacterRequest plain = request;
        plain.QuestId = GameId{};
        plain.QuestAliasId = 0;
        Buffer plainBuffer(2048);
        Buffer::Writer plainWriter(&plainBuffer);
        plain.Serialize(plainWriter);
        const size_t plainBytes = (plainWriter.GetBitPosition() + 7) / 8;
        // Drop the whole optional section (empty GameId + alias varint) as an older client would never have sent it.
        auto decoded = decode(plainBuffer, plainBytes);
        CHECK(decoded->QuestId == GameId{});
        CHECK(decoded->QuestAliasId == 0);
    }
}
