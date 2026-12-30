#ifdef OPENPUZZLE_ENABLE_VANITY_PREVIEW
#include "VanityPanel.hpp"
#endif
#include "MainWindow.hpp"
#include "SupportDiagnostic.hpp"
#include "StorageBadge.hpp"
#include "openpuzzle/core/LocalPaths.hpp"
#include <QThreadPool>
#include <QApplication>
#include "GpuControlPanel.hpp"
#include <QCloseEvent>
#include <QClipboard>

#include "ThermalSettings.hpp"
#include "openpuzzle/ui/RunCommandBuilder.hpp"

#include <QByteArray>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QTextCursor>
#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFileInfo>
#include <QFrame>
#include <QGridLayout>
#include <QHash>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPixmap>
#include <QProcess>
#include <QProcessEnvironment>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QStandardItemModel>
#include <QPushButton>
#include <QRegularExpression>
#include <QSaveFile>
#include <QScrollArea>
#include <QScrollBar>
#include <QSizePolicy>
#include <QSpinBox>
#include <QStandardPaths>
#include <QSettings>
#include <QSignalBlocker>
#include <QStatusBar>
#include <QSysInfo>
#include <QStyle>
#include <QStringList>
#include <QTabWidget>
#include <QTimer>
#include <QThread>
#include <QVBoxLayout>
#include <QVector>
#include <QWidget>

#include <exception>
#ifdef _WIN32
#include "openpuzzle/core/WindowsPrivateFile.hpp"
#include "openpuzzle/runtime/WorkspaceSecurity.hpp"
#endif

namespace openpuzzle::ui {

namespace {
#ifdef OPENPUZZLE_DESKTOP_WINDOWS
bool windowsVanityAvailable() {
  return QFileInfo(QDir(QCoreApplication::applicationDirPath()).filePath("engines/vanity-offline.exe")).isFile();
}

QString windowsVanityTestExecutable() {
  const QDir directory(QCoreApplication::applicationDirPath());
  const QFileInfo launcher(directory.filePath("openpuzzle-vanity-cuda-test.exe"));
  return launcher.isFile() && windowsVanityAvailable() ? launcher.absoluteFilePath() : QString();
}
#endif

void hideDesktopConsole(QProcess* process){
#ifdef _WIN32
 process->setCreateProcessArgumentsModifier([](QProcess::CreateProcessArguments* args){args->flags|=CREATE_NO_WINDOW;});
#else
 Q_UNUSED(process);
#endif
}

#ifdef _WIN32
bool protectDesktopLog(const QString& path){
 try{const auto native=std::filesystem::path(path.toStdWString());WorkspaceSecurity::prepare(native.parent_path());
  windowsFile::Security security;windowsFile::Handle file(CreateFileW(native.c_str(),GENERIC_WRITE|READ_CONTROL|WRITE_DAC,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_ALWAYS,FILE_FLAG_OPEN_REPARSE_POINT, nullptr));
  return file.valid()&&security.protect(file.get());
 }catch(...){return false;}
}
#endif

struct RuntimeSlotStatus {
  QHash<QString, QString> fields;
};

QVector<RuntimeSlotStatus> parseRuntimeSlots(
    const QString& output) {
  static const QRegularExpression fieldPattern(
      R"(^(.+?)\.{2,}\s*(.*)$)");

  QVector<RuntimeSlotStatus> runtimeSlots;
  RuntimeSlotStatus current;

  for (const QString& line : output.split('\n')) {
    const auto match = fieldPattern.match(line.trimmed());
    if (!match.hasMatch()) {
      continue;
    }

    const QString key = match.captured(1).trimmed();
    const QString value = match.captured(2).trimmed();

    if (key == "Slot" && !current.fields.isEmpty()) {
      runtimeSlots.push_back(current);
      current.fields.clear();
    }

    current.fields.insert(key, value);
  }

  if (!current.fields.isEmpty()) {
    runtimeSlots.push_back(current);
  }

  return runtimeSlots;
}

bool slotIdentityUnavailable(const RuntimeSlotStatus& slot) {
  return slot.fields.value("Status").compare(
             "identity unavailable", Qt::CaseInsensitive) == 0 ||
         slot.fields.value("Runtime identity").compare(
             "unavailable", Qt::CaseInsensitive) == 0;
}

bool slotActive(const RuntimeSlotStatus& slot) {
  const QString state = slot.fields.value("Status").toLower();
  return state == "running" || state == "waiting" ||
         (slot.fields.contains("Runtime PID") &&
          !slotIdentityUnavailable(slot));
}

bool validRuntimeStatus(const QVector<RuntimeSlotStatus>& runtimeSlots) {
  if (runtimeSlots.isEmpty()) {
    return false;
  }
  static const QStringList states = {
      "idle", "running", "waiting", "stopped", "paused", "solution found",
      "identity unavailable"};
  for (const auto& slot : runtimeSlots) {
    const QString state = slot.fields.value("Status").toLower();
    if (states.contains(state)) {
      continue;
    }
    // Retain compatibility with the older supervisor-only PID output.
    bool validPid = false;
    const qlonglong pid = slot.fields.value("Runtime PID").toLongLong(&validPid);
    if (!state.isEmpty() || !validPid || pid <= 0) {
      return false;
    }
  }
  return true;
}

QString statusField(
    const RuntimeSlotStatus& slot,
    const QString& key) {
  const QString value = slot.fields.value(key);
  return value.isEmpty() ? QStringLiteral("—") : value;
}

QString thermalStateKey(QString state) {
  state = state.trimmed().toLower();
  static const QStringList knownStates = {
      "disabled",
      "unavailable",
      "normal",
      "warning",
      "critical",
      "invalid",
  };

  return knownStates.contains(state)
      ? "thermal_state_" + state
      : QString();
}

QString thermalAlertLevelName(
    const ThermalAlertLevel level) {
  switch (level) {
  case ThermalAlertLevel::Critical:
    return QStringLiteral("critical");
  case ThermalAlertLevel::Invalid:
    return QStringLiteral("invalid");
  case ThermalAlertLevel::Warning:
    return QStringLiteral("warning");
  case ThermalAlertLevel::None:
  default:
    return QStringLiteral("none");
  }
}

QString systemdQuote(QString value) {
  value.replace("%", "%%");
  value.replace("\\", "\\\\");
  value.replace("\"", "\\\"");
  return "\"" + value + "\"";
}

void setTextPreservingScroll(
    QPlainTextEdit* editor,
    const QString& text) {
  if (editor->toPlainText() == text) {
    return;
  }

  auto* scrollBar = editor->verticalScrollBar();
  const bool wasEmpty = editor->toPlainText().isEmpty();
  const int previousPosition = scrollBar->value();
  const bool followedEnd =
      previousPosition >= scrollBar->maximum() - 2;

  editor->setPlainText(text);
  if (wasEmpty) {
    scrollBar->setValue(0);
  } else if (followedEnd) {
    scrollBar->setValue(scrollBar->maximum());
  } else {
    scrollBar->setValue(
        qMin(previousPosition, scrollBar->maximum()));
  }
}

QLabel* formLabel(const QString& text) {
  auto* label = new QLabel(text);
  label->setObjectName("FormLabel");
  return label;
}

QFrame* createMetric(
    const QString& nameText,
    const QString& valueText) {
  auto* frame = new QFrame;
  frame->setObjectName("Metric");

  auto* layout = new QVBoxLayout(frame);
  layout->setContentsMargins(12, 9, 12, 9);
  layout->setSpacing(3);

  auto* name = new QLabel(nameText);
  name->setObjectName("MetricName");

  auto* value = new QLabel(valueText);
  value->setObjectName("MetricValue");
  value->setTextInteractionFlags(
      Qt::TextSelectableByMouse);
  value->setWordWrap(true);

  layout->addWidget(name);
  layout->addWidget(value);
  return frame;
}

} // namespace

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent),
      statusProcess_(new QProcess(this)),
      refreshTimer_(new QTimer(this)),
      statusTimeout_(new QTimer(this)) {
  initializeDesktopAppearance();
  hideDesktopConsole(statusProcess_);
  setFont(QApplication::font());
  QSettings settings;
  currentLanguage_ = languageFromCode(
      settings.value("ui/language", "en").toString());
  currentTheme_ = themeFromCode(
      settings.value("ui/theme", "light").toString());

  buildInterface();
  diskSpace_ = new QLabel(this);
  diskSpace_->setObjectName("diskSpace");
  diskSpace_->setProperty("controlId", "diskSpace");
  statusBar()->addPermanentWidget(diskSpace_);
  auto* diskTimer = new QTimer(this);
  connect(diskTimer, &QTimer::timeout, this, &MainWindow::refreshDiskSpace);
  diskTimer->start(60000);

  // Archive only the default desktop log, outside the UI thread.
  if (!qEnvironmentVariableIsSet("OPENPUZZLE_UI_RUNTIME_LOG")) {
    try {
      const QString folder = QFileInfo(runtimeLogPath()).absolutePath();
      QThreadPool::globalInstance()->start([folder] {
        const auto result = storage::archivePreviousLog(folder);
        if (result == storage::ArchiveResult::PrivacyUnavailable)
          qWarning("Desktop log archive skipped. Could not confirm private permissions.");
        else if (result == storage::ArchiveResult::Failed)
          qWarning("Could not archive the previous desktop log.");
      });
    } catch (const std::exception&) {
      qWarning("Desktop log path unavailable.");
    }
  }
  loadThermalSettings();
  thermalHistory_.load();

  const int savedMode = settings.value(
      "run/mode",
      static_cast<int>(RunMode::BitCrackCuda)).toInt();
  const int savedModeIndex = mode_->findData(savedMode);
  if (savedModeIndex >= 0) {
    mode_->setCurrentIndex(savedModeIndex);
  }
  puzzle_->setValue(settings.value("run/puzzle",
#ifdef OPENPUZZLE_DESKTOP_WINDOWS
      0
#else
      71
#endif
      ).toInt());
  const int savedKangarooPuzzle = settings.value(
      "run/kangaroo_puzzle", 140).toInt();
  const int savedKangarooIndex =
      kangarooPuzzle_->findData(savedKangarooPuzzle);
  if (savedKangarooIndex >= 0) {
    kangarooPuzzle_->setCurrentIndex(savedKangarooIndex);
  }
  device_->setValue(settings.value("run/device", 0).toInt());
  openclDevice_->setValue(
      settings.value("run/opencl_device", 1).toInt());
  cpuThreads_->setValue(
      settings.value(
          "run/cpu_threads",
          qMax(1, QThread::idealThreadCount() - 1)).toInt());
  rusticlRadeonsi_->setChecked(
      settings.value("run/rusticl_radeonsi", false).toBool());
  {
    const QSignalBlocker blocker(autoStart_);
    autoStart_->setChecked(
        settings.value("run/auto_start", false).toBool());
  }
  updateSelectionRules();
#ifdef OPENPUZZLE_DESKTOP_WINDOWS
  if(selectedRunMode()!=RunMode::BitCrackCuda&&selectedRunMode()!=RunMode::BitCrackOpencl&&selectedRunMode()!=RunMode::KeyHuntCpu&&
      selectedRunMode()!=RunMode::VanityCuda&&!windowsVanityTestSelected())
    mode_->setCurrentIndex(mode_->findData(static_cast<int>(RunMode::BitCrackCuda)));
  {const QSignalBlocker blocker(autoStart_);autoStart_->setChecked(false);}
  auto* items=qobject_cast<QStandardItemModel*>(mode_->model());
  if(items)for(int i=0;i<mode_->count();++i){const auto m=static_cast<RunMode>(mode_->itemData(i).toInt());
    if(m!=RunMode::BitCrackCuda&&m!=RunMode::BitCrackOpencl&&m!=RunMode::KeyHuntCpu&&m!=RunMode::VanityCuda&&m!=RunMode::VanityCudaLocalTest){items->item(i)->setEnabled(false);items->item(i)->setToolTip(t("windows_unavailable"));}}
  const auto changed=[this]{desktopProfileReady_=false;updateActionAvailability();QTimer::singleShot(0,this,&MainWindow::refreshStatus);};
  connect(mode_,qOverload<int>(&QComboBox::currentIndexChanged),this,changed);
  for(auto* spin:{device_,cpuThreads_})connect(spin,qOverload<int>(&QSpinBox::valueChanged),this,changed);
  connect(device_, qOverload<int>(&QSpinBox::valueChanged), this, [this] {
    windowsVanityTestStatus_ = QStringLiteral("windows_vanity_test_help");
    windowsVanityTestHint_->setText(t(windowsVanityTestStatus_));
  });
  discoverDesktopDevices(!settings.contains("run/mode"));
#endif

  statusProcess_->setProcessChannelMode(
      QProcess::MergedChannels);

  connect(
      statusProcess_,
      &QProcess::finished,
      this,
      [this](int exitCode, QProcess::ExitStatus exitStatus) {
        statusTimeout_->stop();
        handleStatusResult(exitCode, exitStatus == QProcess::NormalExit);
      });

  connect(
      statusProcess_,
      &QProcess::errorOccurred,
      this,
      [this](QProcess::ProcessError error) {
        statusProcessError_ = true;
        if (error == QProcess::FailedToStart) {
          statusTimeout_->stop();
          cliAvailable_ = false;
        }
        if (!statusTimedOut_) {
          markStatusUnavailable(
              error == QProcess::FailedToStart ? "control_failed" : "status_failed",
              statusProcess_->errorString());
        }
      });

  statusTimeout_->setSingleShot(true);
  statusTimeout_->setInterval(10000);

  connect(
      statusTimeout_,
      &QTimer::timeout,
      this,
      [this]() {
        if (statusProcess_->state() != QProcess::NotRunning) {
          statusTimedOut_ = true;
          markStatusUnavailable("status_timeout");
          statusProcess_->kill();
        }
      });

  refreshTimer_->setInterval(3000);
  connect(
      refreshTimer_,
      &QTimer::timeout,
      this,
      &MainWindow::refreshStatus);
  refreshTimer_->start();

  applyLanguage();
  applyTheme();
  refreshStatus();
}

