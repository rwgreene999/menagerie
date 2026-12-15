#include "Murmuration.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace menagerie {
namespace {

float smoothstep(float t)
{
    t = std::clamp(t, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

const std::array<const char*, static_cast<int>(MenageriePattern::Count)> kLabels = {
    "Drift", "Swirl", "Pulse",  "Scatter", "Orbit",
    "Ribbon", "Vortex", "Wander", "Cascade", "Helix",
};

bool isCircularPattern(MenageriePattern pattern)
{
    return pattern == MenageriePattern::Swirl || pattern == MenageriePattern::Orbit
           || pattern == MenageriePattern::Vortex || pattern == MenageriePattern::Helix;
}

const std::array<MenageriePattern, 6> kIdlePatterns = {
    MenageriePattern::Drift,
    MenageriePattern::Pulse,
    MenageriePattern::Scatter,
    MenageriePattern::Ribbon,
    MenageriePattern::Wander,
    MenageriePattern::Cascade,
};

} // namespace

QString patternLabel(MenageriePattern pattern)
{
    const int index = static_cast<int>(pattern);
    if (index < 0 || index >= static_cast<int>(kLabels.size())) {
        return QStringLiteral("Drift");
    }
    return QString::fromLatin1(kLabels.at(static_cast<std::size_t>(index)));
}

Murmuration::Murmuration(quint32 seed)
    : rng_(seed)
{
    reset();
}

void Murmuration::reset()
{
    current_ = MenageriePattern::Drift;
    previous_ = current_;
    timer_ = durationForPattern(current_);
    blendTimer_ = blendDuration_;
    phase_ = 0.0f;
    wanderAngle_ = randomRange(0.0f, 6.2831853f);
    wanderSpeed_ = randomRange(0.35f, 0.9f);
    idle_ = false;
    locked_ = false;
}

void Murmuration::update(float deltaSeconds)
{
    const float dt = std::clamp(deltaSeconds, 0.0f, 0.1f);
    phase_ += dt;
    wanderAngle_ += wanderSpeed_ * dt + 0.35f * std::sin(phase_ * 0.9f) * dt;

    if (!locked_) {
        timer_ -= dt;
        if (timer_ <= 0.0f) {
            chooseNextPattern();
        }
    }

    blendTimer_ = std::min(blendTimer_ + dt, blendDuration_);
}

Vec2 Murmuration::steering(const Vec2& position, const Vec2& center, float referenceRadius) const
{
    const Vec2 current = patternSteering(current_, position, center, referenceRadius);
    if (blendTimer_ >= blendDuration_ || previous_ == current_) {
        return current;
    }

    const Vec2 previous = patternSteering(previous_, position, center, referenceRadius);
    const float t = smoothstep(blendTimer_ / blendDuration_);
    return lerp(previous, current, t);
}

float Murmuration::blend() const
{
    return smoothstep(blendTimer_ / blendDuration_);
}

float Murmuration::durationForPattern(MenageriePattern pattern)
{
    float minimum = minimumSeconds_;
    float maximum = maximumSeconds_;
    switch (pattern) {
    case MenageriePattern::Pulse:
        // Short-lived burst: no more than 2 seconds.
        minimum = std::min(minimum, 1.0f);
        maximum = std::min(maximum, 2.0f);
        break;
    case MenageriePattern::Scatter:
        // Half the normal steering-pattern time.
        minimum *= 0.5f;
        maximum *= 0.5f;
        break;
    default:
        break;
    }
    minimum = std::max(0.01f, minimum);
    maximum = std::max(minimum, maximum);
    return randomRange(minimum, maximum);
}

void Murmuration::chooseNextPattern()
{
    if (locked_) {
        return;
    }
    previous_ = current_;
    MenageriePattern next = current_;
    if (idle_) {
        const unsigned count = static_cast<unsigned>(kIdlePatterns.size());
        while (next == current_) {
            next = kIdlePatterns.at(static_cast<std::size_t>(rng_() % count));
        }
    } else {
        const unsigned count = static_cast<unsigned>(MenageriePattern::Count);
        while (next == current_) {
            next = static_cast<MenageriePattern>(rng_() % count);
        }
    }
    current_ = next;
    timer_ = durationForPattern(current_);
    blendTimer_ = 0.0f;
    wanderSpeed_ = randomRange(0.3f, 1.25f);
    wanderAngle_ += randomRange(0.4f, 1.6f);
}

void Murmuration::setPattern(MenageriePattern pattern)
{
    previous_ = current_;
    current_ = pattern;
    blendTimer_ = blendDuration_;
    timer_ = durationForPattern(current_);
}

void Murmuration::lockPattern(MenageriePattern pattern)
{
    locked_ = true;
    if (pattern != current_) {
        previous_ = current_;
        current_ = pattern;
        blendTimer_ = 0.0f;
    }
}

void Murmuration::unlockPattern()
{
    if (!locked_) {
        return;
    }
    locked_ = false;
    timer_ = durationForPattern(current_);
    if (idle_ && isCircularPattern(current_)) {
        // Resume the idle rule straight away if the locked pattern was a loop.
        chooseNextPattern();
    }
}

void Murmuration::setIdle(bool idle)
{
    if (idle_ == idle) {
        return;
    }
    idle_ = idle;
    if (!locked_ && idle_ && isCircularPattern(current_)) {
        // Blend away from a loop as soon as the pointer goes quiet.
        chooseNextPattern();
    }
}

void Murmuration::setTimingForTest(float minimumSeconds, float maximumSeconds, float blendSeconds)
{
    minimumSeconds_ = std::max(0.01f, minimumSeconds);
    maximumSeconds_ = std::max(minimumSeconds_, maximumSeconds);
    blendDuration_ = std::max(0.01f, blendSeconds);
    timer_ = std::min(timer_, minimumSeconds_);
    blendTimer_ = blendDuration_;
}

Vec2 Murmuration::patternSteering(MenageriePattern pattern,
                                  const Vec2& position,
                                  const Vec2& center,
                                  float referenceRadius) const
{
    Vec2 offset = position - center;
    float distance = offset.length();
    Vec2 radial = distance > 0.001f ? offset / distance : Vec2(1.0f, 0.0f);
    const Vec2 tangent(-radial.y, radial.x);
    const float radius = std::max(1.0f, referenceRadius);

    switch (pattern) {
    case MenageriePattern::Drift: {
        const Vec2 direction(std::cos(wanderAngle_), std::sin(wanderAngle_));
        return direction * (0.8f + 0.2f * std::sin(phase_ * 0.4f));
    }
    case MenageriePattern::Swirl:
        return tangent * (0.9f + 0.15f * std::sin(phase_ * 1.3f)) + radial * 0.08f;
    case MenageriePattern::Pulse: {
        const float wave = std::sin(phase_ * 1.4f);
        // Push outward twice as strongly as it pulls inward.
        const float magnitude = wave >= 0.0f ? wave * 1.4f : wave * 0.7f;
        return radial * magnitude;
    }
    case MenageriePattern::Scatter:
        return radial * 1.0f;
    case MenageriePattern::Orbit: {
        const float correction = std::clamp((radius - distance) / radius, -1.0f, 1.0f);
        return tangent * 0.95f + radial * correction * 0.9f;
    }
    case MenageriePattern::Ribbon: {
        const float wave = std::sin((position.x - center.x) * 0.012f + phase_ * 1.1f);
        return Vec2(0.72f * std::cos(wanderAngle_ * 0.35f), wave * 0.78f);
    }
    case MenageriePattern::Vortex:
        return tangent * 1.12f + radial * -0.27f;
    case MenageriePattern::Wander: {
        const Vec2 direction(std::cos(wanderAngle_), std::sin(wanderAngle_));
        return direction * (0.75f + 0.25f * std::sin(phase_ * 0.7f));
    }
    case MenageriePattern::Cascade: {
        // A travelling wave that flows downward with a sideways ripple.
        const float wave = std::sin((position.x - center.x) * 0.016f - phase_ * 1.8f);
        return Vec2(wave * 0.85f, 0.65f);
    }
    case MenageriePattern::Helix: {
        // Corkscrew: tangential swirl plus a vertical bob along the body.
        const float bob = std::sin(phase_ * 2.1f + (position.y - center.y) * 0.011f);
        return tangent * 0.90f + Vec2(0.0f, bob * 0.80f);
    }
    case MenageriePattern::Count:
        break;
    }
    return Vec2();
}

float Murmuration::randomRange(float minimum, float maximum)
{
    std::uniform_real_distribution<float> distribution(minimum, maximum);
    return distribution(rng_);
}

} // namespace menagerie
