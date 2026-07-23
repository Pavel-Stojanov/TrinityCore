/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "Conversation.h"
#include "InstanceScript.h"
#include "MotionMaster.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellAuras.h"
#include "SpellScript.h"
#include "nerubar_palace.h"

enum UlgraxTheDevourerSpells
{
    // Intro
    SPELL_SWALLOWING_DARKNESS          = 451409,
    SPELL_SWALLOWING_DARKNESS_TELEPORT = 451411,
    SPELL_SWALLOWING_DARKNESS_DAMAGE   = 451412,

    // Phase One - Gleeful Brutality
    SPELL_VENOMOUS_LASH                = 435136,
    SPELL_DIGESTIVE_ACID               = 435138,
    SPELL_CARNIVOROUS_CONTEST          = 434776,
    SPELL_BRUTAL_CRUSH                 = 434697,
    SPELL_TENDERIZED                   = 434705,

    // Phase Two - The Feeding Frenzy
    SPELL_JUGGERNAUT_CHARGE            = 436255,
    SPELL_HULKING_CRASH                = 435341,
    SPELL_READY_TO_FEED                = 440177,
    SPELL_HUNGERING_BELLOWS            = 438012,
    SPELL_INSATIABLE_RAGE              = 438041,

    // Ravenous Spawn
    SPELL_DISEMBOWEL                   = 439037,
    SPELL_CHUNKY_VISCERA               = 438657
};

enum UlgraxTheDevourerConversations
{
    CONVERSATION_ULGRAX_INTRO   = 24332
};

enum UlgraxTheDevourerPoints
{
    POINT_ULGRAX_INTRO         = 1,
    POINT_JUGGERNAUT_CHARGE    = 2,
    POINT_HULKING_CRASH        = 3
};

enum UlgraxTheDevourerEvents
{
    EVENT_ENERGY_DRAIN = 1,
    EVENT_VENOMOUS_LASH,
    EVENT_DIGESTIVE_ACID,
    EVENT_CARNIVOROUS_CONTEST,
    EVENT_BRUTAL_CRUSH,
    EVENT_JUGGERNAUT_CHARGE,
    EVENT_RAVENOUS_SPAWN_WAVE,
    EVENT_HUNGERING_BELLOWS
};

enum UlgraxTheDevourerData
{
    DATA_RAVENOUS_SPAWN_CONSUMED = 1
};

enum UlgraxTheDevourerCreatures
{
    NPC_RAVENOUS_SPAWN = 216205
};

enum UlgraxTheDevourerMisc
{
    MAX_JUGGERNAUT_CHARGES  = 3,
    ENERGY_PER_SPAWN        = 20,
    RAVENOUS_SPAWNS_PER_WAVE = 3
};

constexpr Position UlgraxStartTeleportPosition = { -2991.9705f, -124.82639f, -1137.0024f };
constexpr Position UlgraxStartCombatPosition = { -2862.7395f, -251.90973f, -1189.6f, 5.550147f };

// Id xxxx - Areatrigger
struct at_ulgrax_intro : AreaTriggerAI
{
    at_ulgrax_intro(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger) { }

    void OnUnitEnter(Unit* unit) override
    {
        InstanceScript* instance = at->GetInstanceScript();
        if (!instance)
            return;

        Player* player = unit->ToPlayer();
        if (!player || player->IsGameMaster())
            return;

        if (Creature* queenAnsurek = instance->GetCreature(DATA_QUEEN_ANSUREK))
            Conversation::CreateConversation(CONVERSATION_ULGRAX_INTRO, queenAnsurek, queenAnsurek->GetPosition(), ObjectGuid::Empty);

        if (Creature* ulgrax = instance->GetCreature(DATA_ULGRAX_THE_DEVOURER))
            ulgrax->GetMotionMaster()->MovePoint(POINT_ULGRAX_INTRO, UlgraxStartTeleportPosition);

        at->Remove();
    }
};

