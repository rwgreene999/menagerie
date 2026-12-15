#pragma once

#include "MenagerieSettings.h"

#include <QColor>
#include <QString>

class QApplication;

namespace menagerie {

struct CommandLine {
    bool countSet = false;
    int count = 100;

    bool neighborCapSet = false;
    int neighborCap = kDefaultNeighborCap;

    bool speedSet = false;
    double speed = 1.0;

    bool colorSpeedSet = false;
    double colorSpeed = 1.0;

    bool mouseToleranceSet = false;
    double mouseTolerance = kDefaultMouseTolerance;

    bool patternSet = false;
    QString pattern;

    bool styleSet = false;
    QString style;

    bool backgroundSet = false;
    QColor background;

    bool fullscreenSet = false;
    bool fullscreen = false;

    bool debugSet = false;
    bool debug = false;

    bool showOverlaysSet = false;
    bool showOverlays = true;

    QString spriteDirectory;
    QString configPath;
    bool resetConfig = false;
    bool noSave = false;
    QString screenshotPath;
    bool smokeTest = false;

    // Returns false after filling errorString().  --help and --version exit the
    // process from inside this call, which is the usual Qt behaviour.
    bool parse(QApplication& application);
    void applyTo(MenagerieSettings& settings) const;

    QString errorString() const { return error_; }

private:
    QString error_;
};

} // namespace menagerie
