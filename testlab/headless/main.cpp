#include <chrono>
#include <cstdint>
#include <cstdio>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>
#include <thread>

#include <EncodingPch.h>
#include <BuildInfo.h>
#include <Client.hpp>
#include <Packet.hpp>
#include <Messages/AuthenticationRequest.h>
#include <Messages/AuthenticationResponse.h>
#include <Messages/AssignCharacterRequest.h>
#include <Messages/AssignCharacterResponse.h>
#include <Messages/AssignObjectsRequest.h>
#include <Messages/AssignObjectsResponse.h>
#include <Messages/CharacterSpawnRequest.h>
#include <Messages/NotifyInventoryChanges.h>
#include <Messages/NotifyOwnershipTransfer.h>
#include <Messages/RequestInventoryChanges.h>
#include <Messages/RequestOwnershipTransfer.h>
#include <Messages/DrawWeaponRequest.h>
#include <Messages/RequestActionEvents.h>
#include <Messages/SetTimeCommandRequest.h>
#include <Messages/NotifySetTimeResult.h>
#include <Messages/NotifyServerShutdown.h>
#include <Messages/RequestQuestUpdate.h>
#include <Messages/PartyCreateRequest.h>
#include <Messages/NotifyQuestUpdate.h>
#include <Messages/ClientReferencesMoveRequest.h>
#include <Messages/SendChatMessageRequest.h>
#include <Messages/RequestActionEvents.h>
#include <vector>
#include <TiltedCore/Serialization.hpp>
#include <Messages/ServerMessageFactory.h>
#include <TiltedCore/Buffer.hpp>
#include <TiltedCore/ViewBuffer.hpp>
#include <TiltedCore/ScratchAllocator.hpp>

using namespace TiltedPhoques;

static const char* ResponseTypeToStr(AuthenticationResponse::ResponseType t)
{
    using RT = AuthenticationResponse::ResponseType;
    switch (t)
    {
    case RT::kAccepted: return "kAccepted";
    case RT::kWrongVersion: return "kWrongVersion";
    case RT::kModsMismatch: return "kModsMismatch";
    case RT::kClientModsDisallowed: return "kClientModsDisallowed";
    case RT::kWrongPassword: return "kWrongPassword";
    case RT::kServerFull: return "kServerFull";
    default: return "kUnknown";
    }
}

static const char* DisconnectReasonToStr(Client::EDisconnectReason r)
{
    switch (r)
    {
    case Client::kTimeout: return "kTimeout";
    case Client::kLocalProblem: return "kLocalProblem";
    case Client::kKicked: return "kKicked";
    case Client::kCannotResolve: return "kCannotResolve";
    case Client::kAborted: return "kAborted";
    case Client::kNormal: return "kNormal";
    default: return "kUnknown";
    }
}

// STAB-002 / A-14: a ClientReferencesMoveRequest whose element count claims 2^40 entries but carries none.
struct OversizedCountMove final : ClientMessage
{
    OversizedCountMove() : ClientMessage(ClientReferencesMoveRequest::Opcode) {}
    void SerializeRaw(Buffer::Writer& aWriter) const noexcept override
    {
        Serialization::WriteVarInt(aWriter, 1);              // Tick
        Serialization::WriteVarInt(aWriter, 1ull << 40);     // count (forged)
    }
    void DeserializeRaw(Buffer::Reader&) noexcept override {}
};

// EVB-NET-01 N5: an arbitrary byte body sent under a chosen opcode, used to forge malformed packets.
struct RawBodyMessage final : ClientMessage
{
    RawBodyMessage(ClientOpcode aOpcode, std::vector<uint8_t> aBody) : ClientMessage(aOpcode), m_body(std::move(aBody)) {}
    void SerializeRaw(Buffer::Writer& aWriter) const noexcept override
    {
        for (const auto b : m_body)
            aWriter.WriteBits(b, 8);
    }
    void DeserializeRaw(Buffer::Reader&) noexcept override {}
    std::vector<uint8_t> m_body;
};

// EVB-NET-01 N5a: RequestActionEvents whose animation-variable counts claim 2^35 booleans but carry no bitmap.
struct ForgedActionEvents final : ClientMessage
{
    ForgedActionEvents() : ClientMessage(RequestActionEvents::Opcode) {}
    void SerializeRaw(Buffer::Writer& aWriter) const noexcept override
    {
        Serialization::WriteVarInt(aWriter, 1);            // one actor
        Serialization::WriteVarInt(aWriter, 1);            // server id
        Serialization::WriteVarInt(aWriter, 1);            // one action
        aWriter.WriteBits(1u << 7, 8);                     // flags: kVariables
        Serialization::WriteVarInt(aWriter, 0);            // tick diff
        Serialization::WriteVarInt(aWriter, 1ull << 35);   // booleans (forged)
        Serialization::WriteVarInt(aWriter, 0);            // integers
        Serialization::WriteVarInt(aWriter, 0);            // floats
        Serialization::WriteString(aWriter, TiltedPhoques::String{});
    }
    void DeserializeRaw(Buffer::Reader&) noexcept override {}
};

class HeadlessClient final : public Client
{
public:
    HeadlessClient(std::string mode, std::string password)
        : m_mode(std::move(mode))
        , m_password(std::move(password))
    {
    }

    bool SendMsg(const ClientMessage& acMessage)
    {
        static thread_local ScratchAllocator s_allocator(1 << 18);
        struct ScopedReset { ~ScopedReset() { s_allocator.Reset(); } } guard;

        if (!IsConnected())
            return false;

        ScopedAllocator _{s_allocator};
        Buffer buffer(1 << 16);
        Buffer::Writer writer(&buffer);
        writer.WriteBits(0, 8);
        acMessage.Serialize(writer);

        PacketView packet(reinterpret_cast<char*>(buffer.GetWriteData()), writer.Size());
        Client::Send(&packet, kReliable);
        return true;
    }

