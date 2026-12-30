#include "DesktopStorage.hpp"
#include "StorageBadge.hpp"
#include "UiTheme.hpp"
#include <QApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QLockFile>
#include <QStatusBar>
#include <QTemporaryDir>
#include <cstdio>
#include <stdexcept>
#include <zlib.h>
#ifdef Q_OS_WIN
#include <windows.h>
#endif

using namespace openpuzzle::ui;
using namespace openpuzzle::ui::storage;

static void require(bool ok, const char* message) {
  if (!ok) throw std::runtime_error(message);
}

static void testBadge() {
  const qint64 gib = 1024LL * 1024 * 1024;
  QStatusBar bar;
  QLabel badge;
  badge.setObjectName("diskSpace");
  bar.addPermanentWidget(&badge);
  bar.resize(720, 42);
  bar.show();
  for (const auto theme : {UiTheme::Dark, UiTheme::Light}) {
    bar.setStyleSheet(themeStyleSheet(theme));
    for (const auto language : {UiLanguage::English, UiLanguage::Portuguese,
                                UiLanguage::French, UiLanguage::Spanish}) {
      updateStorageBadge(badge, language, {2*gib, 48*gib});
      QApplication::processEvents();
      require(badge.property("lowSpace").toBool(), "warning boundary");
      require(badge.text().contains("2") && !badge.text().contains("%1"), "warning amount");
      require(badge.toolTip().contains("48"), "tooltip capacity");
      require(badge.sizeHint().width() <= badge.width(), "clipped warning");
      require(badge.accessibleName() == badge.text(), "accessibility");
      updateStorageBadge(badge, language, {19*gib, 48*gib});
      require(!badge.property("lowSpace").toBool(), "warning did not clear");
      require(badge.text().contains("19"), "available amount");
      updateStorageBadge(badge, language, {});
      require(badge.text() == translated(language, "disk_unknown"), "unavailable");
    }
  }
  require(Space{0, gib}.low() && !Space{2*gib+1, 4*gib}.low(), "space thresholds");
  require(!Space{2*gib, gib}.known() && !Space{-1,gib}.low(), "invalid measurements");
}

static void testArchive() {
  QTemporaryDir temp(QDir::tempPath() + "/Desktop-ç-XXXXXX");
  require(temp.isValid(), "temporary folder");
  const auto folder = temp.path();
  QDir dir(folder);
  require(spaceForDirectory(dir.filePath("missing/data")).known(), "first use");
  require(!dir.exists("missing") && !spaceForDirectory("").known(), "read-only probe");
  const auto path = dir.filePath("ui-runtime.log");
  const QByteArray data(8 * 1024 * 1024 + 103, 'A');
  auto write = [&](const QString& name, const QByteArray& bytes, bool old) {
    QFile f(name);
    require(f.open(QIODevice::WriteOnly | QIODevice::Truncate), "create fixture");
    require(f.write(bytes) == bytes.size() && f.flush(), "write fixture");
    if (old) require(f.setFileTime(QDateTime::fromSecsSinceEpoch(946684800),
        QFileDevice::FileModificationTime), "set timestamp");
  };
  write(dir.filePath("ui-runtime-custom.log.gz"), "unrelated", true);
  write(path, "small", true);
  require(archivePreviousLog(folder)==ArchiveResult::Skipped && dir.exists(path), "small log");
  write(path, data, false);
  require(archivePreviousLog(folder)==ArchiveResult::Skipped && dir.exists(path), "current boot");
  write(path, data, true);
  QLockFile lock(dir.filePath(".ui-runtime-archive.lock"));
  require(lock.tryLock(0) && archivePreviousLog(folder)==ArchiveResult::Skipped, "concurrent access");
  lock.unlock();
#ifdef Q_OS_LINUX
  const auto link = dir.filePath("other.log");
  require(QFile::rename(path,link) && QFile::link(link,path), "link fixture");
  require(archivePreviousLog(folder)==ArchiveResult::Skipped && dir.exists(link), "symlink");
  require(QFile::remove(path) && QFile::rename(link,path), "restore fixture");
#endif
  for (int i=0;i<4;i++) {
    if (i) write(path, data, true);
    const auto status = archivePreviousLog(folder);
    if (status == ArchiveResult::PrivacyUnavailable) {
      QFile original(path);
      require(original.open(QIODevice::ReadOnly) && original.readAll() == data,
              "permission failure damaged original log");
      require(dir.entryList({"ui-runtime-2*.log.gz"},QDir::Files).isEmpty(),
              "unexpected private archive");
      throw std::runtime_error("Could not verify private archive permissions. Original preserved.");
    }
    require(status==ArchiveResult::Archived, "archive failed");
    require(!dir.exists(path), "old log still present");
    const auto files=dir.entryList({"ui-runtime-2*.log.gz"},QDir::Files,QDir::Time);
    require(files.size()==qMin(i+1,3), "retention");
    QFile result(dir.filePath(files.front()));
    require(result.open(QIODevice::ReadOnly), "archive not readable");
#ifdef Q_OS_LINUX
    require(!(result.permissions() & (QFile::ReadGroup | QFile::ReadOther)), "archive permissions");
#endif
    const auto compressed=result.readAll();
    z_stream stream{};
    require(inflateInit2(&stream, 15+16)==Z_OK, "init inflater");
    QByteArray raw(data.size()+1, '\0');
    stream.next_in=reinterpret_cast<Bytef*>(const_cast<char*>(compressed.constData()));
    stream.avail_in=compressed.size();
    stream.next_out=reinterpret_cast<Bytef*>(raw.data());
    stream.avail_out=raw.size();
    const auto decompressed=inflate(&stream, Z_FINISH);
    raw.resize(stream.total_out);
    inflateEnd(&stream);
    require(decompressed==Z_STREAM_END && raw==data, "gzip round trip");
  }
  require(dir.exists("ui-runtime-custom.log.gz"), "unrelated file");
}

int main(int argc, char** argv) {
  QApplication app(argc, argv);
  try {
#ifdef Q_OS_WIN
    require(FindResourceW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(1),
                          MAKEINTRESOURCEW(14)) != nullptr, "missing Windows icon group");
    std::puts("PASS Windows icon resource");
#endif
    testBadge();
    std::puts("PASS status bar, four languages, both themes, low and unknown space");
    testArchive();
    std::puts("PASS temporary data directory, log rotation, gzip, retention and exclusions");
  } catch (const std::exception& e) {
    std::fprintf(stderr, "FAIL %s\n", e.what());
    return 1;
  }
}
