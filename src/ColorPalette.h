#pragma once

#include <QColor>
#include <QString>
#include <QStringList>
#include <QVector>

namespace menagerie {

// Named colour cycles used to tint the member sprites.  Every pattern is a loop:
// advancing the phase past 1.0 wraps back to the first colour, so the renderer
// can simply keep adding to a floating-point phase.
class ColorPalette {
public:
    enum Pattern {
        Rainbow = 0,
        Warm,
        Cool,
        Ocean,
        Fire,
        Forest,
        Neon,
        Pastel,
        Mono,
        Original,
        PatternCount
    };

    static QStringList keys();
    static QStringList displayNames();

    static QString key(Pattern pattern);
    static QString displayName(Pattern pattern);
    static bool isKnownKey(const QString& key);
    static Pattern fromKey(const QString& key, Pattern fallback = Rainbow);
    static bool isOriginal(Pattern pattern);

    // A small, evenly spaced set of colours for this pattern.  The atlas
    // pre-tints one sprite set per entry, so keep this list short.
    static QVector<QColor> colors(Pattern pattern);

    // Smoothly sampled colour at a loop phase in [0, 1).  Phases outside that
    // range are wrapped.
    static QColor colorAt(Pattern pattern, double phase);
};

} // namespace menagerie
