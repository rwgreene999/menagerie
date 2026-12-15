#include "MenagerieWidget.h"

#include "ColorPalette.h"

#include <QAction>
#include <QBrush>
#include <QContextMenuEvent>
#include <QFontMetricsF>
#include <QLinearGradient>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPaintEvent>
#include <QPainterPath>
#include <QPen>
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
    const bool layeredBirds = settings_.showOverlays &&
                              menagerieStyleFromKey(settings_.style) == MenagerieStyle::Birds;
    if (layeredBirds) {
        paintLandscape(painter);
        paintScene(painter, 0);
        paintLandscapeForeground(painter);
        paintScene(painter, 1);
    } else {
        paintBackdrop(painter);
        paintScene(painter);
    }
    paintOverlay(painter);
}

void MenagerieWidget::paintBackdrop(QPainter& painter)
{
    // Style-specific scenery is painted after the background fill but before
    // the flock, so members always swim or fly over it.
    if (!settings_.showOverlays) {
        return;
    }
    switch (menagerieStyleFromKey(settings_.style)) {
    case MenagerieStyle::Birds:
        paintLandscape(painter);
        break;
    case MenagerieStyle::Fish:
        paintFishBackdrop(painter);
        break;
    default:
        break;
    }
}

void MenagerieWidget::paintLandscape(QPainter& painter)
{
    // The landscape is a foreground strip for the birds style only.  It is
    // painted after the background fill but before the flock, so birds still
    // fly over the hills and tree tops.
    if (menagerieStyleFromKey(settings_.style) != MenagerieStyle::Birds ||
        width() <= 1 || height() <= 1) {
        return;
    }

    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QRectF area(rect());
    const double left = area.left();
    const double width = area.width();
    const double top = area.bottom() - area.height() * 0.15;
    const double band = area.bottom() - top;

    const auto px = [left, width](double fraction) {
        return left + fraction * width;
    };
    const auto py = [top, band](double fraction) {
        return top + fraction * band;
    };

    // Pick a green palette that stays legible over both the default dark
    // background and a light colour chosen in the options dialog.
    const QColor background = settings_.background;
    const double luminance = 0.2126 * background.redF() +
                             0.7152 * background.greenF() +
                             0.0722 * background.blueF();
    const bool darkBackground = luminance < 0.45;

    const QColor farFill = darkBackground ? QColor(38, 88, 78, 205)
                                          : QColor(95, 140, 118, 210);
    const QColor midFill = darkBackground ? QColor(22, 66, 57, 230)
                                          : QColor(58, 110, 88, 220);
    const QColor nearFill = darkBackground ? QColor(10, 44, 35, 245)
                                           : QColor(30, 78, 58, 235);
    const QColor ridgeColor = darkBackground ? QColor(150, 210, 175, 110)
                                             : QColor(20, 60, 45, 90);
    const QColor backTreeColor = darkBackground ? QColor(16, 62, 50, 215)
                                                : QColor(55, 105, 78, 210);
    const QColor trunkColor = darkBackground ? QColor(52, 78, 58, 235)
                                             : QColor(74, 58, 38, 230);

    QLinearGradient haze(QPointF(left, top), QPointF(left, area.bottom()));
    haze.setColorAt(0.0, QColor(255, 255, 255, 0));
    haze.setColorAt(1.0, darkBackground ? QColor(150, 205, 175, 28)
                                        : QColor(30, 70, 50, 20));
    painter.fillRect(QRectF(left, top, width, band), haze);

    const auto fillRidge = [&](const QPainterPath& ridge, const QColor& color) {
        QPainterPath filled = ridge;
        filled.lineTo(px(1.0), area.bottom());
        filled.lineTo(px(0.0), area.bottom());
        filled.closeSubpath();
        painter.fillPath(filled, color);
        painter.strokePath(ridge, QPen(ridgeColor, std::max(1.0, band * 0.012)));
    };

    QPainterPath farRidge;
    farRidge.moveTo(px(0.0), py(0.66));
    farRidge.cubicTo(px(0.10), py(0.28), px(0.20), py(0.14), px(0.31), py(0.40));
    farRidge.cubicTo(px(0.42), py(0.66), px(0.54), py(0.18), px(0.67), py(0.30));
    farRidge.cubicTo(px(0.80), py(0.44), px(0.90), py(0.16), px(1.0), py(0.54));
    fillRidge(farRidge, farFill);

    QPainterPath midRidge;
    midRidge.moveTo(px(0.0), py(0.80));
    midRidge.cubicTo(px(0.12), py(0.52), px(0.24), py(0.36), px(0.37), py(0.58));
    midRidge.cubicTo(px(0.49), py(0.78), px(0.61), py(0.40), px(0.74), py(0.50));
    midRidge.cubicTo(px(0.86), py(0.60), px(0.93), py(0.38), px(1.0), py(0.68));
    fillRidge(midRidge, midFill);

    const auto drawPine = [&](double xFraction, double baseFraction,
                              double scale, const QColor& foliage) {
        const double center = px(xFraction);
        const double baseY = py(baseFraction);
        const double treeHeight = band * scale;
        const double treeWidth = treeHeight * 0.52;
        const double trunkWidth = std::max(1.5, treeWidth * 0.14);
        const double trunkHeight = treeHeight * 0.34;

        painter.fillRect(QRectF(center - trunkWidth / 2.0,
                                baseY - trunkHeight,
                                trunkWidth,
                                trunkHeight),
                         trunkColor);

        for (int layer = 0; layer < 3; ++layer) {
            const double layerTop = baseY - treeHeight + layer * treeHeight * 0.23;
            const double layerBottom = layerTop + treeHeight * 0.44;
            const double halfWidth = treeWidth * (0.42 + layer * 0.29);

            QPainterPath foliageLayer;
            foliageLayer.moveTo(center, layerTop);
            foliageLayer.lineTo(center - halfWidth, layerBottom);
            foliageLayer.lineTo(center + halfWidth, layerBottom);
            foliageLayer.closeSubpath();
            painter.fillPath(foliageLayer, foliage);
        }
    };

    // Smaller trees sit between the mid and near ridges for depth.
    drawPine(0.07, 0.76, 0.51, backTreeColor);
    drawPine(0.19, 0.70, 0.63, backTreeColor);
    drawPine(0.33, 0.74, 0.54, backTreeColor);
    drawPine(0.58, 0.72, 0.60, backTreeColor);
    drawPine(0.83, 0.75, 0.53, backTreeColor);

    QPainterPath nearRidge;
    nearRidge.moveTo(px(0.0), py(0.94));
    nearRidge.cubicTo(px(0.16), py(0.70), px(0.33), py(0.68), px(0.48), py(0.84));
    nearRidge.cubicTo(px(0.62), py(0.98), px(0.75), py(0.70), px(1.0), py(0.88));
    fillRidge(nearRidge, nearFill);

    painter.restore();
}