// 215657 - Ulgrax the Devourer
struct boss_ulgrax_the_devourer : public BossAI
{
    boss_ulgrax_the_devourer(Creature* creature) : BossAI(creature, DATA_ULGRAX_THE_DEVOURER),
        _juggernautChargesDone(0), _inFeedingFrenzy(false) { }

    void Reset() override
    {
        _Reset();

        _juggernautChargesDone = 0;
        _inFeedingFrenzy = false;
        me->SetReactState(REACT_AGGRESSIVE);
    }

    void JustEngagedWith(Unit* who) override
    {
        BossAI::JustEngagedWith(who);

        instance->SendEncounterUnit(ENCOUNTER_FRAME_ENGAGE, me, 1);

        me->SetPower(POWER_ENERGY, 100);
        SchedulePhaseOneEvents();
    }

    void JustDied(Unit* /*killer*/) override
    {
        _JustDied();
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);
    }

    void EnterEvadeMode(EvadeReason /*why*/) override
    {
        instance->SendEncounterUnit(ENCOUNTER_FRAME_DISENGAGE, me);

        _EnterEvadeMode();
        _DespawnAtEvade();
    }

    void SetData(uint32 id, uint32 /*value*/) override
    {
        if (id != DATA_RAVENOUS_SPAWN_CONSUMED || !_inFeedingFrenzy)
            return;

        int32 energy = std::min(100, me->GetPower(POWER_ENERGY) + ENERGY_PER_SPAWN);
        me->SetPower(POWER_ENERGY, energy);

        if (energy == 100)
            EndFeedingFrenzy();
    }

    void MovementInform(uint32 /*type*/, uint32 id) override
    {
        switch (id)
        {
            case POINT_ULGRAX_INTRO:
            {
                me->HandleEmoteCommand(EMOTE_ONESHOT_BATTLE_ROAR);

                scheduler.Schedule(2s, [this](TaskContext& context)
                {
                    DoCastSelf(SPELL_SWALLOWING_DARKNESS);

                    context.Schedule(11s, [this](TaskContext const& /*context*/)
                    {
                        me->SetHomePosition(UlgraxStartCombatPosition);
                        me->SetImmuneToAll(false);
                    });
                });
                break;
            }
            case POINT_JUGGERNAUT_CHARGE:
            {
                ++_juggernautChargesDone;
                if (_juggernautChargesDone < MAX_JUGGERNAUT_CHARGES)
                    events.ScheduleEvent(EVENT_JUGGERNAUT_CHARGE, 1500ms);
                else
                    me->GetMotionMaster()->MoveJump(UlgraxStartCombatPosition, 20.0f, 15.0f, POINT_HULKING_CRASH);
                break;
            }
            case POINT_HULKING_CRASH:
            {
                DoCastAOE(SPELL_HULKING_CRASH, true);
                DoCastSelf(SPELL_READY_TO_FEED, true);

                events.ScheduleEvent(EVENT_RAVENOUS_SPAWN_WAVE, 3s);
                events.ScheduleEvent(EVENT_RAVENOUS_SPAWN_WAVE, 23s);
                events.ScheduleEvent(EVENT_HUNGERING_BELLOWS, 10s);
                break;
            }
            default:
                break;
        }
    }

    void SchedulePhaseOneEvents()
    {
        events.ScheduleEvent(EVENT_ENERGY_DRAIN, 1s);
        events.ScheduleEvent(EVENT_VENOMOUS_LASH, 8s);
        events.ScheduleEvent(EVENT_BRUTAL_CRUSH, 12s);
        events.ScheduleEvent(EVENT_DIGESTIVE_ACID, 15s);
        events.ScheduleEvent(EVENT_CARNIVOROUS_CONTEST, 25s);
    }

    void StartFeedingFrenzy()
    {
        _inFeedingFrenzy = true;
        _juggernautChargesDone = 0;

        events.Reset();
        me->AttackStop();
        me->SetReactState(REACT_PASSIVE);
        me->InterruptNonMeleeSpells(false);

        DoCastSelf(SPELL_JUGGERNAUT_CHARGE, true);
        events.ScheduleEvent(EVENT_JUGGERNAUT_CHARGE, 500ms);
    }

    void EndFeedingFrenzy()
    {
        _inFeedingFrenzy = false;

        me->RemoveAurasDueToSpell(SPELL_READY_TO_FEED);
        me->SetReactState(REACT_AGGRESSIVE);

        events.Reset();
        SchedulePhaseOneEvents();
    }

    void UpdateAI(uint32 diff) override
    {
        scheduler.Update(diff);

        if (!UpdateVictim())
            return;

        events.Update(diff);

        if (me->HasUnitState(UNIT_STATE_CASTING))
            return;

        while (uint32 eventId = events.ExecuteEvent())
        {
            switch (eventId)
            {
                case EVENT_ENERGY_DRAIN:
                {
                    int32 energy = std::max(0, me->GetPower(POWER_ENERGY) - 1);
                    me->SetPower(POWER_ENERGY, energy);

                    if (energy == 0)
                        StartFeedingFrenzy();
                    else
                        events.ScheduleEvent(EVENT_ENERGY_DRAIN, 1s);
                    break;
                }
                case EVENT_VENOMOUS_LASH:
                {
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 1, 100.0f, true))
                        DoCast(target, SPELL_VENOMOUS_LASH);
                    events.ScheduleEvent(EVENT_VENOMOUS_LASH, 24s);
                    break;
                }
                case EVENT_DIGESTIVE_ACID:
                {
                    DoCastAOE(SPELL_DIGESTIVE_ACID);
                    events.ScheduleEvent(EVENT_DIGESTIVE_ACID, 24s);
                    break;
                }
                case EVENT_CARNIVOROUS_CONTEST:
                {
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true))
                        DoCast(target, SPELL_CARNIVOROUS_CONTEST);
                    events.ScheduleEvent(EVENT_CARNIVOROUS_CONTEST, 45s);
                    break;
                }
                case EVENT_BRUTAL_CRUSH:
                {
                    DoCastVictim(SPELL_BRUTAL_CRUSH);
                    events.ScheduleEvent(EVENT_BRUTAL_CRUSH, 18s);
                    break;
                }
                case EVENT_JUGGERNAUT_CHARGE:
                {
                    if (Unit* target = SelectTarget(SelectTargetMethod::Random, 0, 100.0f, true))
                        me->GetMotionMaster()->MoveCharge(target->GetPositionX(), target->GetPositionY(), target->GetPositionZ(), 42.0f, POINT_JUGGERNAUT_CHARGE);
                    else
                        me->GetMotionMaster()->MoveJump(UlgraxStartCombatPosition, 20.0f, 15.0f, POINT_HULKING_CRASH);
                    break;
                }
                case EVENT_RAVENOUS_SPAWN_WAVE:
                {
                    for (uint8 i = 0; i < RAVENOUS_SPAWNS_PER_WAVE; ++i)
                        me->SummonCreature(NPC_RAVENOUS_SPAWN, me->GetRandomNearPosition(30.0f), TEMPSUMMON_CORPSE_TIMED_DESPAWN, 30s);
                    break;
                }
                case EVENT_HUNGERING_BELLOWS:
                {
                    DoCastAOE(SPELL_HUNGERING_BELLOWS);
                    DoCastSelf(SPELL_INSATIABLE_RAGE, true);
                    events.ScheduleEvent(EVENT_HUNGERING_BELLOWS, 12s);
                    break;
                }
                default:
                    break;
            }

            if (me->HasUnitState(UNIT_STATE_CASTING))
                return;
        }
    }

