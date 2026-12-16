#include "spring_animator.h"

#include <cmath>

namespace w12::compositor {

bool SpringAnimator::settled() const
{
    const Vec2 delta = target_ - position_;
    const double speed = std::hypot(velocity_.x, velocity_.y);
    return std::hypot(delta.x, delta.y) < params_.settle_epsilon && speed < params_.settle_epsilon;
}

Vec2 SpringAnimator::step(double dt)
{
    const Vec2 displacement = target_ - position_;
    const Vec2 force = displacement * params_.stiffness - velocity_ * params_.damping;
    velocity_ = velocity_ + force * (dt / params_.mass);
    position_ = position_ + velocity_ * dt;

    if (settled()) {
        position_ = target_;
        velocity_ = {};
    }
    return position_;
}

}
