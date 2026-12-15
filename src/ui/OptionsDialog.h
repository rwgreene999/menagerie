#pragma once

#include "MenagerieSettings.h"

#include <QDialog>

class QCheckBox;
class QComboBox;
class QKeyEvent;
class QLabel;
class QPushButton;
class QSlider;
class QSpinBox;

namespace menagerie {

class OptionsDialog : public QDialog {
    Q_OBJECT

public:
    explicit OptionsDialog(QWidget* parent = nullptr);

    void setSettings(const MenagerieSettings& settings, const QString& configPath);
    MenagerieSettings settings() const { return settings_; }

signals:
    void settingsChanged(const menagerie::MenagerieSettings& settings);
    void resetRequested();
    void saveRequested();
    void quitRequested();
    void fullscreenRequested();

protected:
    void keyPressEvent(QKeyEvent* event) override;

private:
    void emitChanged();
    void updateValueLabels();
    void updateBackgroundButton();

    MenagerieSettings settings_;

    QSpinBox* countBox_ = nullptr;
    QSlider* countSlider_ = nullptr;
    QSpinBox* neighborCapBox_ = nullptr;
    QComboBox* patternBox_ = nullptr;
    QComboBox* styleBox_ = nullptr;
    QSlider* speedSlider_ = nullptr;
    QSlider* colorSpeedSlider_ = nullptr;
    QSlider* mouseToleranceSlider_ = nullptr;
    QLabel* speedValue_ = nullptr;
    QLabel* colorSpeedValue_ = nullptr;
    QLabel* mouseToleranceValue_ = nullptr;
    QPushButton* backgroundButton_ = nullptr;
    QCheckBox* overlaysBox_ = nullptr;
    QCheckBox* debugBox_ = nullptr;
    QLabel* configLabel_ = nullptr;
};

} // namespace menagerie