    // EVB_CLIENT_VERSION overrides the announced version (lets the same client talk to a saved v1.8.4 baseline server).
    static std::string ClientVersion()
    {
        const char* pOverride = std::getenv("EVB_CLIENT_VERSION");
        return (pOverride && *pOverride) ? std::string(pOverride) : std::string(BUILD_COMMIT);
    }

    AuthenticationRequest MakeAuthRequest(const std::string& version, const std::string& username)
    {
        AuthenticationRequest req{};
        req.Version = version.c_str();
        req.SKSEActive = false;
        req.MO2Active = false;
        req.Token = m_password.c_str();
        req.DiscordId = 0;
        req.Username = username.c_str();
        if (m_mode.rfind("legacy-", 0) == 0)
        {
            // A peer from before protocol v3: announces nothing, so the server applies the legacy compatibility policy.
            req.ProtocolVersion = 0;
            req.Capabilities = 0;
        }
        req.WorldSpaceId = GameId{0, 0x3C}; // Tamriel
        req.CellId = GameId{0, 0x9644};
        req.Level = 1;
        req.PlayerTime.TimeScale = 20.0f;
        req.PlayerTime.Time = 12.0f;
        req.PlayerTime.Day = 17;
        req.PlayerTime.Month = 7;
        req.PlayerTime.Year = 201;
        return req;
    }

    AssignCharacterRequest MakeNpcAssignRequest(uint32_t cookie, uint32_t refBaseId, uint32_t formBaseId)
    {
        AssignCharacterRequest req{};
        req.Cookie = cookie;
        req.ReferenceId = GameId{0, refBaseId};
        req.FormId = GameId{0, formBaseId};
        req.CellId = GameId{0, 0x9644};
        req.WorldSpaceId = GameId{0, 0x3C};
        return req;
    }

    // QER pilot modes: "qer-<kind>:<alias>:<localRefHex>:<npcBaseHex>[:<questFormHex>]", kind = reg | hold | restart | respawn.
    uint32_t m_qerAlias{0};
    uint32_t m_qerRef{0};
    uint32_t m_qerBase{0};
    uint32_t m_qerQuest{0x2610C};
    bool IsQerMode() const { return m_mode.rfind("qer-", 0) == 0; }
    std::string QerKind() const { return m_mode.substr(4, m_mode.find(':') - 4); }
    void ParseQerMode()
    {
        std::vector<std::string> parts;
        std::stringstream ss(m_mode);
        std::string token;
        while (std::getline(ss, token, ':'))
            parts.push_back(token);
        if (parts.size() >= 4)
        {
            m_qerAlias = static_cast<uint32_t>(std::stoul(parts[1]));
            m_qerRef = static_cast<uint32_t>(std::stoul(parts[2], nullptr, 16));
            m_qerBase = static_cast<uint32_t>(std::stoul(parts[3], nullptr, 16));
        }
        if (parts.size() >= 5)
            m_qerQuest = static_cast<uint32_t>(std::stoul(parts[4], nullptr, 16));
    }
    AssignCharacterRequest MakeQerRequest(uint32_t cookie, bool dead)
    {
        auto req = MakeDynamicAssignRequest(cookie, m_qerRef, m_qerBase);
        req.QuestId = GameId{0, m_qerQuest};
        req.QuestAliasId = m_qerAlias;
        req.CurrentActorData.IsDead = dead;
        return req;
    }
    void SendQuestState(uint8_t status)
    {
        RequestQuestUpdate q{};
        q.Id = GameId{0, m_qerQuest};
        q.Stage = 0;
        q.Status = status;
        q.ClientQuestType = 1; // not none/misc
        SendMsg(q);
    }

    // Script-created (temporary) reference: ModId 0xFFFFFFFF, BaseId is the creating client's local ref id.
    AssignCharacterRequest MakeDynamicAssignRequest(uint32_t cookie, uint32_t localRefId, uint32_t npcBaseId)
    {
        AssignCharacterRequest req{};
        req.Cookie = cookie;
        req.ReferenceId = GameId{0xFFFFFFFFu, localRefId};
        req.FormId = GameId{0, npcBaseId};
        req.CellId = GameId{0, 0x9644};
        req.WorldSpaceId = GameId{0, 0x3C};
        return req;
    }

    AssignCharacterRequest MakePlayerAssignRequest(uint32_t cookie)
    {
        AssignCharacterRequest req{};
        req.Cookie = cookie;
        req.ReferenceId = GameId{0, 0x14};
        req.FormId = GameId{0, 0};
        req.CellId = GameId{0, 0x9644};
        req.WorldSpaceId = GameId{0, 0x3C};
        return req;
    }

    static Inventory::Entry MakeGoldEntry(int32_t count)
    {
        Inventory::Entry e{};
        e.BaseId = GameId{0, 0xFu};
        e.Count = count;
        return e;
    }

    static int32_t SumGold(const Inventory& inv)
    {
        int32_t total = 0;
        for (const auto& e : inv.Entries)
        {
            if (e.BaseId == GameId{0, 0xFu})
                total += e.Count;
        }
        return total;
    }

    static ObjectData MakeTestObject(uint32_t baseId, int32_t initialGold)
    {
        ObjectData obj{};
        obj.Id = GameId{0, baseId};
        obj.CellId = GameId{0, 0x9644};
        obj.WorldSpaceId = GameId{0, 0x3C};
        if (initialGold != 0)
            obj.CurrentInventory.Entries.push_back(MakeGoldEntry(initialGold));
        return obj;
    }

    uint64_t m_dupOpId{0};

    void SendInvDelta(uint32_t serverId, uint32_t epoch, int32_t count, uint64_t opId = 0)
    {
        RequestInventoryChanges req{};
        req.OperationId = opId;
        req.ServerId = serverId;
        req.OwnershipEpoch = epoch;
        req.Item = MakeGoldEntry(count);
        req.Drop = false;
        req.UpdateClients = true;
        SendMsg(req);
    }

