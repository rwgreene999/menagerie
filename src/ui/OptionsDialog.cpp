#include "OptionsDialog.h"

#include "ColorPalette.h"

#include <QCheckBox>
#include <QColorDialog>
#include <QComboBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSlider>
#include <QSpinBox>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>

namespace menagerie
{

    OptionsDialog::OptionsDialog(QWidget *parent)
        : QDialog(parent)
    {
        setWindowTitle(QStringLiteral("Menagerie options"));
        setWindowFlag(Qt::Tool, true);
        setModal(false);
        setMinimumWidth(400);

        setStyleSheet(QStringLiteral(
            "QDialog { background: #141a2e; color: #e8eefc; }"
            "QLabel { color: #e8eefc; }"
            "QSpinBox, QComboBox {"
            "  background: #0e1425; color: #e8eefc; border: 1px solid #2c3859;"
            "  padding: 4px 6px; border-radius: 4px; min-height: 22px;"
            "}"
            "QComboBox QAbstractItemView {"
            "  background: #0e1425; color: #e8eefc; selection-background-color: #2b3d69;"
            "}"
            "QSlider::groove:horizontal {"
            "  height: 5px; background: #2c3859; border-radius: 2px;"
            "}"
            "QSlider::sub-page:horizontal { background: #5b8def; border-radius: 2px; }"
            "QSlider::handle:horizontal {"
            "  background: #dce7ff; width: 14px; margin: -5px 0; border-radius: 7px;"
            "}"
            "QPushButton {"
            "  background: #223055; color: #e8eefc; border: 1px solid #34456f;"
            "  padding: 6px 12px; border-radius: 5px;"
            "}"
            "QPushButton:hover { background: #2b3d69; }"
            "QPushButton:pressed { background: #1a2542; }"));

        auto *root = new QVBoxLayout(this);
        root->setContentsMargins(18, 16, 18, 14);
        root->setSpacing(12);

        auto *title = new QLabel(QStringLiteral("Murmuration options"), this);
        QFont titleFont = title->font();
        titleFont.setPointSizeF(titleFont.pointSizeF() + 2.0);
        titleFont.setBold(true);
        title->setFont(titleFont);
        root->addWidget(title);

        auto *form = new QFormLayout();
        form->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        form->setFormAlignment(Qt::AlignLeft | Qt::AlignTop);
        form->setHorizontalSpacing(16);
        form->setVerticalSpacing(10);

        styleBox_ = new QComboBox(this);
        const QStringList styleKeys = menagerieStyleKeys();
        const QStringList styleNames = menagerieStyleDisplayNames();
        for (int i = 0; i < styleKeys.size(); ++i)
        {
            styleBox_->addItem(styleNames.value(i), styleKeys.at(i));
        }
        form->addRow(QStringLiteral("Flock style"), styleBox_);

        auto *countRow = new QWidget(this);
        auto *countLayout = new QHBoxLayout(countRow);
        countLayout->setContentsMargins(0, 0, 0, 0);
        countLayout->setSpacing(10);
        countSlider_ = new QSlider(Qt::Horizontal, countRow);
        countSlider_->setRange(kMinBirds, kMaxBirds);
        countSlider_->setSingleStep(10);
        countSlider_->setPageStep(100);
        countSlider_->setToolTip(QStringLiteral("Flock size: small to full size"));
        countBox_ = new QSpinBox(countRow);
        countBox_->setRange(kMinBirds, kMaxBirds);
        countBox_->setSingleStep(10);
        countBox_->setSuffix(QStringLiteral(" items"));
        countBox_->setMinimumWidth(106);
        countLayout->addWidget(countSlider_, 1);
        countLayout->addWidget(countBox_);
        form->addRow(QStringLiteral("Flock size"), countRow);

        neighborCapBox_ = new QSpinBox(this);
        neighborCapBox_->setRange(kMinNeighborCap, kMaxNeighborCap);
        neighborCapBox_->setSingleStep(8);
        neighborCapBox_->setSuffix(QStringLiteral(" neighbors"));
        neighborCapBox_->setToolTip(
            QStringLiteral("Maximum neighbours used for flocking math. "
                           "Lower is faster when the flock is dense."));
        form->addRow(QStringLiteral("Neighbor cap"), neighborCapBox_);

        backgroundButton_ = new QPushButton(this);
        backgroundButton_->setMinimumWidth(120);
        form->addRow(QStringLiteral("Background"), backgroundButton_);

        patternBox_ = new QComboBox(this);
        const QStringList keys = ColorPalette::keys();
        const QStringList names = ColorPalette::displayNames();
        for (int i = 0; i < keys.size(); ++i)
        {
            patternBox_->addItem(names.value(i), keys.at(i));
        }
        form->addRow(QStringLiteral("Color pattern"), patternBox_);

        overlaysBox_ = new QCheckBox(
            QStringLiteral("Show scenery overlays (birds hills/trees, fish lake)"), this);
        overlaysBox_->setToolTip(
            QStringLiteral("Draws style-specific scenery in front of the background but behind the flock."));
        form->addRow(QStringLiteral("Overlays"), overlaysBox_);

        auto *speedRow = new QWidget(this);
        auto *speedLayout = new QHBoxLayout(speedRow);
        speedLayout->setContentsMargins(0, 0, 0, 0);
        speedLayout->setSpacing(10);
        speedSlider_ = new QSlider(Qt::Horizontal, speedRow);
        speedSlider_->setRange(
            static_cast<int>(kMinSpeed * 100.0), static_cast<int>(kMaxSpeed * 100.0));
        speedValue_ = new QLabel(speedRow);
        speedValue_->setMinimumWidth(48);
        speedValue_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        speedLayout->addWidget(speedSlider_, 1);
        speedLayout->addWidget(speedValue_);
        form->addRow(QStringLiteral("Flock speed"), speedRow);

        auto *toleranceRow = new QWidget(this);
        auto *toleranceLayout = new QHBoxLayout(toleranceRow);
        toleranceLayout->setContentsMargins(0, 0, 0, 0);
        toleranceLayout->setSpacing(10);
        mouseToleranceSlider_ = new QSlider(Qt::Horizontal, toleranceRow);
        mouseToleranceSlider_->setRange(static_cast<int>(kMinMouseTolerance),
                                        static_cast<int>(kMaxMouseTolerance));
        mouseToleranceSlider_->setToolTip(
            QStringLiteral("How close flock members try to get to the mouse pointer (0 allows piling on)."));
        mouseToleranceValue_ = new QLabel(toleranceRow);
        mouseToleranceValue_->setMinimumWidth(48);
        mouseToleranceValue_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        toleranceLayout->addWidget(mouseToleranceSlider_, 1);
        toleranceLayout->addWidget(mouseToleranceValue_);
        form->addRow(QStringLiteral("Mouse intolerance"), toleranceRow);

        auto *colorRow = new QWidget(this);
        auto *colorLayout = new QHBoxLayout(colorRow);
        colorLayout->setContentsMargins(0, 0, 0, 0);
        colorLayout->setSpacing(10);
        colorSpeedSlider_ = new QSlider(Qt::Horizontal, colorRow);
        colorSpeedSlider_->setRange(
            static_cast<int>(kMinColorSpeed * 100.0), static_cast<int>(kMaxColorSpeed * 100.0));
        colorSpeedValue_ = new QLabel(colorRow);
        colorSpeedValue_->setMinimumWidth(48);
        colorSpeedValue_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        colorLayout->addWidget(colorSpeedSlider_, 1);
        colorLayout->addWidget(colorSpeedValue_);
        form->addRow(QStringLiteral("Color chg speed"), colorRow);

        auto *fullscreenButton = new QPushButton(QStringLiteral("Toggle full screen (F11)"), this);
        form->addRow(QStringLiteral("Full screen"), fullscreenButton);

        debugBox_ = new QCheckBox(
            QStringLiteral("Show current steering pattern in the title"), this);
        debugBox_->setToolTip(
            QStringLiteral("Adds the active murmuration pattern to the window title."));
        form->addRow(QStringLiteral("Debug information"), debugBox_);

        root->addLayout(form);

        auto *separator = new QFrame(this);
        separator->setFrameShape(QFrame::HLine);
        separator->setStyleSheet(QStringLiteral("color: #2c3859;"));
        root->addWidget(separator);

        configLabel_ = new QLabel(this);
        configLabel_->setWordWrap(true);
        configLabel_->setTextInteractionFlags(Qt::TextSelectableByMouse);
        QFont small = configLabel_->font();
        small.setPointSizeF(std::max(7.0, small.pointSizeF() - 1.0));
        configLabel_->setFont(small);
        configLabel_->setStyleSheet(QStringLiteral("color: #9fb0d6;"));
        root->addWidget(configLabel_);

        auto *buttonGrid = new QHBoxLayout();
        buttonGrid->setSpacing(8);

        auto *resetButton = new QPushButton(QStringLiteral("Reset"), this);
        auto *saveButton = new QPushButton(QStringLiteral("Save now"), this);
        auto *closeButton = new QPushButton(QStringLiteral("Close"), this);
        auto *quitButton = new QPushButton(QStringLiteral("Quit Menagerie"), this);
        quitButton->setStyleSheet(QStringLiteral(
            "QPushButton { background: #5a1f2b; border-color: #8a3344; }"
            "QPushButton:hover { background: #742838; }"));

        buttonGrid->addWidget(resetButton);
        buttonGrid->addWidget(saveButton);
        buttonGrid->addStretch(1);
        buttonGrid->addWidget(closeButton);
        buttonGrid->addWidget(quitButton);
        root->addLayout(buttonGrid);

        connect(countBox_, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int value)
                {
        const QSignalBlocker blockSlider(countSlider_);
        countSlider_->setValue(value);
        settings_.count = value;
        emitChanged(); });
        connect(countSlider_, &QSlider::valueChanged, this, [this](int value)
                {
        const QSignalBlocker blockBox(countBox_);
        countBox_->setValue(value);
        settings_.count = value;
        emitChanged(); });
        connect(neighborCapBox_, QOverload<int>::of(&QSpinBox::valueChanged), this,
                [this](int value)
                {
                    settings_.neighborCap = value;
                    emitChanged();
                });
        connect(patternBox_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
                [this](int index)
                {
                    settings_.pattern = patternBox_->itemData(index).toString();
                    emitChanged();
                });
        connect(styleBox_, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
                [this](int index)
                {
                    settings_.style = styleBox_->itemData(index).toString();
                    emitChanged();
                });
        connect(speedSlider_, &QSlider::valueChanged, this, [this](int value)
                {
        settings_.speed = value / 100.0;
        updateValueLabels();
        emitChanged(); });
        connect(mouseToleranceSlider_, &QSlider::valueChanged, this, [this](int value)
                {
        settings_.mouseTolerance = static_cast<double>(value);
        updateValueLabels();
        emitChanged(); });
        connect(colorSpeedSlider_, &QSlider::valueChanged, this, [this](int value)
                {
        settings_.colorSpeed = value / 100.0;
        updateValueLabels();
        emitChanged(); });
        connect(backgroundButton_, &QPushButton::clicked, this, [this]
                {
        const QColor chosen = QColorDialog::getColor(
            settings_.background, this, QStringLiteral("Background color"));
        if (chosen.isValid()) {
            settings_.background = chosen;
            updateBackgroundButton();
            emitChanged();
        } });
        connect(fullscreenButton, &QPushButton::clicked, this,
                &OptionsDialog::fullscreenRequested);
        connect(overlaysBox_, &QCheckBox::toggled, this, [this](bool checked)
                {
        settings_.showOverlays = checked;
        emitChanged(); });
        connect(debugBox_, &QCheckBox::toggled, this, [this](bool checked)
                {
        settings_.debug = checked;
        emitChanged(); });
        connect(resetButton, &QPushButton::clicked, this, &OptionsDialog::resetRequested);
        connect(saveButton, &QPushButton::clicked, this, &OptionsDialog::saveRequested);
        connect(closeButton, &QPushButton::clicked, this, &QDialog::hide);
        connect(quitButton, &QPushButton::clicked, this, &OptionsDialog::quitRequested);

