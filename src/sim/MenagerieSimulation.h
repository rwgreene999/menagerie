#pragma once

#include "MenagerieSettings.h"
#include "core/Vec2.h"
#include "sim/Murmuration.h"
#include "sim/SpatialGrid.h"

#include <QRectF>
#include <random>
#include <vector>

namespace menagerie {

// Boids-style flocking with mouse seeking and a murmuration steering layer.
// The class is deliberately widget-free so it can be tested headlessly and
// reused by another front end.
class MenagerieSimulation {
public:
    MenagerieSimulation();

    void reset(int count, const QRectF& bounds, quint32 seed = 0x12345678u);
    void setCount(int count);
    void setShapeCount(int shapes);
    void setBounds(const QRectF& bounds);
    void setMouse(const Vec2& position, float speedPixelsPerSecond);
    void setSpeedMultiplier(float multiplier);
    void setNeighborCap(int cap);
    void setMouseTolerance(float tolerance);
    void update(float deltaSeconds);

    int count() const { return static_cast<int>(birds_.size()); }
    int neighborCap() const { return neighborCap_; }
    const QRectF& bounds() const { return bounds_; }

    const Vec2& position(int index) const;
    const Vec2& velocity(int index) const;
    float heading(int index) const;
    int shape(int index) const;
    float flapPhase(int index) const;
    int frameIndex(int index, int frameCount) const;

    Murmuration& murmuration() { return murmuration_; }
    const Murmuration& murmuration() const { return murmuration_; }

    float gatherAmount() const { return gather_; }
    Vec2 centroid() const;
    float averageDistanceFromCentroid() const;

private:
    struct Bird {
        Vec2 position;
        Vec2 velocity;
        float heading = 0.0f;
        float flapPhase = 0.0f;
        int shape = 0;
    };

    void addBird();
    Vec2 boundaryForce(const Bird& bird) const;

    std::vector<Bird> birds_;
    std::vector<Vec2> positionBuffer_;
    QRectF bounds_ = QRectF(0.0, 0.0, 1280.0, 800.0);
    Vec2 mouse_;
    float mouseSpeed_ = 0.0f;
    float mouseIdleSeconds_ = 0.0f;
    float gather_ = 0.0f;
    float speedMultiplier_ = 1.0f;
    float mouseTolerance_ = static_cast<float>(kDefaultMouseTolerance);
    int neighborCap_ = kDefaultNeighborCap;
    int shapeCount_ = 4;
    SpatialGrid grid_;
    Murmuration murmuration_;
    std::mt19937 rng_;
    std::vector<int> neighbors_;
};

} // namespace menagerie