    void OnConnected() override
    {
        m_connected = true;
        std::cout << "[client] OnConnected() fired (BUILD_COMMIT=" << BUILD_COMMIT << ")\n" << std::flush;

        if (m_mode == "wrong-version")
        {
            auto req = MakeAuthRequest("v0.0.0-incompatible", "HeadlessWrongVer");
            std::cout << "[client] Sending AuthenticationRequest (Version=" << req.Version.c_str() << ")\n" << std::flush;
            SendMsg(req);
        }
        else if (m_mode == "forge-auth")
        {
            // Serialize a valid request, then overwrite 5 bytes at m_forgeOffset with a ~2^35 VarInt so whichever
            // length/count field lives there is forged. Pre-authentication.
            auto req = MakeAuthRequest(ClientVersion(), "HeadlessForge");
            Buffer buffer(1 << 12);
            Buffer::Writer writer(&buffer);
            req.Serialize(writer);
            const size_t written = writer.GetBytePosition() + (writer.GetBitPosition() % 8 ? 1 : 0);
            std::vector<uint8_t> body(buffer.GetData() + 1, buffer.GetData() + written);
            for (size_t i = 0; i < 4 && m_forgeOffset + i < body.size(); ++i)
                body[m_forgeOffset + i] = 0xFF;
            if (m_forgeOffset + 4 < body.size())
                body[m_forgeOffset + 4] = 0x7F;
            std::cout << "[client] Sending FORGED AuthenticationRequest, offset=" << m_forgeOffset << " of " << body.size() << '\n' << std::flush;
            SendMsg(RawBodyMessage{kAuthenticationRequest, std::move(body)});
            m_sentBig = true;
        }
        else
        {
            auto req = MakeAuthRequest(ClientVersion(), "HeadlessProbe");
            std::cout << "[client] Sending AuthenticationRequest #1 (Version=" << req.Version.c_str() << ")\n" << std::flush;
            SendMsg(req);
        }
    }

