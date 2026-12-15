#include "AppConfig.h"

#include "ColorPalette.h"

#include <QDir>
#include <QFileInfo>
#include <QSettings>
#include <QStandardPaths>

namespace menagerie {
namespace AppConfig {
namespace {

constexpr auto kGroup = "menagerie";

} // namespace

QString defaultPath()
{
    QString root = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    if (root.isEmpty()) {
        root = QDir::homePath() + QStringLiteral("/.config");
    }
    return root + QStringLiteral("/menagerie/menagerie.conf");
}

MenagerieSettings load(const QString& path)
{
    MenagerieSettings settings;

    QSettings file(path, QSettings::IniFormat);
    file.beginGroup(QLatin1String(kGroup));

    settings.count = file.value(QStringLiteral("count"), settings.count).toInt();
    settings.neighborCap =
        file.value(QStringLiteral("neighborCap"), settings.neighborCap).toInt();
    settings.speed = file.value(QStringLiteral("speed"), settings.speed).toDouble();
    settings.colorSpeed =
        file.value(QStringLiteral("colorSpeed"), settings.colorSpeed).toDouble();
    settings.mouseTolerance =
        file.value(QStringLiteral("mouseTolerance"), settings.mouseTolerance).toDouble();
    settings.pattern = file.value(QStringLiteral("colorPattern"), settings.pattern).toString();
    settings.style = file.value(QStringLiteral("style"), settings.style).toString();
    const QString background =
        file.value(QStringLiteral("background"), settings.background.name()).toString();
    settings.background = QColor(background);
    settings.fullscreen = file.value(QStringLiteral("fullscreen"), settings.fullscreen).toBool();
    settings.debug = file.value(QStringLiteral("debug"), settings.debug).toBool();
    settings.showOverlays = file.value(QStringLiteral("showOverlays"), settings.showOverlays).toBool();

    settings.sanitize();
    return settings;
}

bool save(const QString& path, const MenagerieSettings& settings)
{
    const QFileInfo info(path);
    if (!QDir().mkpath(info.absolutePath())) {
        return false;
    }

    QSettings file(path, QSettings::IniFormat);
    file.beginGroup(QLatin1String(kGroup));
    file.setValue(QStringLiteral("count"), settings.count);
    file.setValue(QStringLiteral("neighborCap"), settings.neighborCap);
    file.setValue(QStringLiteral("speed"), settings.speed);
    file.setValue(QStringLiteral("colorSpeed"), settings.colorSpeed);
    file.setValue(QStringLiteral("mouseTolerance"), settings.mouseTolerance);
    file.setValue(QStringLiteral("colorPattern"), settings.pattern);
    file.setValue(QStringLiteral("style"), settings.style);
    file.setValue(QStringLiteral("background"), settings.background.name());
    file.setValue(QStringLiteral("fullscreen"), settings.fullscreen);
    file.setValue(QStringLiteral("debug"), settings.debug);
    file.setValue(QStringLiteral("showOverlays"), settings.showOverlays);
    file.setValue(QStringLiteral("formatVersion"), 4);
    file.endGroup();
    file.sync();

    return file.status() == QSettings::NoError;
}

} // namespace AppConfig
} // namespace menagerie
