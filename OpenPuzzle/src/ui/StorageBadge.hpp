#pragma once

#include "DesktopStorage.hpp"
#include "UiLanguage.hpp"
#include <QLabel>
#include <QLocale>
#include <QStyle>

namespace openpuzzle::ui {
inline void updateStorageBadge(QLabel& badge, UiLanguage language, storage::Space space) {
  const auto tr = [language](const char* key) { return translated(language, key); };
  const QLocale locale(languageCode(language));
  const auto format = [&](qint64 value) {
    return locale.formattedDataSize(value, 1, QLocale::DataSizeIecFormat);
  };
  badge.setTextFormat(Qt::PlainText);
  badge.setText(space.known()
      ? tr(space.low() ? "disk_low" : "disk_free").arg(format(space.available))
      : tr("disk_unknown"));
  badge.setToolTip(space.known()
      ? tr("disk_details").arg(format(space.available), format(space.total))
      : tr("disk_unknown"));
  badge.setAccessibleName(badge.text());
  if (badge.property("lowSpace").toBool() != space.low()) {
    badge.setProperty("lowSpace", space.low());
    badge.style()->unpolish(&badge);
    badge.style()->polish(&badge);
  }
}
} // namespace openpuzzle::ui
