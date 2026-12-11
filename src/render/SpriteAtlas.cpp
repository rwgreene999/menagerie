#include "SpriteAtlas.h"

#include <QDir>
#include <QImage>
#include <QPainter>
#include <QStringList>
#include <QTransform>

#include <algorithm>
#include <cmath>

namespace menagerie {
namespace {

constexpr int kCellSize = 36;
constexpr int kContentSize = 24;
constexpr int kRotations = 16;
constexpr float kTwoPi = 6.28318530718f;

} // namespace

struct SpriteAtlas::Impl {
    bool loaded = false;
    int shapes = 0;
    int frames = 0;
    int colors = 0;
    bool original = false;
    QSize cell = QSize(kCellSize, kCellSize);
    QVector<QPixmap> bases;
    QVector<QPixmap> tinted;
    QPixmap empty;
};

SpriteAtlas::SpriteAtlas()
    : d_(std::make_unique<Impl>())
{
}

SpriteAtlas::~SpriteAtlas() = default;

bool SpriteAtlas::load(const QString& externalDirectory, QString* errorMessage)
{
    d_->loaded = false;
    d_->bases.clear();
    d_->tinted.clear();
    d_->shapes = 0;
    d_->frames = 0;
    d_->colors = 0;
    d_->original = false;

    QStringList files;
    QString root;

    if (!externalDirectory.isEmpty()) {
        QDir directory(externalDirectory);
        if (!directory.exists()) {
            if (errorMessage) {
                *errorMessage = QStringLiteral("Sprite directory does not exist: %1")
                                    .arg(externalDirectory);
            }
            return false;
        }
        files = directory.entryList({QStringLiteral("*.png"), QStringLiteral("*.PNG")},
                                    QDir::Files, QDir::Name);
        root = directory.absolutePath();
    } else {
        QDir resources(QStringLiteral(":/sprites"));
        files = resources.entryList({QStringLiteral("*.png")}, QDir::Files, QDir::Name);
        root = QStringLiteral(":/sprites");
    }

    if (files.isEmpty()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("No PNG sprites found in %1").arg(root);
        }
        return false;
    }

    // Three files per shape are treated as animation frames; any other count is
    // treated as one static image per shape.
    if (files.size() >= 3 && files.size() % 3 == 0) {
        d_->frames = 3;
        d_->shapes = files.size() / 3;
    } else {
        d_->frames = 1;
        d_->shapes = files.size();
    }

    d_->bases.reserve(d_->shapes * d_->frames * kRotations);

    for (int shape = 0; shape < d_->shapes; ++shape) {
        for (int frame = 0; frame < d_->frames; ++frame) {
            const QString path = root + QLatin1Char('/') + files.at(shape * d_->frames + frame);
            QImage source(path);
            if (source.isNull()) {
                if (errorMessage) {
                    *errorMessage = QStringLiteral("Could not load sprite: %1").arg(path);
                }
                d_->bases.clear();
                return false;
            }

            source = source.convertToFormat(QImage::Format_ARGB32_Premultiplied);
            source = source.scaled(kContentSize, kContentSize, Qt::KeepAspectRatio,
                                   Qt::SmoothTransformation);

            // Centre the artwork in a transparent square.  The margin leaves
            // room for the pre-rotated copies without clipping the wings.
            QImage base(kCellSize, kCellSize, QImage::Format_ARGB32_Premultiplied);
            base.fill(Qt::transparent);
            {
                QPainter painter(&base);
                painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
                painter.drawImage(
                    QPointF((kCellSize - source.width()) / 2.0,
                            (kCellSize - source.height()) / 2.0),
                    source);
            }

            for (int rotation = 0; rotation < kRotations; ++rotation) {
                QImage rotated(kCellSize, kCellSize, QImage::Format_ARGB32_Premultiplied);
                rotated.fill(Qt::transparent);
                QPainter painter(&rotated);
                painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
                painter.translate(kCellSize / 2.0, kCellSize / 2.0);
                painter.rotate(rotation * 360.0 / kRotations);
                painter.drawImage(QPointF(-kCellSize / 2.0, -kCellSize / 2.0), base);
                painter.end();
                d_->bases.append(QPixmap::fromImage(rotated));
            }
        }
    }

    if (d_->bases.isEmpty()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral("No usable sprites found in %1").arg(root);
        }
        return false;
    }

    d_->loaded = true;
    setColors({QColor(226, 238, 255)}, false);
    return true;
}

bool SpriteAtlas::isLoaded() const
{
    return d_->loaded;
}

int SpriteAtlas::shapeCount() const
{
    return d_->shapes;
}

int SpriteAtlas::frameCount() const
{
    return d_->frames;
}

int SpriteAtlas::rotationCount() const
{
    return kRotations;
}

int SpriteAtlas::colorCount() const
{
    return d_->colors;
}

QSize SpriteAtlas::cellSize() const
{
    return d_->cell;
}

int SpriteAtlas::rotationIndex(float headingRadians)
{
    float angle = headingRadians;
    while (angle < 0.0f) {
        angle += kTwoPi;
    }
    while (angle >= kTwoPi) {
        angle -= kTwoPi;
    }
    const int index = static_cast<int>(std::lround(angle / (kTwoPi / kRotations)));
    return index % kRotations;
}

bool SpriteAtlas::setColors(const QVector<QColor>& colors, bool original)
{
    if (!d_->loaded || d_->bases.isEmpty()) {
        return false;
    }

    d_->original = original;
    d_->tinted.clear();

    if (original || colors.isEmpty()) {
        d_->colors = 1;
        d_->tinted = d_->bases;
        return true;
    }

    d_->colors = colors.size();
    d_->tinted.reserve(d_->bases.size() * colors.size());
    for (const QPixmap& base : d_->bases) {
        for (const QColor& color : colors) {
            QPixmap tinted = base;
            QPainter painter(&tinted);
            painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
            painter.fillRect(tinted.rect(), color);
            painter.end();
            d_->tinted.append(tinted);
        }
    }
    return true;
}

const QPixmap& SpriteAtlas::pixmap(int shape, int frame, int rotation, int color) const
{
    if (!d_->loaded || d_->bases.isEmpty()) {
        return d_->empty;
    }

    const int safeShape = std::clamp(shape, 0, std::max(0, d_->shapes - 1));
    const int safeFrame = std::clamp(frame, 0, std::max(0, d_->frames - 1));
    const int safeRotation = std::clamp(rotation, 0, kRotations - 1);
    const int safeColor = std::clamp(color, 0, std::max(0, d_->colors - 1));

    const int baseIndex = (safeShape * d_->frames + safeFrame) * kRotations + safeRotation;
    const int index = baseIndex * std::max(1, d_->colors) + safeColor;
    if (index < 0 || index >= d_->tinted.size()) {
        return d_->empty;
    }
    return d_->tinted.at(index);
}

} // namespace menagerie
