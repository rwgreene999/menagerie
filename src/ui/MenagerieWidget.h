#pragma once

#include "MenagerieSettings.h"
#include "render/SpriteAtlas.h"
#include "sim/MenagerieSimulation.h"

#include <QElapsedTimer>
#include <QImage>
#include <QPointF>
#include <QTimer>
#include <QWidget>

class QContextMenuEvent;
class QMouseEvent;
class QPaintEvent;
class QResizeEvent;
class QShowEvent;

namespace menagerie {

class MenagerieWidget : public QWidget {
    Q_OBJECT

public:
    explicit MenagerieWidget(QWidget* parent = nullptr);
    ~MenagerieWidget() override;

    void applySettings(const MenagerieSettings& settings);
    MenagerieSettings settings() const { return settings_; }

    void setSpriteDirectory(const QString& directory);
    bool loadSprites(QString* errorMessage = nullptr);
    QString spriteError() const { return spriteError_; }

    // Name of the steering pattern currently in use, for the debug title.
    QString steeringPatternName() const;
    bool steeringPatternLocked() const;

    // Deterministic helpers used by --screenshot and --smoke-test.
    void advanceForTest(double seconds);
    QImage grabFrame();

signals:
    void optionsRequested(const QPoint& globalPosition);
    void steeringPatternChanged(const QString& patternName);

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void showEvent(QShowEvent* event) override;

private slots:
    void tick();

private:
    void updateVirtualBounds();
    void applyPatternColors();
    void paintBackdrop(QPainter& painter);
    void paintLandscape(QPainter& painter);
    void paintLandscapeForeground(QPainter& painter);
    void paintFishBackdrop(QPainter& painter);
    void paintScene(QPainter& painter, int depthPass = -1);
    void paintOverlay(QPainter& painter);
    void step(double deltaSeconds);
    int colorIndexForBird(int birdIndex, int baseIndex) const;

    MenagerieSettings settings_;
    MenagerieSimulation simulation_;
    SpriteAtlas atlas_;

    QTimer timer_;
    QElapsedTimer frameClock_;

    QPointF mousePosition_;
    QPointF lastMousePosition_;
    QElapsedTimer mouseClock_;
    float mouseSpeed_ = 0.0f;
    bool mouseValid_ = false;

    double colorPhase_ = 0.0;
    double hintTimer_ = 0.0;
    bool hintVisible_ = true;
    bool initialized_ = false;

    bool spritesReady_ = false;
    QString spriteDirectory_;
    QString spriteError_;
    QString currentPatternKey_;
    MenageriePattern lastPattern_ = MenageriePattern::Drift;
};

} // namespace menagerie
