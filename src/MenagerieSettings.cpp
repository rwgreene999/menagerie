#include "MenagerieSettings.h"

#include "ColorPalette.h"

#include <array>

namespace menagerie {
namespace {

const std::array<const char*, static_cast<int>(MenagerieStyle::Count)> kStyleKeys = {
    "birds", "bats", "dots", "fish",
};

const std::array<const char*, static_cast<int>(MenagerieStyle::Count)> kStyleNames = {
    "Birds", "Bats", "Small dots", "Fish",
};

const std::array<const char*, static_cast<int>(MenagerieStyle::Count)> kStyleRoots = {
    ":/sprites", ":/sprites_bats", ":/sprites_dots", ":/sprites_fish",
};

} // namespace

QStringList menagerieStyleKeys()
{
    QStringList result;
    for (const char* key : kStyleKeys) {
        result.append(QString::fromLatin1(key));
    }
    return result;
}

QStringList menagerieStyleDisplayNames()
{
    QStringList result;
    for (const char* name : kStyleNames) {
        result.append(QString::fromLatin1(name));
    }
    return result;
}

QString menagerieStyleKey(MenagerieStyle style)
{
    return QString::fromLatin1(kStyleKeys.at(static_cast<int>(style)));
}

QString menagerieStyleDisplayName(MenagerieStyle style)
{
    return QString::fromLatin1(kStyleNames.at(static_cast<int>(style)));
}

bool isKnownMenagerieStyle(const QString& key)
{
    for (const char* candidate : kStyleKeys) {
        if (key == QLatin1String(candidate)) {
            return true;
        }
    }
    return false;
}

MenagerieStyle menagerieStyleFromKey(const QString& key, MenagerieStyle fallback)
{
    for (int i = 0; i < static_cast<int>(MenagerieStyle::Count); ++i) {
        if (key == QLatin1String(kStyleKeys.at(i))) {
            return static_cast<MenagerieStyle>(i);
        }
    }
    return fallback;
}

QString menagerieStyleResourceRoot(MenagerieStyle style)
{
    return QString::fromLatin1(kStyleRoots.at(static_cast<int>(style)));
}

void MenagerieSettings::sanitize()
{
    count = clampBirdCount(count);
    neighborCap = clampNeighborCap(neighborCap);
    speed = clampSpeed(speed);
    colorSpeed = clampColorSpeed(colorSpeed);
    mouseTolerance = clampMouseTolerance(mouseTolerance);

    if (!ColorPalette::isKnownKey(pattern)) {
        pattern = ColorPalette::key(ColorPalette::Rainbow);
    }
    if (!isKnownMenagerieStyle(style)) {
        style = menagerieStyleKey(MenagerieStyle::Birds);
    }
    if (!background.isValid()) {
        background = QColor(0x0b, 0x10, 0x20);
    }
}

} // namespace menagerie