void MainWindow::closeEvent(QCloseEvent* event) {
#ifdef OPENPUZZLE_ENABLE_VANITY_PREVIEW
  if(vanityBusy()){QMessageBox::information(this,"Vanity / CUDA",vanity_->caption(13));event->ignore();return;}
#endif
  if (benchmarkRunning_) {
    QMessageBox::information(this, t("benchmark"), t("linux_benchmark_close"));
    event->ignore();
    return;
  }
  if(gpuControls_ && gpuControls_->applying()){
    QMessageBox::information(this,t("gpu_controls"),t("gpu_write_busy"));
    event->ignore();return;
  }
  QMainWindow::closeEvent(event);
}

MainWindow::~MainWindow() {
  refreshTimer_->stop();
  statusTimeout_->stop();

  const auto processes = findChildren<QProcess*>();
  for (auto* process : processes) {
    QObject::disconnect(process, nullptr, this, nullptr);
    if (process->state() == QProcess::NotRunning) {
      continue;
    }

    process->terminate();
    if (!process->waitForFinished(500)) {
      process->kill();
      process->waitForFinished(1000);
    }
  }
}

void MainWindow::buildInterface() {
  setWindowTitle(QStringLiteral("OpenPuzzle %1").arg(QStringLiteral(OPENPUZZLE_VERSION)));
  setMinimumSize(820, 620);
  resize(1120, 860);

  auto* central = new QWidget(this);
  central->setObjectName("PageBackground");
  auto* shell = new QHBoxLayout(central);
  shell->setContentsMargins(20, 0, 20, 0);
  shell->addStretch(1);

  auto* content = new QWidget;
  content->setObjectName("PageContent");
  content->setMinimumWidth(760);
  content->setMaximumWidth(1240);
  content->setSizePolicy(
      QSizePolicy::Expanding,
      QSizePolicy::Expanding);

  auto* page = new QVBoxLayout(content);
  page->setContentsMargins(28, 24, 28, 24);
  page->setSpacing(18);

  shell->addWidget(content, 10);
  shell->addStretch(1);

  auto* header = new QHBoxLayout;
  auto* logo = new QLabel;
  logo->setObjectName("LogoPlate");
  logo->setAlignment(Qt::AlignCenter);
  logo->setFixedSize(164, 92);
  logo->setPixmap(
      QPixmap(":/branding/openpuzzle-logo-header.png")
          .scaled(
              154,
              82,
              Qt::KeepAspectRatio,
              Qt::SmoothTransformation));
  header->addWidget(logo);

  auto* identity = new QVBoxLayout;
  subtitle_ = new QLabel;
  subtitle_->setObjectName("Subtitle");
  subtitle_->setWordWrap(true);
  identity->addWidget(subtitle_);
  version_ = new QLabel(
      QStringLiteral("OpenPuzzle %1")
          .arg(QStringLiteral(OPENPUZZLE_VERSION)));
  version_->setObjectName("VersionLabel");
  identity->addWidget(version_);
  header->addLayout(identity);
  header->addStretch();

  auto* selectors = new QGridLayout;
  auto* languageName = formLabel(QString());
  languageName->setProperty("translationKey", "language");
  auto* themeName = formLabel(QString());
  themeName->setProperty("translationKey", "theme");

  language_ = new QComboBox;
  language_->setProperty("controlId","language");
  language_->addItem("English", "en");
  language_->addItem("Português", "pt");
  language_->addItem("Français", "fr");
  language_->addItem("Español", "es");
  language_->setCurrentIndex(
      language_->findData(languageCode(currentLanguage_)));

  theme_ = new QComboBox;
  theme_->addItem(QString(), "light");
  theme_->addItem(QString(), "dark");
  theme_->setCurrentIndex(
      theme_->findData(themeCode(currentTheme_)));

  selectors->addWidget(languageName, 0, 0);
  selectors->addWidget(themeName, 0, 1);
  selectors->addWidget(language_, 1, 0);
  selectors->addWidget(theme_, 1, 1);
  header->addLayout(selectors);

  statusBadge_ = new QLabel;
  statusBadge_->setObjectName("StatusBadge");
  statusBadge_->setProperty("controlId", "statusBadge");
  statusBadge_->setAlignment(Qt::AlignCenter);
  header->addWidget(statusBadge_);
  page->addLayout(header);

  thermalAlertBanner_ = new QFrame;
  thermalAlertBanner_->setObjectName("ThermalAlertBanner");
  thermalAlertBanner_->setProperty(
      "controlId", "thermalAlertBanner");
  thermalAlertBanner_->setProperty(
      "thermalAlertLevel", "none");
  auto* thermalAlertLayout =
      new QVBoxLayout(thermalAlertBanner_);
  thermalAlertLayout->setContentsMargins(16, 12, 16, 12);
  thermalAlertLayout->setSpacing(4);

  thermalAlertTitle_ = new QLabel;
  thermalAlertTitle_->setObjectName("ThermalAlertTitle");
  thermalAlertTitle_->setProperty(
      "controlId", "thermalAlertTitle");
  thermalAlertMessage_ = new QLabel;
  thermalAlertMessage_->setObjectName("ThermalAlertMessage");
  thermalAlertMessage_->setProperty(
      "controlId", "thermalAlertMessage");
  thermalAlertMessage_->setWordWrap(true);

  thermalAlertLayout->addWidget(thermalAlertTitle_);
  thermalAlertLayout->addWidget(thermalAlertMessage_);
  thermalAlertBanner_->setVisible(false);
  page->addWidget(thermalAlertBanner_);

  auto* stateCard = new QFrame;
  stateCard->setObjectName("Card");
  auto* stateLayout = new QVBoxLayout(stateCard);
  auto* stateHeader = new QHBoxLayout;
  currentStateTitle_ = new QLabel;
  currentStateTitle_->setObjectName("CardTitle");
  refresh_ = new QPushButton;
  refresh_->setProperty("controlId", "refresh");
  refresh_->setObjectName("SecondaryButton");
  stateHeader->addWidget(currentStateTitle_);
  stateHeader->addStretch();
  stateHeader->addWidget(refresh_);
  stateLayout->addLayout(stateHeader);

  summary_ = new QLabel;
  summary_->setProperty("controlId", "statusSummary");
  summary_->setWordWrap(true);
  stateLayout->addWidget(summary_);

  slotsHost_ = new QWidget;
  slotsHost_->setObjectName("StatusSlots");
  slotsLayout_ = new QGridLayout(slotsHost_);
  slotsLayout_->setContentsMargins(0, 0, 0, 0);
  slotsLayout_->setSpacing(10);
  slotsHost_->setVisible(false);
  stateLayout->addWidget(slotsHost_);
  page->addWidget(stateCard);

  auto* runCard = new QFrame;
  runCard->setObjectName("Card");
  auto* runLayout = new QVBoxLayout(runCard);
  newExecutionTitle_ = new QLabel;
  newExecutionTitle_->setObjectName("CardTitle");
  runLayout->addWidget(newExecutionTitle_);

  auto* form = new QGridLayout;
  form->setHorizontalSpacing(14);
  form->setVerticalSpacing(10);

  puzzle_ = new QSpinBox;
  puzzle_->setProperty("controlId", "puzzle");
  puzzle_->setRange(1, 256);
#ifdef OPENPUZZLE_DESKTOP_WINDOWS
  puzzle_->setMinimum(0);
#endif
  puzzle_->setValue(71);

  kangarooPuzzle_ = new QComboBox;
  kangarooPuzzle_->setProperty(
      "controlId", "kangarooPuzzle");
  for (const int value : {140, 145, 150, 155, 160}) {
    kangarooPuzzle_->addItem(
        QString::number(value),
        value);
  }

  mode_ = new QComboBox;
  mode_->setProperty("controlId", "executionMode");
  mode_->addItem(QString(), static_cast<int>(RunMode::BitCrackCuda));
  mode_->addItem(QString(), static_cast<int>(RunMode::BitCrackOpencl));
  mode_->addItem(QString(), static_cast<int>(RunMode::BitCrackCudaOpencl));
  mode_->addItem(QString(), static_cast<int>(RunMode::KeyHuntCpu));
  mode_->addItem(QString(), static_cast<int>(RunMode::KangarooCuda));
#ifdef OPENPUZZLE_DESKTOP_WINDOWS
  if (windowsVanityAvailable()) {
    mode_->addItem(t("windows_vanity_coordinated_mode"), static_cast<int>(RunMode::VanityCuda));
  }
  if (!windowsVanityTestExecutable().isEmpty()) {
    mode_->addItem(t("windows_vanity_test_mode"), static_cast<int>(RunMode::VanityCudaLocalTest));
  }
#elif defined(OPENPUZZLE_ENABLE_VANITY_PREVIEW)
  mode_->addItem("Vanity / CUDA",qEnvironmentVariableIsSet("OPENPUZZLE_VANITY_STORE")
      ? 100 : static_cast<int>(RunMode::VanityCuda));
#endif

  device_ = new QSpinBox;
  device_->setProperty("controlId", "cudaDevice");
  device_->setRange(0, 31);
#ifdef OPENPUZZLE_DESKTOP_WINDOWS
  device_->setMaximum(255);
#endif
  device_->setValue(0);

  openclDevice_ = new QSpinBox;
  openclDevice_->setProperty(
      "controlId", "openclDevice");
  openclDevice_->setRange(0, 31);
  openclDevice_->setValue(1);

  cpuThreads_ = new QSpinBox;
  cpuThreads_->setProperty("controlId", "cpuThreads");
  const int logicalCpuCount =
      qMax(1, QThread::idealThreadCount());
  cpuThreads_->setRange(1,
#ifdef OPENPUZZLE_DESKTOP_WINDOWS
      qMin(logicalCpuCount,256)
#else
      logicalCpuCount
#endif
  );
  cpuThreads_->setValue(qMax(1, logicalCpuCount - 1));

  rusticlRadeonsi_ = new QCheckBox;
  rusticlRadeonsi_->setProperty(
      "controlId", "rusticlRadeonsi");

  autoStart_ = new QCheckBox;
  autoStart_->setProperty("controlId", "autoStart");

  puzzleName_ = formLabel(QString());
  modeName_ = formLabel(QString());
  deviceName_ = formLabel(QString());
  openclDeviceName_ = formLabel(QString());
  cpuThreadsName_ = formLabel(QString());

  form->addWidget(puzzleName_, 0, 0);
  form->addWidget(puzzle_, 1, 0);
  form->addWidget(kangarooPuzzle_, 1, 0);
  form->addWidget(modeName_, 0, 1);
  form->addWidget(mode_, 1, 1, 1, 2);
  form->addWidget(deviceName_, 0, 3);
  form->addWidget(device_, 1, 3);
  form->addWidget(openclDeviceName_, 2, 0);
  form->addWidget(openclDevice_, 3, 0);
  form->addWidget(cpuThreadsName_, 2, 0);
  form->addWidget(cpuThreads_, 3, 0);
  form->addWidget(rusticlRadeonsi_, 3, 1, 1, 3);
  runLayout->addLayout(form);
  runLayout->addWidget(autoStart_);
#ifdef OPENPUZZLE_DESKTOP_WINDOWS
  windowsVanityTestHint_ = new QLabel;
  windowsVanityTestHint_->setProperty("controlId", "windowsVanityTestHint");
  windowsVanityTestHint_->setObjectName("HintText");
  windowsVanityTestHint_->setWordWrap(true);
  runLayout->addWidget(windowsVanityTestHint_);
#endif
#ifdef OPENPUZZLE_ENABLE_VANITY_PREVIEW
  vanity_=new VanityPanel(cliExecutable(),currentLanguage_,runCard,true);
  vanity_->setVisible(false);
#endif

  auto* actions = new QHBoxLayout;
  start_ = new QPushButton;
  start_->setProperty("controlId", "start");
  start_->setObjectName("PrimaryButton");
  safeStop_ = new QPushButton;
  safeStop_->setProperty("controlId", "safeStop");
  safeStop_->setObjectName("SafeStopButton");
  stop_ = new QPushButton;
  stop_->setProperty("controlId", "stop");
  stop_->setObjectName("DangerButton");
  actions->addWidget(start_);
  pauseKangaroo_ = new QPushButton;
  pauseKangaroo_->setProperty("controlId", "pauseKangaroo");
  pauseKangaroo_->setObjectName("SecondaryButton");
  actions->addWidget(pauseKangaroo_);
  connect(pauseKangaroo_, &QPushButton::clicked, this, [this] {
    runCommand("kangaroo_pause", {"pause"});
  });
#ifdef OPENPUZZLE_ENABLE_VANITY_PREVIEW
  resumeVanity_=new QPushButton;resumeVanity_->setProperty("controlId","resumeVanity");resumeVanity_->setObjectName("SecondaryButton");actions->addWidget(resumeVanity_);
  connect(resumeVanity_,&QPushButton::clicked,this,[this]{if(vanitySelected())vanity_->requestResume();});
#endif
  actions->addStretch();
  actions->addWidget(safeStop_);
  actions->addWidget(stop_);
  runLayout->addLayout(actions);
#ifdef OPENPUZZLE_ENABLE_VANITY_PREVIEW
  runLayout->addWidget(vanity_);
#endif
  page->addWidget(runCard);

  auto* thermalCard = new QFrame;
  thermalCard->setObjectName("Card");
  auto* thermalLayout = new QVBoxLayout(thermalCard);

  thermalTitle_ = new QLabel;
  thermalTitle_->setObjectName("CardTitle");
  thermalLayout->addWidget(thermalTitle_);

  thermalHint_ = new QLabel;
  thermalHint_->setWordWrap(true);
  thermalHint_->setObjectName("HintText");
  thermalLayout->addWidget(thermalHint_);

  thermalEnabled_ = new QCheckBox;
  thermalEnabled_->setProperty(
      "controlId", "thermalEnabled");
  thermalLayout->addWidget(thermalEnabled_);

  auto* thermalGrid = new QGridLayout;
  thermalGrid->setHorizontalSpacing(14);
  thermalGrid->setVerticalSpacing(8);

  thermalWarningName_ = formLabel(QString());
  thermalCriticalName_ = formLabel(QString());

  thermalWarning_ = new QDoubleSpinBox;
  thermalWarning_->setProperty(
      "controlId", "thermalWarning");
  thermalWarning_->setRange(30.0, 110.0);
  thermalWarning_->setDecimals(1);
  thermalWarning_->setSingleStep(0.5);
  thermalWarning_->setSuffix(" °C");

  thermalCritical_ = new QDoubleSpinBox;
  thermalCritical_->setProperty(
      "controlId", "thermalCritical");
  thermalCritical_->setRange(30.5, 120.0);
  thermalCritical_->setDecimals(1);
  thermalCritical_->setSingleStep(0.5);
  thermalCritical_->setSuffix(" °C");

  thermalGrid->addWidget(thermalWarningName_, 0, 0);
  thermalGrid->addWidget(thermalCriticalName_, 0, 1);
  thermalGrid->addWidget(thermalWarning_, 1, 0);
  thermalGrid->addWidget(thermalCritical_, 1, 1);
  thermalLayout->addLayout(thermalGrid);

  thermalStopOnCritical_ = new QCheckBox;
  thermalStopOnCritical_->setProperty(
      "controlId", "thermalStopOnCritical");
  thermalLayout->addWidget(thermalStopOnCritical_);

  auto* thermalActions = new QHBoxLayout;
  thermalActions->addStretch();
  saveThermal_ = new QPushButton;
  saveThermal_->setProperty(
      "controlId", "saveThermal");
  saveThermal_->setObjectName("SecondaryButton");
  thermalActions->addWidget(saveThermal_);
  thermalLayout->addLayout(thermalActions);
  page->addWidget(thermalCard);
  gpuControls_ = new GpuControlPanel(cliExecutable());
  page->addWidget(gpuControls_);

  auto* toolsCard = new QFrame;
  toolsCard->setObjectName("Card");
  auto* toolsLayout = new QVBoxLayout(toolsCard);
  toolsTitle_ = new QLabel;
  toolsTitle_->setObjectName("CardTitle");
  toolsLayout->addWidget(toolsTitle_);

  auto* toolGrid = new QGridLayout;
  toolGrid->setSpacing(9);
  benchmark_ = new QPushButton;
  benchmark_->setProperty("controlId", "benchmark");
  selfTest_ = new QPushButton;
  selfTest_->setProperty("controlId", "selfTest");
  doctor_ = new QPushButton;
  doctor_->setProperty("controlId", "doctor");
  updates_ = new QPushButton;
  updates_->setProperty("controlId", "updates");
  audit_ = new QPushButton;
  audit_->setProperty("controlId", "audit");
  installKangaroo_ = new QPushButton;
  installKangaroo_->setProperty(
      "controlId", "installKangaroo");

  for (auto* button : {
           benchmark_,
           selfTest_,
           doctor_,
           updates_,
           audit_,
           installKangaroo_,
       }) {
    button->setObjectName("ToolButton");
  }

  toolGrid->addWidget(benchmark_, 0, 0);
  toolGrid->addWidget(selfTest_, 0, 1);
  toolGrid->addWidget(doctor_, 0, 2);
  toolGrid->addWidget(updates_, 1, 0);
  toolGrid->addWidget(audit_, 1, 1);
  toolGrid->addWidget(installKangaroo_, 1, 2);

  toolsLayout->addLayout(toolGrid);
  page->addWidget(toolsCard);

  detailsTitle_ = new QLabel;
  detailsTitle_->setObjectName("CardTitle");
  page->addWidget(detailsTitle_);

  detailsTabs_ = new QTabWidget;
  detailsTabs_->setObjectName("DetailsTabs");

  auto* messagesTab = new QWidget;
  auto* messagesLayout = new QVBoxLayout(messagesTab);
  messagesLayout->setContentsMargins(0, 0, 0, 0);
  messagesLayout->setSpacing(8);

  auto* messagesActions = new QHBoxLayout;
  messagesActions->addStretch();
  copyDiagnostic_ = new QPushButton;
  copyDiagnostic_->setProperty("controlId", "copyDiagnostic");
  copyDiagnostic_->setObjectName("SecondaryButton");
  messagesActions->addWidget(copyDiagnostic_);
  messagesLayout->addLayout(messagesActions);
  connect(copyDiagnostic_, &QPushButton::clicked, this, &MainWindow::copySupportDiagnostic);

  output_ = new QPlainTextEdit;
  output_->setProperty("controlId", "messagesOutput");
  output_->setReadOnly(true);
  output_->setMinimumHeight(180);
  output_->setMaximumHeight(280);

  statusOutput_ = new QPlainTextEdit;
  statusOutput_->setProperty("controlId", "statusOutput");
  statusOutput_->setReadOnly(true);
  statusOutput_->setMinimumHeight(180);
  statusOutput_->setMaximumHeight(280);

  runtimeLogOutput_ = new QPlainTextEdit;
  runtimeLogOutput_->setProperty(
      "controlId", "runtimeLogOutput");
  runtimeLogOutput_->setReadOnly(true);
  runtimeLogOutput_->setMinimumHeight(180);
  runtimeLogOutput_->setMaximumHeight(280);

  auto* thermalHistoryTab = new QWidget;
  auto* thermalHistoryLayout =
      new QVBoxLayout(thermalHistoryTab);
  thermalHistoryLayout->setContentsMargins(0, 0, 0, 0);
  thermalHistoryLayout->setSpacing(8);

  thermalHistoryOutput_ = new QPlainTextEdit;
  thermalHistoryOutput_->setProperty(
      "controlId", "thermalHistoryOutput");
  thermalHistoryOutput_->setReadOnly(true);
  thermalHistoryOutput_->setMinimumHeight(180);
  thermalHistoryOutput_->setMaximumHeight(280);
  thermalHistoryLayout->addWidget(thermalHistoryOutput_);

  auto* thermalHistoryActions = new QHBoxLayout;
  thermalHistoryActions->addStretch();
  clearThermalHistory_ = new QPushButton;
  clearThermalHistory_->setProperty(
      "controlId", "clearThermalHistory");
  clearThermalHistory_->setObjectName("SecondaryButton");
  thermalHistoryActions->addWidget(clearThermalHistory_);
  thermalHistoryLayout->addLayout(thermalHistoryActions);

  messagesLayout->addWidget(output_);
  detailsTabs_->addTab(messagesTab, QString());
  detailsTabs_->addTab(statusOutput_, QString());
  detailsTabs_->addTab(runtimeLogOutput_, QString());
  detailsTabs_->addTab(thermalHistoryTab, QString());
  page->addWidget(detailsTabs_);
  page->addStretch(1);

  auto* scroll = new QScrollArea(this);
  scroll->setObjectName("PageScrollArea");
  scroll->viewport()->setObjectName("PageViewport");
  scroll->setWidgetResizable(true);
  scroll->setFrameShape(QFrame::NoFrame);
  scroll->setHorizontalScrollBarPolicy(
      Qt::ScrollBarAlwaysOff);
  scroll->setWidget(central);
  setCentralWidget(scroll);

  connect(
      refresh_,
      &QPushButton::clicked,
      this,
      [this]{refreshStatus();
#ifdef OPENPUZZLE_DESKTOP_WINDOWS
        discoverDesktopDevices(false);
#endif
      });
  connect(
      start_,
      &QPushButton::clicked,
      this,
      &MainWindow::startExecution);
  connect(
      safeStop_,
      &QPushButton::clicked,
      this,
      [this]() {
        #ifdef OPENPUZZLE_ENABLE_VANITY_PREVIEW
        if(vanitySelected()){vanity_->requestSafeStop();return;}
#endif
        runCommand("safe_stop", {"safestop"});
      });
  connect(
      stop_,
      &QPushButton::clicked,
      this,
      &MainWindow::confirmStop);
  connect(
      benchmark_,
      &QPushButton::clicked,
      this,
      [this]() {
        runBenchmark();
      });
  connect(
      selfTest_,
      &QPushButton::clicked,
      this,
      &MainWindow::runSelfTest);
  connect(
      doctor_,
      &QPushButton::clicked,
      this,
      [this]() {
        runCommand("doctor", {"doctor"});
      });
  connect(
      updates_,
      &QPushButton::clicked,
      this,
      [this]() {
        runCommand("updates", {"update", "--check"});
      });
  connect(
      audit_,
      &QPushButton::clicked,
      this,
      [this]() {
        runCommand("audit", {"audit", "--limit", "20"});
      });
  connect(
      installKangaroo_,
      &QPushButton::clicked,
      this,
      &MainWindow::confirmKangarooInstall);
  connect(
      mode_,
      &QComboBox::currentIndexChanged,
      this,
      [this]() {
        QSettings().setValue(
            "run/mode",
            mode_->currentData().toInt());
        updateSelectionRules();
        updateActionAvailability();updateStatusSummary();updateStatusBadge();
      });
  connect(
      puzzle_,
      &QSpinBox::valueChanged,
      this,
      [](int value) {
        QSettings().setValue("run/puzzle", value);
      });
  connect(
      kangarooPuzzle_,
      &QComboBox::currentIndexChanged,
      this,
      [this]() {
        QSettings().setValue(
            "run/kangaroo_puzzle",
            kangarooPuzzle_->currentData().toInt());
      });
  connect(
      device_,
      &QSpinBox::valueChanged,
      this,
      [](int value) {
        QSettings().setValue("run/device", value);
      });
  connect(
      openclDevice_,
      &QSpinBox::valueChanged,
      this,
      [](int value) {
        QSettings().setValue("run/opencl_device", value);
      });
  connect(
      cpuThreads_,
      &QSpinBox::valueChanged,
      this,
      [](int value) {
        QSettings().setValue("run/cpu_threads", value);
      });
  connect(
      rusticlRadeonsi_,
      &QCheckBox::toggled,
      this,
      [](bool checked) {
        QSettings().setValue("run/rusticl_radeonsi", checked);
      });
  connect(
      autoStart_,
      &QCheckBox::toggled,
      this,
      &MainWindow::configureAutomaticStart);
  connect(
      thermalEnabled_,
      &QCheckBox::toggled,
      this,
      [this]() {
        updateThermalControlState();
      });
  connect(
      thermalWarning_,
      &QDoubleSpinBox::valueChanged,
      this,
      [this](double warningC) {
        thermalCritical_->setMinimum(warningC + 0.5);
      });
  connect(
      saveThermal_,
      &QPushButton::clicked,
      this,
      &MainWindow::saveThermalSettings);
  connect(
      clearThermalHistory_,
      &QPushButton::clicked,
      this,
      &MainWindow::confirmClearThermalHistory);
  connect(
      language_,
      &QComboBox::currentIndexChanged,
      this,
      [this]() {
        currentLanguage_ = languageFromCode(
            language_->currentData().toString());
        QSettings().setValue(
            "ui/language",
            languageCode(currentLanguage_));
        applyLanguage();
      });
  connect(
      theme_,
      &QComboBox::currentIndexChanged,
      this,
      [this]() {
        currentTheme_ = themeFromCode(
            theme_->currentData().toString());
        QSettings().setValue(
            "ui/theme",
            themeCode(currentTheme_));
        applyTheme();
      });

#ifdef OPENPUZZLE_ENABLE_VANITY_PREVIEW
  vanity_->stateChanged=[this]{updateActionAvailability();updateStatusSummary();updateStatusBadge();};
#endif
  updateSelectionRules();
  updateActionAvailability();
}