        setSettings(MenagerieSettings{}, QString());
    }

    void OptionsDialog::setSettings(const MenagerieSettings &settings, const QString &configPath)
    {
        settings_ = settings;
        settings_.sanitize();

        const QSignalBlocker blockCount(countBox_);
        const QSignalBlocker blockCountSlider(countSlider_);
        const QSignalBlocker blockNeighborCap(neighborCapBox_);
        const QSignalBlocker blockPattern(patternBox_);
        const QSignalBlocker blockStyle(styleBox_);
        const QSignalBlocker blockSpeed(speedSlider_);
        const QSignalBlocker blockColorSpeed(colorSpeedSlider_);
        const QSignalBlocker blockMouseTolerance(mouseToleranceSlider_);
        const QSignalBlocker blockOverlays(overlaysBox_);
        const QSignalBlocker blockDebug(debugBox_);

        countBox_->setValue(settings_.count);
        countSlider_->setValue(settings_.count);
        neighborCapBox_->setValue(settings_.neighborCap);

        const int patternIndex = patternBox_->findData(settings_.pattern);
        patternBox_->setCurrentIndex(patternIndex >= 0 ? patternIndex : 0);

        const int styleIndex = styleBox_->findData(settings_.style);
        styleBox_->setCurrentIndex(styleIndex >= 0 ? styleIndex : 0);

        speedSlider_->setValue(static_cast<int>(std::lround(settings_.speed * 100.0)));
        colorSpeedSlider_->setValue(static_cast<int>(std::lround(settings_.colorSpeed * 100.0)));
        mouseToleranceSlider_->setValue(static_cast<int>(std::lround(settings_.mouseTolerance)));
        overlaysBox_->setChecked(settings_.showOverlays);
        debugBox_->setChecked(settings_.debug);

        updateValueLabels();
        updateBackgroundButton();

        if (configPath.isEmpty())
        {
            configLabel_->setText(QStringLiteral("Changes are saved automatically."));
        }
        else
        {
            configLabel_->setText(
                QStringLiteral("Settings: %1\nChanges are saved automatically.").arg(configPath));
        }
        adjustSize();
    }

    void OptionsDialog::keyPressEvent(QKeyEvent *event)
    {
        if (event->key() == Qt::Key_Escape)
        {
            hide();
            event->accept();
            return;
        }
        QDialog::keyPressEvent(event);
    }

    void OptionsDialog::emitChanged()
    {
        emit settingsChanged(settings_);
    }

    void OptionsDialog::updateValueLabels()
    {
        speedValue_->setText(
            QStringLiteral("%1x").arg(speedSlider_->value() / 100.0, 0, 'f', 1));
        if (colorSpeedSlider_->value() == 0)
        {
            colorSpeedValue_->setText(QStringLiteral("off"));
        }
        else
        {
            colorSpeedValue_->setText(
                QStringLiteral("%1x").arg(colorSpeedSlider_->value() / 100.0, 0, 'f', 1));
        }
        mouseToleranceValue_->setText(QStringLiteral("%1 px").arg(mouseToleranceSlider_->value()));
    }

    void OptionsDialog::updateBackgroundButton()
    {
        backgroundButton_->setText(settings_.background.name().toUpper());
        const QColor textColor = settings_.background.lightness() > 140
                                     ? QColor(20, 24, 34)
                                     : QColor(240, 244, 255);
        backgroundButton_->setStyleSheet(
            QStringLiteral("QPushButton { background-color: %1; color: %2;"
                           " border: 1px solid #4a5d8c; padding: 6px 12px;"
                           " border-radius: 5px; }")
                .arg(settings_.background.name(), textColor.name()));
    }

} // namespace menagerie