private:
    uint8 _juggernautChargesDone;
    bool _inFeedingFrenzy;
};

// 216205 - Ravenous Spawn
struct npc_ulgrax_ravenous_spawn : public ScriptedAI
{
    npc_ulgrax_ravenous_spawn(Creature* creature) : ScriptedAI(creature), _instance(creature->GetInstanceScript()) { }

    void JustEngagedWith(Unit* /*who*/) override
    {
        _scheduler.Schedule(8s, [this](TaskContext& context)
        {
            DoCastVictim(SPELL_DISEMBOWEL);
            context.Repeat(10s);
        });
    }

    void JustDied(Unit* /*killer*/) override
    {
        DoCastSelf(SPELL_CHUNKY_VISCERA, true);

        if (!_instance)
            return;

        // Simplification of the retail viscera-carry mechanic: a spawn dying
        // inside the arena is treated as immediately fed to Ulgrax.
        if (Creature* ulgrax = _instance->GetCreature(DATA_ULGRAX_THE_DEVOURER))
            ulgrax->AI()->SetData(DATA_RAVENOUS_SPAWN_CONSUMED, 1);
    }

    void UpdateAI(uint32 diff) override
    {
        _scheduler.Update(diff);

        if (!UpdateVictim())
            return;
    }

private:
    InstanceScript* _instance;
    TaskScheduler _scheduler;
};

