#pragma once

#include "UiLanguage.hpp"
#include "UiTheme.hpp"
#include "ThermalAlerts.hpp"
#include "ThermalHistory.hpp"
#include "openpuzzle/ui/RunCommandBuilder.hpp"

#include <QMainWindow>
#include <QStringList>
#include <QStringDecoder>
#include <QHash>

class QComboBox;
class QCheckBox;
class QDoubleSpinBox;
class QFrame;
class QGridLayout;
class QHBoxLayout;
class QLabel;
class QPlainTextEdit;
class QProcess;
class QPushButton;
class QSpinBox;
class QTabWidget;
class QTimer;
class QWidget;

namespace openpuzzle::ui {
class GpuControlPanel;
class VanityPanel;

class MainWindow final : public QMainWindow {
  Q_OBJECT

public:
  explicit MainWindow(QWidget* parent = nullptr);
  ~MainWindow() override;

private:
  void closeEvent(QCloseEvent* event) override;
  GpuControlPanel* gpuControls_ = nullptr;
  void buildInterface();
  void applyLanguage();
  void applyTheme();
  void loadThermalSettings();
  void updateThermalControlState();
  void saveThermalSettings();
  void updateSelectionRules();
  void updateActionAvailability();
  void refreshStatus();
  void handleStatusResult(int exitCode, bool normalExit);
  void markStatusUnavailable(
      const QString& reasonKey,
      const QString& details = QString());
  void updateStatusSummary();
  void updateStatusBadge();
  void refreshRuntimeLog();
  void refreshDiskSpace();
  QLabel* diskSpace_ = nullptr;
  void copySupportDiagnostic();
  void putSupportDiagnosticOnClipboard(const QString& inventory);
  void showSolutionNotice(const QString& assignmentId);
  void configureAutomaticStart(bool enabled);
  bool writeAutomaticStartUnit(QString& error);
  bool runSystemctl(
      const QStringList& arguments,
      QString& error) const;
  QString automaticStartUnitPath() const;
  QString runtimeLogPath() const;
  QString systemctlExecutable() const;
  void rebuildSlotCards(const QString& statusOutput);
  void updateThermalAlerts(
      const QString& statusOutput,
      bool announceTransitions = true);
  void refreshThermalHistory();
  void confirmClearThermalHistory();
  void startExecution();
  void recoverVanitySlot(
      const QString& slot,
      const QString& assignment,
      int puzzle,
      int device);
  void launchExecution(
      const QStringList& arguments,
      const QString& executionSlot = QString());
  void runCommand(
      const QString& titleKey,
      const QStringList& arguments);
  void runSelfTest();
  void runBenchmark();
  void cancelBenchmark();
  void confirmStop();
  void confirmKangarooInstall();
  void releaseCommand(QProcess* process);
  QString cliExecutable() const;
  void showOutput(const QString& title, const QString& output);
  QString t(const QString& key) const;
  RunMode selectedRunMode() const;
#ifdef OPENPUZZLE_DESKTOP_WINDOWS
  bool windowsVanityTestSelected() const;
  void startWindowsVanityTest();
  QString desktopBackend() const;
  QString desktopSelectionKey() const;
  void discoverDesktopDevices(bool chooseDefault);
  bool desktopProfileReady_=false,desktopPreserved_=false,desktopDiscoveryRunning_=false;
  QString desktopStatusSelection_;
  QHash<QString,QString> desktopDeviceNames_,desktopDiscoveryIssues_;
  QLabel* windowsVanityTestHint_ = nullptr;
  QString windowsVanityTestStatus_ = QStringLiteral("windows_vanity_test_help");
#endif

