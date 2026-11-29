#pragma once
#include "playerbot/strategy/Value.h"

class Unit;

namespace ai
{
    class HealthValue : public Uint8CalculatedValue, public Qualified
    {
    public:
        HealthValue(PlayerbotAI* ai, std::string name = "health") : Uint8CalculatedValue(ai, name), Qualified() {}

        Unit* GetTarget()
        {
            AiObjectContext* ctx = AiObject::context;
            return ai->GetUnit(ctx->GetValue<ObjectGuid>(qualifier)->Get());
        }

        virtual uint8 Calculate() override;
    };

    class IsDeadValue : public BoolCalculatedValue, public Qualified
    {
    public:
        IsDeadValue(PlayerbotAI* ai, std::string name = "dead") : BoolCalculatedValue(ai, name), Qualified() {}

        Unit* GetTarget()
        {
            AiObjectContext* ctx = AiObject::context;
            return ai->GetUnit(ctx->GetValue<ObjectGuid>(qualifier)->Get());
        }

        virtual bool Calculate() override;
    };

    class PetIsDeadValue : public BoolCalculatedValue
    {
    public:
        PetIsDeadValue(PlayerbotAI* ai, std::string name = "pet dead") : BoolCalculatedValue(ai, name) {}
        virtual bool Calculate() override;
    };

    class PetIsHappyValue : public BoolCalculatedValue
    {
    public:
        PetIsHappyValue(PlayerbotAI* ai, std::string name = "pet happy") : BoolCalculatedValue(ai, name) {}
        virtual bool Calculate() override;
    };

    class RageValue : public Uint8CalculatedValue, public Qualified
    {
    public:
        RageValue(PlayerbotAI* ai, std::string name = "rage") : Uint8CalculatedValue(ai, name), Qualified() {}

        Unit* GetTarget()
        {
            AiObjectContext* ctx = AiObject::context;
            return ai->GetUnit(ctx->GetValue<ObjectGuid>(qualifier)->Get());
        }

        virtual uint8 Calculate() override;
    };

    class EnergyValue : public Uint8CalculatedValue, public Qualified
    {
    public:
        EnergyValue(PlayerbotAI* ai, std::string name = "energy") : Uint8CalculatedValue(ai, name), Qualified() {}

        Unit* GetTarget()
        {
            AiObjectContext* ctx = AiObject::context;
            return ai->GetUnit(ctx->GetValue<ObjectGuid>(qualifier)->Get());
        }

        virtual uint8 Calculate() override;
    };

    class ManaValue : public Uint8CalculatedValue, public Qualified
    {
    public:
        ManaValue(PlayerbotAI* ai, std::string name = "mana") : Uint8CalculatedValue(ai, name), Qualified() {}

        Unit* GetTarget()
        {
            AiObjectContext* ctx = AiObject::context;
            return ai->GetUnit(ctx->GetValue<ObjectGuid>(qualifier)->Get());
        }

        virtual uint8 Calculate() override;
    };

    class HasManaValue : public BoolCalculatedValue, public Qualified
    {
    public:
        HasManaValue(PlayerbotAI* ai, std::string name = "has mana") : BoolCalculatedValue(ai, name), Qualified() {}

        Unit* GetTarget()
        {
            AiObjectContext* ctx = AiObject::context;
            return ai->GetUnit(ctx->GetValue<ObjectGuid>(qualifier)->Get());
        }

        virtual bool Calculate() override;
    };

    class ComboPointsValue : public Uint8CalculatedValue, public Qualified
    {
    public:
        ComboPointsValue(PlayerbotAI* ai, std::string name = "combo points") : Uint8CalculatedValue(ai, name), Qualified() {}

        Unit* GetTarget()
        {
            AiObjectContext* ctx = AiObject::context;
            return ai->GetUnit(ctx->GetValue<ObjectGuid>(qualifier)->Get());
        }

        virtual uint8 Calculate() override;
    };

    class IsMountedValue : public BoolCalculatedValue, public Qualified
    {
    public:
        IsMountedValue(PlayerbotAI* ai, std::string name = "mounted") : BoolCalculatedValue(ai, name), Qualified() {}

        Unit* GetTarget()
        {
            AiObjectContext* ctx = AiObject::context;
            return ai->GetUnit(ctx->GetValue<ObjectGuid>(qualifier)->Get());
        }

        virtual bool Calculate() override;
    };

    class IsInCombatValue : public MemoryCalculatedValue<bool>, public Qualified
    {
    public:
        IsInCombatValue(PlayerbotAI* ai, std::string name = "combat") : MemoryCalculatedValue(ai, name), Qualified() {}

        Unit* GetTarget()
        {
            AiObjectContext* ctx = AiObject::context;
            return ai->GetUnit(ctx->GetValue<ObjectGuid>(qualifier)->Get());
        }

