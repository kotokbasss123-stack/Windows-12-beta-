#include "snap_layouts.h"

#include <algorithm>
#include <unordered_map>

namespace w12::compositor {

Layout SnapEngine::coding_layout()
{
    return {"код + терминал", {{0.0, 0.0, 0.62, 1.0}, {0.62, 0.0, 0.38, 1.0}}};
}

Layout SnapEngine::browsing_notes_layout()
{
    return {"браузер + заметки", {{0.0, 0.0, 0.5, 1.0}, {0.5, 0.0, 0.5, 1.0}}};
}

Layout SnapEngine::default_grid(size_t windows)
{
    Layout layout{"сетка", {}};
    const size_t n = std::max<size_t>(windows, 1);
    for (size_t i = 0; i < n; i++) {
        layout.slots.push_back({0.0, 0.0, 1.0 / n, 1.0});
    }
    return layout;
}

Layout SnapEngine::suggest(const std::vector<WindowInfo> &windows) const
{
    std::unordered_map<TaskKind, int> counts;
    for (const auto &w : windows)
        counts[w.kind]++;

    auto dominant = std::max_element(counts.begin(), counts.end(),
        [](const auto &a, const auto &b) { return a.second < b.second; });

    if (dominant != counts.end()) {
        switch (dominant->first) {
        case TaskKind::Coding:
            if (windows.size() >= 2)
                return coding_layout();
            break;
        case TaskKind::Browsing:
        case TaskKind::Writing:
            if (windows.size() >= 2)
                return browsing_notes_layout();
            break;
        default:
            break;
        }
    }
    return default_grid(windows.size());
}

}
