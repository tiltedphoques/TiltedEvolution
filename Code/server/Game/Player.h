#pragma once

#include <deque>
#include <unordered_set>

struct ServerMessage;
struct Player
{
    Player(ConnectionId_t aConnectionId);
    ~Player() noexcept = default;

    Player(Player&&) noexcept;
    Player& operator=(Player&&) noexcept = default;

    Player(const Player&) = delete;
    Player& operator=(const Player&) = delete;

    [[nodiscard]] uint32_t GetId() const noexcept { return m_id; }
    [[nodiscard]] ConnectionId_t GetConnectionId() const noexcept { return m_connectionId; }
    [[nodiscard]] std::optional<entt::entity> GetCharacter() const noexcept { return m_character; }
    [[nodiscard]] PartyComponent& GetParty() noexcept { return m_party; }
    [[nodiscard]] const PartyComponent& GetParty() const noexcept { return m_party; }
    [[nodiscard]] const String& GetUsername() const noexcept { return m_username; }
    [[nodiscard]] const String& GetEndPoint() const noexcept { return m_endpoint; }
    [[nodiscard]] const uint64_t GetDiscordId() const noexcept { return m_discordId; }
    [[nodiscard]] const uint32_t GetStringCacheId() const noexcept { return m_stringCacheId; }
    [[nodiscard]] const uint16_t GetLevel() const noexcept { return m_level; }

    [[nodiscard]] CellIdComponent& GetCellComponent() noexcept;
    [[nodiscard]] const CellIdComponent& GetCellComponent() const noexcept;
    [[nodiscard]] QuestLogComponent& GetQuestLogComponent() noexcept;
    [[nodiscard]] const QuestLogComponent& GetQuestLogComponent() const noexcept;

    void SetDiscordId(uint64_t aDiscordId) noexcept;
    void SetEndpoint(String aEndpoint) noexcept;
    void SetUsername(String aUsername) noexcept;
    void SetMods(Vector<String> aMods) noexcept;
    void SetModIds(Vector<uint16_t> aModIds) noexcept;
    void SetCharacter(entt::entity aCharacter) noexcept;
    void SetStringCacheId(uint32_t aStringCacheId) noexcept;
    // TODO(cosideci): update on level up
    void SetLevel(uint16_t aLevel) noexcept;
    // Negotiated protocol capabilities (ADR-0012). 0 until the handshake completes.
    void SetCapabilities(uint64_t aCapabilities) noexcept { m_capabilities = aCapabilities; }
    [[nodiscard]] uint64_t GetCapabilities() const noexcept { return m_capabilities; }

    void SetCellComponent(const CellIdComponent& aCellComponent) noexcept;

    // Idempotency window for client operations. Returns false if aOperationId was already seen for this player.
    // 0 means "no key" and is always accepted. Bounded: the oldest id is forgotten after kOperationWindow entries.
    [[nodiscard]] bool RegisterOperation(uint64_t aOperationId) noexcept
    {
        if (aOperationId == 0)
            return true;
        if (!m_recentOperationSet.insert(aOperationId).second)
            return false;
        m_recentOperationOrder.push_back(aOperationId);
        if (m_recentOperationOrder.size() > kOperationWindow)
        {
            m_recentOperationSet.erase(m_recentOperationOrder.front());
            m_recentOperationOrder.pop_front();
        }
        return true;
    }

    void Send(const ServerMessage& acServerMessage, TiltedPhoques::EPacketFlags aPacketFlags = TiltedPhoques::kReliable) const;

private:
    uint32_t m_id{0};
    ConnectionId_t m_connectionId;
    std::optional<entt::entity> m_character;
    Vector<String> m_mods;
    Vector<uint16_t> m_modIds;
    uint64_t m_discordId{0};
    String m_endpoint;
    String m_username;
    PartyComponent m_party;
    QuestLogComponent m_questLog;
    CellIdComponent m_cell;
    uint32_t m_stringCacheId{0};
    uint16_t m_level{0};
    uint64_t m_capabilities{0};
    static constexpr size_t kOperationWindow = 1024;
    std::deque<uint64_t> m_recentOperationOrder;
    std::unordered_set<uint64_t> m_recentOperationSet;
};