bool MainWindow::vanitySelected() const {
#ifdef OPENPUZZLE_ENABLE_VANITY_PREVIEW
 return mode_&&mode_->currentData().toInt()==100;
#else
 return false;
#endif
}
bool MainWindow::vanityBusy() const {
#ifdef OPENPUZZLE_ENABLE_VANITY_PREVIEW
 return vanity_&&vanity_->busy();
#else
 return false;
#endif
}
QString MainWindow::t(const QString& key) const {
  return translated(currentLanguage_, key);
}

RunMode MainWindow::selectedRunMode() const {
  return static_cast<RunMode>(
      mode_->currentData().toInt());
}
#ifdef OPENPUZZLE_DESKTOP_WINDOWS
bool MainWindow::windowsVanityTestSelected() const {
  return selectedRunMode() == RunMode::VanityCudaLocalTest;
}

QString MainWindow::desktopBackend()const{
 return selectedRunMode()==RunMode::KeyHuntCpu?"cpu":selectedRunMode()==RunMode::BitCrackOpencl?"opencl":"cuda";
}
QString MainWindow::desktopSelectionKey()const{
 const auto b=desktopBackend();return b+":"+QString::number(b=="cpu"?0:device_->value())+":"+QString::number(b=="cpu"?cpuThreads_->value():0);
}
void MainWindow::discoverDesktopDevices(bool chooseDefault){
 if(desktopDiscoveryRunning_)return;
 const auto executable=cliExecutable();if(executable.isEmpty())return;
 desktopDiscoveryRunning_=true;updateActionAvailability();
 auto* process=new QProcess(this);hideDesktopConsole(process);process->setObjectName("desktopDeviceDiscovery");process->setProcessChannelMode(QProcess::MergedChannels);
 const auto selection=desktopSelectionKey();
 const auto failed=[this](const QString& detail){
  desktopDiscoveryRunning_=false;desktopDeviceNames_.clear();
  if(gpuControls_)gpuControls_->setDetectedGpus({});
  for(const auto& b:{QString("cuda"),QString("opencl")})desktopDiscoveryIssues_.insert(b,detail);
  showOutput(t("gpu_discovery_diagnostics"),detail);updateActionAvailability();
 };
 connect(process,&QProcess::errorOccurred,this,[this,process,failed](QProcess::ProcessError error){
  if(error!=QProcess::FailedToStart)return;
  failed(process->errorString());process->deleteLater();
 });
 connect(process,&QProcess::finished,this,[this,process,chooseDefault,selection,failed](int code,QProcess::ExitStatus status){
  const auto bytes=process->readAll();process->deleteLater();
  if(code!=0||status!=QProcess::NormalExit){failed(QString::fromUtf8(bytes).left(8192));return;}
  QJsonParseError error;const auto json=QJsonDocument::fromJson(bytes,&error);
  if(error.error!=QJsonParseError::NoError||!json.isObject()){failed(t("gpu_discovery_invalid"));return;}
  desktopDiscoveryRunning_=false;desktopDeviceNames_.clear();desktopDiscoveryIssues_.clear();
  const auto object=json.object();const auto diagnostics=object.value("diagnostics").toObject();
  QString preferred,report;int preferredDevice=0;
  for(const auto& backend:{QString("cuda"),QString("opencl")}){
   const auto diagnostic=diagnostics.value(backend).toObject();
   if(diagnostic.value("code").toInt()!=0){
    const auto detail=diagnostic.value("message").toString(t("gpu_discovery_invalid"));
    desktopDiscoveryIssues_.insert(backend,detail);report+=backend.toUpper()+": "+detail+"\n";
   }
   for(const auto& value:object.value(backend).toArray()){
    const auto device=value.toObject();const auto index=device.value("engine_index").toInt(-1);if(index<0||index>255)continue;
    const auto name=device.value("display_name").toString(device.value("name").toString());
    if(name.isEmpty())continue;
    desktopDeviceNames_.insert(backend+":"+QString::number(index),name);
    if(preferred.isEmpty()){preferred=backend;preferredDevice=index;}
   }
  }
  const auto hardware=object.value("hardware_report").toString();if(!hardware.isEmpty())report+="\n"+hardware;
  if(!report.isEmpty())showOutput(t("gpu_discovery_diagnostics"),report);
  if(gpuControls_){auto names=desktopDeviceNames_.values();names.removeDuplicates();names.sort();gpuControls_->setDetectedGpus(names);}
  const bool savedGpuUnavailable=desktopBackend()!="cpu"&&
    !desktopDeviceNames_.contains(desktopBackend()+":"+QString::number(device_->value()));
  if(!windowsVanityTestSelected()&&selectedRunMode()!=RunMode::VanityCuda&&
     (chooseDefault||(savedGpuUnavailable&&!preferred.isEmpty()))&&selection==desktopSelectionKey()&&!commandProcess_&&!launchPending_&&!active_){
   const auto mode=preferred=="cuda"?RunMode::BitCrackCuda:preferred=="opencl"?RunMode::BitCrackOpencl:RunMode::KeyHuntCpu;
   mode_->setCurrentIndex(mode_->findData(static_cast<int>(mode)));if(mode!=RunMode::KeyHuntCpu)device_->setValue(preferredDevice);
  }
  updateActionAvailability();refreshStatus();
 });
 QTimer::singleShot(70000,process,[process]{if(process->state()!=QProcess::NotRunning)process->kill();});
 process->start(executable,{"desktop-capabilities"});
}
#endif