        virtual bool EqualToLast(bool value) override { return value == lastValue; }
        virtual bool Calculate() override;

        virtual std::string Format() override
        {
            return this->Calculate() ? "true" : "false";
        }
    };

    class BagSpaceValue : public Uint8CalculatedValue
    {
    public:
        BagSpaceValue(PlayerbotAI* ai, std::string name = "bag space") : Uint8CalculatedValue(ai, name) {}
        virtual uint8 Calculate() override;
    };

    class BankSpaceValue : public Uint8CalculatedValue
    {
    public:
        BankSpaceValue(PlayerbotAI* ai, std::string name = "bank space") : Uint8CalculatedValue(ai, name) {}
        virtual uint8 Calculate() override;
    };

    class DurabilityValue : public Uint8CalculatedValue
    {
    public:
        DurabilityValue(PlayerbotAI* ai, std::string name = "durability") : Uint8CalculatedValue(ai, name) {}
        virtual uint8 Calculate() override;
    };

    class DurabilityInventoryValue : public Uint8CalculatedValue
    {
    public:
        DurabilityInventoryValue(PlayerbotAI* ai, std::string name = "durability inventory") : Uint8CalculatedValue(ai, name) {}
        virtual uint8 Calculate() override;
    };

    class LowestDurabilityValue : public Uint8CalculatedValue
    {
    public:
        LowestDurabilityValue(PlayerbotAI* ai, std::string name = "lowest durability") : Uint8CalculatedValue(ai, name) {}
        virtual uint8 Calculate() override;
    };

     class SpeedValue : public Uint8CalculatedValue, public Qualified
    {
    public:
        SpeedValue(PlayerbotAI* ai, std::string name = "speed") : Uint8CalculatedValue(ai, name), Qualified() {}

        Unit* GetTarget()
        {
            AiObjectContext* ctx = AiObject::context;
            return ai->GetUnit(ctx->GetValue<ObjectGuid>(qualifier)->Get());
        }

        virtual uint8 Calculate() override;
    };

    class IsInGroupValue : public BoolCalculatedValue
    {
    public:
        IsInGroupValue(PlayerbotAI* ai, std::string name = "in group") : BoolCalculatedValue(ai, name) {}
        virtual bool Calculate() override { return bot->GetGroup(); }
    };

    class DeathCountValue : public ManualSetValue<uint32>
    {
    public:
        DeathCountValue(PlayerbotAI* ai, std::string name = "death count") : ManualSetValue<uint32>(ai, 0, name) {}

        virtual std::string Format() override
        {
            std::ostringstream out; out << (int)this->value;
            return out.str();
        }
    };


    class ExperienceValue : public MemoryCalculatedValue<uint32>
    {
    public:
        ExperienceValue(PlayerbotAI* ai, std::string name = "experience", uint32 checkInterval = 60) : MemoryCalculatedValue<uint32>(ai, name, checkInterval) {}
        virtual bool EqualToLast(uint32 value) override { return value != lastValue; }
        virtual uint32 Calculate() override { return bot->GetUInt32Value(PLAYER_XP);}

        virtual std::string Format() override
        {
            std::ostringstream out; out << (int)this->Calculate() << " last change:" << LastChangeDelay() << "s";
            return out.str();
        }
    };

    class ProgressValue : public MemoryCalculatedValue<uint32>
    {
    public:
        ProgressValue(PlayerbotAI* ai, std::string name = "progress", uint32 checkInterval = 20) : MemoryCalculatedValue<uint32>(ai, name, checkInterval) {}
        virtual bool EqualToLast(uint32 value) override { return value == lastValue; }
        virtual uint32 Calculate() override;
        virtual std::string Format() override;

        struct Snapshot
        {
            uint32 xp = 0;
            uint32 money = 0;
            uint32 questObjectives = 0;
            uint32 kills = 0;
            uint32 items = 0;

            bool operator==(Snapshot const& other) const
            {
                return xp == other.xp && money == other.money && questObjectives == other.questObjectives && kills == other.kills && items == other.items;
            }
        };

        Snapshot SnapshotNow();

    private:
        Snapshot lastSnapshot;
        uint32 changeCount = 0;
    };

    class HonorValue : public ExperienceValue
    {
    public:
        HonorValue(PlayerbotAI* ai, std::string name = "honor", uint32 checkInterval = 60) : ExperienceValue(ai, name, checkInterval) {}
        virtual bool EqualToLast(uint32 value) override { return value != lastValue; }
        virtual uint32 Calculate() override { return bot->GetUInt32Value(PLAYER_FIELD_LIFETIME_HONORABLE_KILLS); }        
    };
}
