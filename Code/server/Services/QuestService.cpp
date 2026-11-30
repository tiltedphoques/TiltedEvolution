#include <GameServer.h>
#include <Components.h>

#include <World.h>
#include <Services/QuestService.h>

#include <Messages/RequestQuestUpdate.h>
#include <Messages/NotifyQuestUpdate.h>

#include <Setting.h>
namespace
{
Console::Setting bEnableMiscQuestSync{"Gameplay:bEnableMiscQuestSync", "(Experimental) Syncs miscellaneous quests when possible", false};
Console::Setting bProtagonistMode{"Gameplay:bProtagonistMode", "(Experimental) Only the party leader (the protagonist) can progress quests. Quest updates from guest party members are ignored.", false};

}

bool QuestService::IsProtagonistModeEnabled() noexcept
{
    return bProtagonistMode;
}

QuestService::QuestService(World& aWorld, entt::dispatcher& aDispatcher)
    : m_world(aWorld)
{
    m_questUpdateConnection = aDispatcher.sink<PacketEvent<RequestQuestUpdate>>().connect<&QuestService::OnQuestChanges>(this);
}

uint32_t QuestService::GetQuestInstance(const GameId& aQuestId) const noexcept
{
    const auto it = m_questRuns.find({aQuestId.ModId, aQuestId.BaseId});
    if (it == m_questRuns.end())
        return 1u;
    return it->second.Running ? it->second.Instance : it->second.Instance + 1u;
}

void QuestService::OnQuestChanges(const PacketEvent<RequestQuestUpdate>& acMessage) noexcept
{
    const auto& message = acMessage.Packet;

    auto* pPlayer = acMessage.pPlayer;

    // Protagonist mode: a guest in a party cannot advance the story on their own. The update is dropped before it
    // touches the quest log or reaches the party; the leader's updates flow as usual. A player outside any party
    // is unaffected, and the default (off) leaves behaviour unchanged.
    if (bProtagonistMode && m_world.GetPartyService().IsPlayerInParty(pPlayer) && !m_world.GetPartyService().IsPlayerLeader(pPlayer))
    {
        spdlog::info("Protagonist mode: ignored quest update from guest player {}, quest: {:X} status: {} stage: {}", pPlayer->GetId(), message.Id.LogFormat(), message.Status, message.Stage);
        return;
    }

    // Quest execution instance: a start while the quest was not running opens a new run; a stop closes it.
    if (message.Status == RequestQuestUpdate::Started)
    {
        auto& run = m_questRuns[{message.Id.ModId, message.Id.BaseId}];
        if (!run.Running)
        {
            ++run.Instance;
            run.Running = true;
        }
    }
    else if (message.Status == RequestQuestUpdate::Stopped)
        m_questRuns[{message.Id.ModId, message.Id.BaseId}].Running = false;

    auto& questComponent = pPlayer->GetQuestLogComponent();
    auto& entries = questComponent.QuestContent.Entries;

    auto questIt = std::find_if(entries.begin(), entries.end(), [&message](const auto& e) { return e.Id == message.Id; });

    NotifyQuestUpdate notify{};
    notify.Id = message.Id;
    notify.Stage = message.Stage;
    notify.Status = message.Status;
    notify.ClientQuestType = message.ClientQuestType;

    if (notify.ClientQuestType == 0 ||  notify.ClientQuestType == 6) // Types None or Miscellaneous. Hard-coded to avoid client header file.
    {
        if (!bEnableMiscQuestSync)
            return;
        spdlog::debug("{}: syncing type none/misc quest to party, gameId {:X} questStage {} questStatus {} questType {}",
                     __FUNCTION__, notify.Id.LogFormat(), notify.Stage, notify.Status, notify.ClientQuestType);
    }

    if (message.Status == RequestQuestUpdate::Started || message.Status == RequestQuestUpdate::StageUpdate)
    {
        // in order to prevent bugs when a quest is in progress
        // and being updated we add it as a new quest record to
        // maintain a proper remote questlog state.
        if (questIt == entries.end())
        {
            auto& newQuest = entries.emplace_back();
            newQuest.Id = message.Id;
            newQuest.Stage = message.Stage;

            if (message.Status == RequestQuestUpdate::Started)
            {
                spdlog::debug("Started quest: {:X} stage: {}", message.Id.LogFormat(), message.Stage);

                notify.Status = NotifyQuestUpdate::Started;
            }
            else
            {
                notify.Status = NotifyQuestUpdate::StageUpdate;
            }
        }
        else
        {
            spdlog::debug("Updated quest: {:X}, stage: {}", message.Id.LogFormat(), message.Stage);

            auto& record = *questIt;
            record.Id = message.Id;
            record.Stage = message.Stage;

            notify.Status = NotifyQuestUpdate::StageUpdate;
        }
    }
    else if (message.Status == RequestQuestUpdate::Stopped)
    {
        spdlog::debug("Stopped quest: {:X}, stage: {}", message.Id.LogFormat(), message.Stage);

        if (questIt != entries.end())
            entries.erase(questIt);
        else
            spdlog::warn("Unable to delete quest object {:X}", message.Id.LogFormat());

        notify.Status = NotifyQuestUpdate::Stopped;
    }

    const auto& partyComponent = acMessage.pPlayer->GetParty();
    PartyService::Party* pParty = m_world.GetPartyService().GetPlayerParty(pPlayer);
    if (!pParty)
        return;

    // Party members' scripts often reach the same stage on their own, only relay it once
    if (message.Status == RequestQuestUpdate::StageUpdate)
    {
        if (!pParty->QuestStages[message.Id].insert(message.Stage).second)
        {
            spdlog::debug("Dropped duplicate quest stage from player {}, quest: {:X}, stage: {}", pPlayer->GetId(), message.Id.LogFormat(), message.Stage);
            return;
        }
    }
    else
    {
        // A started quest has run none of its stages yet, a stopped one may run them again when restarted
        pParty->QuestStages.erase(message.Id);
    }

    GameServer::Get()->SendToParty(notify, partyComponent, acMessage.GetSender());
}