void MenagerieWidget::paintLandscapeForeground(QPainter& painter)
{
    if (menagerieStyleFromKey(settings_.style) != MenagerieStyle::Birds ||
        width() <= 1 || height() <= 1) {
        return;
    }

    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QRectF area(rect());
    const double left = area.left();
    const double width = area.width();
    const double top = area.bottom() - area.height() * 0.15;
    const double band = area.bottom() - top;

    const auto px = [left, width](double fraction) {
        return left + fraction * width;
    };
    const auto py = [top, band](double fraction) {
        return top + fraction * band;
    };

    const QColor background = settings_.background;
    const double luminance = 0.2126 * background.redF() +
                             0.7152 * background.greenF() +
                             0.0722 * background.blueF();
    const bool darkBackground = luminance < 0.45;

    const QColor frontTreeColor = darkBackground ? QColor(7, 34, 27, 245)
                                                 : QColor(24, 70, 50, 240);
    const QColor trunkColor = darkBackground ? QColor(52, 78, 58, 235)
                                             : QColor(74, 58, 38, 230);

    const auto drawPine = [&](double xFraction, double baseFraction,
                              double scale, const QColor& foliage) {
        const double center = px(xFraction);
        const double baseY = py(baseFraction);
        const double treeHeight = band * scale;
        const double treeWidth = treeHeight * 0.52;
        const double trunkWidth = std::max(1.5, treeWidth * 0.14);
        const double trunkHeight = treeHeight * 0.34;

        painter.fillRect(QRectF(center - trunkWidth / 2.0,
                                baseY - trunkHeight,
                                trunkWidth,
                                trunkHeight),
                         trunkColor);

        for (int layer = 0; layer < 3; ++layer) {
            const double layerTop = baseY - treeHeight + layer * treeHeight * 0.23;
            const double layerBottom = layerTop + treeHeight * 0.44;
            const double halfWidth = treeWidth * (0.42 + layer * 0.29);

            QPainterPath foliageLayer;
            foliageLayer.moveTo(center, layerTop);
            foliageLayer.lineTo(center - halfWidth, layerBottom);
            foliageLayer.lineTo(center + halfWidth, layerBottom);
            foliageLayer.closeSubpath();
            painter.fillPath(foliageLayer, foliage);
        }
    };

    struct Tree {
        double x;
        double base;
        double scale;
    };
    const Tree trees[] = {
        {0.02, 0.98, 0.69}, {0.10, 0.92, 0.93}, {0.17, 0.97, 0.60},
        {0.25, 0.89, 1.08}, {0.34, 0.96, 0.72}, {0.42, 0.91, 0.96},
        {0.50, 0.98, 0.63}, {0.59, 0.90, 1.02}, {0.68, 0.96, 0.69},
        {0.76, 0.88, 1.11}, {0.85, 0.94, 0.78}, {0.93, 0.91, 0.90},
    };
    for (const Tree& tree : trees) {
        drawPine(tree.x, tree.base, tree.scale, frontTreeColor);
    }

    painter.restore();
}