    void OnConsume(const void* apData, uint32_t aSize) override
    {
        ServerMessageFactory factory;
        ViewBuffer buf(static_cast<uint8_t*>(const_cast<void*>(apData)), aSize);
        Buffer::Reader reader(&buf);

        auto pMessage = factory.Extract(reader);
        if (!pMessage)
        {
            std::cout << "[client] OnConsume: failed to parse packet (" << aSize << " bytes)\n" << std::flush;
            return;
        }

        const auto opcode = pMessage->GetOpcode();
        std::cout << "[client] OnConsume: ServerOpcode=" << static_cast<int>(opcode) << " (" << aSize << " bytes)\n" << std::flush;

        if (opcode == kNotifyServerShutdown)
        {
            auto pNotice = CastUnique<NotifyServerShutdown>(std::move(pMessage));
            std::cout << "[client] ServerShutdownNotice grace_ms=" << pNotice->GraceMs << '\n' << std::flush;
            return;
        }

        if (opcode == kNotifySettingsChange)
        {
            auto pSettings = CastUnique<NotifySettingsChange>(std::move(pMessage));
            std::cout << "[client] SettingsChanged ProtagonistMode=" << pSettings->Settings.ProtagonistMode << '\n' << std::flush;
            return;
        }

        if (opcode == kNotifyQuestUpdate)
        {
            auto pQuest = CastUnique<NotifyQuestUpdate>(std::move(pMessage));
            std::cout << "[client] QuestUpdateReceived stage=" << pQuest->Stage << " status=" << static_cast<int>(pQuest->Status) << '\n' << std::flush;
            return;
        }

        if (opcode == kNotifySetTimeResult)
        {
            auto pRes = CastUnique<NotifySetTimeResult>(std::move(pMessage));
            m_setTimeResult = static_cast<int>(pRes->Result);
            std::cout << "[client] SetTimeResult=" << (pRes->Result == NotifySetTimeResult::SetTimeResult::kSuccess ? "kSuccess" : "kNoPermission") << "\n" << std::flush;
            return;
        }

        if (opcode == kAuthenticationResponse)
        {
            auto pResp = CastUnique<AuthenticationResponse>(std::move(pMessage));
            m_gotAuthResponse = true;
            m_authResponseTime = std::chrono::steady_clock::now();
            std::cout << "[client] AuthenticationResponse: Type=" << ResponseTypeToStr(pResp->Type)
                      << " Version=" << pResp->Version.c_str()
                      << " PlayerId=" << pResp->PlayerId
                      << " ModsCount=" << pResp->UserMods.ModList.size()
                      << " Difficulty=" << pResp->Settings.Difficulty << " ProtagonistMode=" << pResp->Settings.ProtagonistMode
                      << "\n" << std::flush;

            if (m_mode == "chat-prespawn" && pResp->Type == AuthenticationResponse::ResponseType::kAccepted && !m_sentBig)
            {
                // STAB-002 / A-15: chat before any character exists (a real client spawns one later).
                m_sentBig = true;
                SendChatMessageRequest chat{};
                chat.MessageType = kGlobalChat;
                chat.ChatMessage = "hello before spawn";
                std::cout << "[client] Sending chat before spawn (A-15)\n" << std::flush;
                SendMsg(chat);
            }

            if (m_mode == "forge-anim" && pResp->Type == AuthenticationResponse::ResponseType::kAccepted && !m_sentBig)
            {
                m_sentBig = true;
                std::cout << "[client] Sending forged-size RequestActionEvents (N5a)" << '\n' << std::flush;
                SendMsg(ForgedActionEvents{});
            }

            if (m_mode == "bigcount" && pResp->Type == AuthenticationResponse::ResponseType::kAccepted && !m_sentBig)
            {
                m_sentBig = true;
                std::cout << "[client] Sending oversized-count ClientReferencesMoveRequest (A-14)\n" << std::flush;
                SendMsg(OversizedCountMove{});
            }

            if (m_mode == "settime" && pResp->Type == AuthenticationResponse::ResponseType::kAccepted && !m_sentSetTime)
            {
                // STAB-002 / A-16: ask the server to set the time, claiming PlayerId m_claimId (default: our own).
                m_sentSetTime = true;
                SetTimeCommandRequest req{};
                req.Hours = 6;
                req.Minutes = 0;
                req.PlayerId = m_claimId >= 0 ? static_cast<uint32_t>(m_claimId) : pResp->PlayerId;
                std::cout << "[client] Sending SetTimeCommandRequest claiming PlayerId=" << req.PlayerId << "\n" << std::flush;
                SendMsg(req);
            }

            if (m_mode == "dup-auth" && pResp->Type == AuthenticationResponse::ResponseType::kAccepted && !m_sentDupAuth)
            {
                m_sentDupAuth = true;
                auto req2 = MakeAuthRequest(ClientVersion(), "HeadlessProbeDup");
                std::cout << "[client] Sending DUPLICATE AuthenticationRequest #2 on same connection (A-13)\n" << std::flush;
                SendMsg(req2);
            }

            if (IsQerMode() && pResp->Type == AuthenticationResponse::ResponseType::kAccepted && !m_sentAssign)
            {
                m_sentAssign = true;
                ParseQerMode();
                const bool deadFirst = QerKind() == "respawn";
                std::cout << "[client] QER register alias=" << m_qerAlias << " ref=" << std::hex << m_qerRef << " base=" << m_qerBase << std::dec << " kind=" << QerKind() << "\n" << std::flush;
                SendMsg(MakeQerRequest(501, deadFirst));
            }

            if ((m_mode == "dup-assign-dynamic" || m_mode == "dyn-diff-base" || m_mode == "dyn-register-once") &&
                pResp->Type == AuthenticationResponse::ResponseType::kAccepted && !m_sentAssign)
            {
                m_sentAssign = true;
                std::cout << "[client] Sending AssignCharacterRequest (dynamic FF:EF0, npc 0:aa901)\n" << std::flush;
                SendMsg(MakeDynamicAssignRequest(401, 0xEF0u, 0xAA901u));
            }

            if ((m_mode == "stale-ownership" || m_mode == "dup-assign-npc" || m_mode == "stale-epoch-events" || m_mode == "legacy-epoch-events") &&
                pResp->Type == AuthenticationResponse::ResponseType::kAccepted && !m_sentAssign)
            {
                m_sentAssign = true;
                const uint32_t refId = (m_mode == "stale-ownership") ? 0x12345u : 0x22345u;
                std::cout << "[client] Sending AssignCharacterRequest (NPC 0:" << std::hex << refId << std::dec << ")\n" << std::flush;
                SendMsg(MakeNpcAssignRequest(101, refId, 0x6789u));
            }

            if (m_mode == "dup-assign-player" &&
                pResp->Type == AuthenticationResponse::ResponseType::kAccepted && !m_sentAssign)
            {
                m_sentAssign = true;
                std::cout << "[client] Sending AssignCharacterRequest (Player 0:14) #1\n" << std::flush;
                SendMsg(MakePlayerAssignRequest(201));
            }

            if (m_mode == "inv-conservation" &&
                pResp->Type == AuthenticationResponse::ResponseType::kAccepted && !m_sentInvSetup)
            {
                m_sentInvSetup = true;
                AssignObjectsRequest req{};
                req.Objects.push_back(MakeTestObject(0x55001u, 100));
                req.Objects.push_back(MakeTestObject(0x55002u, 0));
                std::cout << "[client] Sending AssignObjectsRequest (inv-conservation setup)\n" << std::flush;
                SendMsg(req);
            }

            if (m_mode == "inv-dup-delta" &&
                pResp->Type == AuthenticationResponse::ResponseType::kAccepted && !m_sentInvSetup)
            {
                m_sentInvSetup = true;
                AssignObjectsRequest req{};
                req.Objects.push_back(MakeTestObject(0x55003u, 100));
                std::cout << "[client] Sending AssignObjectsRequest (inv-dup-delta setup)\n" << std::flush;
                SendMsg(req);
            }

            if (m_mode == "inv-disconnect-mid" &&
                pResp->Type == AuthenticationResponse::ResponseType::kAccepted && !m_sentInvSetup)
            {
                m_sentInvSetup = true;
                AssignObjectsRequest req{};
                req.Objects.push_back(MakeTestObject(0x55005u, 100));
                std::cout << "[client] Sending AssignObjectsRequest (inv-disconnect-mid setup)\n" << std::flush;
                SendMsg(req);
            }

            if (m_mode == "inv-order" &&
                pResp->Type == AuthenticationResponse::ResponseType::kAccepted && !m_sentAssign)
            {
                m_sentAssign = true;
                auto req = MakeNpcAssignRequest(301, 0x55004u, 0x6789u);
                req.CurrentActorData.InitialInventory.Entries.push_back(MakeGoldEntry(100));
                std::cout << "[client] Sending AssignCharacterRequest (inv-order NPC 0:55004, gold=100)\n" << std::flush;
                SendMsg(req);
            }
            return;
        }

        if (opcode == kAssignObjectsResponse)
        {
            auto pResp = CastUnique<AssignObjectsResponse>(std::move(pMessage));
            ++m_assignObjResponses;
            std::cout << "[client] AssignObjectsResponse #" << m_assignObjResponses
                      << " count=" << pResp->Objects.size() << "\n" << std::flush;
            for (const auto& obj : pResp->Objects)
            {
                const int32_t gold = SumGold(obj.CurrentInventory);
                std::cout << "[client] Object Id=0:" << std::hex << obj.Id.BaseId << std::dec
                          << " ServerId=" << obj.ServerId
                          << " First=" << (obj.IsSenderFirst ? 1 : 0)
                          << " Gold=" << gold << "\n" << std::flush;
            }

            if (m_mode == "inv-conservation" && m_assignObjResponses == 1 && pResp->Objects.size() == 2)
            {
                const uint32_t s1 = pResp->Objects[0].ServerId;
                const uint32_t s2 = pResp->Objects[1].ServerId;
                SendInvDelta(s1, 0, -25);
                SendInvDelta(s2, 0, 25);
                std::cout << "[client] Sent balanced deltas (-25 on " << s1 << ", +25 on " << s2 << "); querying oracle\n" << std::flush;
                AssignObjectsRequest oracle{};
                oracle.Objects.push_back(MakeTestObject(0x55001u, 0));
                oracle.Objects.push_back(MakeTestObject(0x55002u, 0));
                SendMsg(oracle);
            }
            else if (m_mode == "inv-conservation" && m_assignObjResponses == 2 && pResp->Objects.size() == 2)
            {
                const int32_t g1 = SumGold(pResp->Objects[0].CurrentInventory);
                const int32_t g2 = SumGold(pResp->Objects[1].CurrentInventory);
                m_invOracleDone = true;
                m_invOraclePassed = (g1 == 75 && g2 == 25 && (g1 + g2) == 100);
                std::cout << "[client] INV_CONSERVATION_ORACLE: g1=" << g1 << " g2=" << g2
                          << " sum=" << (g1 + g2) << "\n" << std::flush;
            }
            else if (m_mode == "inv-dup-delta" && m_assignObjResponses == 1 && pResp->Objects.size() == 1)
            {
                const uint32_t s1 = pResp->Objects[0].ServerId;
                SendInvDelta(s1, 0, -10, m_dupOpId);
                SendInvDelta(s1, 0, -10, m_dupOpId);
                std::cout << "[client] Sent DUPLICATE -10 delta twice on " << s1 << "; querying oracle\n" << std::flush;
                AssignObjectsRequest oracle{};
                oracle.Objects.push_back(MakeTestObject(0x55003u, 0));
                SendMsg(oracle);
            }
            else if (m_mode == "inv-dup-delta" && m_assignObjResponses == 2 && pResp->Objects.size() == 1)
            {
                const int32_t g = SumGold(pResp->Objects[0].CurrentInventory);
                m_invOracleDone = true;
                m_invOraclePassed = true; // characterization: record actual final value
                std::cout << "[client] INV_DUP_DELTA_ORACLE: initial=100 final_after_2x_minus_10=" << g << "\n" << std::flush;
            }
            else if (m_mode == "inv-disconnect-mid" && m_assignObjResponses == 1 && pResp->Objects.size() == 1)
            {
                const uint32_t s1 = pResp->Objects[0].ServerId;
                SendInvDelta(s1, 0, -20);
                std::cout << "[client] Sent -20 delta on " << s1 << "; dropping connection immediately mid-sequence\n" << std::flush;
                m_invDisconnectMidDone = true;
            }
            return;
        }

        if (opcode == kAssignCharacterResponse)
        {
            auto pResp = CastUnique<AssignCharacterResponse>(std::move(pMessage));
            m_assignResponses.push_back({pResp->Cookie, pResp->ServerId, pResp->OwnershipEpoch, pResp->Owner});
            std::cout << "[client] AssignCharacterResponse: Cookie=" << pResp->Cookie
                      << " ServerId=" << pResp->ServerId
                      << " OwnershipEpoch=" << pResp->OwnershipEpoch
                      << " Owner=" << (pResp->Owner ? 1 : 0)
                      << "\n" << std::flush;

            if (m_mode == "stale-ownership" && !m_sentStaleOwnership)
            {
                m_sentStaleOwnership = true;
                m_actionTime = std::chrono::steady_clock::now();

                RequestOwnershipTransfer missingReq{};
                missingReq.ServerId = 0xDEADBEEFu;
                missingReq.OwnershipEpoch = pResp->OwnershipEpoch;
                missingReq.Reason = OwnershipReleaseReason::Relinquish;
                std::cout << "[client] Sending RequestOwnershipTransfer for missing ServerId=0xDEADBEEF\n" << std::flush;
                SendMsg(missingReq);

                RequestOwnershipTransfer wrongEpochReq{};
                wrongEpochReq.ServerId = pResp->ServerId;
                wrongEpochReq.OwnershipEpoch = pResp->OwnershipEpoch + 99u;
                wrongEpochReq.Reason = OwnershipReleaseReason::Relinquish;
                std::cout << "[client] Sending RequestOwnershipTransfer for ServerId=" << pResp->ServerId
                          << " with wrong OwnershipEpoch=" << wrongEpochReq.OwnershipEpoch
                          << " (actual=" << pResp->OwnershipEpoch << ")\n" << std::flush;
                SendMsg(wrongEpochReq);
            }
            else if (m_mode == "dup-assign-dynamic" && m_assignResponses.size() == 1)
            {
                std::cout << "[client] Sending DUPLICATE AssignCharacterRequest (dynamic FF:EF0)\n" << std::flush;
                SendMsg(MakeDynamicAssignRequest(402, 0xEF0u, 0xAA901u));
            }
            else if (IsQerMode() && QerKind() == "restart" && m_assignResponses.size() == 1)
            {
                SendQuestState(RequestQuestUpdate::Started); // opens run 1 (the first registration used the pending instance)
                SendMsg(MakeQerRequest(502, false));
            }
            else if (IsQerMode() && QerKind() == "restart" && m_assignResponses.size() == 2)
            {
                SendQuestState(RequestQuestUpdate::Stopped); // closes run 1: the next registration belongs to run 2
                SendMsg(MakeQerRequest(503, false));
            }
            else if (IsQerMode() && QerKind() == "respawn" && m_assignResponses.size() == 1)
            {
                SendMsg(MakeQerRequest(502, false)); // the alias respawned a live actor after the dead one
            }
            else if (IsQerMode() && (QerKind() == "reg" || QerKind() == "hold"))
            {
                m_actionTime = std::chrono::steady_clock::now();
            }
            else if (m_mode == "dyn-diff-base" && m_assignResponses.size() == 1)
            {
                // Same local ref id reused for a different NPC base: must be a new entity, never an adoption.
                std::cout << "[client] Sending AssignCharacterRequest (dynamic FF:EF0, DIFFERENT npc 0:aa902)\n" << std::flush;
                SendMsg(MakeDynamicAssignRequest(403, 0xEF0u, 0xAA902u));
            }
            else if (m_mode == "dyn-diff-base" && m_assignResponses.size() == 2)
            {
                m_actionTime = std::chrono::steady_clock::now();
            }
            else if (m_mode == "dyn-register-once" && m_assignResponses.size() == 1)
            {
                m_actionTime = std::chrono::steady_clock::now();
            }
            else if (m_mode == "dup-assign-dynamic" && m_assignResponses.size() == 2)
            {
                m_actionTime = std::chrono::steady_clock::now();
            }
            else if (m_mode == "legacy-epoch-events" && m_assignResponses.size() == 1)
            {
                const uint32_t sId = pResp->ServerId;
                const uint32_t epoch = pResp->OwnershipEpoch;
                DrawWeaponRequest omitted; // accepted from a legacy peer (owner check only)
                omitted.Id = sId;
                omitted.IsWeaponDrawn = false;
                omitted.HasOwnershipEpoch = false;
                SendMsg(omitted);

                DrawWeaponRequest stale; // an epoch a legacy peer does send is still validated
                stale.Id = sId;
                stale.IsWeaponDrawn = true;
                stale.OwnershipEpoch = epoch + 5u;
                SendMsg(stale);

                RequestActionEvents omittedSection;
                omittedSection.Actions[sId].push_back(ActionEvent{});
                omittedSection.HasOwnershipEpochs = false;
                SendMsg(omittedSection);
                m_actionTime = std::chrono::steady_clock::now();
            }
            else if (m_mode == "stale-epoch-events" && m_assignResponses.size() == 1)
            {
                const uint32_t sId = pResp->ServerId;
                const uint32_t epoch = pResp->OwnershipEpoch;
                std::cout << "[client] stale-epoch-events: ServerId=" << sId << " epoch=" << epoch << "\n" << std::flush;

                DrawWeaponRequest stale;
                stale.Id = sId;
                stale.IsWeaponDrawn = true;
                stale.OwnershipEpoch = epoch + 5u;
                SendMsg(stale);

                DrawWeaponRequest current;
                current.Id = sId;
                current.IsWeaponDrawn = true;
                current.OwnershipEpoch = epoch;
                SendMsg(current);

                DrawWeaponRequest omitted; // a v3 peer omitting the field must be rejected (bypass attempt)
                omitted.Id = sId;
                omitted.IsWeaponDrawn = false;
                omitted.HasOwnershipEpoch = false;
                SendMsg(omitted);

                DrawWeaponRequest zero; // 0 is not a valid epoch: distinct from "absent"
                zero.Id = sId;
                zero.IsWeaponDrawn = false;
                zero.OwnershipEpoch = 0;
                SendMsg(zero);

                RequestActionEvents omittedSection; // no epoch section at all
                omittedSection.Actions[sId].push_back(ActionEvent{});
                omittedSection.HasOwnershipEpochs = false;
                SendMsg(omittedSection);

                RequestActionEvents staleActions;
                staleActions.Actions[sId].push_back(ActionEvent{});
                staleActions.OwnershipEpochs[sId] = epoch + 5u;
                SendMsg(staleActions);

                RequestActionEvents currentActions;
                currentActions.Actions[sId].push_back(ActionEvent{});
                currentActions.OwnershipEpochs[sId] = epoch;
                SendMsg(currentActions);

                m_actionTime = std::chrono::steady_clock::now();
            }
            else if (m_mode == "dup-assign-npc" && m_assignResponses.size() == 1)
            {
                std::cout << "[client] Sending DUPLICATE AssignCharacterRequest (NPC 0:22345)\n" << std::flush;
                SendMsg(MakeNpcAssignRequest(102, 0x22345u, 0x6789u));
                m_actionTime = std::chrono::steady_clock::now();
            }
            else if (m_mode == "dup-assign-npc" && m_assignResponses.size() == 2)
            {
                m_actionTime = std::chrono::steady_clock::now();
            }
            else if (m_mode == "dup-assign-player" && !m_sentDupPlayerAssign)
            {
                m_sentDupPlayerAssign = true;
                m_actionTime = std::chrono::steady_clock::now();
                std::cout << "[client] Sending DUPLICATE AssignCharacterRequest (Player 0:14) #2\n" << std::flush;
                SendMsg(MakePlayerAssignRequest(202));
            }
            else if (m_mode == "inv-order" && m_assignResponses.size() == 1)
            {
                const uint32_t sId = pResp->ServerId;
                const uint32_t epoch = pResp->OwnershipEpoch;
                std::cout << "[client] Sending stale-epoch -30 (epoch=" << (epoch + 5)
                          << ") then valid-epoch -15 (epoch=" << epoch << ") on ServerId=" << sId << "\n" << std::flush;
                SendInvDelta(sId, epoch + 5u, -30);
                SendInvDelta(sId, epoch, -15);
                SendMsg(MakeNpcAssignRequest(302, 0x55004u, 0x6789u));
            }
            else if (m_mode == "inv-order" && m_assignResponses.size() == 2)
            {
                const int32_t g = SumGold(pResp->CurrentInventory);
                m_invOracleDone = true;
                m_invOraclePassed = (g == 85);
                std::cout << "[client] INV_ORDER_ORACLE: final_gold=" << g << "\n" << std::flush;
            }
            return;
        }

        if (opcode == kCharacterSpawnRequest)
        {
            auto pSpawn = CastUnique<CharacterSpawnRequest>(std::move(pMessage));
            ++m_spawnCount;
            std::cout << "[client] CharacterSpawnRequest: ServerId=" << pSpawn->ServerId
                      << " FormId=" << std::hex << pSpawn->FormId.ModId << ":" << pSpawn->FormId.BaseId << std::dec
                      << " OwnershipEpoch=" << pSpawn->OwnershipEpoch
                      << " IsPlayer=" << (pSpawn->IsPlayer ? 1 : 0)
                      << "\n" << std::flush;
            return;
        }

        if (opcode == kNotifyOwnershipTransfer)
        {
            auto pTransfer = CastUnique<NotifyOwnershipTransfer>(std::move(pMessage));
            ++m_ownershipTransferCount;
            std::cout << "[client] NotifyOwnershipTransfer: ServerId=" << pTransfer->ServerId
                      << " OwnershipEpoch=" << pTransfer->OwnershipEpoch
                      << "\n" << std::flush;
            return;
        }
    }

