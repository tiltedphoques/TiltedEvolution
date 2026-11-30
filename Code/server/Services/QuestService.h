#pragma once

#include <Events/PacketEvent.h>
#include <Structs/GameId.h>

struct World;
struct UpdateEvent;
struct RequestQuestUpdate;

/**
 * @brief Dispatch quest sync messages.
 *
 * This service is currently not in use.
 */
class QuestService
{
public:
    static bool IsProtagonistModeEnabled() noexcept;

    /**
     * @brief Quest execution instance used by the quest entity registry. A new instance opens only on a genuine new
     * run (a start while the quest was not running), so duplicate starts from several clients do not split one run.
     * Before the first start the pending instance (current + 1) is returned, because quest-created actors can be
     * registered before the start message reaches the server.
     */
    uint32_t GetQuestInstance(const GameId& aQuestId) const noexcept;
    QuestService(World& aWorld, entt::dispatcher& aDispatcher);

private:
    void OnQuestChanges(const PacketEvent<RequestQuestUpdate>& aChanges) noexcept;

    World& m_world;
    struct QuestRun
    {
        uint32_t Instance{0};
        bool Running{false};
    };
    std::map<std::pair<uint32_t, uint32_t>, QuestRun> m_questRuns;

    entt::scoped_connection m_questUpdateConnection;
    entt::scoped_connection m_updateConnection;
    entt::scoped_connection m_joinConnection;
};
