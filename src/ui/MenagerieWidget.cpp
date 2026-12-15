#include "MenagerieWidget.h"

#include "ColorPalette.h"

#include <QAction>
#include <QContextMenuEvent>
#include <QFontMetricsF>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPaintEvent>
#include <QResizeEvent>
#include <QShowEvent>

#include <algorithm>
#include <cmath>

namespace menagerie {

MenagerieWidget::MenagerieWidget(QWidget* parent)
    : QWidget(parent)
{
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setMinimumSize(480, 360);
    setAttribute(Qt::WA_OpaquePaintEvent, true);

    loadSprites();

    timer_.setTimerType(Qt::PreciseTimer);
    timer_.setInterval(16);
    connect(&timer_, &QTimer::timeout, this, &MenagerieWidget::tick);
    timer_.start();

    frameClock_.start();
    mouseClock_.start();
}

MenagerieWidget::~MenagerieWidget() = default;

void MenagerieWidget::applySettings(const MenagerieSettings& settings)
{
    const QString previousStyle = settings_.style;
    settings_ = settings;
    settings_.sanitize();

    // A style change selects a different built-in sprite pack, so the atlas
    // has to be loaded again before the pattern tint cache is rebuilt.
    if (settings_.style != previousStyle || !spritesReady_) {
        loadSprites();
    }

    // The style also decides which part of the screen the flock may use, so
    // rebuild the virtual bounds when it changes.
    if (settings_.style != previousStyle) {
        updateVirtualBounds();
    }

    simulation_.setCount(settings_.count);
    simulation_.setNeighborCap(settings_.neighborCap);
    simulation_.setSpeedMultiplier(static_cast<float>(settings_.speed));
    simulation_.setMouseTolerance(static_cast<float>(settings_.mouseTolerance));

    // Rebuilding the tint cache is the expensive part of a settings change, so
    // only do it when the pattern actually changes.
    if (settings_.pattern != currentPatternKey_ || atlas_.colorCount() == 0) {
        applyPatternColors();
        colorPhase_ = 0.0;
    }

    update();
}

void MenagerieWidget::setSpriteDirectory(const QString& directory)
{
    spriteDirectory_ = directory;
    loadSprites();
}

bool MenagerieWidget::loadSprites(QString* errorMessage)
{
    // An explicit sprite directory always wins; otherwise use the sprite pack
    // selected by the flock style setting.
    const QString root = spriteDirectory_.isEmpty()
                             ? menagerieStyleResourceRoot(menagerieStyleFromKey(settings_.style))
                             : spriteDirectory_;

    QString error;
    if (!atlas_.load(root, &error)) {
        spritesReady_ = false;
        spriteError_ = error;
        if (errorMessage) {
            *errorMessage = error;
        }
        update();
        return false;
    }

    spritesReady_ = true;
    spriteError_.clear();
    simulation_.setShapeCount(atlas_.shapeCount());
    applyPatternColors();
    update();
    return true;
}

QString MenagerieWidget::steeringPatternName() const
{
    return patternLabel(simulation_.murmuration().pattern());
}

bool MenagerieWidget::steeringPatternLocked() const
{
    return simulation_.murmuration().isLocked();
}

void MenagerieWidget::applyPatternColors()
{
    const ColorPalette::Pattern pattern = ColorPalette::fromKey(settings_.pattern);
    atlas_.setColors(ColorPalette::colors(pattern), ColorPalette::isOriginal(pattern));
    currentPatternKey_ = settings_.pattern;
}

void MenagerieWidget::updateVirtualBounds()
{
    if (width() <= 1 || height() <= 1) {
        return;
    }

    // 1.1x in each dimension: five percent beyond every edge.  Flock members
    // are free to fly outside the visible window but stay inside this virtual
    // rectangle.
    const double marginX = width() * 0.05;
    const double marginY = height() * 0.05;
    const double mediumMarginY = height() * 0.10;

    // Keep each style in its natural medium: birds stay clear of the bottom
    // band (the ground) and fish stay clear of the top band (the surface).
    // Bats and dots use the full virtual rectangle.
    const MenagerieStyle style = menagerieStyleFromKey(settings_.style);
    double top = -marginY;
    double bottom = height() + marginY;
    if (style == MenagerieStyle::Birds) {
        bottom = height() - mediumMarginY;
    } else if (style == MenagerieStyle::Fish) {
        top = mediumMarginY;
    }

    const QRectF bounds(-marginX, top, width() * 1.10, bottom - top);

    if (!initialized_) {
        simulation_.reset(settings_.count, bounds);
        initialized_ = true;
    } else {
        simulation_.setBounds(bounds);
    }

    if (!mouseValid_) {
        mousePosition_ = QPointF(width() / 2.0, height() / 2.0);
    }
}

void MenagerieWidget::tick()
{
    const qint64 nanoseconds = frameClock_.nsecsElapsed();
    frameClock_.restart();
    double dt = static_cast<double>(nanoseconds) / 1.0e9;
    if (dt <= 0.0 || dt > 0.10) {
        dt = 1.0 / 60.0;
    }
    step(dt);
    update();
}

void MenagerieWidget::step(double deltaSeconds)
{
    const float dt = static_cast<float>(std::clamp(deltaSeconds, 0.0, 0.05));

    if (!mouseValid_) {
        mousePosition_ = QPointF(width() / 2.0, height() / 2.0);
    }

    // Decay the pointer speed when the mouse stops moving.  Mouse-move events
    // inject a fresh speed sample.
    mouseSpeed_ *= std::exp(-3.2f * dt);
    if (mouseSpeed_ < 1.0f) {
        mouseSpeed_ = 0.0f;
    }

    if (hintVisible_) {
        hintTimer_ += dt;
        if (hintTimer_ > 8.0) {
            hintVisible_ = false;
        }
    }

    colorPhase_ += static_cast<double>(dt) * 0.125 * settings_.colorSpeed;
    while (colorPhase_ >= 1.0) {
        colorPhase_ -= 1.0;
    }

    simulation_.setMouse(
        Vec2(static_cast<float>(mousePosition_.x()), static_cast<float>(mousePosition_.y())),
        mouseSpeed_);
    simulation_.update(dt);

    const MenageriePattern pattern = simulation_.murmuration().pattern();
    if (pattern != lastPattern_) {
        lastPattern_ = pattern;
        emit steeringPatternChanged(patternLabel(pattern));
    }
}

void MenagerieWidget::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    updateVirtualBounds();
}

