#include "SpatialGrid.h"

#include <algorithm>
#include <cmath>

namespace menagerie {

void SpatialGrid::build(const std::vector<Vec2>& points, const QRectF& bounds, float cellSize)
{
    bounds_ = bounds;
    cellSize_ = std::max(1.0f, cellSize);

    const double width = std::max(1.0, bounds.width());
    const double height = std::max(1.0, bounds.height());
    columns_ = std::max(1, static_cast<int>(std::ceil(width / cellSize_)));
    rows_ = std::max(1, static_cast<int>(std::ceil(height / cellSize_)));

    const int cellCount = columns_ * rows_;
    starts_.assign(static_cast<std::size_t>(cellCount) + 1, 0);
    items_.assign(points.size(), 0);

    auto cellIndexFor = [this](const Vec2& point) {
        const int column = std::clamp(
            static_cast<int>((point.x - bounds_.left()) / cellSize_), 0, columns_ - 1);
        const int row = std::clamp(
            static_cast<int>((point.y - bounds_.top()) / cellSize_), 0, rows_ - 1);
        return row * columns_ + column;
    };

    for (const Vec2& point : points) {
        ++starts_[static_cast<std::size_t>(cellIndexFor(point)) + 1];
    }
    for (int i = 0; i < cellCount; ++i) {
        starts_[static_cast<std::size_t>(i) + 1] += starts_[static_cast<std::size_t>(i)];
    }

    std::vector<int> cursor(starts_.begin(), starts_.end() - 1);
    for (std::size_t index = 0; index < points.size(); ++index) {
        const int cell = cellIndexFor(points[index]);
        items_[static_cast<std::size_t>(cursor[static_cast<std::size_t>(cell)]++)] =
            static_cast<int>(index);
    }
}

void SpatialGrid::query(const Vec2& center,
                        float radius,
                        std::vector<int>& out,
                        int maxResults,
                        unsigned sampleOffset) const
{
    if (columns_ == 0 || rows_ == 0 || items_.empty()) {
        return;
    }

    const double safeRadius = std::max(0.0f, radius);
    const int firstColumn = std::clamp(
        static_cast<int>((center.x - safeRadius - bounds_.left()) / cellSize_), 0, columns_ - 1);
    const int lastColumn = std::clamp(
        static_cast<int>((center.x + safeRadius - bounds_.left()) / cellSize_), 0, columns_ - 1);
    const int firstRow = std::clamp(
        static_cast<int>((center.y - safeRadius - bounds_.top()) / cellSize_), 0, rows_ - 1);
    const int lastRow = std::clamp(
        static_cast<int>((center.y + safeRadius - bounds_.top()) / cellSize_), 0, rows_ - 1);

    const auto appendCell = [this, &out](int cell) {
        const int begin = starts_[static_cast<std::size_t>(cell)];
        const int end = starts_[static_cast<std::size_t>(cell) + 1];
        for (int i = begin; i < end; ++i) {
            out.push_back(items_[static_cast<std::size_t>(i)]);
        }
    };

    if (maxResults <= 0) {
        for (int row = firstRow; row <= lastRow; ++row) {
            for (int column = firstColumn; column <= lastColumn; ++column) {
                appendCell(row * columns_ + column);
            }
        }
        return;
    }

    // Count the candidates first so the sampling stride is even across the
    // whole query area, rather than per cell.  This keeps dense and sparse
    // cells fairly represented.
    int total = 0;
    for (int row = firstRow; row <= lastRow; ++row) {
        for (int column = firstColumn; column <= lastColumn; ++column) {
            const int cell = row * columns_ + column;
            total += starts_[static_cast<std::size_t>(cell) + 1]
                     - starts_[static_cast<std::size_t>(cell)];
        }
    }

    if (total <= maxResults) {
        for (int row = firstRow; row <= lastRow; ++row) {
            for (int column = firstColumn; column <= lastColumn; ++column) {
                appendCell(row * columns_ + column);
            }
        }
        return;
    }

    // Walk the candidate list in order and keep every `step`-th entry.  The
    // phase shifts the sampling window between callers (birds), so a dense
    // flock does not always favour the same low-index members.
    const double step = static_cast<double>(total) / static_cast<double>(maxResults);
    double next = (static_cast<double>(sampleOffset % 1000u) / 1000.0) * step;
    int cursor = 0;
    int appended = 0;
    for (int row = firstRow; row <= lastRow && appended < maxResults; ++row) {
        for (int column = firstColumn; column <= lastColumn && appended < maxResults; ++column) {
            const int cell = row * columns_ + column;
            const int begin = starts_[static_cast<std::size_t>(cell)];
            const int end = starts_[static_cast<std::size_t>(cell) + 1];
            for (int i = begin; i < end && appended < maxResults; ++i, ++cursor) {
                if (static_cast<double>(cursor) >= next) {
                    out.push_back(items_[static_cast<std::size_t>(i)]);
                    ++appended;
                    next += step;
                }
            }
        }
    }
}

} // namespace menagerie
