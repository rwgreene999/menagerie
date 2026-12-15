#include "CommandLine.h"

#include "ColorPalette.h"

#include <QApplication>
#include <QCommandLineOption>
#include <QCommandLineParser>

#include <cmath>

namespace menagerie {
namespace {

QCommandLineOption makeOption(const QStringList& names,
                              const QString& description,
                              const QString& valueName = QString())
{
    return QCommandLineOption(names, description, valueName);
}

} // namespace

bool CommandLine::parse(QApplication& application)
{
    QCommandLineParser parser;
    parser.setApplicationDescription(
        QStringLiteral("Interactive murmuration of birds, bats, fish or dots that follows the mouse."));
    parser.addHelpOption();
    parser.addVersionOption();

    const QCommandLineOption countOption = makeOption(
        {QStringLiteral("n"), QStringLiteral("count")},
        QStringLiteral("Number of flock members (10-5000, default 100)."),
        QStringLiteral("count"));
    const QCommandLineOption neighborCapOption = makeOption(
        {QStringLiteral("k"), QStringLiteral("neighbor-cap")},
        QStringLiteral("Maximum neighbours considered per member (8-512, default 64)."),
        QStringLiteral("count"));
    const QCommandLineOption speedOption = makeOption(
        {QStringLiteral("s"), QStringLiteral("speed")},
        QStringLiteral("Flock speed multiplier (0.2-3.0, default 1.0)."),
        QStringLiteral("factor"));
    const QCommandLineOption patternOption = makeOption(
        {QStringLiteral("p"), QStringLiteral("pattern")},
        QStringLiteral("Color pattern: rainbow, warm, cool, ocean, fire, forest, neon, "
                       "pastel, mono or original."),
        QStringLiteral("pattern"));
    const QCommandLineOption styleOption = makeOption(
        {QStringLiteral("t"), QStringLiteral("flock-style")},
        QStringLiteral("Flock style: birds, bats, dots or fish."),
        QStringLiteral("style"));
    const QCommandLineOption colorSpeedOption = makeOption(
        {QStringLiteral("c"), QStringLiteral("color-speed")},
        QStringLiteral("Color change speed (0.0-3.0, default 1.0)."),
        QStringLiteral("factor"));
    const QCommandLineOption mouseToleranceOption = makeOption(
        {QStringLiteral("mouse-tolerance")},
        QStringLiteral("How close flock members try to get to the mouse (0-400, default 60)."),
        QStringLiteral("pixels"));
    const QCommandLineOption backgroundOption = makeOption(
        {QStringLiteral("b"), QStringLiteral("background")},
        QStringLiteral("Background color as #rrggbb (default #0b1020)."),
        QStringLiteral("color"));
    const QCommandLineOption fullscreenOption = makeOption(
        {QStringLiteral("f"), QStringLiteral("fullscreen")},
        QStringLiteral("Start in full screen."));
    const QCommandLineOption windowedOption = makeOption(
        {QStringLiteral("windowed")},
        QStringLiteral("Start windowed, overriding the saved setting."));
    const QCommandLineOption debugOption = makeOption(
        {QStringLiteral("debug")},
        QStringLiteral("Show the current steering pattern in the window title."));
    const QCommandLineOption noDebugOption = makeOption(
        {QStringLiteral("no-debug")},
        QStringLiteral("Hide debug information, overriding the saved setting."));
    const QCommandLineOption showOverlaysOption = makeOption(
        {QStringLiteral("show-overlays")},
        QStringLiteral("Show style-specific scenery overlays (birds hills/trees, fish lake)."));
    const QCommandLineOption noOverlaysOption = makeOption(
        {QStringLiteral("no-overlays")},
        QStringLiteral("Hide style-specific scenery overlays."));
    const QCommandLineOption spritesOption = makeOption(
        {QStringLiteral("sprites")},
        QStringLiteral("Use PNG sprites from this directory."),
        QStringLiteral("directory"));
    const QCommandLineOption configOption = makeOption(
        {QStringLiteral("config")},
        QStringLiteral("Use an alternate configuration file."),
        QStringLiteral("file"));
    const QCommandLineOption resetOption = makeOption(
        {QStringLiteral("reset-config")},
        QStringLiteral("Reset saved settings to defaults."));
    const QCommandLineOption noSaveOption = makeOption(
        {QStringLiteral("no-save")},
        QStringLiteral("Do not write settings during this run."));
    const QCommandLineOption screenshotOption = makeOption(
        {QStringLiteral("screenshot")},
        QStringLiteral("Render a PNG frame to this path and exit."),
        QStringLiteral("file"));
    const QCommandLineOption smokeTestOption = makeOption(
        {QStringLiteral("smoke-test")},
        QStringLiteral("Start briefly and exit (used by packaging tests)."));

    parser.addOptions({countOption, neighborCapOption, speedOption, patternOption, styleOption,
                       colorSpeedOption, mouseToleranceOption, backgroundOption, fullscreenOption,
                       windowedOption, debugOption, noDebugOption, showOverlaysOption,
                       noOverlaysOption, spritesOption, configOption,
                       resetOption, noSaveOption, screenshotOption, smokeTestOption});

    parser.process(application);

    if (parser.isSet(fullscreenOption) && parser.isSet(windowedOption)) {
        error_ = QStringLiteral("--fullscreen and --windowed cannot be used together");
        return false;
    }

    if (parser.isSet(debugOption) && parser.isSet(noDebugOption)) {
        error_ = QStringLiteral("--debug and --no-debug cannot be used together");
        return false;
    }

    if (parser.isSet(showOverlaysOption) && parser.isSet(noOverlaysOption)) {
        error_ = QStringLiteral("--show-overlays and --no-overlays cannot be used together");
        return false;
    }

    if (parser.isSet(countOption)) {
        bool ok = false;
        const int value = parser.value(countOption).toInt(&ok);
        if (!ok || value < kMinBirds || value > kMaxBirds) {
            error_ = QStringLiteral("--count must be an integer from %1 to %2")
                         .arg(kMinBirds)
                         .arg(kMaxBirds);
            return false;
        }
        countSet = true;
        count = value;
    }

    if (parser.isSet(neighborCapOption)) {
        bool ok = false;
        const int value = parser.value(neighborCapOption).toInt(&ok);
        if (!ok || value < kMinNeighborCap || value > kMaxNeighborCap) {
            error_ = QStringLiteral("--neighbor-cap must be an integer from %1 to %2")
                         .arg(kMinNeighborCap)
                         .arg(kMaxNeighborCap);
            return false;
        }
        neighborCapSet = true;
        neighborCap = value;
    }

    if (parser.isSet(speedOption)) {
        bool ok = false;
        const double value = parser.value(speedOption).toDouble(&ok);
        if (!ok || value < kMinSpeed || value > kMaxSpeed) {
            error_ = QStringLiteral("--speed must be between %1 and %2")
                         .arg(kMinSpeed)
                         .arg(kMaxSpeed);
            return false;
        }
        speedSet = true;
        speed = value;
    }

    if (parser.isSet(colorSpeedOption)) {
        bool ok = false;
        const double value = parser.value(colorSpeedOption).toDouble(&ok);
        if (!ok || value < kMinColorSpeed || value > kMaxColorSpeed) {
            error_ = QStringLiteral("--color-speed must be between %1 and %2")
                         .arg(kMinColorSpeed)
                         .arg(kMaxColorSpeed);
            return false;
        }
        colorSpeedSet = true;
        colorSpeed = value;
    }

    if (parser.isSet(mouseToleranceOption)) {
        bool ok = false;
        const double value = parser.value(mouseToleranceOption).toDouble(&ok);
        if (!ok || value < kMinMouseTolerance || value > kMaxMouseTolerance) {
            error_ = QStringLiteral("--mouse-tolerance must be between %1 and %2")
                         .arg(kMinMouseTolerance)
                         .arg(kMaxMouseTolerance);
            return false;
        }
        mouseToleranceSet = true;
        mouseTolerance = value;
    }

    if (parser.isSet(patternOption)) {
        const QString value = parser.value(patternOption).trimmed().toLower();
        if (!ColorPalette::isKnownKey(value)) {
            error_ = QStringLiteral("Unknown color pattern: %1").arg(value);
            return false;
        }
        patternSet = true;
        pattern = value;
    }

    if (parser.isSet(styleOption)) {
        const QString value = parser.value(styleOption).trimmed().toLower();
        if (!isKnownMenagerieStyle(value)) {
            error_ = QStringLiteral("Unknown flock style: %1 (use birds, bats, dots or fish)")
                         .arg(value);
            return false;
        }
        styleSet = true;
        style = value;
    }

    if (parser.isSet(backgroundOption)) {
        const QColor value(parser.value(backgroundOption));
        if (!value.isValid()) {
            error_ = QStringLiteral("--background must be a color such as #0b1020");
            return false;
        }
        backgroundSet = true;
        background = value;
    }

    if (parser.isSet(fullscreenOption) || parser.isSet(windowedOption)) {
        fullscreenSet = true;
        fullscreen = parser.isSet(fullscreenOption);
    }

    if (parser.isSet(debugOption) || parser.isSet(noDebugOption)) {
        debugSet = true;
        debug = parser.isSet(debugOption);
    }

    if (parser.isSet(showOverlaysOption) || parser.isSet(noOverlaysOption)) {
        showOverlaysSet = true;
        showOverlays = parser.isSet(showOverlaysOption);
    }

    spriteDirectory = parser.value(spritesOption).trimmed();
    configPath = parser.value(configOption).trimmed();
    resetConfig = parser.isSet(resetOption);
    noSave = parser.isSet(noSaveOption);
    screenshotPath = parser.value(screenshotOption).trimmed();
    smokeTest = parser.isSet(smokeTestOption);

    return true;
}

void CommandLine::applyTo(MenagerieSettings& settings) const
{
    if (countSet) {
        settings.count = count;
    }
    if (neighborCapSet) {
        settings.neighborCap = neighborCap;
    }
    if (speedSet) {
        settings.speed = speed;
    }
    if (colorSpeedSet) {
        settings.colorSpeed = colorSpeed;
    }
    if (mouseToleranceSet) {
        settings.mouseTolerance = mouseTolerance;
    }
    if (patternSet) {
        settings.pattern = pattern;
    }
    if (styleSet) {
        settings.style = style;
    }
    if (backgroundSet) {
        settings.background = background;
    }
    if (fullscreenSet) {
        settings.fullscreen = fullscreen;
    }
    if (debugSet) {
        settings.debug = debug;
    }
    if (showOverlaysSet) {
        settings.showOverlays = showOverlays;
    }
}

} // namespace menagerie