void MainWindow::loadThermalSettings() {
  const auto settings = ThermalSettingsStore::load();

  const QSignalBlocker enabledBlocker(thermalEnabled_);
  const QSignalBlocker stopBlocker(thermalStopOnCritical_);
  const QSignalBlocker warningBlocker(thermalWarning_);
  const QSignalBlocker criticalBlocker(thermalCritical_);

  thermalEnabled_->setChecked(settings.enabled);
  thermalStopOnCritical_->setChecked(
      settings.stopOnCritical);
  thermalWarning_->setValue(settings.warningC);
  thermalCritical_->setMinimum(settings.warningC + 0.5);
  thermalCritical_->setValue(settings.criticalC);
  updateThermalControlState();
}

void MainWindow::updateThermalControlState() {
  const bool editable = !vanitySelected() && !vanityBusy() && statusAvailable_ &&
      !active_ && !identityUnavailable_ && !launchPending_ && !commandProcess_;
  const bool policyEnabled =
      editable && thermalEnabled_->isChecked();

  thermalEnabled_->setEnabled(editable);
  thermalWarning_->setEnabled(policyEnabled);
  thermalCritical_->setEnabled(policyEnabled);
  thermalStopOnCritical_->setEnabled(policyEnabled);
  saveThermal_->setEnabled(editable);
}

void MainWindow::saveThermalSettings() {
  ThermalSettings settings;
  settings.enabled = thermalEnabled_->isChecked();
  settings.stopOnCritical =
      thermalStopOnCritical_->isChecked();
  settings.warningC = thermalWarning_->value();
  settings.criticalC = thermalCritical_->value();

  switch (ThermalSettingsStore::save(settings)) {
  case ThermalSettingsSaveResult::Saved:
    showOutput(
        t("thermal_safety"),
        t("thermal_saved_message"));
    break;
  case ThermalSettingsSaveResult::Invalid:
    showOutput(
        t("thermal_safety"),
        t("thermal_invalid"));
    break;
  case ThermalSettingsSaveResult::Failed:
    showOutput(
        t("thermal_safety"),
        t("thermal_save_failed"));
    break;
  }
}

void MainWindow::applyLanguage() {
  if(gpuControls_) gpuControls_->setLanguage(currentLanguage_);
#ifdef OPENPUZZLE_ENABLE_VANITY_PREVIEW
  vanity_->setLanguage(currentLanguage_);resumeVanity_->setText(vanity_->caption(22));
#endif
  subtitle_->setText(t("subtitle"));
  currentStateTitle_->setText(t("current_state"));
  newExecutionTitle_->setText(t("new_execution"));
  toolsTitle_->setText(t("tools"));
  thermalTitle_->setText(t("thermal_safety"));
  thermalHint_->setText(t("thermal_hint"));
  thermalWarningName_->setText(t("thermal_warning"));
  thermalCriticalName_->setText(t("thermal_critical"));
  detailsTitle_->setText(t("details"));

  puzzleName_->setText(t("puzzle"));
#ifdef OPENPUZZLE_DESKTOP_WINDOWS
  puzzle_->setToolTip(t("puzzle_auto_hint"));
  const int vanityIndex = mode_->findData(static_cast<int>(RunMode::VanityCuda));
  if (vanityIndex >= 0) {
    mode_->setItemText(vanityIndex, t("windows_vanity_coordinated_mode"));
  }
  const int vanityTestIndex = mode_->findData(static_cast<int>(RunMode::VanityCudaLocalTest));
  if (vanityTestIndex >= 0) mode_->setItemText(vanityTestIndex, t("windows_vanity_test_mode"));
  windowsVanityTestHint_->setText(t(windowsVanityTestStatus_));
#endif
  modeName_->setText(t("execution_mode"));
  openclDeviceName_->setText(t("opencl_device"));
  cpuThreadsName_->setText(t("cpu_threads"));

  mode_->setItemText(0, t("bitcrack_cuda"));
  mode_->setItemText(1, t("bitcrack_opencl"));
  mode_->setItemText(2, t("bitcrack_cuda_opencl"));
  mode_->setItemText(3, t("keyhunt_cpu"));
  mode_->setItemText(4, t("kangaroo_cuda"));
  rusticlRadeonsi_->setText(t("rusticl_radeonsi"));
  autoStart_->setText(t("auto_start"));
  thermalEnabled_->setText(t("thermal_enabled"));
  thermalStopOnCritical_->setText(
      t("thermal_stop_on_critical"));
  saveThermal_->setText(t("save_thermal"));

  refresh_->setText(t("refresh"));
  start_->setText(t("start"));
  safeStop_->setText(t("safe_stop"));
  stop_->setText(t("stop_now"));
  benchmark_->setText(t("benchmark"));
  selfTest_->setText(t("self_test"));
  doctor_->setText(t("doctor"));
  updates_->setText(t("updates"));
  audit_->setText(t("audit"));
  installKangaroo_->setText(t("install_kangaroo"));

  for (auto* label : findChildren<QLabel*>()) {
    const QString key =
        label->property("translationKey").toString();
    if (!key.isEmpty()) {
      label->setText(t(key));
    }
  }

  theme_->setItemText(0, t("light"));
  theme_->setItemText(1, t("dark"));
  copyDiagnostic_->setText(t("copy_diagnostic"));
  output_->setPlaceholderText(t("details_hint"));
  statusOutput_->setPlaceholderText(t("status_hint"));
  runtimeLogOutput_->setPlaceholderText(
      t("runtime_log_hint"));
  thermalHistoryOutput_->setPlaceholderText(
      t("thermal_history_empty"));
  clearThermalHistory_->setText(
      t("thermal_history_clear"));
  detailsTabs_->setTabText(0, t("messages"));
  detailsTabs_->setTabText(1, t("status_details"));
  detailsTabs_->setTabText(2, t("runtime_log"));
  detailsTabs_->setTabText(3, t("thermal_history"));
  statusBar()->showMessage(t("footer"));
  refreshDiskSpace();

  updateStatusBadge();
  updateStatusSummary();

  safeStop_->setToolTip(
      kangarooActive_
          ? t("kangaroo_stop_hint")
          : t("safe_stop_hint"));

  rebuildSlotCards(statusOutput_->toPlainText());
  updateThermalAlerts(
      statusOutput_->toPlainText(),
      false);
  refreshThermalHistory();

  updateSelectionRules();
  updateActionAvailability();
}

void MainWindow::applyTheme() {
  setStyleSheet(themeStyleSheet(currentTheme_));
}

void MainWindow::updateActionAvailability() {
  const bool busy = launchPending_ || commandProcess_ || vanityBusy();
  const bool ready = !busy && cliAvailable_;
  const bool occupied = active_ || identityUnavailable_;
  const bool idle = statusAvailable_ && !occupied && !solutionFound_ && ready;
  const bool local = vanitySelected();
  bool canStart=idle, canBenchmark=idle && !(gpuControls_ && gpuControls_->applying());
  bool canSafe=ready && occupied && !kangarooActive_;
  bool canStop=(benchmarkRunning_ && !benchmarkCancelRequested_) || (ready && occupied);
  QString startText=t(kangarooPaused_ ? "kangaroo_resume" : "start"),stopText=t(benchmarkRunning_ ? "linux_benchmark_cancel" : "stop_now");
  #ifdef OPENPUZZLE_ENABLE_VANITY_PREVIEW
  if(vanityPaused_ && selectedRunMode()==RunMode::VanityCuda) startText=vanity_->caption(22);
#endif
  QString safeHint=kangarooActive_ ? t("kangaroo_stop_hint") : t("safe_stop_hint");
#ifdef OPENPUZZLE_ENABLE_VANITY_PREVIEW
  const bool hostAllowed=statusAvailable_&&!occupied&&!solutionFound_&&cliAvailable_&&!launchPending_&&!commandProcess_&&!(gpuControls_&&gpuControls_->applying());
  vanity_->setHostAllowed(hostAllowed);
  resumeVanity_->setVisible(local);resumeVanity_->setEnabled(local&&vanity_->canResume());
  if(local){
    canStart=vanity_->canRun();canBenchmark=vanity_->canBenchmark();
    canSafe=vanity_->canSafeStop();canStop=vanity_->canStop();
    startText=vanity_->caption(4);stopText=vanity_->caption(7);safeHint=vanity_->caption(15);
  }
#endif
  // Apply the final state once. A transient disable during a mouse press makes
  // QAbstractButton discard the click when the user releases the mouse.
  for (auto* button : slotsHost_->findChildren<QPushButton*>()) {
    if (button->property("controlId").toString() != "recoverVanitySlot") continue;
    const bool primary = button->property("executionSlot").toString() == "primary";
    button->setEnabled(ready && statusAvailable_ && !identityUnavailable_ &&
                       !solutionFound_ && !(primary && active_) &&
                       !(gpuControls_ && gpuControls_->applying()) &&
                       button->property("recoveryVerified").toBool());
  }
  start_->setEnabled(canStart);start_->setText(startText);
  safeStop_->setEnabled(canSafe);safeStop_->setToolTip(safeHint);
  stop_->setEnabled(canStop || (ready && kangarooPaused_));stop_->setText(stopText);
  pauseKangaroo_->setText(t("kangaroo_pause"));
  pauseKangaroo_->setToolTip(t("kangaroo_pause_hint"));
  pauseKangaroo_->setVisible(kangarooActive_ || kangarooPaused_ || selectedRunMode()==RunMode::KangarooCuda);
  pauseKangaroo_->setEnabled(ready && kangarooActive_ && !identityUnavailable_);
  benchmark_->setEnabled(canBenchmark);
  if (gpuControls_) gpuControls_->setEnabled(!benchmarkRunning_ && !vanityBusy());
  refresh_->setEnabled(!busy);
  selfTest_->setEnabled(idle && !local && selectedRunMode()!=RunMode::VanityCuda);
  installKangaroo_->setEnabled(idle);
  doctor_->setEnabled(ready);updates_->setEnabled(ready);audit_->setEnabled(ready);
  mode_->setEnabled(idle && !kangarooPaused_);
  puzzle_->setEnabled(idle && !local && !kangarooPaused_);kangarooPuzzle_->setEnabled(idle && !kangarooPaused_);
  device_->setEnabled(idle && !local && !kangarooPaused_);openclDevice_->setEnabled(idle && !kangarooPaused_);
  cpuThreads_->setEnabled(idle);rusticlRadeonsi_->setEnabled(idle);
  autoStart_->setEnabled(idle && !local && selectedRunMode()!=RunMode::VanityCuda);
#ifdef OPENPUZZLE_DESKTOP_WINDOWS
  const auto selectedGpu=desktopDeviceNames_.value(desktopBackend()+":"+QString::number(device_->value()));
  const bool knownSelection=desktopBackend()=="cpu"||(!desktopDiscoveryRunning_&&!selectedGpu.isEmpty());
  const bool localWindowsTest = windowsVanityTestSelected();
  const bool canRunWindowsTest = canBenchmark && knownSelection;
  start_->setEnabled(localWindowsTest ? canRunWindowsTest
                                      : canStart&&desktopProfileReady_&&!desktopPreserved_&&knownSelection);
  benchmark_->setEnabled(!localWindowsTest && canBenchmark&&knownSelection);
  if (localWindowsTest) {
    start_->setText(t("windows_vanity_test_start"));
    selfTest_->setEnabled(false);
    if (gpuControls_) gpuControls_->setEnabled(!commandProcess_);
  }
  if (selectedRunMode() == RunMode::VanityCuda && !RunCommandBuilder::supportsPuzzle(RunMode::VanityCuda, puzzle_->value()))
    start_->setEnabled(false);
  for(auto* button:{updates_,audit_,installKangaroo_}){button->setEnabled(false);button->setToolTip(t("windows_unavailable"));}
  for(auto* box:{autoStart_,rusticlRadeonsi_}){box->setEnabled(false);box->setToolTip(t("windows_unavailable"));}
  if(!localWindowsTest&&!desktopProfileReady_&&!active_)start_->setToolTip(t("desktop_benchmark_required"));else start_->setToolTip(QString());
  const auto gpuIssue=desktopDiscoveryIssues_.value(desktopBackend(),t("gpu_discovery_unavailable"));
  device_->setToolTip(selectedGpu.isEmpty()?gpuIssue:selectedGpu);
  deviceName_->setText((desktopBackend()=="opencl"?t("opencl_device"):t("cuda_device"))+"\n"+
    (selectedGpu.isEmpty()?t("gpu_discovery_unavailable"):selectedGpu));
  deviceName_->setWordWrap(true);
  if(!knownSelection){start_->setToolTip(gpuIssue);benchmark_->setToolTip(gpuIssue);}
  for(auto* button:slotsHost_->findChildren<QPushButton*>())if(button->property("controlId").toString()=="recoverWindowsSlot")
    button->setEnabled(ready&&statusAvailable_&&!identityUnavailable_&&!solutionFound_&&!active_);
#endif
  updateThermalControlState();
  const QString busyHint = !statusAvailable_ ? t("status_unavailable_hint")
      : identityUnavailable_ ? t("identity_unavailable_message") : active_ ? t("busy_active") : QString();
#ifdef OPENPUZZLE_DESKTOP_WINDOWS
  benchmark_->setToolTip(!knownSelection?gpuIssue:busyHint);
#else
  benchmark_->setToolTip(busyHint);
#endif
  selfTest_->setToolTip(busyHint);
#ifndef OPENPUZZLE_DESKTOP_WINDOWS
  installKangaroo_->setToolTip(busyHint);
#endif
}

