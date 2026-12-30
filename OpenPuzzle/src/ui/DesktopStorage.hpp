#pragma once

#include <QString>

namespace openpuzzle::ui::storage {
struct Space {
  qint64 available = -1;
  qint64 total = -1;
  bool known() const { return available >= 0 && total > 0 && available <= total; }
  bool low() const { return known() && available <= 2LL * 1024 * 1024 * 1024; }
};

Space spaceForDirectory(QString path);
enum class ArchiveResult { Skipped, Archived, PrivacyUnavailable, Failed };
ArchiveResult archivePreviousLog(const QString& directory);
} // namespace openpuzzle::ui::storage
