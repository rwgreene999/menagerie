#include "AppConfig.h"
#include "ColorPalette.h"
#include "MenagerieSettings.h"
#include "core/Vec2.h"
#include "render/SpriteAtlas.h"
#include "sim/MenagerieSimulation.h"
#include "sim/Murmuration.h"
#include "sim/SpatialGrid.h"

#include <QColor>
#include <QFileInfo>
#include <QGuiApplication>
#include <QPixmap>
#include <QTemporaryDir>

#include <cmath>
#include <cstdio>

namespace {

int g_failures = 0;

} // namespace

#define CHECK(condition)                                                                    \
    do {                                                                                    \
        if (!(condition)) {                                                                 \
            std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition);       \
            ++g_failures;                                                                   \
        }                                                                                   \
    } while (false)

#define CHECK_NEAR(actual, expected, tolerance)                                             \
    CHECK(std::abs((actual) - (expected)) <= (tolerance))

namespace {

void testVectors()
{
    using menagerie::Vec2;

    const Vec2 a(3.0f, 4.0f);
    CHECK_NEAR(a.length(), 5.0f, 1.0e-5);

    const Vec2 normalized = a.normalized();
    CHECK_NEAR(normalized.length(), 1.0f, 1.0e-5);

    const Vec2 limited = Vec2(30.0f, 40.0f).limited(5.0f);
    CHECK_NEAR(limited.length(), 5.0f, 1.0e-4);

    CHECK_NEAR((a + Vec2(2.0f, -1.0f)).x, 5.0f, 1.0e-5);
    CHECK_NEAR((a - Vec2(2.0f, -1.0f)).y, 5.0f, 1.0e-5);
    CHECK_NEAR(a.dot(Vec2(1.0f, 0.0f)), 3.0f, 1.0e-5);
    CHECK_NEAR(Vec2(1.0f, 0.0f).heading(), 0.0f, 1.0e-6);
}

void testPalette()
{
    using menagerie::ColorPalette;

    CHECK(ColorPalette::keys().size() == ColorPalette::PatternCount);
    CHECK(ColorPalette::displayNames().size() == ColorPalette::PatternCount);

    for (int i = 0; i < ColorPalette::PatternCount; ++i) {
        const auto pattern = static_cast<ColorPalette::Pattern>(i);
        CHECK(!ColorPalette::colors(pattern).isEmpty());
        CHECK(ColorPalette::colorAt(pattern, 0.0).isValid());
        CHECK(ColorPalette::colorAt(pattern, 0.37).isValid());
        CHECK(ColorPalette::colorAt(pattern, 1.25).isValid());
        CHECK(ColorPalette::colorAt(pattern, -0.4).isValid());
    }

    CHECK(ColorPalette::isKnownKey(QStringLiteral("ocean")));
    CHECK(!ColorPalette::isKnownKey(QStringLiteral("not-a-pattern")));
    CHECK(ColorPalette::fromKey(QStringLiteral("neon")) == ColorPalette::Neon);
    CHECK(ColorPalette::fromKey(QStringLiteral("bogus")) == ColorPalette::Rainbow);
}

void testConfigRoundTrip()
{
    using namespace menagerie;

    QTemporaryDir temporary;
    CHECK(temporary.isValid());
    const QString path = temporary.filePath(QStringLiteral("nested/menagerie.conf"));

    MenagerieSettings original;
    original.count = 432;
    original.neighborCap = 200;
    original.speed = 2.2;
    original.colorSpeed = 0.45;
    original.mouseTolerance = 123.0;
    original.pattern = QStringLiteral("ocean");
    original.style = QStringLiteral("bats");
    original.background = QColor(QStringLiteral("#123456"));
    original.fullscreen = true;
    original.debug = true;
    original.showOverlays = false;

    CHECK(AppConfig::save(path, original));
    CHECK(QFileInfo::exists(path));

    const MenagerieSettings loaded = AppConfig::load(path);
    CHECK(loaded.count == original.count);
    CHECK(loaded.neighborCap == original.neighborCap);
    CHECK_NEAR(loaded.speed, original.speed, 1.0e-6);
    CHECK_NEAR(loaded.colorSpeed, original.colorSpeed, 1.0e-6);
    CHECK_NEAR(loaded.mouseTolerance, original.mouseTolerance, 1.0e-6);
    CHECK(loaded.pattern == original.pattern);
    CHECK(loaded.style == original.style);
    CHECK(loaded.background == original.background);
    CHECK(loaded.fullscreen == original.fullscreen);
    CHECK(loaded.debug == original.debug);
    CHECK(loaded.showOverlays == original.showOverlays);

    CHECK(kMaxBirds == 5000);
    CHECK(kMinBirds == 10);
    CHECK(kDefaultNeighborCap == 64);
    CHECK(kMinNeighborCap == 8);
    CHECK(kMaxNeighborCap == 512);
    CHECK(clampNeighborCap(0) == kMinNeighborCap);
    CHECK(clampNeighborCap(9999) == kMaxNeighborCap);
    CHECK(clampNeighborCap(128) == 128);
    CHECK(kDefaultMouseTolerance == 60.0);
    CHECK(kMinMouseTolerance == 0.0);
    CHECK(kMaxMouseTolerance == 400.0);
    CHECK(clampMouseTolerance(-5.0) == kMinMouseTolerance);
    CHECK(clampMouseTolerance(9999.0) == kMaxMouseTolerance);
    CHECK(clampMouseTolerance(75.0) == 75.0);
    CHECK(menagerieStyleKeys().size() == static_cast<int>(MenagerieStyle::Count));
    CHECK(menagerieStyleDisplayNames().size() == static_cast<int>(MenagerieStyle::Count));
    CHECK(isKnownMenagerieStyle(QStringLiteral("birds")));
    CHECK(isKnownMenagerieStyle(QStringLiteral("bats")));
    CHECK(isKnownMenagerieStyle(QStringLiteral("dots")));
    CHECK(isKnownMenagerieStyle(QStringLiteral("fish")));
    CHECK(!isKnownMenagerieStyle(QStringLiteral("fishheads")));
    CHECK(menagerieStyleFromKey(QStringLiteral("dots")) == MenagerieStyle::Dots);
    CHECK(menagerieStyleFromKey(QStringLiteral("fish")) == MenagerieStyle::Fish);
    CHECK(menagerieStyleFromKey(QStringLiteral("fishheads")) == MenagerieStyle::Birds);
    CHECK(menagerieStyleResourceRoot(MenagerieStyle::Bats) == QStringLiteral(":/sprites_bats"));
    CHECK(menagerieStyleResourceRoot(MenagerieStyle::Dots) == QStringLiteral(":/sprites_dots"));
    CHECK(menagerieStyleResourceRoot(MenagerieStyle::Fish) == QStringLiteral(":/sprites_fish"));

    CHECK(MenagerieSettings{}.showOverlays);

    // Out-of-range values are clamped instead of breaking the app.
    MenagerieSettings broken;
    broken.count = 99999;
    broken.neighborCap = 99999;
    broken.speed = -5.0;
    broken.colorSpeed = 9.0;
    broken.mouseTolerance = 9999.0;
    broken.pattern = QStringLiteral("unknown");
    broken.style = QStringLiteral("fishheads");
    broken.background = QColor();
    broken.sanitize();
    CHECK(broken.count == kMaxBirds);
    CHECK(broken.neighborCap == kMaxNeighborCap);
    CHECK_NEAR(broken.speed, kMinSpeed, 1.0e-9);
    CHECK_NEAR(broken.colorSpeed, kMaxColorSpeed, 1.0e-9);
    CHECK_NEAR(broken.mouseTolerance, kMaxMouseTolerance, 1.0e-9);
    CHECK(broken.pattern == QStringLiteral("rainbow"));
    CHECK(broken.style == QStringLiteral("birds"));
    CHECK(broken.background.isValid());
}

void testSimulation()
{
    using namespace menagerie;

    MenagerieSimulation simulation;
    const QRectF bounds(-128.0, -80.0, 1536.0, 960.0);
    simulation.reset(300, bounds, 0xabcdefu);
    simulation.setSpeedMultiplier(1.0f);
    simulation.setMouse(Vec2(600.0f, 400.0f), 0.0f);

    CHECK(simulation.count() == 300);
    CHECK(simulation.murmuration().pattern() != MenageriePattern::Count);

    // The neighbour cap can be adjusted live and is clamped to the public
    // range.  Run the long stability loop with a low cap to exercise sampling.
    CHECK(simulation.neighborCap() == kDefaultNeighborCap);
    simulation.setNeighborCap(16);
    CHECK(simulation.neighborCap() == 16);
    simulation.setNeighborCap(9999);
    CHECK(simulation.neighborCap() == kMaxNeighborCap);
    simulation.setNeighborCap(1);
    CHECK(simulation.neighborCap() == kMinNeighborCap);
    simulation.setNeighborCap(kDefaultNeighborCap);

    bool finite = true;
    bool inside = true;
    for (int step = 0; step < 900; ++step) {
        simulation.update(1.0f / 60.0f);
        for (int i = 0; i < simulation.count(); ++i) {
            const Vec2 position = simulation.position(i);
            const Vec2 velocity = simulation.velocity(i);
            if (!std::isfinite(position.x) || !std::isfinite(position.y)
                || !std::isfinite(velocity.x) || !std::isfinite(velocity.y)) {
                finite = false;
            }
            if (position.x < bounds.left() - 0.01 || position.x > bounds.right() + 0.01
                || position.y < bounds.top() - 0.01 || position.y > bounds.bottom() + 0.01) {
                inside = false;
            }
        }
    }

    CHECK(finite);
    CHECK(inside);
    CHECK(simulation.averageDistanceFromCentroid() > 0.0f);

    // A stationary pointer fades out and puts the murmuration into idle mode.
    CHECK(simulation.murmuration().isIdle());
    simulation.setMouse(Vec2(600.0f, 400.0f), 1200.0f);
    simulation.update(1.0f / 60.0f);
    CHECK(!simulation.murmuration().isIdle());

    // Mouse tolerance: with an active pointer, a larger tolerance keeps the
    // flock farther from the mouse than tolerance 0 does.
    {
        MenagerieSimulation tight;
        tight.reset(120, bounds, 0x42u);
        tight.setSpeedMultiplier(1.0f);
        tight.setMouseTolerance(0.0f);
        for (int step = 0; step < 900; ++step) {
            tight.setMouse(Vec2(600.0f, 400.0f), 900.0f);
            tight.update(1.0f / 60.0f);
        }

        MenagerieSimulation spaced;
        spaced.reset(120, bounds, 0x42u);
        spaced.setSpeedMultiplier(1.0f);
        spaced.setMouseTolerance(100.0f);
        for (int step = 0; step < 900; ++step) {
            spaced.setMouse(Vec2(600.0f, 400.0f), 900.0f);
            spaced.update(1.0f / 60.0f);
        }

        auto averageDistanceToMouse = [](const MenagerieSimulation& sim, const Vec2& mouse) {
            float total = 0.0f;
            for (int i = 0; i < sim.count(); ++i) {
                total += sim.position(i).distance(mouse);
            }
            return total / static_cast<float>(sim.count());
        };

        const Vec2 mouse(600.0f, 400.0f);
        const float tightDistance = averageDistanceToMouse(tight, mouse);
        const float spacedDistance = averageDistanceToMouse(spaced, mouse);
        CHECK(spacedDistance > tightDistance + 10.0f);
        CHECK(spacedDistance > 35.0f);
    }

    // Growing and shrinking the flock keeps the count consistent.
    simulation.setCount(100);
    CHECK(simulation.count() == 100);
    simulation.setCount(kMaxBirds);
    CHECK(simulation.count() == kMaxBirds);
    simulation.setCount(1);
    CHECK(simulation.count() == kMinBirds);
}

void testMurmuration()
{
    using namespace menagerie;

    Murmuration murmuration(0x1234u);
    murmuration.setTimingForTest(0.08f, 0.08f, 0.05f);

    const MenageriePattern first = murmuration.pattern();
    bool changed = false;
    bool blended = false;
    for (int i = 0; i < 200; ++i) {
        murmuration.update(0.02f);
        if (murmuration.pattern() != first) {
            changed = true;
        }
        if (murmuration.blend() < 0.999f) {
            blended = true;
        }
    }

    CHECK(changed);
    CHECK(blended);
}

void testIdleMurmuration()
{
    using namespace menagerie;

    Murmuration murmuration(0x9876u);
    murmuration.setTimingForTest(0.05f, 0.05f, 0.02f);
    murmuration.setIdle(true);

    bool sawPattern = false;
    for (int i = 0; i < 500; ++i) {
        murmuration.update(0.02f);
        const MenageriePattern pattern = murmuration.pattern();
        CHECK(pattern != MenageriePattern::Swirl);
        CHECK(pattern != MenageriePattern::Orbit);
        CHECK(pattern != MenageriePattern::Vortex);
        CHECK(pattern != MenageriePattern::Helix);
        CHECK(pattern != MenageriePattern::Count);
        sawPattern = sawPattern || pattern != MenageriePattern::Drift;
    }
    CHECK(sawPattern);

    // Going idle while already in a circular pattern switches away promptly.
    murmuration.setIdle(false);
    murmuration.setPattern(MenageriePattern::Orbit);
    murmuration.setIdle(true);
    CHECK(murmuration.pattern() != MenageriePattern::Orbit);
}

void testNewSteeringPatterns()
{
    using namespace menagerie;

    const MenageriePattern patterns[] = {
        MenageriePattern::Cascade,
        MenageriePattern::Helix,
    };

    for (MenageriePattern pattern : patterns) {
        Murmuration murmuration(0x77u);
        murmuration.setPattern(pattern);
        CHECK(murmuration.pattern() == pattern);
        CHECK(!patternLabel(pattern).isEmpty());
        CHECK(patternLabel(pattern) != QStringLiteral("Drift"));

        const Vec2 steering =
            murmuration.steering(Vec2(25.0f, 10.0f), Vec2(0.0f, 0.0f), 60.0f);
        CHECK(steering.lengthSquared() > 1.0e-6f);
        CHECK(std::isfinite(steering.x));
        CHECK(std::isfinite(steering.y));
    }
}

void testLockedMurmuration()
{
    using namespace menagerie;

    Murmuration murmuration(0x55aau);
    murmuration.setTimingForTest(0.02f, 0.02f, 0.01f);
    murmuration.lockPattern(MenageriePattern::Vortex);
    CHECK(murmuration.isLocked());
    CHECK(murmuration.pattern() == MenageriePattern::Vortex);

    // The locked pattern must survive the normal timer and the idle logic.
    for (int i = 0; i < 1000; ++i) {
        murmuration.update(0.02f);
        CHECK(murmuration.pattern() == MenageriePattern::Vortex);
    }
    murmuration.setIdle(true);
    for (int i = 0; i < 100; ++i) {
        murmuration.update(0.02f);
        CHECK(murmuration.pattern() == MenageriePattern::Vortex);
    }

    // Returning to random lets the timed rotation take over again.
    murmuration.unlockPattern();
    CHECK(!murmuration.isLocked());
    bool changed = false;
    for (int i = 0; i < 1000; ++i) {
        murmuration.update(0.02f);
        if (murmuration.pattern() != MenageriePattern::Vortex) {
            changed = true;
        }
    }
    CHECK(changed);
}

void testSpatialGridQuery()
{
    using namespace menagerie;

    // A dense cluster that all shares one grid cell, so an uncapped query
    // returns every point and a capped query has to sample.
    std::vector<Vec2> points;
    points.reserve(400);
    for (int i = 0; i < 400; ++i) {
        points.emplace_back(10.0f + static_cast<float>(i % 20),
                            10.0f + static_cast<float>(i / 20));
    }

    SpatialGrid grid;
    grid.build(points, QRectF(0.0, 0.0, 200.0, 200.0), 74.0f);

    std::vector<int> all;
    grid.query(Vec2(20.0f, 20.0f), 74.0f, all);
    CHECK(all.size() == points.size());

    std::vector<int> capped;
    grid.query(Vec2(20.0f, 20.0f), 74.0f, capped, 16, 0);
    CHECK(capped.size() <= 16);
    CHECK(!capped.empty());

    // A different sampling phase picks a different subset.
    std::vector<int> shifted;
    grid.query(Vec2(20.0f, 20.0f), 74.0f, shifted, 16, 7);
    CHECK(shifted.size() <= 16);
    CHECK(!shifted.empty());
    CHECK(capped != shifted);

    // Below the cap, nothing is dropped.
    std::vector<int> underCap;
    grid.query(Vec2(20.0f, 20.0f), 74.0f, underCap, 1000, 0);
    CHECK(underCap.size() == points.size());
}

void testAtlas()
{
    using namespace menagerie;

    SpriteAtlas atlas;
    QString error;
    CHECK(atlas.load(QString(), &error));
    CHECK(atlas.isLoaded());
    CHECK(atlas.shapeCount() >= 1);
    CHECK(atlas.frameCount() >= 1);
    CHECK(atlas.rotationCount() == 16);
    CHECK(atlas.cellSize().isValid());

    const QVector<QColor> colors = ColorPalette::colors(ColorPalette::Rainbow);
    CHECK(atlas.setColors(colors, false));
    CHECK(atlas.colorCount() == colors.size());

    const QPixmap& sprite = atlas.pixmap(0, 0, 0, 0);
    CHECK(!sprite.isNull());
    CHECK(sprite.size() == atlas.cellSize());

    CHECK(atlas.setColors({QColor(Qt::white)}, true));
    CHECK(atlas.colorCount() == 1);
    CHECK(!atlas.pixmap(0, 0, 0, 0).isNull());

    CHECK(SpriteAtlas::rotationIndex(0.0f) == 0);
    CHECK(SpriteAtlas::rotationIndex(6.2831853f) == 0);
    CHECK(SpriteAtlas::rotationIndex(-1.5707963f) == 12);

    // The alternate built-in style packs are real resources too.
    CHECK(atlas.load(QStringLiteral(":/sprites_bats"), &error));
    CHECK(atlas.shapeCount() == 4);
    CHECK(atlas.frameCount() == 3);
    CHECK(atlas.load(QStringLiteral(":/sprites_fish"), &error));
    CHECK(atlas.shapeCount() == 4);
    CHECK(atlas.frameCount() == 3);
    CHECK(atlas.load(QStringLiteral(":/sprites_dots"), &error));
    CHECK(atlas.shapeCount() == 5);
    CHECK(atlas.frameCount() == 1);
}

} // namespace

int main(int argc, char* argv[])
{
    qputenv("QT_QPA_PLATFORM", "offscreen");

    QGuiApplication application(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("menagerie-tests"));
    QCoreApplication::setOrganizationName(QStringLiteral("Misty Mountain Group"));

    testVectors();
    testPalette();
    testConfigRoundTrip();
    testSimulation();
    testMurmuration();
    testIdleMurmuration();
    testNewSteeringPatterns();
    testLockedMurmuration();
    testSpatialGridQuery();
    testAtlas();

    if (g_failures != 0) {
        std::fprintf(stderr, "%d test(s) failed\n", g_failures);
        return 1;
    }

    std::printf("all menagerie tests passed\n");
    return 0;
}
