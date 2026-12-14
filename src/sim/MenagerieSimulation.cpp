#include "MenagerieSimulation.h"

#include "MenagerieSettings.h"

#include <algorithm>
#include <cmath>

namespace menagerie {
namespace {

constexpr float kNeighborRadius = 74.0f;
constexpr float kSeparationRadius = 22.0f;
constexpr float kBirdSpeed = 132.0f;
constexpr float kBirdForce = 470.0f;
constexpr float kEdgeMargin = 70.0f;
constexpr float kTwoPi = 6.28318530718f;
constexpr float kHalfPi = 1.57079632679f;

// Pointer attraction fades once the mouse has been still for a while.  The
// fade avoids a rotating ring around a parked cursor and lets the murmuration
// patterns take over naturally.
constexpr float kMouseIdleSpeed = 30.0f;
constexpr float kMouseIdleFadeStart = 2.4f;
constexpr float kMouseIdleFadeEnd = 5.2f;

float smoothstep(float t)
{
    t = std::clamp(t, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

float randomRange(std::mt19937& rng, float minimum, float maximum)
{
    std::uniform_real_distribution<float> distribution(minimum, maximum);
    return distribution(rng);
}

} // namespace

MenagerieSimulation::MenagerieSimulation()
    : murmuration_()
{
    mouse_ = Vec2(static_cast<float>(bounds_.center().x()),
                  static_cast<float>(bounds_.center().y()));
}

void MenagerieSimulation::reset(int wantedCount, const QRectF& bounds, quint32 seed)
{
    const int wanted = clampBirdCount(wantedCount);
    if (bounds.width() > 1.0 && bounds.height() > 1.0) {
        bounds_ = bounds.normalized();
    }
    mouse_ = Vec2(static_cast<float>(bounds_.center().x()),
                  static_cast<float>(bounds_.center().y()));
    mouseIdleSeconds_ = 0.0f;
    gather_ = 0.0f;

    rng_.seed(seed);
    murmuration_ = Murmuration(seed ^ 0x9e3779b9u);

    birds_.clear();
    birds_.reserve(static_cast<std::size_t>(wanted));
    for (int i = 0; i < wanted; ++i) {
        addBird();
    }
}

void MenagerieSimulation::setCount(int wantedCount)
{
    const int wanted = clampBirdCount(wantedCount);
    if (wanted == count()) {
        return;
    }
    if (wanted < count()) {
        birds_.resize(static_cast<std::size_t>(wanted));
        return;
    }
    birds_.reserve(static_cast<std::size_t>(wanted));
    while (count() < wanted) {
        addBird();
    }
}

void MenagerieSimulation::setShapeCount(int shapes)
{
    shapeCount_ = std::max(1, shapes);
    for (Bird& bird : birds_) {
        bird.shape %= shapeCount_;
    }
}

void MenagerieSimulation::setBounds(const QRectF& bounds)
{
    if (bounds.width() <= 1.0 || bounds.height() <= 1.0) {
        return;
    }
    bounds_ = bounds.normalized();

    for (Bird& bird : birds_) {
        bird.position.x = std::clamp(bird.position.x,
                                     static_cast<float>(bounds_.left()),
                                     static_cast<float>(bounds_.right()));
        bird.position.y = std::clamp(bird.position.y,
                                     static_cast<float>(bounds_.top()),
                                     static_cast<float>(bounds_.bottom()));
    }
}

void MenagerieSimulation::setMouse(const Vec2& position, float speedPixelsPerSecond)
{
    mouse_ = position;
    mouseSpeed_ = std::max(0.0f, speedPixelsPerSecond);
}

void MenagerieSimulation::setSpeedMultiplier(float multiplier)
{
    speedMultiplier_ = std::clamp(multiplier, static_cast<float>(kMinSpeed),
                                  static_cast<float>(kMaxSpeed));
}

void MenagerieSimulation::setNeighborCap(int cap)
{
    neighborCap_ = clampNeighborCap(cap);
}

void MenagerieSimulation::setMouseTolerance(float tolerance)
{
    mouseTolerance_ = static_cast<float>(clampMouseTolerance(static_cast<double>(tolerance)));
}

void MenagerieSimulation::update(float deltaSeconds)
{
    const float dt = std::clamp(deltaSeconds, 0.0f, 0.05f);
    if (birds_.empty() || dt <= 0.0f) {
        return;
    }

    // Fast pointer movement makes the flock bunch up around the cursor.  The
    // effect eases in and out instead of switching abruptly.
    const float gatherTarget = std::clamp((mouseSpeed_ - 220.0f) / 680.0f, 0.0f, 1.0f);
    gather_ += (gatherTarget - gather_) * std::min(1.0f, dt * 3.2f);

    if (mouseSpeed_ > kMouseIdleSpeed) {
        mouseIdleSeconds_ = 0.0f;
    } else {
        mouseIdleSeconds_ += dt;
    }

    const float idleBlend =
        smoothstep((mouseIdleSeconds_ - kMouseIdleFadeStart)
                   / (kMouseIdleFadeEnd - kMouseIdleFadeStart));
    const float mouseInfluence = 1.0f - idleBlend;
    murmuration_.setIdle(idleBlend >= 0.5f);

    murmuration_.update(dt);

    const Vec2 flockCenter = centroid();
    const float flockRadius = std::max(20.0f, averageDistanceFromCentroid());

    positionBuffer_.resize(birds_.size());
    for (std::size_t i = 0; i < birds_.size(); ++i) {
        positionBuffer_[i] = birds_[i].position;
    }
    grid_.build(positionBuffer_, bounds_, kNeighborRadius);

    const float maxSpeed = kBirdSpeed * speedMultiplier_ * (1.0f + 0.30f * gather_);
    const float maxForce = kBirdForce * speedMultiplier_;

    for (std::size_t index = 0; index < birds_.size(); ++index) {
        Bird& bird = birds_[index];

        neighbors_.clear();
        grid_.query(bird.position, kNeighborRadius, neighbors_, neighborCap_,
                    static_cast<unsigned>(index));

        Vec2 separation;
        Vec2 alignment;
        Vec2 cohesion;
        int neighborCount = 0;

        for (int otherIndex : neighbors_) {
            if (otherIndex < 0 || static_cast<std::size_t>(otherIndex) == index) {
                continue;
            }
            const Bird& other = birds_[static_cast<std::size_t>(otherIndex)];
            const Vec2 offset = bird.position - other.position;
            const float distanceSquared = offset.lengthSquared();
            if (distanceSquared > kNeighborRadius * kNeighborRadius
                || distanceSquared < 1.0e-6f) {
                continue;
            }

            alignment += other.velocity;
            cohesion += other.position;
            ++neighborCount;

            if (distanceSquared < kSeparationRadius * kSeparationRadius) {
                separation += offset / distanceSquared;
            }
        }

        Vec2 acceleration;

        if (separation.lengthSquared() > 1.0e-8f) {
            const Vec2 desired = separation.normalized() * maxSpeed;
            acceleration += (desired - bird.velocity).limited(maxForce) * 1.65f;
        }

        if (neighborCount > 0) {
            const float inverse = 1.0f / static_cast<float>(neighborCount);
            const Vec2 averageVelocity = alignment * inverse;
            if (averageVelocity.lengthSquared() > 1.0e-6f) {
                const Vec2 desired = averageVelocity.normalized() * maxSpeed;
                acceleration += (desired - bird.velocity).limited(maxForce) * 0.72f;
            }

            const Vec2 center = cohesion * inverse;
            const Vec2 desired = (center - bird.position).normalized() * maxSpeed;
            acceleration +=
                (desired - bird.velocity).limited(maxForce) * (0.55f + 1.75f * gather_);
        }

        // Mouse seeking.  It dominates when the pointer is moving quickly so
        // the flock visibly gathers on the cursor.  Once the pointer has been
        // still for a while, the influence fades out so the flock does not keep
        // orbiting a parked cursor.  Members aim for a ring around the pointer
        // (mouseTolerance_) rather than piling directly on top of it.
        const Vec2 toMouse = mouse_ - bird.position;
        const float mouseDistanceSquared = toMouse.lengthSquared();
        if (mouseInfluence > 0.001f && mouseDistanceSquared > 1.0e-6f) {
            const float mouseDistance = std::sqrt(mouseDistanceSquared);
            const float tolerance = mouseTolerance_;
            if (tolerance <= 1.0f || mouseDistance > tolerance) {
                float blend = 1.0f;
                if (tolerance > 1.0f) {
                    const float ramp = std::max(18.0f, tolerance * 0.45f);
                    blend = smoothstep((mouseDistance - tolerance) / ramp);
                }
                const Vec2 desired = toMouse.normalized() * maxSpeed;
                acceleration += (desired - bird.velocity).limited(maxForce)
                                * (0.95f + 2.30f * gather_) * mouseInfluence * blend;
            } else {
                const float ramp = std::max(18.0f, tolerance * 0.45f);
                const float blend = smoothstep((tolerance - mouseDistance) / ramp);
                const Vec2 desired = (toMouse / mouseDistance) * -maxSpeed;
                acceleration += (desired - bird.velocity).limited(maxForce)
                                * (0.90f + 1.10f * gather_) * mouseInfluence * blend;
            }
        } else if (mouseInfluence > 0.001f && mouseTolerance_ > 1.0f) {
            // Exactly on top of the pointer: nudge outward along the heading.
            const Vec2 outward(std::cos(bird.heading), std::sin(bird.heading));
            if (outward.lengthSquared() > 1.0e-6f) {
                acceleration += outward.normalized() * maxForce * 0.90f * mouseInfluence;
            }
        }

        const Vec2 pattern = murmuration_.steering(bird.position, flockCenter, flockRadius);
        if (pattern.lengthSquared() > 1.0e-6f) {
            const Vec2 desired = pattern.normalized() * maxSpeed;
            acceleration += (desired - bird.velocity).limited(maxForce) * 1.12f;
        }

        acceleration += boundaryForce(bird);
        acceleration = acceleration.limited(maxForce);

        bird.velocity += acceleration * dt;
        bird.velocity = bird.velocity.limited(maxSpeed);
        bird.position += bird.velocity * dt;

        const float left = static_cast<float>(bounds_.left());
        const float right = static_cast<float>(bounds_.right());
        const float top = static_cast<float>(bounds_.top());
        const float bottom = static_cast<float>(bounds_.bottom());

        bool bounced = false;
        if (bird.position.x < left) {
            bird.position.x = left;
            bird.velocity.x = std::abs(bird.velocity.x);
            bounced = true;
        } else if (bird.position.x > right) {
            bird.position.x = right;
            bird.velocity.x = -std::abs(bird.velocity.x);
            bounced = true;
        }
        if (bird.position.y < top) {
            bird.position.y = top;
            bird.velocity.y = std::abs(bird.velocity.y);
            bounced = true;
        } else if (bird.position.y > bottom) {
            bird.position.y = bottom;
            bird.velocity.y = -std::abs(bird.velocity.y);
            bounced = true;
        }
        if (bounced) {
            // Reflect away at the inverse angle of impact, with a small energy loss.
            bird.velocity *= 0.80f;
        }

        if (bird.velocity.lengthSquared() > 9.0f) {
            bird.heading = bird.velocity.heading();
        }

        bird.flapPhase += dt * (9.0f + bird.velocity.length() * 0.045f);
        while (bird.flapPhase > kTwoPi) {
            bird.flapPhase -= kTwoPi;
        }
    }
}

const Vec2& MenagerieSimulation::position(int index) const
{
    static const Vec2 fallback;
    if (index < 0 || index >= count()) {
        return fallback;
    }
    return birds_[static_cast<std::size_t>(index)].position;
}

const Vec2& MenagerieSimulation::velocity(int index) const
{
    static const Vec2 fallback;
    if (index < 0 || index >= count()) {
        return fallback;
    }
    return birds_[static_cast<std::size_t>(index)].velocity;
}

float MenagerieSimulation::heading(int index) const
{
    if (index < 0 || index >= count()) {
        return 0.0f;
    }
    return birds_[static_cast<std::size_t>(index)].heading;
}

int MenagerieSimulation::shape(int index) const
{
    if (index < 0 || index >= count()) {
        return 0;
    }
    return birds_[static_cast<std::size_t>(index)].shape;
}

float MenagerieSimulation::flapPhase(int index) const
{
    if (index < 0 || index >= count()) {
        return 0.0f;
    }
    return birds_[static_cast<std::size_t>(index)].flapPhase;
}

int MenagerieSimulation::frameIndex(int index, int frameCount) const
{
    if (frameCount <= 1) {
        return 0;
    }

    const int step = static_cast<int>(flapPhase(index) / kHalfPi) % 4;
    static const int order[4] = {0, 1, 2, 1};
    return order[step] % frameCount;
}

Vec2 MenagerieSimulation::centroid() const
{
    if (birds_.empty()) {
        return Vec2(static_cast<float>(bounds_.center().x()),
                    static_cast<float>(bounds_.center().y()));
    }
    Vec2 sum;
    for (const Bird& bird : birds_) {
        sum += bird.position;
    }
    return sum / static_cast<float>(birds_.size());
}

float MenagerieSimulation::averageDistanceFromCentroid() const
{
    if (birds_.empty()) {
        return 0.0f;
    }
    const Vec2 center = centroid();
    float total = 0.0f;
    for (const Bird& bird : birds_) {
        total += bird.position.distance(center);
    }
    return total / static_cast<float>(birds_.size());
}

void MenagerieSimulation::addBird()
{
    Bird bird;
    const float left = static_cast<float>(bounds_.left());
    const float top = static_cast<float>(bounds_.top());
    const float width = static_cast<float>(bounds_.width());
    const float height = static_cast<float>(bounds_.height());

    bird.position = Vec2(left + randomRange(rng_, 0.08f, 0.92f) * width,
                         top + randomRange(rng_, 0.08f, 0.92f) * height);
    const float angle = randomRange(rng_, 0.0f, kTwoPi);
    const float speed = randomRange(rng_, 20.0f, 75.0f);
    bird.velocity = Vec2(std::cos(angle), std::sin(angle)) * speed;
    bird.heading = angle;
    bird.flapPhase = randomRange(rng_, 0.0f, kTwoPi);
    bird.shape = static_cast<int>(rng_() % static_cast<unsigned>(std::max(1, shapeCount_)));
    birds_.push_back(bird);
}

Vec2 MenagerieSimulation::boundaryForce(const Bird& bird) const
{
    const float left = static_cast<float>(bounds_.left());
    const float right = static_cast<float>(bounds_.right());
    const float top = static_cast<float>(bounds_.top());
    const float bottom = static_cast<float>(bounds_.bottom());

    Vec2 push;
    const float leftGap = bird.position.x - left;
    const float rightGap = right - bird.position.x;
    const float topGap = bird.position.y - top;
    const float bottomGap = bottom - bird.position.y;

    if (leftGap < kEdgeMargin) {
        push.x += (kEdgeMargin - leftGap) / kEdgeMargin;
    }
    if (rightGap < kEdgeMargin) {
        push.x -= (kEdgeMargin - rightGap) / kEdgeMargin;
    }
    if (topGap < kEdgeMargin) {
        push.y += (kEdgeMargin - topGap) / kEdgeMargin;
    }
    if (bottomGap < kEdgeMargin) {
        push.y -= (kEdgeMargin - bottomGap) / kEdgeMargin;
    }

    return push * (kBirdForce * 1.25f);
}

} // namespace menagerie
