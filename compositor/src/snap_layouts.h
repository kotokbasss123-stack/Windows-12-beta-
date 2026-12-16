#pragma once

#include <cstdint>

#include <string>
#include <vector>

namespace w12::compositor {

struct Rect {
    double x = 0.0;
    double y = 0.0;
    double w = 0.0;
    double h = 0.0;
};

enum class TaskKind {
    Unknown,
    Coding,
    Browsing,
    Writing,
    Meeting,
    Gaming
};

struct WindowInfo {
    uint64_t id = 0;
    TaskKind kind = TaskKind::Unknown;
    std::string title;
};

struct Layout {
    std::string name;
    std::vector<Rect> slots;
};

class SnapEngine {
public:
    Layout suggest(const std::vector<WindowInfo> &windows) const;

private:
    static Layout coding_layout();
    static Layout browsing_notes_layout();
    static Layout default_grid(size_t windows);
};

}
