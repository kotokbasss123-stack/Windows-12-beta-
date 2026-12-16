#include "window_group.h"

#include <algorithm>

namespace w12::compositor {

void GroupStore::save(const WindowGroup &group)
{
    auto it = std::find_if(groups_.begin(), groups_.end(),
        [&](const WindowGroup &g) { return g.name == group.name; });
    if (it != groups_.end())
        *it = group;
    else
        groups_.push_back(group);
}

std::optional<WindowGroup> GroupStore::restore(const std::string &name) const
{
    auto it = std::find_if(groups_.begin(), groups_.end(),
        [&](const WindowGroup &g) { return g.name == name; });
    if (it == groups_.end())
        return std::nullopt;
    return *it;
}

std::vector<std::string> GroupStore::names() const
{
    std::vector<std::string> out;
    out.reserve(groups_.size());
    for (const auto &g : groups_)
        out.push_back(g.name);
    return out;
}

}
