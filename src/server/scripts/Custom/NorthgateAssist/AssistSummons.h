#ifndef NORTHGATE_ASSIST_SUMMONS_H
#define NORTHGATE_ASSIST_SUMMONS_H

#include "AssistTypes.h"
#include "PhaseShift.h"

class Creature;
class Player;
class Unit;

namespace NorthgateAssist
{
    constexpr uint32 ASSIST_SUMMON_ENTRY = 950025;

    void StartAssistZonePetIndex();
    void UpdateAssistZonePetIndex();
    void LoadAssistDefaultPets();
    bool IsAssistSummonSourceAvailable(uint32 entry);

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
        void SetDamage(float petSwing, float guardianSwing);
        void Clear();

    private:
        Creature* Get(ObjectGuid guid) const;
        Creature* Summon(Player const& owner, uint32 entry, uint32 durationMs);
        void Remove(ObjectGuid& guid);
        void MaintainPet(Player const& owner, ObjectGuid& guid, uint32 entry, uint32& retryMs);

        Creature* _companion;
        ObjectGuid _pet;
        ObjectGuid _guardian;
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
        std::optional<PhaseShift> _ownerPhase;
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
