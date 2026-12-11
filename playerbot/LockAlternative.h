#pragma once

namespace ai
{
    template<class Lock>
    bool HasItemKeyAlternative(const Lock& lock, unsigned itemType)
    {
        for (int i = 0; i < 8; ++i)
            if (lock.Type[i] == itemType && lock.Index[i])
                return true;
        return false;
    }

    // Lock.dbc cases are alternatives. Prefer an owned key over a skill so
    // callers can use its real item spell without also requiring lockpicking.
    // Empty and unsupported cases are not evidence that a lock is open.
    template<class Lock, class HasItem, class CanUseSkill>
    int SelectLockAlternative(const Lock& lock, unsigned itemType, unsigned skillType,
        HasItem hasItem, CanUseSkill canUseSkill)
    {
        for (int i = 0; i < 8; ++i)
            if (lock.Type[i] == itemType && lock.Index[i] && hasItem(lock.Index[i]))
                return i;

        for (int i = 0; i < 8; ++i)
            if (lock.Type[i] == skillType && canUseSkill(lock.Index[i], lock.Skill[i]))
                return i;

        return -1;
    }
}