void MenagerieWidget::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
    updateVirtualBounds();
    setFocus(Qt::OtherFocusReason);
}

void MenagerieWidget::mouseMoveEvent(QMouseEvent* event)
{
    const QPointF position = event->position();

    if (mouseValid_) {
        const qint64 nanoseconds = mouseClock_.nsecsElapsed();
        const double seconds = static_cast<double>(nanoseconds) / 1.0e9;
        if (seconds > 0.0005) {
            const double distance = (position - lastMousePosition_).manhattanLength();
            const float sample = static_cast<float>(distance / seconds);
            mouseSpeed_ = std::max(mouseSpeed_ * 0.45f, std::min(sample, 6000.0f));
        }
    }

    mouseClock_.restart();
    lastMousePosition_ = position;
    mousePosition_ = position;
    mouseValid_ = true;
    QWidget::mouseMoveEvent(event);
}

void MenagerieWidget::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        hintVisible_ = false;
        setFocus(Qt::MouseFocusReason);
        emit optionsRequested(event->globalPosition().toPoint());
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void MenagerieWidget::contextMenuEvent(QContextMenuEvent* event)
{
    Murmuration& murmuration = simulation_.murmuration();

    QMenu menu(this);
    QAction* randomAction = menu.addAction(QStringLiteral("Random (automatic)"));
    randomAction->setCheckable(true);
    randomAction->setChecked(!murmuration.isLocked());
    menu.addSeparator();

    const MenageriePattern current = murmuration.pattern();
    for (int i = 0; i < static_cast<int>(MenageriePattern::Count); ++i) {
        const MenageriePattern pattern = static_cast<MenageriePattern>(i);
        QAction* action = menu.addAction(patternLabel(pattern));
        action->setCheckable(true);
        action->setChecked(murmuration.isLocked() && pattern == current);
        action->setData(i);
    }

    QAction* chosen = menu.exec(event->globalPos());
    if (!chosen) {
        event->ignore();
        return;
    }

    if (chosen == randomAction) {
        murmuration.unlockPattern();
    } else {
        murmuration.lockPattern(static_cast<MenageriePattern>(chosen->data().toInt()));
    }

    lastPattern_ = murmuration.pattern();
    emit steeringPatternChanged(patternLabel(lastPattern_));
    event->accept();
}

