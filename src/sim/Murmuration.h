#pragma once

#include "core/Vec2.h"

#include <QString>
#include <random>

namespace menagerie {

enum class MenageriePattern {
    Drift,
    Swirl,
    Pulse,
    Scatter,
    Orbit,
    Ribbon,
    Vortex,
    Wander,
    Cascade,
    Helix,
    Count
};

QString patternLabel(MenageriePattern pattern);

// Chooses group movement patterns and blends between them over a short
// transition, so the flock changes style without snapping.
class Murmuration {
public:
    explicit Murmuration(quint32 seed = 0x5eed1234u);

    void reset();
    void update(float deltaSeconds);

    // Unit-ish steering vector for a bird at `position`; `center` is the flock
    // centroid and `referenceRadius` the current spread of the flock.
    Vec2 steering(const Vec2& position, const Vec2& center, float referenceRadius) const;

    MenageriePattern pattern() const { return current_; }
    MenageriePattern previousPattern() const { return previous_; }
    float blend() const;

    void chooseNextPattern();
    void setPattern(MenageriePattern pattern);

    // Hold one pattern indefinitely, or resume the normal timed rotation.
    void lockPattern(MenageriePattern pattern);
    void unlockPattern();
    bool isLocked() const { return locked_; }

    // When idle, avoid closed circular patterns (Swirl, Orbit, Vortex) and
    // switch away from one promptly.  The normal full pattern set resumes when
    // the pointer starts moving again.
    void setIdle(bool idle);
    bool isIdle() const { return idle_; }

    // Shorten the intervals so the unit tests can observe transitions quickly.
    void setTimingForTest(float minimumSeconds, float maximumSeconds, float blendSeconds);

private:
    Vec2 patternSteering(MenageriePattern pattern,
                         const Vec2& position,
                         const Vec2& center,
                         float referenceRadius) const;
    float durationForPattern(MenageriePattern pattern);
    float randomRange(float minimum, float maximum);

    std::mt19937 rng_;
    MenageriePattern current_ = MenageriePattern::Drift;
    MenageriePattern previous_ = MenageriePattern::Drift;
    float timer_ = 8.75f;
    float blendTimer_ = 1.6f;
    float blendDuration_ = 1.6f;
    float minimumSeconds_ = 8.75f;
    float maximumSeconds_ = 17.5f;
    float phase_ = 0.0f;
    float wanderAngle_ = 0.0f;
    float wanderSpeed_ = 0.55f;
    bool idle_ = false;
    bool locked_ = false;
};

} // namespace menagerie
