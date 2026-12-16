#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace w12::compositor {

struct WindowRef {
    uint64_t id = 0;
    double x = 0.0;
    double y = 0.0;
    double w = 0.0;
    double h = 0.0;
    uint32_t desktop = 0;
};

struct WindowGroup {
    std::string name;
    std::vector<WindowRef> windows;
};

class GroupStore {
public:
    void save(const WindowGroup &group);
    std::optional<WindowGroup> restore(const std::string &name) const;
    std::vector<std::string> names() const;

private:
    std::vector<WindowGroup> groups_;
};

}
