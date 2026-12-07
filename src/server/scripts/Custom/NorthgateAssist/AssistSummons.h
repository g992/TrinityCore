#ifndef NORTHGATE_ASSIST_SUMMONS_H
#define NORTHGATE_ASSIST_SUMMONS_H

#include "AssistTypes.h"
#include "PhaseShift.h"
#include <array>

class Creature;
class Player;
class Unit;

namespace NorthgateAssist
{
    constexpr uint32 ASSIST_SUMMON_ENTRY = 950025;

    struct AssistZonePetIndexStatus
    {
        char const* state;
        char const* failure;
        uint64 rows;
        uint64 totalRows;
        size_t candidates;
        size_t buckets;
        int64 elapsedMs;
        size_t zoneEntries = 0;
        std::array<uint32, 5> sampleEntries{};
    };

    void StartAssistZonePetIndex();
    void UpdateAssistZonePetIndex();
    AssistZonePetIndexStatus GetAssistZonePetIndexStatus(Player const& player);
    void LoadAssistDefaultPets();
    bool IsAssistSummonSourceAvailable(uint32 entry);
    bool HasAssistSummonProxy();

    struct AssistSummonPulse
    {
        Creature* source;
        uint32 spellId;
    };

    class AssistSummons
    {
    public:
        explicit AssistSummons(Creature* companion) : _companion(companion) { }

        void Tick(uint32 diff);
        uint32 GetPetEntry() const { return _petEntry; }
        void PreferDifferentBeast(uint32 entry) { _previousBeast = entry; }
        void Refresh(Player const& owner, AssistSpecProfile const& profile, uint32 zone);
        void Assist(Unit* target);
        bool CommandAttack(Unit* target);
        bool SummonGuardian(Player const& owner, uint32 entry, uint32 durationMs);
        bool SummonStationary(Player const& owner, Unit& anchor, uint32 entry, uint32 durationMs, uint32 pulseSpell,
            uint32 firstPulseMs, uint32 intervalMs);
        std::optional<AssistSummonPulse> TakePulse();
        void ClearTimed();
        void ValidateTimed(Player const& owner);
        bool HasGuardian() const;
        bool HasPulse(uint32 spellId) const;
        void SetDamage(float petSwing, float guardianSwing);
        void Clear();

    private:
        Creature* Get(ObjectGuid guid) const;
        Creature* Summon(Player const& owner, uint32 entry, uint32 durationMs, Unit* anchor = nullptr);
        void Remove(ObjectGuid& guid);
        void MaintainPet(Player const& owner, ObjectGuid& guid, uint32 entry, uint32& retryMs);

        Creature* _companion;
        ObjectGuid _pet;
        ObjectGuid _guardian;
        ObjectGuid _stationary;
        uint32 _pulseSpell = 0;
        uint32 _pulseTimer = 0;
        uint32 _pulseInterval = 0;
        bool _timedGuardian = false;
        uint32 _petEntry = 0;
        uint32 _previousBeast = 0;
        uint32 _secondBeastEntry = 0;
        uint32 _zone = 0;
        uint32 _grid = 0;
        uint32 _map = 0;
        uint32 _terrain = 0;
        bool _allowExotic = false;
        bool _zonePetIndexReady = false;
        ObjectGuid::LowType _petSpawn = 0;
        ObjectGuid::LowType _secondBeastSpawn = 0;
        std::optional<PhaseShift> _beastSelectionPhase;
        uint32 _retryMs = 0;
        uint32 _secondRetryMs = 0;
        uint32 _petSwingMs = 0;
        uint32 _guardianSwingMs = 0;
        float _petSwing = 0.0f;
        float _guardianSwing = 0.0f;
    };
}

void AddSC_northgate_assist_summon();

#endif