void MainWindow::updateSelectionRules() {
  const RunMode mode = selectedRunMode();
  const bool kangaroo = mode == RunMode::KangarooCuda;
  const bool cpu = mode == RunMode::KeyHuntCpu;
  const bool openclOnly = mode == RunMode::BitCrackOpencl;
  const bool concurrent = mode == RunMode::BitCrackCudaOpencl;
  const bool usesOpencl = openclOnly || concurrent;

  bool showPuzzle = !vanitySelected();
#ifdef OPENPUZZLE_DESKTOP_WINDOWS
  const bool localWindowsTest = windowsVanityTestSelected();
  windowsVanityTestHint_->setVisible(localWindowsTest);
  showPuzzle = showPuzzle && !localWindowsTest;
  if (mode == RunMode::VanityCuda && puzzle_->value() == 0) puzzle_->setValue(71);
#endif
#ifdef OPENPUZZLE_ENABLE_VANITY_PREVIEW
  vanity_->setVisible(vanitySelected());
#endif
  puzzleName_->setVisible(showPuzzle);
  autoStart_->setVisible(showPuzzle);
  puzzle_->setVisible(!kangaroo && showPuzzle);
  kangarooPuzzle_->setVisible(kangaroo);

  deviceName_->setVisible(!cpu&&!vanitySelected());
  device_->setVisible(!cpu&&!vanitySelected());
  deviceName_->setText(
      openclOnly
          ? t("opencl_device")
          : t("cuda_device"));

  openclDeviceName_->setVisible(concurrent);
  openclDevice_->setVisible(concurrent);

  cpuThreadsName_->setVisible(cpu);
  cpuThreads_->setVisible(cpu);

  rusticlRadeonsi_->setVisible(usesOpencl);
}

QString MainWindow::cliExecutable() const {
  const QString overridePath =
      qEnvironmentVariable("OPENPUZZLE_CLI");

  if (!overridePath.isEmpty()) {
    return overridePath;
  }

  const QString bundled =
      QDir(QCoreApplication::applicationDirPath())
#ifdef OPENPUZZLE_DESKTOP_WINDOWS
          .filePath("openpuzzle-desktop.exe");
#else
          .filePath("openpuzzle");
#endif
  const QFileInfo bundledInfo(bundled);
  if (bundledInfo.isFile() && bundledInfo.isExecutable()) {
    return bundledInfo.absoluteFilePath();
  }

  return QStandardPaths::findExecutable(
#ifdef OPENPUZZLE_DESKTOP_WINDOWS
      "openpuzzle-desktop.exe"
#else
      "openpuzzle"
#endif
      );
}

void MainWindow::refreshStatus() {
  if (statusProcess_->state() != QProcess::NotRunning) {
    return;
  }

  statusRequestGeneration_ = launchGeneration_;

  const QString executable = cliExecutable();
  if (executable.isEmpty()) {
    cliAvailable_ = false;
    markStatusUnavailable("cli_missing");
    return;
  }

  cliAvailable_ = true;
  statusTimedOut_ = false;
  statusProcessError_ = false;
  updateActionAvailability();
  statusTimeout_->start();
  QStringList statusArguments{QStringLiteral("status")};
#ifdef OPENPUZZLE_DESKTOP_WINDOWS
  desktopStatusSelection_=desktopSelectionKey();
  statusArguments<<"--backend"<<desktopBackend()<<"--device"<<QString::number(selectedRunMode()==RunMode::KeyHuntCpu?0:device_->value())<<"--threads"<<QString::number(cpuThreads_->value());
#endif
  statusProcess_->start(
      executable,
      statusArguments);
}

void MainWindow::handleStatusResult(int exitCode, bool normalExit) {
  const QString result = QString::fromUtf8(
      statusProcess_->readAll()).trimmed();

  // A pre-launch observation cannot settle the new launch reservation.
  if (launchPending_ && statusRequestGeneration_ != launchGeneration_) {
    QTimer::singleShot(1200, this, &MainWindow::refreshStatus);
    return;
  }

  launchPending_ = false;

  if (statusTimedOut_) {
    markStatusUnavailable("status_timeout");
    return;
  }
  if (!normalExit || exitCode != 0 || statusProcessError_) {
    markStatusUnavailable("status_failed", result);
    return;
  }

  if (result.isEmpty()) {
    markStatusUnavailable("empty_status");
    return;
  }

  const auto runtimeSlots = parseRuntimeSlots(result);
  if (!validRuntimeStatus(runtimeSlots)) {
    markStatusUnavailable("invalid_status", result);
    return;
  }

  statusAvailable_ = true;
#ifdef OPENPUZZLE_DESKTOP_WINDOWS
  if(desktopStatusSelection_!=desktopSelectionKey()){desktopProfileReady_=false;QTimer::singleShot(0,this,&MainWindow::refreshStatus);return;}
  static const QRegularExpression profileReadyPattern(R"((?:^|\n)Desktop profile\.{2,}\s+ready(?:\n|$))");
  desktopProfileReady_=profileReadyPattern.match(result).hasMatch();
  desktopPreserved_=result.contains("pending supervisor");
#endif
  statusIssueKey_.clear();

  setTextPreservingScroll(statusOutput_, result);
  refreshRuntimeLog();
  updateThermalAlerts(result);

  active_ = false;
  vanityPaused_ = false;
  kangarooPaused_ = false;
  identityUnavailable_ = false;
  kangarooActive_ = false;
  QString solutionAssignmentId;
  for (const auto& slot : runtimeSlots) {
    const bool slotRunning = slotActive(slot);
    const bool slotUnknown = slotIdentityUnavailable(slot);
    if(slot.fields.value("Engine").compare("Vanity",Qt::CaseInsensitive)==0 && !slotRunning && !slotUnknown &&
        slot.fields.value("Status").compare("stopped",Qt::CaseInsensitive)==0) {
      vanityPaused_ = vanityPaused_ || slot.fields.value("Slot", "primary") == "primary";
      auto index=mode_->findData(static_cast<int>(RunMode::VanityCuda));
      if(index>=0){mode_->setCurrentIndex(index);puzzle_->setValue(slot.fields.value("Puzzle").toInt());}
    }
    if (slot.fields.value("Engine").compare("Kangaroo",Qt::CaseInsensitive)==0 &&
        slot.fields.value("Status").compare("paused",Qt::CaseInsensitive)==0 && !slotUnknown) {
      kangarooPaused_ = true;
      const int index = mode_->findData(static_cast<int>(RunMode::KangarooCuda));
      if (index >= 0) mode_->setCurrentIndex(index);
      const int puzzleIndex = kangarooPuzzle_->findData(slot.fields.value("Puzzle").toInt());
      if (puzzleIndex >= 0) kangarooPuzzle_->setCurrentIndex(puzzleIndex);
    }
    active_ = active_ || slotRunning;
    identityUnavailable_ = identityUnavailable_ || slotUnknown;
    kangarooActive_ = kangarooActive_ ||
        ((slotRunning || slotUnknown) &&
         slot.fields.value("Engine").compare(
             "Kangaroo", Qt::CaseInsensitive) == 0);
    if (slot.fields.value("Status").compare(
            "solution found",
            Qt::CaseInsensitive) == 0 && solutionAssignmentId.isEmpty()) {
      solutionAssignmentId = slot.fields.value("Assignment");
      if (solutionAssignmentId.isEmpty()) {
        solutionAssignmentId = QStringLiteral("solution");
      }
    }
  }

  solutionFound_ = !solutionAssignmentId.isEmpty();

  updateStatusBadge();

  safeStop_->setToolTip(
      kangarooActive_
          ? t("kangaroo_stop_hint")
          : t("safe_stop_hint"));
  updateActionAvailability();

  updateStatusSummary();
  rebuildSlotCards(result);
  if (solutionFound_) {
    showSolutionNotice(solutionAssignmentId);
  }
}

void MainWindow::markStatusUnavailable(
    const QString& reasonKey,
    const QString& details) {
  if (launchPending_ && statusRequestGeneration_ != launchGeneration_) {
    return;
  }

  statusAvailable_ = false;
  statusIssueKey_ = reasonKey;
  launchPending_ = false;
  updateStatusBadge();
  updateStatusSummary();
  updateActionAvailability();
  if (!details.isEmpty()) {
    showOutput(t("status_unavailable"), details);
  }
}

void MainWindow::updateStatusSummary() {
#ifdef OPENPUZZLE_ENABLE_VANITY_PREVIEW
  if(vanitySelected()&&!active_&&!identityUnavailable_&&statusAvailable_){summary_->setText(vanity_->statusText());return;}
#endif
  if (!statusAvailable_) {
    summary_->setText(statusIssueKey_ == "consulting"
        ? t("consulting")
        : t(statusIssueKey_) + " " + t("status_unavailable_hint"));
    return;
  }
  summary_->setText(solutionFound_
      ? t("solution_saved")
      : (identityUnavailable_
             ? t("identity_unavailable_message")
             : (kangarooPaused_ ? t("kangaroo_paused_hint") : (active_ ? t("runtime_active") : t("no_execution")))));
}

void MainWindow::updateStatusBadge() {
  statusBadge_->setToolTip({});
  const char* statusKey = active_ ? "running" : "stopped";
  if (!statusAvailable_) {
    statusKey = statusIssueKey_ == "consulting" ? "status_pending" : "status_unavailable";
  } else if (identityUnavailable_) {
    statusKey = "identity_unavailable";
  } else if (solutionFound_) {
    statusKey = "solution_found";
  } else if (kangarooPaused_) {
    statusKey = "kangaroo_paused";
  }
  statusBadge_->setText(t(statusKey));
#ifdef OPENPUZZLE_ENABLE_VANITY_PREVIEW
  if (vanitySelected() && statusAvailable_ && !active_ && !identityUnavailable_ && !solutionFound_) {
    statusBadge_->setText("Vanity / CUDA");
    statusBadge_->setToolTip(vanity_->caption(0));
  }
#endif
  statusBadge_->setProperty("active", active_||vanityBusy());
  statusBadge_->setProperty("identityUnavailable", identityUnavailable_);
  statusBadge_->setProperty("statusUnavailable", !statusAvailable_);
  statusBadge_->style()->unpolish(statusBadge_);
  statusBadge_->style()->polish(statusBadge_);
}

void MainWindow::refreshDiskSpace() {
  storage::Space space;
  try {
    space = storage::spaceForDirectory(QString::fromStdString(
        pathUtf8(localPaths::dataDirectory())));
  } catch (const std::exception&) {
    // The data directory may not be configured on this system.
  }
  updateStorageBadge(*diskSpace_, currentLanguage_, space);
}

void MainWindow::refreshRuntimeLog() {
  QFile file(runtimeLogPath());
  if (!file.open(QIODevice::ReadOnly)) {
    return;
  }

  constexpr qint64 maximumVisibleBytes =
      128 * 1024;
  const qint64 offset =
      qMax<qint64>(0, file.size() - maximumVisibleBytes);

  if (offset > 0) {
    file.seek(offset);
  }

  QByteArray contents = file.readAll();
  if (offset > 0) {
    const qsizetype firstNewline =
        contents.indexOf('\n');
    if (firstNewline >= 0) {
      contents.remove(0, firstNewline + 1);
    }
  }

  setTextPreservingScroll(
      runtimeLogOutput_,
      QString::fromUtf8(contents).trimmed());
}

void MainWindow::copySupportDiagnostic() {
  const QString executable = cliExecutable();
  if (executable.isEmpty()) {
    putSupportDiagnosticOnClipboard({});
    return;
  }

  copyDiagnostic_->setEnabled(false);
  statusBar()->showMessage(t("copy_diagnostic_pending"));
  auto* process = new QProcess(this);
  hideDesktopConsole(process);

  const auto finish = [this, process](const QString& inventory) {
    putSupportDiagnosticOnClipboard(inventory);
    copyDiagnostic_->setEnabled(true);
    process->deleteLater();
  };
  connect(process, &QProcess::finished, this,
          [process, finish](int, QProcess::ExitStatus status) {
            // An inventory may contain usable devices even when one backend failed.
            const QByteArray output = process->readAllStandardOutput();
            finish(status == QProcess::NormalExit ? QString::fromUtf8(output.left(64 * 1024))
                                                  : QString());
          });
  connect(process, &QProcess::errorOccurred, this, [finish](QProcess::ProcessError error) {
    if (error == QProcess::FailedToStart) {
      finish({});
    }
  });
  QTimer::singleShot(8000, process, [process] {
    if (process->state() != QProcess::NotRunning) {
      process->kill();
    }
  });
#ifdef OPENPUZZLE_DESKTOP_WINDOWS
  process->start(executable, {"devices"});
#else
  process->start(executable, {"doctor", "--offline"});
#endif
}