  QLabel* subtitle_ = nullptr;
  QLabel* version_ = nullptr;
  QLabel* currentStateTitle_ = nullptr;
  QLabel* newExecutionTitle_ = nullptr;
  QLabel* toolsTitle_ = nullptr;
  QLabel* thermalTitle_ = nullptr;
  QLabel* thermalHint_ = nullptr;
  QLabel* thermalWarningName_ = nullptr;
  QLabel* thermalCriticalName_ = nullptr;
  QLabel* detailsTitle_ = nullptr;
  QLabel* statusBadge_ = nullptr;
  QFrame* thermalAlertBanner_ = nullptr;
  QLabel* thermalAlertTitle_ = nullptr;
  QLabel* thermalAlertMessage_ = nullptr;
  QLabel* summary_ = nullptr;
  QLabel* puzzleName_ = nullptr;
  QLabel* modeName_ = nullptr;
  QLabel* deviceName_ = nullptr;
  QLabel* openclDeviceName_ = nullptr;
  QLabel* cpuThreadsName_ = nullptr;
  QWidget* slotsHost_ = nullptr;
  QGridLayout* slotsLayout_ = nullptr;
  QSpinBox* puzzle_ = nullptr;
  QComboBox* kangarooPuzzle_ = nullptr;
  QComboBox* mode_ = nullptr;
  QComboBox* language_ = nullptr;
  QComboBox* theme_ = nullptr;
  QSpinBox* device_ = nullptr;
  QSpinBox* openclDevice_ = nullptr;
  QSpinBox* cpuThreads_ = nullptr;
  QCheckBox* rusticlRadeonsi_ = nullptr;
  QCheckBox* autoStart_ = nullptr;
  QCheckBox* thermalEnabled_ = nullptr;
  QCheckBox* thermalStopOnCritical_ = nullptr;
  QDoubleSpinBox* thermalWarning_ = nullptr;
  QDoubleSpinBox* thermalCritical_ = nullptr;
  QPushButton* saveThermal_ = nullptr;
  QPushButton* start_ = nullptr;
  QPushButton* safeStop_ = nullptr;
  QPushButton* stop_ = nullptr;
  QPushButton* pauseKangaroo_ = nullptr;
  bool kangarooPaused_ = false;
  QPushButton* refresh_ = nullptr;
  QPushButton* benchmark_ = nullptr;
  VanityPanel* vanity_ = nullptr;
  QPushButton* resumeVanity_ = nullptr;
  bool vanitySelected() const;
  bool vanityBusy() const;
  QPushButton* selfTest_ = nullptr;
  QPushButton* doctor_ = nullptr;
  QPushButton* updates_ = nullptr;
  QPushButton* audit_ = nullptr;
  QPushButton* installKangaroo_ = nullptr;
  QPushButton* copyDiagnostic_ = nullptr;
  QPlainTextEdit* output_ = nullptr;
  QPlainTextEdit* statusOutput_ = nullptr;
  QPlainTextEdit* runtimeLogOutput_ = nullptr;
  QPlainTextEdit* thermalHistoryOutput_ = nullptr;
  QPushButton* clearThermalHistory_ = nullptr;
  QTabWidget* detailsTabs_ = nullptr;
  QProcess* statusProcess_ = nullptr;
  QProcess* commandProcess_ = nullptr;
  QTimer* refreshTimer_ = nullptr;
  QTimer* statusTimeout_ = nullptr;
  bool benchmarkRunning_ = false;
  bool benchmarkCancelRequested_ = false;
  QStringDecoder benchmarkDecoder_{QStringDecoder::Utf8};
  bool active_ = false;
  bool vanityPaused_ = false;
  bool identityUnavailable_ = false;
  bool statusAvailable_ = false;
  bool statusTimedOut_ = false;
  bool statusProcessError_ = false;
  QString statusIssueKey_ = QStringLiteral("consulting");
  bool solutionFound_ = false;
  bool kangarooActive_ = false;
  bool launchPending_ = false;
  quint64 launchGeneration_ = 0;
  quint64 statusRequestGeneration_ = 0;
  bool cliAvailable_ = true;
  QString lastSolutionNoticeId_;
  ThermalAlertTracker thermalAlertTracker_;
  ThermalHistoryStore thermalHistory_;
  UiLanguage currentLanguage_ = UiLanguage::English;
  UiTheme currentTheme_ = UiTheme::Light;
};

} // namespace openpuzzle::ui
