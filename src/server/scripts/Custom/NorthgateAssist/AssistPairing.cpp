/*
 * NorthgateAssist - Open-world companion pairing implementation
 */

#include "AssistPairing.h"
#include "DatabaseEnv.h"
#include "DB2Structure.h"
#include "DBCEnums.h"
#include "Log.h"
#include "Player.h"

namespace NorthgateAssist
{
    AssistPairing& AssistPairing::Instance()
    {
        static AssistPairing instance;
        return instance;
    }

    void AssistPairing::LoadPairings()
    {
        _pairings.clear();

        QueryResult result = WorldDatabase.Query("SELECT `OwnerClass`, `OwnerSpecID`, `CompanionSpec` FROM `northgate_assist_pairing`");
        if (!result)
        {
            TC_LOG_INFO("server.loading", ">> NorthgateAssist: table northgate_assist_pairing is empty or missing, using built-in role defaults");
            return;
        }

        do
        {
            Field* fields = result->Fetch();
            uint8 ownerClass = fields[0].GetUInt8();
            uint32 ownerSpecId = fields[1].GetUInt32();
            std::string token = fields[2].GetString();

            std::optional<AssistSpec> spec = ParseSpecOrRole(token);
            if (!spec)
            {
                TC_LOG_ERROR("sql.sql", "northgate_assist_pairing: unknown CompanionSpec '{}' (OwnerClass {}, OwnerSpecID {}), skipped", token, ownerClass, ownerSpecId);
                continue;
            }

            _pairings[MakeKey(ownerClass, ownerSpecId)] = *spec;
        } while (result->NextRow());

        TC_LOG_INFO("server.loading", ">> NorthgateAssist: loaded {} companion pairings", _pairings.size());
    }

    void AssistPairing::LoadAppearances()
    {
        _appearances.clear();

        QueryResult result = WorldDatabase.Query("SELECT `CompanionSpec`, `MinLevel`, `MaxLevel`, `DisplayID`, `ItemID1`, `ItemID2`, `ItemID3` FROM `northgate_assist_appearance`");
        if (!result)
        {
            TC_LOG_INFO("server.loading", ">> NorthgateAssist: table northgate_assist_appearance is empty or missing, companions keep template models");
            return;
        }

        uint32 count = 0;
        do
        {
            Field* fields = result->Fetch();
            std::string token = fields[0].GetString();
            std::optional<AssistSpec> spec = ParseSpecOrRole(token);
            if (!spec)
            {
                TC_LOG_ERROR("sql.sql", "northgate_assist_appearance: unknown CompanionSpec '{}', skipped", token);
                continue;
            }

            AssistAppearance look;
            look.minLevel = fields[1].GetUInt8();
            look.maxLevel = fields[2].GetUInt8();
            look.displayId = fields[3].GetUInt32();
            for (uint8 i = 0; i < 3; ++i)
                look.items[i] = fields[4 + i].GetUInt32();

            _appearances[static_cast<uint8>(*spec)].push_back(look);
            ++count;
        } while (result->NextRow());

        TC_LOG_INFO("server.loading", ">> NorthgateAssist: loaded {} companion appearances", count);
    }

    std::optional<AssistAppearance> AssistPairing::PickAppearance(AssistSpec spec, uint8 level, uint64 seed) const
    {
        auto itr = _appearances.find(static_cast<uint8>(spec));
        if (itr == _appearances.end())
            return std::nullopt;

        std::vector<AssistAppearance const*> matching;
        for (AssistAppearance const& look : itr->second)
            if (level >= look.minLevel && level <= look.maxLevel)
                matching.push_back(&look);

        if (matching.empty())
            return std::nullopt;

        return *matching[seed % matching.size()];
    }

    AssistSpec AssistPairing::ResolveDefault(Player const* player) const
    {
        if (!player)
            return AssistSpec::PriestHoly;

        uint8 ownerClass = player->GetClass();
        ChrSpecializationEntry const* specEntry = player->GetPrimarySpecializationEntry();
        uint32 specId = specEntry ? specEntry->ID : 0;

        // 1. Exact spec row, 2. whole-class row (OwnerSpecID = 0)
        if (specId)
            if (auto itr = _pairings.find(MakeKey(ownerClass, specId)); itr != _pairings.end())
                return itr->second;

        if (auto itr = _pairings.find(MakeKey(ownerClass, 0)); itr != _pairings.end())
            return itr->second;

        // 3. Built-in role fallback (also covers specs added after the table was seeded)
        if (!specEntry)
            return AssistSpec::PriestHoly;

        switch (specEntry->GetRole())
        {
            case ChrSpecializationRole::Tank:
                return AssistSpec::PriestDiscipline; // healer that keeps dealing damage
            case ChrSpecializationRole::Healer:
                return AssistSpec::WarriorProtection;
            default:
                break;
        }

        if (specEntry->GetFlags().HasFlag(ChrSpecializationFlag::Melee))
            return AssistSpec::PriestHoly;

        return AssistSpec::PriestDiscipline; // ranged
    }

    AssistSpec AssistPairing::ResolveCompanion(Player const* player) const
    {
        if (!player)
            return AssistSpec::PriestHoly;

        CompanionChoice choice = GetChoice(player->GetGUID());
        if (choice.spec)
            return *choice.spec;

        return ResolveDefault(player);
    }

    void AssistPairing::LoadPlayer(Player const* player)
    {
        if (!player)
            return;

        CompanionChoice choice;
        if (QueryResult result = CharacterDatabase.PQuery("SELECT `CompanionSpec`, `Disabled` FROM `northgate_assist_companion` WHERE `guid` = {}", player->GetGUID().GetCounter()))
        {
            Field* fields = result->Fetch();
            std::string token = fields[0].GetString();
            if (!token.empty() && token != "auto")
                choice.spec = ParseSpecOrRole(token);
            choice.disabled = fields[1].GetUInt8() != 0;
        }

        _choices[player->GetGUID()] = choice;
    }

    void AssistPairing::ForgetPlayer(ObjectGuid guid)
    {
        _choices.erase(guid);
    }

    CompanionChoice AssistPairing::GetChoice(ObjectGuid guid) const
    {
        auto itr = _choices.find(guid);
        return itr != _choices.end() ? itr->second : CompanionChoice();
    }

    void AssistPairing::SetChoice(Player const* player, std::optional<AssistSpec> spec)
    {
        if (!player)
            return;
        CompanionChoice& choice = _choices[player->GetGUID()];
        choice.spec = spec;
        choice.disabled = false;
        SavePlayer(player->GetGUID());
    }

    void AssistPairing::SetDisabled(Player const* player, bool disabled)
    {
        if (!player)
            return;
        _choices[player->GetGUID()].disabled = disabled;
        SavePlayer(player->GetGUID());
    }

    void AssistPairing::SavePlayer(ObjectGuid guid) const
    {
        CompanionChoice choice = GetChoice(guid);
        std::string token = choice.spec ? GetSpecProfile(*choice.spec).shortName : "auto";
        CharacterDatabase.PExecute("REPLACE INTO `northgate_assist_companion` (`guid`, `CompanionSpec`, `Disabled`) VALUES ({}, '{}', {})",
            guid.GetCounter(), token, choice.disabled ? 1 : 0);
    }
}
