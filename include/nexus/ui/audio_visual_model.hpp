#pragma once

#include <GDIListModel.hpp>
#include <vector>
#include <string>
#include <cstddef>

namespace nexus::ui::audio_visual {
template <class Value>
std::vector<std::size_t> match_sessions(const std::vector<Value> &previous, const std::vector<Value> &live) {
    std::vector<bool> used(live.size());
    std::vector<std::size_t> matches(previous.size(), live.size());
    for (std::size_t i = 0; i < previous.size(); ++i)
        for (std::size_t j = 0; j < live.size(); ++j)
            if (!used[j] && previous[i].id == live[j].id) {
                matches[i] = j;
                used[j] = true;
                break;
            }
    for (std::size_t i = 0; i < previous.size(); ++i)
        if (matches[i] == live.size() && !previous[i].stable.empty())
            for (std::size_t j = 0; j < live.size(); ++j)
                if (!used[j] && previous[i].stable == live[j].stable) {
                    matches[i] = j;
                    used[j] = true;
                    break;
                }
    return matches;
}

// Resolve session renewal at the application boundary. GDIEngine knows only
// unique visual keys, never COM instances, formats or cached audio values.
template <class Value>
bool plan(const std::vector<Value> &before, const std::vector<Value> &after, std::size_t anchor,
          std::size_t focus, gdi_engine::ListReconciliation &out) {
    auto matches = match_sessions(before, after);
    std::vector<std::wstring> old_keys, new_keys;
    old_keys.reserve(before.size());
    new_keys.reserve(after.size());
    for (const auto &a : after)
        new_keys.push_back(a.id);
    for (std::size_t i = 0; i < before.size(); ++i)
        old_keys.push_back(matches[i] < after.size() ? after[matches[i]].id : before[i].id);
    return gdi_engine::reconcile_list_rows(old_keys, new_keys, out, anchor, focus);
}
}
