#pragma once

#include <QColor>
#include <QPixmap>
#include <QSize>
#include <QString>
#include <QVector>
#include <memory>

namespace menagerie {

// Loads flock sprites, pre-scales them into a small render cell, pre-rotates
// them into 16 headings and pre-tints them for the active colour pattern.
//
// Doing that work once keeps the per-frame cost to one drawPixmap per member,
// even with thousands of items.  An external PNG directory can replace the
// built-in art without recompiling.
class SpriteAtlas {
public:
    SpriteAtlas();
    ~SpriteAtlas();

    SpriteAtlas(const SpriteAtlas&) = delete;
    SpriteAtlas& operator=(const SpriteAtlas&) = delete;

    bool load(const QString& externalDirectory = QString(),
              QString* errorMessage = nullptr);

    bool isLoaded() const;

    int shapeCount() const;
    int frameCount() const;
    int rotationCount() const;
    int colorCount() const;
    QSize cellSize() const;

    static int rotationIndex(float headingRadians);

    // Rebuilds the tint cache.  Pass a single colour and `original = true` to
    // keep the source artwork colours untouched.
    bool setColors(const QVector<QColor>& colors, bool original = false);

    const QPixmap& pixmap(int shape, int frame, int rotation, int color) const;

private:
    struct Impl;
    std::unique_ptr<Impl> d_;
};

} // namespace menagerie
