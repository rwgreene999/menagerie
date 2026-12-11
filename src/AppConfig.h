#pragma once

#include "MenagerieSettings.h"

#include <QString>

namespace menagerie {
namespace AppConfig {

// $XDG_CONFIG_HOME/menagerie/menagerie.conf, or ~/.config/menagerie/menagerie.conf.
QString defaultPath();

// Missing files, bad values and unreadable files all fall back to defaults.
MenagerieSettings load(const QString& path);

// Creates the parent directory and writes the INI file.  Returns false if the
// file could not be written.
bool save(const QString& path, const MenagerieSettings& settings);

} // namespace AppConfig
} // namespace menagerie