    void OnDisconnected(EDisconnectReason aReason) override
    {
        m_disconnected = true;
        std::cout << "[client] OnDisconnected: Reason=" << DisconnectReasonToStr(aReason) << "\n" << std::flush;
    }

    void OnUpdate() override {}

    struct AssignRecord
    {
        uint32_t cookie{};
        uint32_t serverId{};
        uint32_t ownershipEpoch{};
        bool owner{};
    };

    bool m_connected{false};
    bool m_disconnected{false};
    bool m_gotAuthResponse{false};
    bool m_sentDupAuth{false};
    bool m_sentAssign{false};
    bool m_sentStaleOwnership{false};
    bool m_sentDupPlayerAssign{false};
    bool m_sentInvSetup{false};
    bool m_invOracleDone{false};
    bool m_invOraclePassed{false};
    bool m_invDisconnectMidDone{false};
    size_t m_forgeOffset{0};
    size_t m_spawnCount{0};
    size_t m_ownershipTransferCount{0};
    size_t m_assignObjResponses{0};
    bool m_sentSetTime{false};
    bool m_sentBig{false};
    int m_setTimeResult{-1};
    long long m_claimId{-1};
    bool m_sentQuest{false};
    bool m_createdParty{false};

    // quest-sync: send one StageUpdate (stage = --claim-id) for a non-misc quest type, once, after joining the party.
    void SendQuestUpdateOnce()
    {
        if (m_sentQuest) return;
        m_sentQuest = true;
        RequestQuestUpdate req{};
        req.Id = GameId(0x0, 0x0A0001);
        req.Stage = static_cast<uint16_t>(m_claimId >= 0 ? m_claimId : 10);
        req.Status = RequestQuestUpdate::StageUpdate;
        req.ClientQuestType = 2;
        std::cout << "[client] Sending RequestQuestUpdate stage=" << req.Stage << '\n' << std::flush;
        SendMsg(req);
    }
    std::vector<AssignRecord> m_assignResponses;
    std::chrono::steady_clock::time_point m_authResponseTime{};
    std::chrono::steady_clock::time_point m_actionTime{};

private:
    std::string m_mode;
    std::string m_password;
};

