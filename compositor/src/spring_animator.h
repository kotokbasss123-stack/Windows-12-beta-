#pragma once

namespace w12::compositor {

struct Vec2 {
    double x = 0.0;
    double y = 0.0;
    Vec2 operator+(const Vec2 &o) const { return {x + o.x, y + o.y}; }
    Vec2 operator-(const Vec2 &o) const { return {x - o.x, y - o.y}; }
    Vec2 operator*(double s) const { return {x * s, y * s}; }
};

struct SpringParams {
    double stiffness = 170.0;
    double damping = 22.0;
    double mass = 1.0;
    static constexpr double settle_epsilon = 0.001;
};

class SpringAnimator {
public:
    explicit SpringAnimator(SpringParams params = {}) : params_(params) {}

    void set_target(const Vec2 &target) { target_ = target; }
    void set_position(const Vec2 &position) { position_ = position; }

    Vec2 position() const { return position_; }
    Vec2 velocity() const { return velocity_; }
    bool settled() const;

    Vec2 step(double dt);

private:
    SpringParams params_;
    Vec2 position_;
    Vec2 velocity_;
    Vec2 target_;
};

}
