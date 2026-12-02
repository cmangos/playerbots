
#include "playerbot/playerbot.h"
#include "ConserveManaStrategy.h"
#include "playerbot/PlayerbotAIConfig.h"
#include "playerbot/strategy/actions/GenericSpellActions.h"
#include "playerbot/ServerFacade.h"

using namespace ai;

float ConserveManaMultiplier::GetValue(Action* action)
{
    if (action == NULL) return 1.0f;

    uint8 health = AI_VALUE2(uint8, "health", "self target");
    uint8 targetHealth = AI_VALUE2(uint8, "health", "current target");
    uint8 mana = AI_VALUE2(uint8, "mana", "self target");
    bool hasMana = AI_VALUE2(bool, "has mana", "self target");
    bool mediumMana = hasMana && mana < sPlayerbotAIConfig.mediumMana;

    std::string name = action->getName();

    if (health < sPlayerbotAIConfig.lowHealth)
        return 1.0f;

    Unit* target = ai->GetUnit(AI_VALUE(ObjectGuid, "current target"));
    if (action->GetTarget() != target)
        return 1.0f;

    CastSpellAction* spellAction = dynamic_cast<CastSpellAction*>(action);
    if (!spellAction)
        return 1.0f;

    std::string spell = spellAction->getName();
    uint32 spellId = AI_VALUE2(uint32, "spell id", spell);
    const SpellEntry* const spellInfo = sServerFacade.LookupSpellInfo(spellId);
    if (!spellInfo || spellInfo->powerType != POWER_MANA)
        return 1.0f;

    if (mediumMana && dynamic_cast<CastBuffSpellAction*>(action))
        return 0.0f;

    if (target)
    {
        if (((int)target->GetLevel() - (int)bot->GetLevel()) >= 0)
            return 1.0f;
    }

    return 1.0f;
}

float HealerAutoSaveManaMultiplier::GetValue(Action* action)
{
    if (!action)
        return 1.0f;

    uint8 mana = AI_VALUE2(uint8, "mana", "self target");
    if (mana > sPlayerbotAIConfig.saveManaThreshold)
        return 1.0f;

    if (!ai->ContainsStrategy(STRATEGY_TYPE_HEAL))
        return 1.0f;

    CastHealingSpellAction* healingAction = dynamic_cast<CastHealingSpellAction*>(action);
    if (!healingAction)
    {
        if (!bot->GetGroup())
            return 1.0f;

        CastSpellAction* spellAction = dynamic_cast<CastSpellAction*>(action);
        const SpellEntry* spell = spellAction ? sServerFacade.LookupSpellInfo(spellAction->GetSpellID()) : nullptr;
        if (spell && spell->powerType == POWER_MANA && (spell->manaCost || spell->ManaCostPercentage) &&
            !IsSpellHaveEffect(spell, SPELL_EFFECT_INTERRUPT_CAST) &&
            (IsSpellHaveEffect(spell, SPELL_EFFECT_SCHOOL_DAMAGE) || IsSpellHaveAura(spell, SPELL_AURA_PERIODIC_DAMAGE)))
            return 0.0f;

        return 1.0f;
    }

    Unit* target = action->GetTarget();
    if (!target)
        return 1.0f;

    Player* targetPlayer = target->IsPlayer() ? (Player*)target : nullptr;
    bool isTank = targetPlayer ? PlayerbotAI::IsTank(targetPlayer) : false;
    uint8 health = (uint8)target->GetHealthPercent();
    HealingManaEfficiency manaEfficiency = healingAction->manaEfficiency;
    float estAmount = healingAction->estAmount;
    float lossAmount = 100 - health;

    if (isTank)
    {
        estAmount /= 1.5f;
        if (health >= sPlayerbotAIConfig.mediumHealth &&
            (lossAmount < estAmount || manaEfficiency <= HealingManaEfficiency::MEDIUM))
            return 0.0f;
        if (health >= sPlayerbotAIConfig.lowHealth &&
            (lossAmount < estAmount || manaEfficiency <= HealingManaEfficiency::LOW))
            return 0.0f;
    }
    else
    {
        if (health >= sPlayerbotAIConfig.mediumHealth &&
            (lossAmount < estAmount || manaEfficiency <= HealingManaEfficiency::MEDIUM))
            return 0.0f;
        if (health >= sPlayerbotAIConfig.criticalHealth &&
            (lossAmount < estAmount || manaEfficiency <= HealingManaEfficiency::LOW))
            return 0.0f;
    }

    return 1.0f;
}

void ConserveManaStrategy::InitCombatMultipliers(std::list<Multiplier*> &multipliers)
{
    multipliers.push_back(new ConserveManaMultiplier(ai));
    multipliers.push_back(new HealerAutoSaveManaMultiplier(ai));
}
