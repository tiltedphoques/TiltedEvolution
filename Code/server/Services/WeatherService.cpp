#include <Services/WeatherService.h>

#include <Components.h>
#include <GameServer.h>
#include <World.h>

#include <Messages/RequestWeatherChange.h>
#include <Messages/NotifyWeatherChange.h>
#include <Messages/RequestCurrentWeather.h>

WeatherService::WeatherService(World& aWorld, entt::dispatcher& aDispatcher) noexcept
    : m_world(aWorld)
{
    m_weatherChangeConnection = aDispatcher.sink<PacketEvent<RequestWeatherChange>>().connect<&WeatherService::OnWeatherChange>(this);
    m_currentWeatherConnection = aDispatcher.sink<PacketEvent<RequestCurrentWeather>>().connect<&WeatherService::OnRequestCurrentWeather>(this);
}

void WeatherService::OnWeatherChange(const PacketEvent<RequestWeatherChange>& acMessage) noexcept
{
    if (acMessage.Packet.Id == GameId{})
        return;

    NotifyWeatherChange notify{};
    notify.Id = acMessage.Packet.Id;

    auto* pParty = m_world.GetPartyService().GetPlayerParty(acMessage.pPlayer);
    const bool cIsLeader = pParty && m_world.GetPartyService().IsPlayerLeader(acMessage.pPlayer);

    // Only allow the first player (empty global cache) or a party leader to update global weather.
    if (m_cachedGlobalWeather == GameId{} || cIsLeader)
        m_cachedGlobalWeather = notify.Id;

    if (!pParty)
    {
        // Outside a party, still keep loaded non-party players synced to the authoritative weather.
        for (Player* pPlayer : m_world.GetPlayerManager())
        {
            if (pPlayer != acMessage.pPlayer && pPlayer->GetCellComponent() && !m_world.GetPartyService().GetPlayerParty(pPlayer))
                pPlayer->Send(notify);
        }
        return;
    }

    if (!cIsLeader && pParty->CachedWeather != GameId{})
        return;

    pParty->CachedWeather = notify.Id;
    spdlog::info("[Weather] Party weather updated to {:X}:{:X} by '{}'; broadcasting to {} members", notify.Id.ModId, notify.Id.BaseId, acMessage.pPlayer->GetUsername().c_str(), pParty->Members.size());

    // Broadcast to all party members regardless of cell/range so everyone shares one sky.
    for (Player* pMember : pParty->Members)
    {
        if (pMember && pMember != acMessage.pPlayer)
            pMember->Send(notify);
    }
}

void WeatherService::OnRequestCurrentWeather(const PacketEvent<RequestCurrentWeather>& acMessage) const noexcept
{
    NotifyWeatherChange notify{};

    auto* pParty = m_world.GetPartyService().GetPlayerParty(acMessage.pPlayer);
    if (pParty && pParty->CachedWeather != GameId{})
        notify.Id = pParty->CachedWeather;
    else if (m_cachedGlobalWeather != GameId{})
        notify.Id = m_cachedGlobalWeather;
    else
    {
        spdlog::debug("[Weather] No cached weather yet for '{}'", acMessage.pPlayer->GetUsername().c_str());
        return;
    }

    spdlog::info("[Weather] Sending cached weather {:X}:{:X} to '{}'", notify.Id.ModId, notify.Id.BaseId, acMessage.pPlayer->GetUsername().c_str());
    acMessage.pPlayer->Send(notify);
}