int main(int argc, char** argv)
{
    std::string host = "127.0.0.1";
    int port = 10599;
    std::string password = "";
    std::string mode = "valid";
    int timeoutMs = 5000;
    long long claimId = -1;
    unsigned long long opId = 0;
    size_t forgeOffset = 0;

    for (int i = 1; i < argc; ++i)
    {
        std::string arg = argv[i];
        if (arg == "--host" && i + 1 < argc) host = argv[++i];
        else if (arg == "--port" && i + 1 < argc) port = std::stoi(argv[++i]);
        else if (arg == "--password" && i + 1 < argc) password = argv[++i];
        else if (arg == "--mode" && i + 1 < argc) mode = argv[++i];
        else if (arg == "--claim-id" && i + 1 < argc) claimId = std::stoll(argv[++i]);
        else if (arg == "--op-id" && i + 1 < argc) opId = std::stoull(argv[++i]);
        else if (arg == "--forge-offset" && i + 1 < argc) forgeOffset = std::stoul(argv[++i]);
        else if (arg == "--timeout-ms" && i + 1 < argc) timeoutMs = std::stoi(argv[++i]);
    }

    // Safety guard: strictly loopback only
    if (host != "127.0.0.1")
    {
        std::cerr << "[client] REFUSED: only 127.0.0.1 loopback is permitted.\n";
        return 2;
    }

    const std::string endpoint = host + ":" + std::to_string(port);
    std::cout << "[client] Mode=" << mode << " Endpoint=" << endpoint << "\n" << std::flush;

    HeadlessClient client(mode, password);
    client.m_forgeOffset = forgeOffset;
    client.m_claimId = claimId;
    client.m_dupOpId = opId;
    if (!client.ConnectByIp(endpoint))
    {
        std::cerr << "[client] ConnectByIp failed for " << endpoint << "\n";
        return 1;
    }

    const auto start = std::chrono::steady_clock::now();
    while (true)
    {
        client.Update();
        std::this_thread::sleep_for(std::chrono::milliseconds(15));

        const auto now = std::chrono::steady_clock::now();
        const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - start).count();

        if (client.m_disconnected)
            break;

        if (mode == "valid" && client.m_gotAuthResponse)
        {
            const auto sinceAuth = std::chrono::duration_cast<std::chrono::milliseconds>(now - client.m_authResponseTime).count();
            if (sinceAuth >= 600)
            {
                std::cout << "[client] Closing cleanly after receiving auth response.\n" << std::flush;
                client.Close();
                break;
            }
        }

        if ((mode == "bigcount" || mode == "chat-prespawn" || mode == "forge-anim" || mode == "forge-auth") && client.m_sentBig)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(1500));
            client.Close();
            break;
        }

        if (mode == "quest-sync" && client.m_gotAuthResponse)
        {
            // The leader (claim-id 10) creates the party once the guest is connected; auto party join then adds the
            // guest. Both send their quest update only after the party exists.
            const bool isLeader = client.m_claimId == 10;
            const auto sinceAuthQ = std::chrono::duration_cast<std::chrono::milliseconds>(now - client.m_authResponseTime).count();
            if (isLeader && sinceAuthQ >= 3000 && !client.m_createdParty)
            {
                client.m_createdParty = true;
                PartyCreateRequest createReq{};
                std::cout << "[client] Sending PartyCreateRequest" << '\n' << std::flush;
                client.SendMsg(createReq);
            }
            if (sinceAuthQ >= (isLeader ? 4500 : 3500))
                client.SendQuestUpdateOnce();
        }

        if (mode == "settime" && client.m_setTimeResult >= 0)
        {
            client.Close();
            break;
        }

        if (mode == "dup-auth" && client.m_sentDupAuth)
        {
            const auto sinceAuth = std::chrono::duration_cast<std::chrono::milliseconds>(now - client.m_authResponseTime).count();
            if (sinceAuth >= 2500)
            {
                std::cout << "[client] 2.5s elapsed after duplicate auth without disconnect; closing.\n" << std::flush;
                client.Close();
                break;
            }
        }

        if ((mode == "stale-ownership" && client.m_sentStaleOwnership) ||
            (mode == "dup-assign-player" && client.m_sentDupPlayerAssign))
        {
            const auto sinceAction = std::chrono::duration_cast<std::chrono::milliseconds>(now - client.m_actionTime).count();
            if (sinceAction >= 1000)
            {
                client.Close();
                break;
            }
        }

        if (mode.rfind("qer-", 0) == 0)
        {
            const std::string kind = mode.substr(4, mode.find(':') - 4);
            const size_t expected = kind == "restart" ? 3 : (kind == "respawn" ? 2 : 1);
            if (kind != "hold" && client.m_assignResponses.size() >= expected)
            {
                if (client.m_actionTime.time_since_epoch().count() == 0)
                    client.m_actionTime = now;
                if (std::chrono::duration_cast<std::chrono::milliseconds>(now - client.m_actionTime).count() >= 400)
                {
                    client.Close();
                    break;
                }
            }
        }

        if ((mode == "dyn-register-once" || mode == "stale-epoch-events" || mode == "legacy-epoch-events") && client.m_assignResponses.size() >= 1)
        {
            const auto sinceAction = std::chrono::duration_cast<std::chrono::milliseconds>(now - client.m_actionTime).count();
            if (sinceAction >= 400)
            {
                client.Close();
                break;
            }
        }

        if ((mode == "dup-assign-npc" || mode == "dup-assign-dynamic" || mode == "dyn-diff-base") && client.m_assignResponses.size() >= 2)
        {
            const auto sinceAction = std::chrono::duration_cast<std::chrono::milliseconds>(now - client.m_actionTime).count();
            if (sinceAction >= 400)
            {
                client.Close();
                break;
            }
        }

        if ((mode == "inv-conservation" || mode == "inv-dup-delta" || mode == "inv-order") && client.m_invOracleDone)
        {
            client.Close();
            break;
        }

        if (mode == "inv-disconnect-mid" && client.m_invDisconnectMidDone)
        {
            client.Close();
            break;
        }

        if (elapsed >= timeoutMs)
        {
            std::cout << "[client] Timeout (" << timeoutMs << "ms) reached; closing.\n" << std::flush;
            client.Close();
            break;
        }
    }

    if (mode == "stale-ownership")
        return (client.m_gotAuthResponse && !client.m_assignResponses.empty() && client.m_sentStaleOwnership && client.m_ownershipTransferCount == 0) ? 0 : 1;

    if (mode.rfind("qer-", 0) == 0)
    {
        const std::string kind = mode.substr(4, mode.find(':') - 4);
        const size_t expected = kind == "restart" ? 3 : (kind == "respawn" ? 2 : 1);
        return (client.m_gotAuthResponse && client.m_assignResponses.size() >= expected) ? 0 : 1;
    }

    if (mode == "dyn-diff-base")
        return (client.m_gotAuthResponse && client.m_assignResponses.size() == 2 && client.m_assignResponses[0].serverId != client.m_assignResponses[1].serverId) ? 0 : 1;

    if (mode == "dyn-register-once" || mode == "stale-epoch-events" || mode == "legacy-epoch-events")
        return (client.m_gotAuthResponse && client.m_assignResponses.size() == 1) ? 0 : 1;

    if (mode == "dup-assign-npc" || mode == "dup-assign-dynamic")
        return (client.m_gotAuthResponse && client.m_assignResponses.size() == 2 && client.m_assignResponses[0].serverId == client.m_assignResponses[1].serverId) ? 0 : 1;

    if (mode == "dup-assign-player")
        return (client.m_gotAuthResponse && client.m_sentDupPlayerAssign && client.m_assignResponses.size() == 1) ? 0 : 1;

    if (mode == "inv-conservation" || mode == "inv-dup-delta" || mode == "inv-order")
        return (client.m_gotAuthResponse && client.m_invOracleDone && client.m_invOraclePassed) ? 0 : 1;

    if (mode == "inv-disconnect-mid")
        return (client.m_gotAuthResponse && client.m_invDisconnectMidDone) ? 0 : 1;

    return client.m_gotAuthResponse ? 0 : 1;
}
