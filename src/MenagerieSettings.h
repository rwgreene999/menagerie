#pragma once

#include <QColor>
#include <QString>
#include <QStringList>

namespace menagerie {

// Public limits.  They are enforced in the configuration loader, the command
// line and every UI control so a hand-edited file can never break the app.
// The minimum is deliberately small so the flock can be dialled down to a tiny
// group, while the maximum supports large displays and dense demonstrations.
inline constexpr int kMinBirds = 10;
inline constexpr int kMaxBirds = 5000;
inline constexpr int kMinNeighborCap = 8;
inline constexpr int kMaxNeighborCap = 512;
inline constexpr int kDefaultNeighborCap = 64;
inline constexpr double kMinSpeed = 0.2;
inline constexpr double kMaxSpeed = 3.0;
inline constexpr double kMinColorSpeed = 0.0;
inline constexpr double kMaxColorSpeed = 3.0;
inline constexpr double kMinMouseTolerance = 0.0;
inline constexpr double kMaxMouseTolerance = 400.0;
inline constexpr double kDefaultMouseTolerance = 60.0;

// Built-in sprite packs.  An external --sprites directory still takes
// precedence over the selected style.
enum class MenagerieStyle {
    Birds = 0,
    Bats,
    Dots,
    Fish,
    Count
};

QStringList menagerieStyleKeys();
QStringList menagerieStyleDisplayNames();
QString menagerieStyleKey(MenagerieStyle style);
QString menagerieStyleDisplayName(MenagerieStyle style);
bool isKnownMenagerieStyle(const QString& key);
MenagerieStyle menagerieStyleFromKey(const QString& key, MenagerieStyle fallback = MenagerieStyle::Birds);
QString menagerieStyleResourceRoot(MenagerieStyle style);

struct MenagerieSettings {
    int count = 100;
    int neighborCap = kDefaultNeighborCap;
    double speed = 1.0;
    double colorSpeed = 1.0;
    double mouseTolerance = kDefaultMouseTolerance;
    QString pattern = QStringLiteral("rainbow");
    QString style = QStringLiteral("birds");
    QColor background = QColor(0x0b, 0x10, 0x20);
    bool fullscreen = false;
    bool debug = false;
    bool showOverlays = true;

    void sanitize();
};

inline int clampBirdCount(int value)
{
    return value < kMinBirds ? kMinBirds : (value > kMaxBirds ? kMaxBirds : value);
}

inline int clampNeighborCap(int value)
{
    return value < kMinNeighborCap ? kMinNeighborCap
                                   : (value > kMaxNeighborCap ? kMaxNeighborCap : value);
}

inline double clampSpeed(double value)
{
    return value < kMinSpeed ? kMinSpeed : (value > kMaxSpeed ? kMaxSpeed : value);
}

inline double clampColorSpeed(double value)
{
    return value < kMinColorSpeed ? kMinColorSpeed
                                  : (value > kMaxColorSpeed ? kMaxColorSpeed : value);
}

inline double clampMouseTolerance(double value)
{
    return value < kMinMouseTolerance ? kMinMouseTolerance
                                      : (value > kMaxMouseTolerance ? kMaxMouseTolerance : value);
}

} // namespace menagerie
