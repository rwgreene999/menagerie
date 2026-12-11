#pragma once

#include "MenagerieSettings.h"

#include <QMainWindow>

class QCloseEvent;
class QKeyEvent;
class QTimer;

namespace menagerie {

class MenagerieWidget;
class OptionsDialog;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(const MenagerieSettings& settings,
               const QString& configPath,
               const QString& spriteDirectory,
               bool saveEnabled,
               QWidget* parent = nullptr);

    MenagerieWidget* menagerieWidget() const { return menagerie_; }

    void saveNow();

public slots:
    void toggleFullscreen();

protected:
    void keyPressEvent(QKeyEvent* event) override;
    void closeEvent(QCloseEvent* event) override;

private slots:
    void showOptions(const QPoint& globalPosition);
    void handleSettingsChanged(const MenagerieSettings& settings);
    void handleReset();
    void handleFullscreen();
    void scheduleSave();

private:
    void applySettings(const MenagerieSettings& settings);
    void updateWindowTitle();
    void positionOptions(const QPoint& globalPosition);

    MenagerieWidget* menagerie_ = nullptr;
    OptionsDialog* options_ = nullptr;
    MenagerieSettings settings_;
    QString configPath_;
    bool saveEnabled_ = true;
    QTimer* saveTimer_ = nullptr;
};

} // namespace menagerie