void MainWindow::putSupportDiagnosticOnClipboard(const QString& inventory) {
  QStringList lines = {QStringLiteral("OpenPuzzle %1").arg(QStringLiteral(OPENPUZZLE_VERSION))};
#ifdef OPENPUZZLE_DESKTOP_WINDOWS
  lines << "Platform: Windows " + QSysInfo::currentCpuArchitecture();
#else
  lines << "Platform: Linux " + QSysInfo::currentCpuArchitecture();
#endif
  const auto mode = selectedRunMode();
  lines << "Selected mode: " + mode_->currentText();
  const int puzzle = mode == RunMode::KangarooCuda ? kangarooPuzzle_->currentData().toInt()
                                                 : puzzle_->value();
  lines << QStringLiteral("Selected puzzle: %1").arg(puzzle == 0 ? QStringLiteral("automatic")
                                                                : QString::number(puzzle));
  if (mode == RunMode::KeyHuntCpu) {
    lines << QStringLiteral("CPU threads: %1").arg(cpuThreads_->value());
  } else {
    lines << QStringLiteral("Selected device: %1").arg(device_->value());
    if (mode == RunMode::BitCrackCudaOpencl) {
      lines << QStringLiteral("Selected OpenCL device: %1").arg(openclDevice_->value());
    }
  }

  const auto gpus = diagnosticGpus(inventory);
  lines << QString() << "GPUs and drivers:";
  lines << (gpus.isEmpty() ? QStringList{"Unavailable"} : gpus);

  static const QRegularExpression publicNumber(R"(^[0-9]{1,19}$)");
  static const QRegularExpression slotName(R"(^(?:primary|cpu(?:-[0-9]{1,3})?|(?:cuda|opencl)-[0-9]{1,3})$)");
  static const QStringList states = {
      "idle", "running", "waiting", "stopped", "paused", "solution found", "identity unavailable"};
  static const QStringList engines = {"vanity", "kangaroo", "psckangaroo", "keyhunt", "bitcrack"};
  static const QStringList backends = {"cuda", "opencl", "cpu"};
  lines << QString() << "Execution status:";
  if (statusAvailable_) {
    const auto runtimeSlots = parseRuntimeSlots(statusOutput_->toPlainText());
    for (const auto& slot : runtimeSlots) {
      const auto id = slot.fields.value("Slot");
      const auto state = slot.fields.value("Status").toLower();
      if (!states.contains(state)) {
        continue;
      }
      QStringList fields;
      if (slotName.match(id).hasMatch()) {
        fields << id;
      }
      fields << state;
      const auto engine = slot.fields.value("Engine").toLower();
      const auto backend = slot.fields.value("Backend").toLower();
      if (engines.contains(engine)) {
        fields << engine;
      }
      if (backends.contains(backend)) {
        fields << backend;
      }
      const auto puzzleNumber = slot.fields.value("Puzzle");
      const auto rangeNumber = slot.fields.value("Assignment number");
      if (publicNumber.match(puzzleNumber).hasMatch()) {
        fields << "Puzzle " + puzzleNumber;
      }
      if (publicNumber.match(rangeNumber).hasMatch()) {
        fields << "Range #" + rangeNumber;
      }
      if (slot.fields.value("Synchronization") == "pending supervisor") {
        fields << "pending supervisor";
      }
      bool hasExitCode = false;
      const int exitCode = slot.fields.value("Exit code").toInt(&hasExitCode);
      if (hasExitCode) {
        fields << QStringLiteral("exit code %1").arg(exitCode);
      }
      lines << fields.join(" | ");
    }
  } else {
    lines << (statusIssueKey_.isEmpty() ? QStringLiteral("Unavailable") : statusIssueKey_);
  }

  QStringList errors = diagnosticErrors(runtimeLogOutput_->toPlainText() + '\n' + output_->toPlainText());
  for (const auto& error : diagnosticErrors(inventory)) {
    if (!errors.contains(error) && errors.size() < 6) {
      errors << error;
    }
  }
  lines << QString() << "Recent diagnostic codes:";
  lines << (errors.isEmpty() ? QStringList{"None recorded"} : errors);
  QApplication::clipboard()->setText(lines.join('\n') + '\n');
  statusBar()->showMessage(t("copy_diagnostic_done"), 5000);
}

void MainWindow::showSolutionNotice(
    const QString& assignmentId) {
  if (assignmentId == lastSolutionNoticeId_) {
    return;
  }

  lastSolutionNoticeId_ = assignmentId;
  showOutput(t("solution_found"), t("solution_saved"));
}

QString MainWindow::automaticStartUnitPath() const {
  return QStandardPaths::writableLocation(
      QStandardPaths::ConfigLocation) +
      "/systemd/user/openpuzzle-ui-autostart.service";
}

QString MainWindow::runtimeLogPath() const {
#ifdef _WIN32
  return QString::fromStdWString((localPaths::dataDirectory()/"ui-runtime.log").wstring());
#endif
  const QString overridePath =
      qEnvironmentVariable(
          "OPENPUZZLE_UI_RUNTIME_LOG");
  if (!overridePath.isEmpty()) {
    return overridePath;
  }

  return QStandardPaths::writableLocation(
      QStandardPaths::GenericDataLocation) +
      "/OpenPuzzle/ui-runtime.log";
}

QString MainWindow::systemctlExecutable() const {
  const QString overridePath =
      qEnvironmentVariable("OPENPUZZLE_SYSTEMCTL");
  return overridePath.isEmpty()
      ? QStandardPaths::findExecutable("systemctl")
      : overridePath;
}

bool MainWindow::runSystemctl(
    const QStringList& arguments,
    QString& error) const {
  const QString executable = systemctlExecutable();
  if (executable.isEmpty()) {
    error = "systemctl was not found";
    return false;
  }

  QProcess process;
  process.setProcessChannelMode(QProcess::MergedChannels);
  process.start(executable, arguments);
  if (!process.waitForStarted(3000)) {
    error = process.errorString();
    return false;
  }
  if (!process.waitForFinished(10000)) {
    process.kill();
    process.waitForFinished(1000);
    error = "systemctl timed out";
    return false;
  }
  if (process.exitStatus() != QProcess::NormalExit ||
      process.exitCode() != 0) {
    error = QString::fromUtf8(process.readAll()).trimmed();
    return false;
  }
  return true;
}

bool MainWindow::writeAutomaticStartUnit(
    QString& error) {
  const QString executable = cliExecutable();
  if (executable.isEmpty()) {
    error = t("cli_missing");
    return false;
  }

  RunSelection selection;
  selection.mode = selectedRunMode();
  selection.puzzle =
      selection.mode == RunMode::KangarooCuda
          ? kangarooPuzzle_->currentData().toInt()
          : puzzle_->value();
  selection.device = device_->value();
  selection.openclDevice = openclDevice_->value();
  selection.cpuThreads = cpuThreads_->value();
  selection.rusticlRadeonsi = rusticlRadeonsi_->isChecked();

  QStringList arguments;
  try {
    for (const auto& argument :
         RunCommandBuilder::build(selection)) {
      arguments.push_back(QString::fromStdString(argument));
    }
  } catch (const std::exception& exception) {
    error = QString::fromUtf8(exception.what());
    return false;
  }

  const QString unitPath = automaticStartUnitPath();
  if (!QDir().mkpath(QFileInfo(unitPath).absolutePath())) {
    error = "Unable to create the systemd user directory";
    return false;
  }

  QStringList quotedCommand{systemdQuote(executable)};
  for (const QString& argument : arguments) {
    quotedCommand.push_back(systemdQuote(argument));
  }

  QSaveFile unit(unitPath);
  if (!unit.open(QIODevice::WriteOnly | QIODevice::Text)) {
    error = unit.errorString();
    return false;
  }
  if (!unit.setPermissions(
          QFileDevice::ReadOwner |
          QFileDevice::WriteOwner)) {
    error = unit.errorString();
    return false;
  }

  const QString contents =
      "[Unit]\n"
      "Description=OpenPuzzle automatic search\n"
      "Wants=network-online.target\n"
      "After=network-online.target\n\n"
      "[Service]\n"
      "Type=simple\n"
      "ExecStart=" + quotedCommand.join(' ') + "\n"
      "Restart=on-failure\n"
      "RestartSec=30s\n"
      "TimeoutStopSec=180s\n"
      "KillMode=mixed\n"
      "KillSignal=SIGTERM\n"
      "UMask=0077\n"
      "WorkingDirectory=%h\n"
      "StandardOutput=journal\n"
      "StandardError=journal\n\n"
      "[Install]\n"
      "WantedBy=default.target\n";

  const QByteArray unitBytes = contents.toUtf8();
  if (unit.write(unitBytes) != unitBytes.size() ||
      !unit.commit()) {
    error = unit.errorString();
    return false;
  }
  return true;
}

void MainWindow::configureAutomaticStart(bool enabled) {
#ifdef OPENPUZZLE_DESKTOP_WINDOWS
  Q_UNUSED(enabled);const QSignalBlocker blocker(autoStart_);autoStart_->setChecked(false);return;
#endif
#ifdef OPENPUZZLE_ENABLE_VANITY_PREVIEW
  if(vanitySelected()){return;}
#endif
  autoStart_->setEnabled(false);
  QString error;
  bool success = true;

  if (enabled) {
    success = writeAutomaticStartUnit(error) &&
        runSystemctl({"--user", "daemon-reload"}, error) &&
        runSystemctl(
            {"--user", "enable", "openpuzzle-ui-autostart.service"},
            error);
  } else {
    success = runSystemctl(
        {"--user", "disable", "openpuzzle-ui-autostart.service"},
        error);
    if (success && QFile::exists(automaticStartUnitPath())) {
      success = QFile::remove(automaticStartUnitPath());
      if (!success) {
        error = "Unable to remove the systemd user service";
      }
    }
    if (success) {
      success = runSystemctl({"--user", "daemon-reload"}, error);
    }
  }

  if (!success) {
    const QSignalBlocker blocker(autoStart_);
    autoStart_->setChecked(!enabled);
    showOutput(t("auto_start_failed"), error);
  } else {
    QSettings().setValue("run/auto_start", enabled);
    showOutput(
        t(enabled ? "auto_start_enabled" : "auto_start_disabled"),
        t(enabled
              ? "auto_start_enabled_message"
              : "auto_start_disabled_message"));
  }
  autoStart_->setEnabled(true);
}

void MainWindow::rebuildSlotCards(
    const QString& statusOutput) {
  while (auto* item = slotsLayout_->takeAt(0)) {
    if (auto* widget = item->widget()) {
      widget->deleteLater();
    }
    delete item;
  }

  const auto runtimeSlots = parseRuntimeSlots(statusOutput);
  for (const auto& slot : runtimeSlots) {
    const bool identityUnavailable = slotIdentityUnavailable(slot);
    const bool stoppedVanity =
        slot.fields.value("Engine").compare("Vanity", Qt::CaseInsensitive) == 0 &&
        slot.fields.value("Backend").compare("CUDA", Qt::CaseInsensitive) == 0 &&
        slot.fields.value("Status").compare("stopped", Qt::CaseInsensitive) == 0;
    bool stoppedDesktop=false;
#ifdef OPENPUZZLE_DESKTOP_WINDOWS
    stoppedDesktop=slot.fields.value("Synchronization")=="pending supervisor";
#endif
    if (!slotActive(slot) && !identityUnavailable && !stoppedVanity&&!stoppedDesktop) {
      continue;
    }

    auto* card = new QFrame;
    card->setObjectName("SlotCard");
    card->setProperty("controlId", "runtimeSlot");

    auto* cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(12, 10, 12, 10);
    cardLayout->setSpacing(8);

    QString slotName = slot.fields.value("Slot").toUpper();
    if (slotName.isEmpty()) {
      slotName = slot.fields.value("Backend").toUpper();
    }
    if (slotName.isEmpty()) {
      slotName = t("primary_slot");
    }

    auto* cardHeader = new QHBoxLayout;
    cardHeader->setContentsMargins(0, 0, 0, 0);

    auto* title = new QLabel(t("slot") + " " + slotName);
    title->setObjectName("SlotTitle");
    cardHeader->addWidget(title);
    cardHeader->addStretch();

    if (identityUnavailable) {
      auto* identityBadge = new QLabel(t("identity_unavailable"));
      identityBadge->setObjectName("RuntimeIdentityBadge");
      identityBadge->setProperty("controlId", "runtimeIdentityBadge");
      identityBadge->setAlignment(Qt::AlignCenter);
      identityBadge->setToolTip(t("identity_unavailable_message"));
      cardHeader->addWidget(identityBadge);
    }

    const QString rawThermalState =
        slot.fields.value("Thermal state");
    const QString thermalKey =
        thermalStateKey(rawThermalState);
    if (!rawThermalState.isEmpty()) {
      auto* thermalBadge = new QLabel(
          thermalKey.isEmpty()
              ? rawThermalState
              : t(thermalKey));
      thermalBadge->setObjectName("ThermalBadge");
      thermalBadge->setProperty(
          "controlId",
          "thermalStateBadge");
      thermalBadge->setProperty(
          "thermalState",
          rawThermalState.trimmed().toLower());
      thermalBadge->setAlignment(Qt::AlignCenter);
      thermalBadge->setToolTip(t("thermal_state"));
      cardHeader->addWidget(thermalBadge);
    }

    cardLayout->addLayout(cardHeader);

    auto* metrics = new QGridLayout;
    metrics->setContentsMargins(0, 0, 0, 0);
    metrics->setHorizontalSpacing(8);
    metrics->setVerticalSpacing(8);

    QString assignment = slot.fields.value("Assignment number");
    if (!assignment.isEmpty()) {
      assignment.prepend('#');
    } else {
      assignment = statusField(slot, "Assignment");
    }

    metrics->addWidget(
        createMetric(t("puzzle"), statusField(slot, "Puzzle")),
        0, 0);
    metrics->addWidget(
        createMetric(t("assignment"), assignment),
        0, 1);
    metrics->addWidget(
        createMetric(t("engine"), statusField(slot, "Engine")),
        1, 0);
    metrics->addWidget(
        createMetric(t("backend"), statusField(slot, "Backend")),
        1, 1);
    if (stoppedVanity) {
      const QString reason = slot.fields.value("Stop reason");
      static const QHash<QString, QString> reasonKeys = {
          {"interrupted", "vanity_interrupted"},
          {"engine exited successfully", "vanity_exit_success"},
          {"engine exited with error", "vanity_exit_error"},
          {"exit record unavailable", "vanity_exit_missing"}};
      metrics->addWidget(
          createMetric(t("stop_reason"), reasonKeys.contains(reason)
              ? t(reasonKeys.value(reason)) : statusField(slot, "Stop reason")), 2, 0);
      const QString stoppedAt = slot.fields.value("Stopped at");
      metrics->addWidget(
          createMetric(t("stopped_at"), stoppedAt == "unknown"
              ? t("unknown") : statusField(slot, "Stopped at")), 2, 1);
      static const QRegularExpression checkedPattern(
          R"(^verified locally \(([0-9]+) keys checked\)$)");
      const auto checked = checkedPattern.match(slot.fields.value("Checkpoint"));
      metrics->addWidget(
          createMetric(t("checkpoint"), checked.hasMatch()
              ? t("checkpoint_verified").arg(checked.captured(1))
              : t("checkpoint_review")), 3, 0, 1, 2);

      auto* recover = new QPushButton(t("recover"));
      recover->setObjectName("SecondaryButton");
      recover->setProperty("controlId", "recoverVanitySlot");
      const QString executionSlot = slot.fields.value("Slot", "primary");
      const QString assignmentId = slot.fields.value("Assignment");
      bool validPuzzle = false, validDevice = false;
      const int puzzle = slot.fields.value("Puzzle").toInt(&validPuzzle);
      const int device = slot.fields.value("Device").toInt(&validDevice);
      const bool validSlot = executionSlot == "primary" ||
          executionSlot == QString("cuda-%1").arg(device);
      recover->setProperty("executionSlot", executionSlot);
      recover->setProperty("recoveryVerified",
          checked.hasMatch() && !identityUnavailable && validSlot &&
          validPuzzle && puzzle >= 65 && puzzle <= 80 &&
          validDevice && device >= 0 && !assignmentId.isEmpty());
      recover->setToolTip(t("vanity_recover_hint"));
      connect(recover, &QPushButton::clicked, this,
          [this, executionSlot, assignmentId, puzzle, device] {
            recoverVanitySlot(executionSlot, assignmentId, puzzle, device);
          });
      cardLayout->addLayout(metrics);
      cardLayout->addWidget(recover);
      slotsLayout_->addWidget(card, slotsLayout_->count() / 2, slotsLayout_->count() % 2);
      continue;
    }
    metrics->addWidget(
        createMetric(t("speed"), statusField(slot, "Speed")),
        2, 0);
    metrics->addWidget(
        createMetric(t("progress"), statusField(slot, "Progress")),
        2, 1);

    const bool hasTemperature =
        slot.fields.contains("Temperature");
    const bool hasPower = slot.fields.contains("Power");

    if (hasTemperature || hasPower) {
      metrics->addWidget(
          createMetric(
              t("temperature"),
              statusField(slot, "Temperature")),
          3, 0);
      metrics->addWidget(
          createMetric(
              t("power"),
              statusField(slot, "Power")),
          3, 1);
    }

    cardLayout->addLayout(metrics);
#ifdef OPENPUZZLE_DESKTOP_WINDOWS
    if(stoppedDesktop){auto* recover=new QPushButton(t("recover"));recover->setProperty("controlId","recoverWindowsSlot");
      const auto executionSlot=slot.fields.value("Slot");connect(recover,&QPushButton::clicked,this,[this,executionSlot]{runCommand("recover",{"recover","--slot",executionSlot});});cardLayout->addWidget(recover);}
#endif
    slotsLayout_->addWidget(card, slotsLayout_->count() / 2, slotsLayout_->count() % 2);
  }

  slotsLayout_->setColumnStretch(0, 1);
  slotsLayout_->setColumnStretch(1, slotsLayout_->count() > 1 ? 1 : 0);
  slotsHost_->setVisible(slotsLayout_->count() > 0);
  updateActionAvailability();
}