void MenagerieWidget::paintFishBackdrop(QPainter& painter)
{
    if (menagerieStyleFromKey(settings_.style) != MenagerieStyle::Fish ||
        width() <= 1 || height() <= 1) {
        return;
    }

    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QRectF area(rect());
    const double left = area.left();
    const double width = area.width();
    const double top = area.top();
    const double band = area.height() * 0.20;
    const double bottom = top + band;

    const auto px = [left, width](double fraction) {
        return left + fraction * width;
    };
    const auto py = [top, band](double fraction) {
        return top + fraction * band;
    };

    // Sky above the lake surface, which sits at roughly 10% of the window
    // where the fish flight bounds begin.
    QLinearGradient sky(QPointF(left, top), QPointF(left, py(0.55)));
    sky.setColorAt(0.0, QColor(120, 195, 230, 240));
    sky.setColorAt(1.0, QColor(205, 235, 245, 235));
    painter.fillRect(QRectF(left, top, width, band * 0.56), sky);

    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(255, 255, 255, 120));
    painter.drawEllipse(QRectF(px(0.10), py(0.13), width * 0.11, band * 0.055));
    painter.drawEllipse(QRectF(px(0.15), py(0.10), width * 0.08, band * 0.065));
    painter.drawEllipse(QRectF(px(0.20), py(0.14), width * 0.10, band * 0.050));
    painter.drawEllipse(QRectF(px(0.57), py(0.19), width * 0.09, band * 0.045));
    painter.drawEllipse(QRectF(px(0.62), py(0.16), width * 0.07, band * 0.055));
    painter.drawEllipse(QRectF(px(0.67), py(0.20), width * 0.08, band * 0.042));

    painter.setBrush(QColor(255, 248, 205, 180));
    painter.drawEllipse(QRectF(px(0.84), py(0.07), band * 0.16, band * 0.16));

    QPainterPath surface;
    surface.moveTo(px(0.0), py(0.52));
    surface.cubicTo(px(0.12), py(0.48), px(0.22), py(0.56), px(0.34), py(0.52));
    surface.cubicTo(px(0.46), py(0.48), px(0.56), py(0.56), px(0.68), py(0.52));
    surface.cubicTo(px(0.80), py(0.48), px(0.90), py(0.56), px(1.0), py(0.52));

    QLinearGradient water(QPointF(left, py(0.52)), QPointF(left, bottom));
    water.setColorAt(0.0, QColor(70, 155, 185, 235));
    water.setColorAt(1.0, QColor(20, 85, 125, 245));

    QPainterPath lake = surface;
    lake.lineTo(px(1.0), bottom);
    lake.lineTo(px(0.0), bottom);
    lake.closeSubpath();
    painter.fillPath(lake, water);
    painter.strokePath(
        surface,
        QPen(QColor(220, 245, 250, 170), std::max(1.5, band * 0.014)));

    const QPen smallWave(
        QColor(190, 230, 240, 120), std::max(1.0, band * 0.010));
    painter.setPen(smallWave);
    QPainterPath wave;
    wave.moveTo(px(0.04), py(0.66));
    wave.cubicTo(px(0.12), py(0.63), px(0.18), py(0.69), px(0.26), py(0.66));
    wave.moveTo(px(0.44), py(0.76));
    wave.cubicTo(px(0.52), py(0.73), px(0.58), py(0.79), px(0.66), py(0.76));
    wave.moveTo(px(0.74), py(0.88));
    wave.cubicTo(px(0.82), py(0.85), px(0.88), py(0.91), px(0.96), py(0.88));
    painter.strokePath(wave, smallWave);

    const QColor kelpColor(28, 105, 72, 220);
    const QColor leafColor(58, 145, 95, 210);
    const QPen kelpPen(kelpColor,
                       std::max(1.5, band * 0.022),
                       Qt::SolidLine,
                       Qt::RoundCap,
                       Qt::RoundJoin);

    const auto drawKelp = [&](double xFraction, double lean, double tipFraction) {
        QPainterPath stalk;
        stalk.moveTo(px(xFraction), bottom);
        stalk.cubicTo(px(xFraction - 0.01), py(0.88),
                      px(xFraction + lean * 0.6 + 0.015), py(0.74),
                      px(xFraction + lean), py(tipFraction));
        painter.strokePath(stalk, kelpPen);

        painter.setPen(Qt::NoPen);
        painter.setBrush(leafColor);
        for (int i = 0; i < 4; ++i) {
            const double yFraction = 0.62 + i * 0.10;
            const double side = (i % 2 == 0) ? -1.0 : 1.0;
            const double progress = (1.0 - yFraction) / (1.0 - tipFraction);
            const double leafX = px(xFraction + lean * progress + side * 0.012);
            const double leafWidth = std::max(3.0, band * 0.045);
            const double leafHeight = std::max(2.0, band * 0.022);
            painter.drawEllipse(QRectF(leafX - leafWidth / 2.0,
                                       py(yFraction) - leafHeight / 2.0,
                                       leafWidth,
                                       leafHeight));
        }
    };

    drawKelp(0.08, 0.02, 0.56);
    drawKelp(0.22, -0.025, 0.60);
    drawKelp(0.46, 0.015, 0.54);
    drawKelp(0.67, -0.02, 0.58);
    drawKelp(0.88, 0.025, 0.56);

    const auto drawLilyPad = [&](double xFraction, double yFraction,
                                 double sizeFraction, bool flower) {
        const double center = px(xFraction);
        const double middle = py(yFraction);
        const double padWidth = width * sizeFraction;
        const double padHeight = band * 0.10;

        painter.setPen(QPen(QColor(18, 70, 50, 220),
                            std::max(1.0, band * 0.008)));
        painter.setBrush(QColor(70, 145, 85, 235));
        painter.drawEllipse(QRectF(center - padWidth / 2.0,
                                   middle - padHeight / 2.0,
                                   padWidth,
                                   padHeight));

        QPainterPath notch;
        notch.moveTo(center, middle);
        notch.lineTo(center + padWidth * 0.48, middle - padHeight * 0.28);
        notch.lineTo(center + padWidth * 0.48, middle + padHeight * 0.28);
        notch.closeSubpath();
        painter.fillPath(notch, QColor(55, 130, 165, 235));

        if (flower) {
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(255, 180, 205, 240));
            painter.drawEllipse(QRectF(center + padWidth * 0.16,
                                       middle - padHeight * 0.18,
                                       padWidth * 0.16,
                                       padHeight * 0.36));
        }
    };

    drawLilyPad(0.14, 0.64, 0.045, false);
    drawLilyPad(0.36, 0.72, 0.038, true);
    drawLilyPad(0.57, 0.60, 0.050, false);
    drawLilyPad(0.78, 0.70, 0.042, false);
    drawLilyPad(0.92, 0.62, 0.034, true);

    painter.restore();
}

void MenagerieWidget::paintScene(QPainter& painter, int depthPass)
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
        // For the birds overlay we split the flock into two passes so some birds
        // fly behind the foreground trees and some in front.
        if (depthPass >= 0) {
            const bool frontBird = (index % 2) == 0;
            if ((depthPass == 1) != frontBird) {
                continue;
            }
        }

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
    const bool layeredBirds = settings_.showOverlays &&
                              menagerieStyleFromKey(settings_.style) == MenagerieStyle::Birds;
    if (layeredBirds) {
        paintLandscape(painter);
        paintScene(painter, 0);
        paintLandscapeForeground(painter);
        paintScene(painter, 1);
    } else {
        paintBackdrop(painter);
        paintScene(painter);
    }
    paintOverlay(painter);
    painter.end();
    return image;
}

} // namespace menagerie
