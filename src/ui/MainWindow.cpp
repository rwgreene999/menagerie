#include "MainWindow.h"

#include "AppConfig.h"
#include "ui/MenagerieWidget.h"
#include "ui/OptionsDialog.h"

#include <QCloseEvent>
#include <QGuiApplication>
#include <QIcon>
#include <QKeyEvent>
#include <QKeySequence>
#include <QScreen>
#include <QShortcut>
#include <QTimer>

#include <algorithm>

namespace menagerie {

MainWindow::MainWindow(const MenagerieSettings& settings,
                       const QString& configPath,
                       const QString& spriteDirectory,
                       bool saveEnabled,
                       QWidget* parent)
    : QMainWindow(parent)
    , settings_(settings)
    , configPath_(configPath)
    , saveEnabled_(saveEnabled)
{
    settings_.sanitize();

    setWindowTitle(QStringLiteral("Menagerie"));
    setWindowIcon(QIcon(QStringLiteral(":/icons/menagerie-256.png")));
    resize(1280, 800);
    setMinimumSize(640, 480);

    menagerie_ = new MenagerieWidget(this);
    setCentralWidget(menagerie_);

    if (!spriteDirectory.isEmpty()) {
        menagerie_->setSpriteDirectory(spriteDirectory);
    }
    menagerie_->applySettings(settings_);
    updateWindowTitle();

    options_ = new OptionsDialog(this);
    options_->setSettings(settings_, configPath_);

    saveTimer_ = new QTimer(this);
    saveTimer_->setSingleShot(true);
    saveTimer_->setInterval(500);
    connect(saveTimer_, &QTimer::timeout, this, &MainWindow::saveNow);

    connect(menagerie_, &MenagerieWidget::optionsRequested, this, &MainWindow::showOptions);
    connect(menagerie_, &MenagerieWidget::steeringPatternChanged, this,
            [this](const QString&) { updateWindowTitle(); });
    connect(options_, &OptionsDialog::settingsChanged, this,
            &MainWindow::handleSettingsChanged);
    connect(options_, &OptionsDialog::resetRequested, this, &MainWindow::handleReset);
    connect(options_, &OptionsDialog::saveRequested, this, &MainWindow::saveNow);
    connect(options_, &OptionsDialog::quitRequested, this, &QWidget::close);
    connect(options_, &OptionsDialog::fullscreenRequested, this,
            &MainWindow::handleFullscreen);

    auto* fullscreenShortcut = new QShortcut(QKeySequence(Qt::Key_F11), this);
    fullscreenShortcut->setContext(Qt::ApplicationShortcut);
    connect(fullscreenShortcut, &QShortcut::activated, this, &MainWindow::toggleFullscreen);

    auto* quitShortcut = new QShortcut(QKeySequence::Quit, this);
    quitShortcut->setContext(Qt::ApplicationShortcut);
    connect(quitShortcut, &QShortcut::activated, this, &QWidget::close);

    auto* escapeShortcut = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    escapeShortcut->setContext(Qt::ApplicationShortcut);
    connect(escapeShortcut, &QShortcut::activated, this, [this] {
        if (options_->isVisible()) {
            options_->hide();
        } else if (isFullScreen()) {
            showNormal();
            settings_.fullscreen = false;
            scheduleSave();
        }
    });
}

void MainWindow::applySettings(const MenagerieSettings& settings)
{
    settings_ = settings;
    settings_.sanitize();
    menagerie_->applySettings(settings_);
    updateWindowTitle();
}

void MainWindow::updateWindowTitle()
{
    QString title = QStringLiteral("Menagerie");
    if (settings_.debug && menagerie_) {
        title += QStringLiteral(" — %1").arg(menagerie_->steeringPatternName());
    }
    setWindowTitle(title);
}

void MainWindow::handleSettingsChanged(const MenagerieSettings& settings)
{
    applySettings(settings);
    scheduleSave();
}

void MainWindow::handleReset()
{
    MenagerieSettings defaults;
    defaults.fullscreen = isFullScreen();
    defaults.sanitize();
    options_->setSettings(defaults, configPath_);
    applySettings(defaults);
    scheduleSave();
}

void MainWindow::handleFullscreen()
{
    toggleFullscreen();
}

void MainWindow::toggleFullscreen()
{
    if (isFullScreen()) {
        showNormal();
    } else {
        showFullScreen();
    }
    settings_.fullscreen = isFullScreen();
    scheduleSave();
}

void MainWindow::showOptions(const QPoint& globalPosition)
{
    if (options_->isVisible()) {
        options_->hide();
        return;
    }

    options_->setSettings(settings_, configPath_);
    positionOptions(globalPosition);
    options_->show();
    options_->raise();
    options_->activateWindow();
}

void MainWindow::positionOptions(const QPoint& globalPosition)
{
    QScreen* targetScreen = QGuiApplication::screenAt(globalPosition);
    if (!targetScreen) {
        targetScreen = screen();
    }
    const QRect available = targetScreen ? targetScreen->availableGeometry()
                                         : QRect(0, 0, 1280, 800);

    const QSize size = options_->sizeHint();
    QPoint position = globalPosition + QPoint(18, 18);

    if (position.x() + size.width() > available.right()) {
        position.setX(globalPosition.x() - size.width() - 18);
    }
    if (position.y() + size.height() > available.bottom()) {
        position.setY(globalPosition.y() - size.height() - 18);
    }

    const int minimumX = available.left() + 8;
    const int minimumY = available.top() + 8;
    const int maximumX = std::max(minimumX, available.right() - size.width() - 8);
    const int maximumY = std::max(minimumY, available.bottom() - size.height() - 8);
    position.setX(std::clamp(position.x(), minimumX, maximumX));
    position.setY(std::clamp(position.y(), minimumY, maximumY));

    options_->move(position);
}

void MainWindow::scheduleSave()
{
    if (saveEnabled_ && saveTimer_) {
        saveTimer_->start();
    }
}

void MainWindow::saveNow()
{
    if (!saveEnabled_) {
        return;
    }
    if (saveTimer_) {
        saveTimer_->stop();
    }
    settings_.fullscreen = isFullScreen();
    AppConfig::save(configPath_, settings_);
}

void MainWindow::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_F11) {
        toggleFullscreen();
        event->accept();
        return;
    }
    if (event->key() == Qt::Key_Escape) {
        if (options_->isVisible()) {
            options_->hide();
        } else if (isFullScreen()) {
            showNormal();
            settings_.fullscreen = false;
            scheduleSave();
        }
        event->accept();
        return;
    }
    QMainWindow::keyPressEvent(event);
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    saveNow();
    if (options_) {
        options_->hide();
    }
    event->accept();
    QMainWindow::closeEvent(event);
}

} // namespace menagerie
