#pragma once

#include "config.h"

#include <algorithm>
#include <map>

// Par périphérique, conserver la destination choisie à l'appui jusqu'au
// relâchement, même si le focus change entre les deux événements.
class PressedKeys {
    std::map<int, int> held;

    bool inUse(int target) const
    {
        return std::any_of(held.begin(), held.end(), [target](auto &key) { return key.second == target; });
    }

public:
    bool pressed(int source) const { return held.contains(source); }

    int route(int source, int value, int target)
    {
        if (value == 1) {
            const bool duplicate = inUse(target);
            const bool inserted = held.emplace(source, target).second;
            return inserted && !duplicate ? target : NOTHING;
        }
        auto it = held.find(source);
        if (it == held.end()) return source;
        const int sent = it->second;
        if (value == 0) {
            held.erase(it);
            if (inUse(sent)) return NOTHING;
        }
        return sent;
    }

    std::vector<int> cancelMappings()
    {
        std::vector<int> releases;
        for (auto &[source, target] : held) {
            if (source == target || target == NOTHING) continue;
            const int sent = target;
            target = NOTHING; // ignorer les répétitions jusqu'au prochain appui
            if (!inUse(sent)) releases.push_back(sent);
        }
        return releases;
    }
};
