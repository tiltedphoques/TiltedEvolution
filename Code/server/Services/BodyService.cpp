#include <Services/BodyService.h>

#include <Components.h>
#include <GameServer.h>
#include <World.h>

#include <Messages/NotifyBodyShape.h>
#include <Messages/NotifyNpcBodyShape.h>
#include <Messages/RequestBodyShape.h>
#include <Messages/RequestNpcBodyShape.h>

BodyService::BodyService(World& aWorld, entt::dispatcher& aDispatcher) noexcept
    : m_world(aWorld)
{
    m_bodyShapeConnection = aDispatcher.sink<PacketEvent<RequestBodyShape>>().connect<&BodyService::OnBodyShapeRequest>(this);
    m_npcBodyShapeConnection = aDispatcher.sink<PacketEvent<RequestNpcBodyShape>>().connect<&BodyService::OnNpcBodyShapeRequest>(this);
}

void BodyService::OnBodyShapeRequest(const PacketEvent<RequestBodyShape>& acMessage) const noexcept
{
    const auto character = acMessage.pPlayer->GetCharacter();
    if (!character || !m_world.valid(*character))
        return;

    NotifyBodyShape notify{};
    notify.PlayerId = acMessage.pPlayer->GetId();
    notify.Shape = acMessage.Packet.Shape;
    notify.Height = acMessage.Packet.Height;

    GameServer::Get()->SendToPlayersInRange(notify, *character, acMessage.GetSender());
}

void BodyService::OnNpcBodyShapeRequest(const PacketEvent<RequestNpcBodyShape>& acMessage) const noexcept
{
    const auto& message = acMessage.Packet;

    const auto view = m_world.view<CharacterComponent, OwnerComponent>();
    const auto it = view.find(static_cast<entt::entity>(message.ServerId));
    if (it == view.end() || view.get<CharacterComponent>(*it).IsPlayer())
        return;

    // Only the current owner decides, so two clients can't keep overwriting each other
    if (!view.get<OwnerComponent>(*it).IsCurrentOwner(acMessage.pPlayer, message.OwnershipEpoch))
        return;

    NotifyNpcBodyShape notify{};
    notify.ServerId = message.ServerId;
    notify.Shape = message.Shape;

    GameServer::Get()->SendToPlayersInRange(notify, *it, acMessage.GetSender());
}