void MenagerieWidget::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.fillRect(rect(), settings_.background);
    paintScene(painter);
    paintOverlay(painter);
}

void MenagerieWidget::paintScene(QPainter& painter)
{
    if (!spritesReady_) {
        painter.setPen(QColor(255, 180, 180));
        QFont font = painter.font();
        font.setPointSizeF(11.0);
        painter.setFont(font);
        painter.drawText(rect().adjusted(24, 24, -24, -24),
                         Qt::AlignCenter | Qt::TextWordWrap,
                         QStringLiteral("Could not load sprites.\n\n%1")
                             .arg(spriteError_));
        return;
    }

    painter.setRenderHint(QPainter::Antialiasing, false);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, false);

    const int colorCount = std::max(1, atlas_.colorCount());
    const int baseColor =
        static_cast<int>(colorPhase_ * colorCount) % colorCount;

    const int total = simulation_.count();
    for (int index = 0; index < total; ++index) {
        const Vec2 position = simulation_.position(index);
        const int shape = simulation_.shape(index) % std::max(1, atlas_.shapeCount());
        const int frame = simulation_.frameIndex(index, atlas_.frameCount());
        const int rotation = SpriteAtlas::rotationIndex(simulation_.heading(index));
        const int color = colorIndexForBird(index, baseColor);
        const QPixmap& sprite = atlas_.pixmap(shape, frame, rotation, color);
        if (sprite.isNull()) {
            continue;
        }

        painter.drawPixmap(
            QPointF(std::round(position.x - sprite.width() / 2.0),
                    std::round(position.y - sprite.height() / 2.0)),
            sprite);
    }
}

void MenagerieWidget::paintOverlay(QPainter& painter)
{
    if (!hintVisible_ || !spritesReady_) {
        return;
    }

    const QString text = QStringLiteral("Click anywhere for options");
    QFont font = painter.font();
    font.setPointSizeF(12.5);
    font.setBold(true);
    painter.setFont(font);

    const QFontMetricsF metrics(font);
    QRectF box = metrics.boundingRect(text);
    box.adjust(-18.0, -11.0, 18.0, 11.0);
    box.moveCenter(QRectF(rect()).center());

    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(0, 0, 0, 120));
    painter.drawRoundedRect(box, 9.0, 9.0);

    painter.setPen(QColor(255, 255, 255, 215));
    painter.drawText(box, Qt::AlignCenter, text);
}

int MenagerieWidget::colorIndexForBird(int birdIndex, int baseIndex) const
{
    const int count = std::max(1, atlas_.colorCount());
    if (count == 1) {
        return 0;
    }
    return (baseIndex + (birdIndex * 5)) % count;
}

void MenagerieWidget::advanceForTest(double seconds)
{
    if (!mouseValid_) {
        mousePosition_ = QPointF(width() / 2.0, height() / 2.0);
        mouseValid_ = true;
    }

    double remaining = std::max(0.0, seconds);
    while (remaining > 0.0) {
        const double dt = std::min(remaining, 1.0 / 60.0);
        step(dt);
        remaining -= dt;
    }
    update();
}

QImage MenagerieWidget::grabFrame()
{
    QImage image(size(), QImage::Format_ARGB32_Premultiplied);
    image.fill(settings_.background);
    QPainter painter(&image);
    paintScene(painter);
    paintOverlay(painter);
    painter.end();
    return image;
}

} // namespace menagerie