void MainWindow::updateThermalAlerts(
    const QString& statusOutput,
    const bool announceTransitions) {
  const ThermalAlertUpdate update =
      thermalAlertTracker_.update(statusOutput);

  if (update.level == ThermalAlertLevel::None) {
    thermalAlertBanner_->setVisible(false);
  } else {
    QString titleKey;
    switch (update.level) {
    case ThermalAlertLevel::Critical:
      titleKey = "thermal_alert_critical_title";
      break;
    case ThermalAlertLevel::Invalid:
      titleKey = "thermal_alert_invalid_title";
      break;
    case ThermalAlertLevel::Warning:
      titleKey = "thermal_alert_warning_title";
      break;
    case ThermalAlertLevel::None:
      break;
    }

    QStringList deviceDescriptions;
    for (const auto& device : update.activeDevices) {
      QString description = device.name;
      if (!device.temperature.isEmpty()) {
        description += " — " + device.temperature;
      }
      deviceDescriptions.push_back(description);
    }

    QString message = deviceDescriptions.join(" · ");
    if (update.level == ThermalAlertLevel::Critical) {
      message += "\n" + t(
          thermalStopOnCritical_->isChecked()
              ? "thermal_alert_stop_requested"
              : "thermal_alert_diagnostic_only");
    } else if (update.level == ThermalAlertLevel::Invalid) {
      message += "\n" + t("thermal_alert_invalid_message");
    }

    thermalAlertTitle_->setText(t(titleKey));
    thermalAlertMessage_->setText(message);
    thermalAlertBanner_->setProperty(
        "thermalAlertLevel",
        thermalAlertLevelName(update.level));
    thermalAlertBanner_->style()->unpolish(
        thermalAlertBanner_);
    thermalAlertBanner_->style()->polish(
        thermalAlertBanner_);
    thermalAlertBanner_->setVisible(true);
  }

  if (!announceTransitions || update.transitions.isEmpty()) {
    return;
  }

  QStringList messages;
  const bool historySaved = thermalHistory_.append(
      update.transitions,
      thermalStopOnCritical_->isChecked());
  refreshThermalHistory();
  for (const auto& transition : update.transitions) {
    const QString temperature =
        transition.device.temperature.isEmpty()
            ? t("unavailable")
            : transition.device.temperature;
    QString key;
    switch (transition.kind) {
    case ThermalAlertTransitionKind::Warning:
      key = "thermal_transition_warning";
      break;
    case ThermalAlertTransitionKind::Critical:
      key = "thermal_transition_critical";
      break;
    case ThermalAlertTransitionKind::Invalid:
      key = "thermal_transition_invalid";
      break;
    case ThermalAlertTransitionKind::Recovered:
      key = "thermal_transition_recovered";
      break;
    }
    messages.push_back(
        t(key)
            .arg(transition.device.name)
            .arg(temperature));
  }
  if (!historySaved) {
    messages.push_back(t("thermal_history_save_failed"));
  }
  statusBar()->showMessage(messages.join(" · "), 10000);
}

void MainWindow::refreshThermalHistory() {
  QStringList lines;
  const auto& entries = thermalHistory_.entries();

  for (auto found = entries.crbegin();
       found != entries.crend();
       ++found) {
    const QString temperature =
        found->temperature.isEmpty()
            ? t("unavailable")
            : found->temperature;
    QString key;
    switch (found->kind) {
    case ThermalAlertTransitionKind::Warning:
      key = "thermal_transition_warning";
      break;
    case ThermalAlertTransitionKind::Critical:
      key = "thermal_transition_critical";
      break;
    case ThermalAlertTransitionKind::Invalid:
      key = "thermal_transition_invalid";
      break;
    case ThermalAlertTransitionKind::Recovered:
      key = "thermal_transition_recovered";
      break;
    }

    QString message = t(key)
                          .arg(found->deviceName)
                          .arg(temperature);
    if (found->kind ==
        ThermalAlertTransitionKind::Critical) {
      message += " " + t(
          found->stopRequested
              ? "thermal_alert_stop_requested"
              : "thermal_alert_diagnostic_only");
    }

    lines.push_back(
        found->timestampUtc
                .toLocalTime()
                .toString(Qt::ISODate) +
        " — " + message);
  }

  thermalHistoryOutput_->setPlainText(
      thermalHistory_.needsRecovery()
          ? t("thermal_history_recovery")
          : (lines.isEmpty()
                 ? t("thermal_history_empty")
                 : lines.join('\n')));
  clearThermalHistory_->setEnabled(
      !entries.isEmpty() ||
      thermalHistory_.needsRecovery());
}

void MainWindow::confirmClearThermalHistory() {
  if (thermalHistory_.entries().isEmpty() &&
      !thermalHistory_.needsRecovery()) {
    return;
  }

  if (QMessageBox::question(
          this,
          t("thermal_history_clear_title"),
          t("thermal_history_clear_question"),
          QMessageBox::Yes | QMessageBox::No,
          QMessageBox::No) != QMessageBox::Yes) {
    return;
  }

  if (!thermalHistory_.clear()) {
    statusBar()->showMessage(
        t("thermal_history_clear_failed"),
        10000);
    return;
  }

  refreshThermalHistory();
  statusBar()->showMessage(
      t("thermal_history_cleared"),
      5000);
}

void MainWindow::startExecution() {
#ifdef OPENPUZZLE_DESKTOP_WINDOWS
  if (windowsVanityTestSelected()) {
    startWindowsVanityTest();
    return;
  }
#endif
#ifdef OPENPUZZLE_ENABLE_VANITY_PREVIEW
  if(vanitySelected()){vanity_->requestRun();return;}
#endif
  if (launchPending_ || commandProcess_) {
    return;
  }

  RunSelection selection;
  selection.mode = selectedRunMode();
  selection.puzzle =
      selection.mode == RunMode::KangarooCuda
          ? kangarooPuzzle_->currentData().toInt()
          : puzzle_->value();
  selection.device = device_->value();
  selection.openclDevice = openclDevice_->value();
  selection.cpuThreads = cpuThreads_->value();
  selection.rusticlRadeonsi =
      rusticlRadeonsi_->isChecked();

  QStringList arguments;

  try {
    for (const auto& argument :
         RunCommandBuilder::build(selection,
#ifdef OPENPUZZLE_DESKTOP_WINDOWS
             true
#else
             false
#endif
             )) {
      arguments.push_back(
          QString::fromStdString(argument));
    }
  } catch (const std::exception& error) {
    QMessageBox::warning(
        this,
        t("invalid_configuration"),
        QString::fromUtf8(error.what()));
    return;
  }

  if (kangarooPaused_) arguments.push_back("--resume-paused");
  launchExecution(arguments);
}

#ifdef OPENPUZZLE_DESKTOP_WINDOWS
void MainWindow::startWindowsVanityTest() {
  if (!start_->isEnabled() || commandProcess_ || launchPending_) {
    return;
  }
  const auto executable = windowsVanityTestExecutable();
  if (executable.isEmpty()) {
    windowsVanityTestStatus_ = QStringLiteral("windows_vanity_test_failed");
    windowsVanityTestHint_->setText(t(windowsVanityTestStatus_));
    showOutput(t("windows_vanity_test_mode"), t("cli_missing"));
    return;
  }

  auto* process = new QProcess(this);
  hideDesktopConsole(process);
  process->setProcessChannelMode(QProcess::MergedChannels);
  commandProcess_ = process;
  windowsVanityTestStatus_ = QStringLiteral("windows_vanity_test_running");
  windowsVanityTestHint_->setText(t(windowsVanityTestStatus_));
  updateActionAvailability();

  const auto complete = [this, process](bool passed, const QString& output) {
    windowsVanityTestStatus_ = passed ? QStringLiteral("windows_vanity_test_passed")
                                     : QStringLiteral("windows_vanity_test_failed");
    windowsVanityTestHint_->setText(t(windowsVanityTestStatus_));
    showOutput(t("windows_vanity_test_mode"), output);
    releaseCommand(process);
    process->deleteLater();
  };
  connect(process, &QProcess::finished, this, [process, complete](int code, QProcess::ExitStatus status) {
    complete(code == 0 && status == QProcess::NormalExit, QString::fromUtf8(process->readAll()).trimmed());
  });
  connect(process, &QProcess::errorOccurred, this, [process, complete](QProcess::ProcessError error) {
    if (error == QProcess::FailedToStart) {
      complete(false, process->errorString());
    }
  });
  process->start(executable, {QString::number(device_->value())});
}
#endif

void MainWindow::recoverVanitySlot(
    const QString& slot,
    const QString& assignment,
    int puzzle,
    int device) {
  if (!statusAvailable_ || identityUnavailable_ || solutionFound_ ||
      launchPending_ || commandProcess_ || vanityBusy() ||
      (gpuControls_ && gpuControls_->applying())) return;
  if (QMessageBox::question(this, t("recover"),
#ifdef OPENPUZZLE_DESKTOP_WINDOWS
          t("windows_vanity_resume_question").arg(puzzle).arg(slot),
#else
          t("vanity_recover_question").arg(puzzle).arg(slot),
#endif
          QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) return;
  launchExecution({"run", QString::number(puzzle), "--engine", "vanity",
                   "--backend", "cuda", "--device", QString::number(device),
#ifdef OPENPUZZLE_DESKTOP_WINDOWS
                   "--recover-assignment", assignment,
                   "--resume-vanity", "--recover-expired"}, slot);
#else
                   "--recover-assignment", assignment, "--recover-expired"}, slot);
#endif
}

