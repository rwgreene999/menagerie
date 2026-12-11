#pragma once

#include "core/Vec2.h"

#include <QRectF>
#include <vector>

namespace menagerie {

// A uniform grid over the virtual flight area.  Neighbour lookups are the
// hot path in the simulation, so the grid is stored as a compact CSR-style
// array that is rebuilt once per frame.
class SpatialGrid {
public:
    void build(const std::vector<Vec2>& points, const QRectF& bounds, float cellSize);

    // Appends the indices of points in the cells overlapping the query circle.
    // Callers still check the exact distance.  When maxResults is positive, the
    // grid samples at most that many candidates evenly across the overlapping
    // cells; sampleOffset varies the sampling phase between callers so a dense
    // flock does not always favour the same low-index birds.
    void query(const Vec2& center,
               float radius,
               std::vector<int>& out,
               int maxResults = 0,
               unsigned sampleOffset = 0) const;

    bool isEmpty() const { return items_.empty(); }
    float cellSize() const { return cellSize_; }
    int columns() const { return columns_; }
    int rows() const { return rows_; }

private:
    QRectF bounds_;
    float cellSize_ = 1.0f;
    int columns_ = 0;
    int rows_ = 0;
    std::vector<int> starts_;
    std::vector<int> items_;
};

} // namespace menagerie
