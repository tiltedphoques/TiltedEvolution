#pragma once

#include <Events/PacketEvent.h>

struct World;
struct RequestBodyShape;
struct RequestNpcBodyShape;

/**
 * @brief Relays the body sliders of players and NPCs.
 */
struct BodyService
{
    BodyService(World& aWorld, entt::dispatcher& aDispatcher) noexcept;
    ~BodyService() noexcept = default;

    TP_NOCOPYMOVE(BodyService);

private:
    void OnBodyShapeRequest(const PacketEvent<RequestBodyShape>& acMessage) const noexcept;
    void OnNpcBodyShapeRequest(const PacketEvent<RequestNpcBodyShape>& acMessage) const noexcept;

    World& m_world;

    entt::scoped_connection m_bodyShapeConnection;
    entt::scoped_connection m_npcBodyShapeConnection;
};
