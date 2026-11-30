#pragma once

#include <cstdint>
#include <iterator>
#include <mutex>
#include <optional>
#include <unordered_map>

namespace EngineBridge
{
// Publishes value-only ownership bindings. Producers never access the game registry.
class EquipmentOwnership
{
public:
    struct Stamp
    {
        uint32_t FormId;
        uint32_t EntityId;
        uint32_t ServerId;
        uint32_t Epoch;
        uint64_t Revision;
    };

    void Publish(uint32_t aEntityId, uint32_t aFormId, uint32_t aServerId, uint32_t aEpoch) noexcept
    {
        const std::lock_guard lock(m_mutex);
        const auto prior = m_byEntity.find(aEntityId);
        if (prior != m_byEntity.end() && prior->second.FormId == aFormId &&
            prior->second.ServerId == aServerId && prior->second.Epoch == aEpoch)
            return;

        RemoveBinding(aEntityId);
        if (aFormId == 0 || aEpoch == 0)
            return;

        m_byEntity.emplace(aEntityId, Stamp{aFormId, aEntityId, aServerId, aEpoch, ++m_revision});
        m_byForm.emplace(aFormId, aEntityId);
    }

    void Revoke(uint32_t aEntityId) noexcept
    {
        const std::lock_guard lock(m_mutex);
        RemoveBinding(aEntityId);
    }

    std::optional<Stamp> Capture(uint32_t aFormId) const noexcept
    {
        const std::lock_guard lock(m_mutex);
        const auto [begin, end] = m_byForm.equal_range(aFormId);
        if (begin == end || std::next(begin) != end)
            return std::nullopt;

        return m_byEntity.find(begin->second)->second;
    }

    bool IsCurrent(const Stamp& acStamp) const noexcept
    {
        const auto current = Capture(acStamp.FormId);
        return current && current->Revision == acStamp.Revision && current->EntityId == acStamp.EntityId &&
               current->ServerId == acStamp.ServerId && current->Epoch == acStamp.Epoch;
    }

private:
    void RemoveBinding(uint32_t aEntityId) noexcept
    {
        const auto binding = m_byEntity.find(aEntityId);
        if (binding == m_byEntity.end())
            return;

        const auto [begin, end] = m_byForm.equal_range(binding->second.FormId);
        for (auto it = begin; it != end; ++it)
        {
            if (it->second == aEntityId)
            {
                m_byForm.erase(it);
                break;
            }
        }
        m_byEntity.erase(binding);
    }

    mutable std::mutex m_mutex;
    std::unordered_map<uint32_t, Stamp> m_byEntity;
    std::unordered_multimap<uint32_t, uint32_t> m_byForm;
    uint64_t m_revision = 0;
};
}