// 451409 - Swallowing Darkness
class spell_ulgrax_the_devourer_swallowing_darkness_intro : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SWALLOWING_DARKNESS_TELEPORT });
    }

    void HandleHit(SpellEffIndex /*effIndex*/)
    {
        Unit* caster = GetCaster();
        caster->CastSpell(caster, SPELL_SWALLOWING_DARKNESS_TELEPORT, true);
    }

    void Register() override
    {
        OnEffectHitTarget += SpellEffectFn(spell_ulgrax_the_devourer_swallowing_darkness_intro::HandleHit, EFFECT_0, SPELL_EFFECT_DUMMY);
    }
};

// 451411 - Swallowing Darkness
class spell_ulgrax_the_devourer_swallowing_darkness_teleport : public SpellScript
{
    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_SWALLOWING_DARKNESS_DAMAGE });
    }

    void SetDest(SpellDestination& dest)
    {
        dest.Relocate(UlgraxStartCombatPosition);
    }

    void HandleAfterHit()
    {
        Unit* caster = GetCaster();
        caster->CastSpell(caster, SPELL_SWALLOWING_DARKNESS_DAMAGE, true);
    }

    void Register() override
    {
        OnDestinationTargetSelect += SpellDestinationTargetSelectFn(spell_ulgrax_the_devourer_swallowing_darkness_teleport::SetDest, EFFECT_0, TARGET_DEST_NEARBY_ENTRY);
        AfterHit += SpellHitFn(spell_ulgrax_the_devourer_swallowing_darkness_teleport::HandleAfterHit);
    }
};

// 434697 - Brutal Crush
class spell_ulgrax_the_devourer_brutal_crush : public SpellScript
{
    static constexpr uint8 TENDERIZED_STACKS = 20;

    bool Validate(SpellInfo const* /*spellInfo*/) override
    {
        return ValidateSpellInfo({ SPELL_TENDERIZED });
    }

    void HandleAfterHit()
    {
        Unit* caster = GetCaster();
        Unit* target = GetHitUnit();
        if (!caster || !target)
            return;

        caster->CastSpell(target, SPELL_TENDERIZED, CastSpellExtraArgsInit{
            .TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
            .TriggeringSpell = GetSpell()
        });

        if (Aura* tenderized = target->GetAura(SPELL_TENDERIZED, caster->GetGUID()))
            tenderized->SetStackAmount(TENDERIZED_STACKS);
    }

    void Register() override
    {
        AfterHit += SpellHitFn(spell_ulgrax_the_devourer_brutal_crush::HandleAfterHit);
    }
};

void AddSC_boss_ulgrax_the_devourer()
{
    RegisterAreaTriggerAI(at_ulgrax_intro);
    RegisterNerubarPalaceCreatureAI(boss_ulgrax_the_devourer);
    RegisterNerubarPalaceCreatureAI(npc_ulgrax_ravenous_spawn);
    RegisterSpellScript(spell_ulgrax_the_devourer_swallowing_darkness_intro);
    RegisterSpellScript(spell_ulgrax_the_devourer_swallowing_darkness_teleport);
    RegisterSpellScript(spell_ulgrax_the_devourer_brutal_crush);
}