void MainWindow::launchExecution(
    const QStringList& arguments,
    const QString& executionSlot) {
  if (!statusAvailable_ || identityUnavailable_ || solutionFound_ ||
      launchPending_ || commandProcess_ || vanityBusy()) return;
  const QString executable = cliExecutable();
  if (executable.isEmpty()) {
    QMessageBox::critical(this, "OpenPuzzle", t("cli_missing"));
    return;
  }

  const QString logPath = runtimeLogPath();
  if (!QDir().mkpath(
          QFileInfo(logPath).absolutePath())) {
    QMessageBox::critical(
        this,
        "OpenPuzzle",
        t("runtime_log_failed"));
    return;
  }

  QFile logFile(logPath);
#ifdef _WIN32
  if(!protectDesktopLog(logPath)){QMessageBox::critical(this,"OpenPuzzle",t("runtime_log_failed"));return;}
#endif
  if (!logFile.open(
          QIODevice::WriteOnly |
          (executionSlot.isEmpty() ? QIODevice::Truncate : QIODevice::Append)) ||
      !logFile.setPermissions(
          QFileDevice::ReadOwner |
          QFileDevice::WriteOwner)) {
    QMessageBox::critical(
        this,
        "OpenPuzzle",
        t("runtime_log_failed"));
    return;
  }
  logFile.close();

  QProcess launcher;
#ifdef _WIN32
  launcher.setCreateProcessArgumentsModifier([](QProcess::CreateProcessArguments* p){p->flags|=CREATE_NO_WINDOW;});
#endif
  launcher.setProgram(executable);
  launcher.setArguments(arguments);
  if (!executionSlot.isEmpty()) {
    auto environment = QProcessEnvironment::systemEnvironment();
    environment.insert("OPENPUZZLE_EXECUTION_SLOT", executionSlot);
    launcher.setProcessEnvironment(environment);
  }
  launcher.setProcessChannelMode(
      QProcess::MergedChannels);
  launcher.setStandardInputFile(
      QProcess::nullDevice());
  launcher.setStandardOutputFile(
      logPath,
      QIODevice::Append);

  qint64 processId = 0;
  if (!launcher.startDetached(&processId)) {
    QMessageBox::critical(
        this,
        "OpenPuzzle",
        t("start_failed"));
    return;
  }

  ++launchGeneration_;
  launchPending_ = true;

  showOutput(
      t("execution_started"),
      executable + " " + arguments.join(' ') +
          "\n" + t("launcher_pid") + ": " +
          QString::number(processId) +
          "\n" + t("runtime_log_path") + ": " +
          logPath);
  updateActionAvailability();
  QTimer::singleShot(
      1200,
      this,
      &MainWindow::refreshStatus);
}

void MainWindow::runCommand(
    const QString& titleKey,
    const QStringList& arguments) {
  if (launchPending_ || commandProcess_) {
    return;
  }

  const QString executable = cliExecutable();
  if (executable.isEmpty()) {
    QMessageBox::critical(
        this,
        "OpenPuzzle",
        t("cli_missing"));
    return;
  }

  auto* process = new QProcess(this);
  hideDesktopConsole(process);
  commandProcess_ = process;
  updateActionAvailability();
  process->setProcessChannelMode(
      QProcess::MergedChannels);

  connect(
      process,
      &QProcess::finished,
      this,
      [this, process, titleKey](
          int,
          QProcess::ExitStatus) {
        const QString result = QString::fromUtf8(
            process->readAll()).trimmed();
        showOutput(
            t(titleKey),
            result);
        process->deleteLater();
        releaseCommand(process);
        QTimer::singleShot(
            700,
            this,
            &MainWindow::refreshStatus);
      });

  connect(
      process,
      &QProcess::errorOccurred,
      this,
      [this, process](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart) {
          return;
        }

        showOutput(
            t("error"),
            t("control_failed"));
        process->deleteLater();
        releaseCommand(process);
      });

  process->start(executable, arguments);
}

void MainWindow::runBenchmark() {
#ifdef OPENPUZZLE_ENABLE_VANITY_PREVIEW
  if(vanitySelected()){vanity_->requestBenchmark();return;}
#endif
  if (!benchmark_->isEnabled() || commandProcess_ || launchPending_ ||
      (gpuControls_ && gpuControls_->applying())) return;

  QDialog dialog(this);
  dialog.setObjectName("linuxBenchmarkDialog");
  dialog.setWindowTitle(t("linux_benchmark_title"));
  auto* layout = new QFormLayout(&dialog);
  auto* backend = new QComboBox(&dialog);
  backend->setObjectName("benchmarkBackend");
  backend->addItem("CUDA", "cuda");
#ifdef OPENPUZZLE_DESKTOP_WINDOWS
  backend->addItem("CPU", "cpu");
#endif
#ifdef OPENPUZZLE_DESKTOP_WINDOWS
  const bool vanityBenchmark = false; // The physical CUDA profile is shared with BitCrack.
#else
  const bool vanityBenchmark = selectedRunMode() == RunMode::VanityCuda;
#endif
  if (!vanityBenchmark) backend->addItem("OpenCL", "opencl");
  backend->setCurrentIndex(
      backend->findData(selectedRunMode()==RunMode::BitCrackOpencl?"opencl":
#ifdef OPENPUZZLE_DESKTOP_WINDOWS
          selectedRunMode()==RunMode::KeyHuntCpu?"cpu":
#endif
          "cuda"));
  backend->setEnabled(!vanityBenchmark);
  auto* device = new QSpinBox(&dialog);
  device->setObjectName("benchmarkDevice");
  device->setRange(0, 31);
#ifdef OPENPUZZLE_DESKTOP_WINDOWS
  device->setMaximum(255);
#endif
  device->setValue(device_->value());
  auto* rusticl = new QCheckBox(t("linux_benchmark_rusticl"), &dialog);
  rusticl->setObjectName("benchmarkRusticl");
  rusticl->setChecked(!vanityBenchmark && rusticlRadeonsi_->isChecked());
  auto* hint = new QLabel(t("linux_benchmark_confirm"), &dialog);
  hint->setWordWrap(true);
  hint->setMinimumWidth(430);
  layout->addRow(hint);
  layout->addRow(t("backend"), backend);
  layout->addRow(t("linux_benchmark_device"), device);
#ifdef OPENPUZZLE_DESKTOP_WINDOWS
  auto* threads=new QSpinBox(&dialog);threads->setObjectName("benchmarkThreads");threads->setRange(cpuThreads_->minimum(),cpuThreads_->maximum());threads->setValue(cpuThreads_->value());
  layout->addRow(t("cpu_threads"),threads);
#endif
  layout->addRow(rusticl);
  auto updateBackend = [backend, rusticl
#ifdef OPENPUZZLE_DESKTOP_WINDOWS
      ,device,threads
#endif
      ] { rusticl->setVisible(backend->currentData() == "opencl");
#ifdef OPENPUZZLE_DESKTOP_WINDOWS
   rusticl->setEnabled(false);device->setEnabled(backend->currentData()!="cpu");threads->setVisible(backend->currentData()=="cpu");
#endif
  };
  connect(backend, qOverload<int>(&QComboBox::currentIndexChanged), &dialog, [this, backend, device, updateBackend](int) {
    if (selectedRunMode() == RunMode::BitCrackCudaOpencl)
      device->setValue(backend->currentData() == "opencl" ? openclDevice_->value() : device_->value());
    updateBackend();
  });
  updateBackend();
  auto* buttons = new QDialogButtonBox(&dialog);
  auto* measure = buttons->addButton(t("linux_benchmark_measure"), QDialogButtonBox::AcceptRole);
  measure->setObjectName("benchmarkConfirm");
  measure->setAutoDefault(false);
  auto* cancel = buttons->addButton(t("cancel"), QDialogButtonBox::RejectRole);
  cancel->setDefault(true);
  layout->addRow(buttons);
  connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
  connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
  if (dialog.exec() != QDialog::Accepted) return;
  // Status may have changed while the modal confirmation was open.
  if (!benchmark_->isEnabled() || commandProcess_ || launchPending_ ||
      (gpuControls_ && gpuControls_->applying())) return;
  const auto executable = cliExecutable();
  if (executable.isEmpty()) { showOutput(t("error"), t("cli_missing")); return; }
  QStringList arguments{"benchmark", "--backend", backend->currentData().toString(),
                        "--gpu", QString::number(device->value()), "--auto", "--real", "--require-idle"};
  if (vanityBenchmark) arguments << "--engine" << "vanity";
  if (backend->currentData() == "opencl" && rusticl->isChecked())
    arguments << "--rusticl-enable" << "radeonsi";
#ifdef OPENPUZZLE_DESKTOP_WINDOWS
  if(backend->currentData()=="cpu")arguments={"benchmark","--backend","cpu","--threads",QString::number(threads->value()),"--real","--require-idle"};
#endif
  const QString measuredBackend=backend->currentData().toString();const int measuredDevice=device->value();
#ifdef OPENPUZZLE_DESKTOP_WINDOWS
  const int measuredThreads=threads->value();
#else
  const int measuredThreads=0;
#endif

  auto* process = new QProcess(this);
  hideDesktopConsole(process);
  process->setObjectName("ownedBenchmarkProcess");
  commandProcess_ = process;
  benchmarkRunning_ = true;
  benchmarkCancelRequested_ = false;
  benchmarkDecoder_ = QStringDecoder(QStringDecoder::Utf8);
  showOutput(t("benchmark"), t("benchmark_running") + "\n");
  output_->document()->setMaximumBlockCount(4000);
  updateActionAvailability();
  process->setProcessChannelMode(QProcess::MergedChannels);
  process->setStandardInputFile(QProcess::nullDevice());
  const auto append = [this, process] {
    const QString text = benchmarkDecoder_(process->readAll());
    output_->moveCursor(QTextCursor::End);
    output_->insertPlainText(text);
  };
  connect(process, &QProcess::readyReadStandardOutput, this, append);
  connect(process, &QProcess::finished, this,
          [this, process, append,measuredBackend,measuredDevice,measuredThreads](int code, QProcess::ExitStatus status) {
    append();
    const auto key = status == QProcess::NormalExit && code == 0
        ? "linux_benchmark_saved"
        : ((benchmarkCancelRequested_||(status == QProcess::NormalExit && code == 130))
              ? "linux_benchmark_cancelled" : "linux_benchmark_failed");
    output_->appendPlainText("\n" + t(key));
    benchmarkRunning_ = false;
    benchmarkCancelRequested_ = false;
    releaseCommand(process);
    process->deleteLater();
#ifdef OPENPUZZLE_DESKTOP_WINDOWS
    if(status==QProcess::NormalExit&&code==0){const auto mode=measuredBackend=="cpu"?RunMode::KeyHuntCpu:measuredBackend=="opencl"?RunMode::BitCrackOpencl:
        selectedRunMode()==RunMode::VanityCuda?RunMode::VanityCuda:RunMode::BitCrackCuda;
      mode_->setCurrentIndex(mode_->findData(static_cast<int>(mode)));if(mode!=RunMode::KeyHuntCpu)device_->setValue(measuredDevice);else cpuThreads_->setValue(measuredThreads);}
#else
    Q_UNUSED(measuredBackend);Q_UNUSED(measuredDevice);Q_UNUSED(measuredThreads);
#endif
    QTimer::singleShot(0, this, &MainWindow::refreshStatus);
  });
  connect(process, &QProcess::errorOccurred, this, [this, process](QProcess::ProcessError error) {
    if (error != QProcess::FailedToStart) return;
    output_->appendPlainText(t("linux_benchmark_failed") + "\n" + process->errorString());
    benchmarkRunning_ = false;
    benchmarkCancelRequested_ = false;
    releaseCommand(process);
    process->deleteLater();
  });
  connect(process, &QProcess::started, this, [this, process] {
    if (benchmarkCancelRequested_) process->terminate();
  });
  process->start(executable, arguments);
}

void MainWindow::cancelBenchmark() {
  if (!benchmarkRunning_ || !commandProcess_ || benchmarkCancelRequested_) return;
  benchmarkCancelRequested_ = true;
  output_->appendPlainText("\n" + t("benchmark_cancelled"));
  // SIGTERM is handled cooperatively by BenchmarkCommand; its process runner
  // stops the owned engine group and the CLI refuses to publish partial data.
  if (commandProcess_->state() == QProcess::Running) commandProcess_->terminate();
#ifdef OPENPUZZLE_DESKTOP_WINDOWS
  // Windows console processes do not receive a cooperative SIGTERM. The
  // owned engine Job Object terminates descendants when this process exits.
  if(commandProcess_->state()==QProcess::Running)commandProcess_->kill();
#endif
  updateActionAvailability();
}

void MainWindow::runSelfTest() {
#ifdef OPENPUZZLE_ENABLE_VANITY_PREVIEW
  if(vanitySelected()){return;}
#endif
  QString backend;
  int device = device_->value();

  switch (selectedRunMode()) {
  case RunMode::BitCrackOpencl:
    backend = "opencl";
    break;
  case RunMode::KeyHuntCpu:
    backend = "cpu";
    break;
  case RunMode::KangarooCuda:
    backend = "kangaroo";
    break;
  case RunMode::BitCrackCudaOpencl:
  case RunMode::BitCrackCuda:
  default:
    backend = "cuda";
    break;
  }

  QStringList arguments = {
      "selftest",
      "--backend",
      backend,
  };

  if (backend != "cpu") {
    arguments << "--device" << QString::number(device);
  }

  if (
      backend == "opencl" &&
      rusticlRadeonsi_->isChecked()) {
    arguments << "--rusticl-enable" << "radeonsi";
  }

  runCommand("self_test", arguments);
}

void MainWindow::confirmStop() {
#ifdef OPENPUZZLE_ENABLE_VANITY_PREVIEW
  if(vanitySelected()){vanity_->requestStop();return;}
#endif
  if (benchmarkRunning_) { cancelBenchmark(); return; }
  if (QMessageBox::question(
          this,
          t("stop_title"),
          t("stop_question"),
          QMessageBox::Yes | QMessageBox::No,
          QMessageBox::No) == QMessageBox::Yes && stop_->isEnabled()) {
    runCommand("stop_now", {"stop"});
  }
}

void MainWindow::confirmKangarooInstall() {
  if (QMessageBox::question(
          this,
          t("install_title"),
          t("install_question"),
          QMessageBox::Yes | QMessageBox::No,
          QMessageBox::No) == QMessageBox::Yes && installKangaroo_->isEnabled()) {
    runCommand(
        "install_kangaroo",
        {"engine", "install", "psckangaroo"});
  }
}

void MainWindow::releaseCommand(QProcess* process) {
  if (commandProcess_ != process) {
    return;
  }
  commandProcess_ = nullptr;
  updateActionAvailability();
}

void MainWindow::showOutput(
    const QString& title,
    const QString& output) {
  output_->setPlainText(
      title + "\n" +
      QString(title.size(), '=') + "\n" +
      (
          output.isEmpty()
              ? t("no_message")
              : output
      ));
  detailsTabs_->setCurrentIndex(0);
  statusBar()->showMessage(title, 5000);
}

} // namespace openpuzzle::ui
