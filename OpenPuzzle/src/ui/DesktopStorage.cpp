#include "DesktopStorage.hpp"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLockFile>
#include <QRegularExpression>
#include <QStorageInfo>
#include <QTemporaryFile>
#include <QUuid>
#include <array>
#include <exception>
#include <zlib.h>

#ifdef Q_OS_WIN
#include "openpuzzle/core/WindowsPrivateFile.hpp"
#include <io.h>
#elif defined(Q_OS_LINUX)
#include <fcntl.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#endif

namespace openpuzzle::ui::storage {
Space spaceForDirectory(QString path) {
  if (!QDir::isAbsolutePath(path)) return {};
  // On first use the data directory might not exist yet.
  while (!QFileInfo::exists(path)) {
    if (QFileInfo(path).isSymLink()) return {};
    const auto parent = QFileInfo(path).absolutePath();
    if (parent == path) return {};
    path = parent;
  }
  if (!QFileInfo(path).isDir()) return {};
  const QStorageInfo disk(path);
  if (!disk.isValid() || !disk.isReady()) return {};
  return {disk.bytesAvailable(), disk.bytesTotal()};
}

namespace {
constexpr qint64 threshold = 8LL * 1024 * 1024;
constexpr int keep = 3;

QDateTime bootTime() {
#ifdef Q_OS_WIN
  return QDateTime::currentDateTimeUtc().addMSecs(-qint64(GetTickCount64()));
#elif defined(Q_OS_LINUX)
  timespec elapsed{};
  if (!clock_gettime(CLOCK_BOOTTIME, &elapsed))
    return QDateTime::currentDateTimeUtc().addSecs(-elapsed.tv_sec - 1);
#endif
  return {};
}

bool singleOwnedFile(const QString& path) {
  const QFileInfo file(path);
  if (!file.isFile() || file.isSymLink()) return false;
#ifdef Q_OS_WIN
  const auto native = std::filesystem::path(path.toStdWString());
  if (!windowsFile::safePath(native)) return false;
  windowsFile::Handle h(CreateFileW(native.c_str(), GENERIC_READ, FILE_SHARE_READ,
      nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr));
  BY_HANDLE_FILE_INFORMATION info{};
  if (!h.valid() || !GetFileInformationByHandle(h.get(), &info) ||
      info.nNumberOfLinks != 1 || (info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT))
    return false;
  windowsFile::Security user;
  PSID owner = nullptr;
  PSECURITY_DESCRIPTOR descriptor = nullptr;
  if (!user.sid() || GetSecurityInfo(h.get(), SE_FILE_OBJECT, OWNER_SECURITY_INFORMATION,
      &owner, nullptr, nullptr, nullptr, &descriptor) != ERROR_SUCCESS) return false;
  const bool owned = owner && EqualSid(owner, user.sid());
  LocalFree(descriptor);
  return owned;
#elif defined(Q_OS_LINUX)
  struct stat st{};
  return lstat(QFile::encodeName(path).constData(), &st) == 0 &&
      S_ISREG(st.st_mode) && st.st_nlink == 1 && st.st_uid == geteuid();
#else
  return false;
#endif
}

#ifdef Q_OS_WIN
// Some filesystems accept a permission change but do not persist a protected
// DACL. Check the actual result while the new archive is still empty.
bool privateAcl(HANDLE handle, PSID user) {
  PACL acl = nullptr;
  PSECURITY_DESCRIPTOR descriptor = nullptr;
  if (GetSecurityInfo(handle, SE_FILE_OBJECT, DACL_SECURITY_INFORMATION,
                      nullptr, nullptr, &acl, nullptr, &descriptor) != ERROR_SUCCESS)
    return false;
  SECURITY_DESCRIPTOR_CONTROL control{};
  DWORD revision = 0;
  void* entry = nullptr;
  const bool ok = GetSecurityDescriptorControl(descriptor, &control, &revision) &&
      (control & SE_DACL_PROTECTED) && acl && acl->AceCount == 1 &&
      GetAce(acl, 0, &entry) &&
      static_cast<ACE_HEADER*>(entry)->AceType == ACCESS_ALLOWED_ACE_TYPE &&
      EqualSid(&static_cast<ACCESS_ALLOWED_ACE*>(entry)->SidStart, user);
  LocalFree(descriptor);
  return ok;
}
#endif

bool makePrivate(QTemporaryFile& file) {
#ifdef Q_OS_WIN
  // Apply the owner-only ACL before writing any data.
  file.close();
  const auto path = file.fileName().toStdWString();
  windowsFile::Security security;
  windowsFile::Handle h(CreateFileW(path.c_str(), READ_CONTROL | WRITE_DAC,
      FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING,
      FILE_FLAG_OPEN_REPARSE_POINT, nullptr));
  if (!h.valid() || !security.protect(h.get()) ||
      !privateAcl(h.get(), security.sid()) || !h.close()) return false;
  return file.open();
#else
  return file.setPermissions(QFile::ReadOwner | QFile::WriteOwner);
#endif
}

bool gzipLog(QFile& source, QFile& destination) {
  z_stream stream{};
  if (deflateInit2(&stream, Z_BEST_SPEED, Z_DEFLATED, 15 + 16, 8,
                   Z_DEFAULT_STRATEGY) != Z_OK) return false;
  struct Guard {
    z_stream* stream;
    ~Guard() { deflateEnd(stream); }
  } guard{&stream};
  std::array<unsigned char, 65536> input, output;
  for (;;) {
    const auto length = source.read(reinterpret_cast<char*>(input.data()), input.size());
    if (length < 0) return false;
    stream.next_in = input.data();
    stream.avail_in = static_cast<uInt>(length);
    do {
      stream.next_out = output.data();
      stream.avail_out = output.size();
      const auto status = deflate(&stream, length ? Z_NO_FLUSH : Z_FINISH);
      if (status != Z_OK && status != Z_STREAM_END) return false;
      const auto size = qint64(output.size() - stream.avail_out);
      if (destination.write(reinterpret_cast<char*>(output.data()), size) != size)
        return false;
      if (status == Z_STREAM_END) return destination.flush();
    } while (stream.avail_in || !length);
  }
}

void pruneArchives(const QDir& directory) {
  const QRegularExpression pattern(
      R"(^ui-runtime-[0-9]{17}-[0-9a-f]{32}\.log\.gz$)");
  int count = 0;
  const auto archives = directory.entryInfoList({"ui-runtime-*.log.gz"},
      QDir::Files | QDir::NoSymLinks, QDir::Time);
  for (const auto& entry : archives) {
    if (!pattern.match(entry.fileName()).hasMatch() ||
        !singleOwnedFile(entry.absoluteFilePath())) continue;
    if (++count > keep) QFile::remove(entry.absoluteFilePath());
  }
}
} // namespace

ArchiveResult archivePreviousLog(const QString& folder) try {
  const QDir directory(folder);
  if (folder.isEmpty() || !directory.isAbsolute() || QFileInfo(folder).isSymLink())
    return ArchiveResult::Skipped;
#ifdef Q_OS_LINUX
  struct stat parent{};
  if (lstat(QFile::encodeName(folder).constData(), &parent) != 0 ||
      !S_ISDIR(parent.st_mode) || parent.st_uid != geteuid() ||
      (parent.st_mode & (S_IWGRP | S_IWOTH))) return ArchiveResult::Skipped;
#endif
  const auto path = directory.filePath("ui-runtime.log");
  const auto boot = bootTime();
  const QFileInfo before(path);
  if (!boot.isValid() || before.size() < threshold || !before.lastModified().isValid() ||
      before.lastModified() >= boot.addSecs(-60) || !singleOwnedFile(path))
    return ArchiveResult::Skipped;
  QLockFile lock(directory.filePath(".ui-runtime-archive.lock"));
  if (!lock.tryLock(0)) return ArchiveResult::Skipped;

  QFile source(path);
  QTemporaryFile archive(directory.filePath(".ui-log-XXXXXX"));
  if (!source.open(QIODevice::ReadOnly) || !archive.open())
    return ArchiveResult::Failed;
  if (!makePrivate(archive)) return ArchiveResult::PrivacyUnavailable;
  if (!gzipLog(source, archive) || source.pos() != before.size())
    return ArchiveResult::Failed;
  source.close();
#ifdef Q_OS_WIN
  if (_commit(archive.handle()) != 0) return ArchiveResult::Failed;
#elif defined(Q_OS_LINUX)
  if (fsync(archive.handle()) != 0) return ArchiveResult::Failed;
#endif
  archive.close();
  const auto name = QStringLiteral("ui-runtime-%1-%2.log.gz")
      .arg(QDateTime::currentDateTimeUtc().toString("yyyyMMddHHmmsszzz"),
           QUuid::createUuid().toString(QUuid::Id128));
  if (!archive.rename(directory.filePath(name))) return ArchiveResult::Failed;
#ifdef Q_OS_LINUX
  const int dirFd = ::open(QFile::encodeName(folder).constData(), O_DIRECTORY | O_RDONLY | O_CLOEXEC);
  if (dirFd < 0) return ArchiveResult::Failed;
  const bool synced = fsync(dirFd) == 0;
  ::close(dirFd);
  if (!synced) return ArchiveResult::Failed;
#endif
  const QFileInfo after(path);
  if (!singleOwnedFile(path) || after.size() != before.size() ||
      after.lastModified() != before.lastModified())
    return ArchiveResult::Skipped;
  if (!QFile::remove(path)) return ArchiveResult::Failed;
  archive.setAutoRemove(false);
  pruneArchives(directory);
  return ArchiveResult::Archived;
} catch (const std::exception&) {
  return ArchiveResult::Failed;
}
} // namespace openpuzzle::ui::storage
