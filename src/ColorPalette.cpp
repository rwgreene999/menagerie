#include "ColorPalette.h"

#include <array>
#include <cmath>

namespace menagerie {
namespace {

QColor hex(const char* value)
{
    return QColor(QString::fromLatin1(value));
}

// Interpolate a short list of anchor colours into a longer loop.  This keeps
// the source readable while giving the atlas enough samples that a slow colour
// cycle still looks smooth.
QVector<QColor> expand(const QVector<QColor>& anchors, int wanted = 12)
{
    if (anchors.isEmpty()) {
        return {QColor(Qt::white)};
    }
    if (anchors.size() == 1) {
        return anchors;
    }

    QVector<QColor> result;
    result.reserve(wanted);
    const int count = anchors.size();
    for (int i = 0; i < wanted; ++i) {
        const double position = static_cast<double>(i) * count / wanted;
        const int index = static_cast<int>(std::floor(position)) % count;
        const double fraction = position - std::floor(position);
        const QColor& a = anchors.at(index);
        const QColor& b = anchors.at((index + 1) % count);
        result.append(QColor::fromRgbF(
            a.redF() + (b.redF() - a.redF()) * fraction,
            a.greenF() + (b.greenF() - a.greenF()) * fraction,
            a.blueF() + (b.blueF() - a.blueF()) * fraction));
    }
    return result;
}

const QVector<QColor>& baseColors(ColorPalette::Pattern pattern)
{
    static const std::array<QVector<QColor>, ColorPalette::PatternCount> table = [] {
        std::array<QVector<QColor>, ColorPalette::PatternCount> value;

        QVector<QColor> rainbow;
        rainbow.reserve(12);
        for (int i = 0; i < 12; ++i) {
            rainbow.append(QColor::fromHsv((i * 30) % 360, 215, 255));
        }
        value[ColorPalette::Rainbow] = rainbow;

        value[ColorPalette::Warm] = expand({
            hex("#ffb703"), hex("#fb8500"), hex("#ff6b6b"),
            hex("#d62828"), hex("#f77f00"), hex("#ffd166"),
        });
        value[ColorPalette::Cool] = expand({
            hex("#48cae4"), hex("#00b4d8"), hex("#0077b6"),
            hex("#4361ee"), hex("#4cc9f0"), hex("#90e0ef"),
        });
        value[ColorPalette::Ocean] = expand({
            hex("#caf0f8"), hex("#90e0ef"), hex("#00b4d8"),
            hex("#0077b6"), hex("#023e8a"), hex("#48cae4"),
        });
        value[ColorPalette::Fire] = expand({
            hex("#fff3b0"), hex("#ffba08"), hex("#f48c06"),
            hex("#e85d04"), hex("#dc2f02"), hex("#9d0208"),
        });
        value[ColorPalette::Forest] = expand({
            hex("#d8f3dc"), hex("#95d5b2"), hex("#52b788"),
            hex("#2d6a4f"), hex("#40916c"), hex("#b7e4c7"),
        });
        value[ColorPalette::Neon] = expand({
            hex("#f72585"), hex("#b5179e"), hex("#7209b7"),
            hex("#3a0ca3"), hex("#4361ee"), hex("#4cc9f0"),
        });
        value[ColorPalette::Pastel] = expand({
            hex("#ffc8dd"), hex("#ffafcc"), hex("#bde0fe"),
            hex("#a2d2ff"), hex("#cdb4db"), hex("#b8f2e6"),
        });
        value[ColorPalette::Mono] = expand({
            hex("#f8f9fa"), hex("#dee2e6"), hex("#ced4da"),
            hex("#adb5bd"), hex("#6c757d"), hex("#495057"),
        });
        value[ColorPalette::Original] = {QColor(Qt::white)};
        return value;
    }();
    return table.at(static_cast<int>(pattern));
}

const std::array<const char*, ColorPalette::PatternCount> kKeys = {
    "rainbow", "warm", "cool", "ocean", "fire",
    "forest", "neon", "pastel", "mono", "original",
};

const std::array<const char*, ColorPalette::PatternCount> kNames = {
    "Rainbow", "Warm sunset", "Cool breeze", "Ocean", "Fire",
    "Forest", "Neon", "Pastel", "Monochrome", "Original art",
};

} // namespace

QStringList ColorPalette::keys()
{
    QStringList result;
    for (const char* key : kKeys) {
        result.append(QString::fromLatin1(key));
    }
    return result;
}

QStringList ColorPalette::displayNames()
{
    QStringList result;
    for (const char* name : kNames) {
        result.append(QString::fromLatin1(name));
    }
    return result;
}

QString ColorPalette::key(Pattern pattern)
{
    return QString::fromLatin1(kKeys.at(static_cast<int>(pattern)));
}

QString ColorPalette::displayName(Pattern pattern)
{
    return QString::fromLatin1(kNames.at(static_cast<int>(pattern)));
}

bool ColorPalette::isKnownKey(const QString& key)
{
    for (const char* candidate : kKeys) {
        if (key == QLatin1String(candidate)) {
            return true;
        }
    }
    return false;
}

ColorPalette::Pattern ColorPalette::fromKey(const QString& key, Pattern fallback)
{
    for (int i = 0; i < PatternCount; ++i) {
        if (key == QLatin1String(kKeys.at(i))) {
            return static_cast<Pattern>(i);
        }
    }
    return fallback;
}

bool ColorPalette::isOriginal(Pattern pattern)
{
    return pattern == Original;
}

QVector<QColor> ColorPalette::colors(Pattern pattern)
{
    return baseColors(pattern);
}

QColor ColorPalette::colorAt(Pattern pattern, double phase)
{
    const QVector<QColor>& palette = baseColors(pattern);
    if (palette.isEmpty()) {
        return QColor(Qt::white);
    }
    if (palette.size() == 1) {
        return palette.first();
    }

    double wrapped = phase - std::floor(phase);
    if (wrapped < 0.0) {
        wrapped += 1.0;
    }

    const double position = wrapped * palette.size();
    const int index = static_cast<int>(std::floor(position)) % palette.size();
    const int next = (index + 1) % palette.size();
    const double fraction = position - std::floor(position);
    const QColor& a = palette.at(index);
    const QColor& b = palette.at(next);
    return QColor::fromRgbF(
        a.redF() + (b.redF() - a.redF()) * fraction,
        a.greenF() + (b.greenF() - a.greenF()) * fraction,
        a.blueF() + (b.blueF() - a.blueF()) * fraction);
}

} // namespace menagerie
