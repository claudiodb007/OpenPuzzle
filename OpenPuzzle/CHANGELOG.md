# Changelog

## 1.0.65 — Desktop maintenance

- Show available space on the data volume in the Linux and Windows status bar.
  Warn at 2 GiB or less and show an explicit message if the reading fails.
- Compress eligible logs from previous boots and keep the three newest archives.
  See [storage and privacy](docs/DESKTOP_UI.md#storage-and-privacy) for the limits.
- Add a multi-size Windows icon to the application, Start menu shortcut,
  installer, uninstaller and installed apps list.
- Keep Windows uninstall available when an installed file is locked, so the
  user can close the application and retry.
- The complete Linux and Windows desktop applications built successfully.
  The isolated desktop storage, icon and uninstall tests passed on native
  Windows. Further visual checks on other Windows systems remain useful.

## 1.0.64 — Windows Vanity range sizing

- Windows Vanity now requests 60-minute ranges by default and sizes subsequent requests using the measured speed of the same session.
- The bundled CUDA engine supports larger ranges and validates completed batches when recovering a checkpoint.

## 1.0.63 — Copy a support diagnostic

- Add **Copy diagnostics** to the desktop Messages tab on Linux and Windows.
- Include GPU models and driver versions, execution status and recent error codes.
- Keep raw logs, local paths, credentials and private key material out of the report.

## 1.0.62 — Vanity recovery on Windows

- Resume the same range while the coordinator accepts its lease.
- Archive the local checkpoint and request a new range when the coordinator
  confirms the old assignment has expired or is missing.

## 1.0.61 — Vanity CUDA on Windows

- Include the Vanity CUDA engine in the Windows installer and portable ZIP.
- Request and complete Puzzle 71 ranges with progress, heartbeats and GPU telemetry.
- Finish the current range with Safe Stop or resume an interrupted range while its lease is valid.

## 1.0.60 — Shared desktop and Windows GPU support

- Improve the visibility of buttons, checkboxes and field arrows in both themes.
- Use the shared Qt desktop on Windows with BitCrack CUDA/OpenCL and KeyHunt CPU.
- Show Windows GPU telemetry and hardware controls where the driver supports them.

## 1.0.59 — Vanity recovery on Linux

- Show the recorded stop reason, time and local checkpoint verification in status.
- Recover verified Vanity slots from the desktop with an assignment check at launch.
- Preserve retired Vanity state and request a new lease with `--recover-expired`.
- Recover checkpoints after a native startup interruption with zero coverage.
- Archive the previous progress log before resuming to prevent decreasing uploads.

## 1.0.58 — Offline Kangaroo checkpoint conversion

- Convert legacy PSCKangaroo checkpoints into compact copies that preserve
  table entries and bucket state.
- Include the converter in the pinned Linux engine installer.
- Show confirmed solutions in the Linux desktop status badge.

## 1.0.57 — Kangaroo pause and resume in Linux controls

- Save a checkpoint cooperatively before confirming an explicit pause.
- Preserve the assignment locally and validate its lease on Resume.
- Block replacement claims after a refused paused resume or pending cancellation.
- Retain ordinary Stop cancellation and the existing native checkpoint format.

## 1.0.56 — Compact PSCKangaroo checkpoints on Linux

- Write compact checkpoints with block and metadata checksums.
- Resume legacy and compact files and reject failed explicit loads.
- Validate the pinned installer patch and preserve the last successful save on I/O failure.

## 1.0.55 — Sparse external Kangaroo checkpoints on Linux

- Preserve the native checkpoint format while skipping zero-only table runs.
- Pin and verify the second source patch in the existing external installer.
- Test byte identity, legacy resume and checkpoint preservation on I/O failures.
- Keep installed external engines unchanged until an explicit local rebuild.

## 1.0.54 — Complete Vanity benchmark grid coverage

- Test all seven supported grids, 64 through 4096, before validating the winner.
- Verify native launch coverage and selection through the synthetic CLI test.
- Preserve existing measured profiles, the 1.0.53 engine and common controls.

## 1.0.53 — Release CPU while Vanity waits for CUDA

- Request and verify blocking synchronization, preserving other context flags.
- Package the exact candidate tested on five RTX 3080 cards simultaneously.
- Preserve kernels, profiles, range sizing, multi-GPU slots and common controls.

## 1.0.52 — Correct native Vanity benchmark ownership

- Exec the benchmark engine directly under the client, preserving owner checks.
- Show bounded native diagnostics and strengthen the synthetic owner regression.
- Preserve the tested 1.0.51 engine, profiles, range sizing and normal controls.

## 1.0.51 — Vanity CUDA architecture compatibility

- Package Maxwell/Pascal/Volta/Turing/Ampere/Ada/Hopper device targets and PTX.
- Preserve legacy CPU hash aliasing semantics and verify address checksums.
- Retain ordinary profiles, range sizing, multi-GPU controls and cancellation.
- Preserve real known-address evidence from one RTX 4070 SUPER and five RTX 3080.

## 1.0.48 — Automatic desktop GPU benchmarks

- Run automatic CUDA/OpenCL tuning from the Linux desktop after confirmation,
  with live output, cooperative cancellation and preservation of prior profiles.
- Create and reopen the first measured profile from the Windows panel; choose
  GPU parameters automatically using the shared candidate and stability rules.
- Preserve the 1.0.47 GPU controls, helper permissions and packaging.
- Require 178 Linux and 24 portable suites for this versioned candidate. Windows
  43-suite preview and manual Windows 10/11 results are recorded separately.

## 1.0.47 — GPU power and fan controls on the desktop

- Add a physical-GPU control card to the Linux desktop, with NVIDIA NVML and
  AMD amdgpu power limits, driver automatic fans and fixed manual fan targets.
- Verify vendor, PCI address and NVIDIA UUID before each explicit change;
  validate supported ranges, read back settings and report rollback failures.
- Package a dedicated root-owned helper and restricted polkit action. Each Apply
  requests authentication; opening the panel does not change driver settings.
- Make Qt confirmation backgrounds opaque and buttons readable in both themes.
- Include the native Windows development panel, four shared languages,
  mandatory coordinator, benchmark, Safe Stop, buffered scrolling, live search
  speed and NVIDIA controls in the source. Windows remains experimental; this
  release distributes Linux packages only.
- Validate 176 Linux suites, package contents and permissions, plus manual
  NVIDIA/AMD Linux controls and NVIDIA Windows controls. Re-run the complete
  Linux suite on the versioned release source before generating release assets.

## 1.0.46 — Validate integer options before changing client controls

- Share complete decimal integer parsing across CLI controls. Reject missing or
  empty values, fractional numbers, trailing text, overflow and duplicate aliases.
- Use defaults only when an option is absent; retain signed decimal input and
  leading zeroes when the complete value is within the supported integer range.
- Reject invalid GPU, benchmark and job options before updating configuration,
  applying Rusticl selectors or initializing device and database contexts.
- Validate run options before runtime acquisition, preserved execution recovery,
  assignment requests and multi-GPU or concurrent supervisor startup.
- Keep existing command-specific bounds for positive puzzle and launch settings,
  non-negative device indices and supported assignment duration.
- Group the corrections in one commit and validate all 154 native client tests,
  adding CliIntegerTests and CliArgumentIntegrityTests with isolated control fixtures.

## 1.0.45 — Preserve configuration during control updates

- Preserve existing empty, malformed or unreadable configuration files when
  thermal controls, GPU selection or benchmark selector updates cannot load them.
- Distinguish a missing configuration from a failed read, require a JSON object,
  retain compatible flat/nested layouts and established typed-field defaults.
- Reject non-regular files and final-path symlinks without blocking on FIFOs or
  changing permissions on symlink targets; protect the opened regular descriptor.
- Keep supported engine, backend, executable, thermal and Rusticl settings when
  changing the GPU device, using the existing atomic configuration writer.
- Share strict saved-device parsing and report GPU selection failure through the
  CLI instead of printing success when the configuration cannot be saved.
- Validate benchmark parameters before changing the Rusticl environment or file;
  damaged configuration stops benchmark initialization with OP-BENCH-010.
- Validate grouped corrections in one commit with all 152 native client tests
  passing, adding ConfigurationReadFailureTests and ConfigurationUpdateFailureTests
  and extending desktop thermal-save regression coverage.

## 1.0.44 — Preserve a stable local client identity

- Serialize identity reading and first creation across cooperating client processes;
  concurrent first callers receive the same complete UUID under a persistent lock.
- Reject malformed identities and extra records instead of registering a partial
  first line; retain existing valid UUIDs, including their case and LF/CRLF layout.
- Preserve empty, unreadable or non-regular identity files rather than silently
  replacing them with a new UUID; only an absent file permits first creation.
- Generate UUID text with the classic locale so regional digit grouping cannot
  change its format or anonymous client identity.
- Publish a new private identity atomically; failed writes leave no partial UUID
  and can be retried after storage recovers. Reject identity and lock symlinks.
- Validate five reproduced defects in one correction commit with all 150 native
  client tests passing, adding ClientIdentityIntegrityTests for concurrency,
  write failures, invalid data, legacy line endings and locale-independent UUIDs.

## 1.0.43 — Preserve local files and numeric recovery

- Parse complete configuration JSON before applying settings; reject incomplete
  documents and numeric prefixes with trailing text instead of partially loading them.
- Serialize JSON and client-state numbers independently of regional formatting;
  retain finite double precision with the shortest round-trip decimal representation.
- Publish private configuration, execution metadata and client-state files atomically;
  failed writes, flushes or renames preserve the previous file and clean up only
  the temporary file created by that operation.
- Preserve carriage returns alongside newlines and literal backslashes in saved
  client-state commands, paths and GPU names.
- Treat negative, signed, overflowing or partially numeric process start identities
  as unavailable without discarding the occupied assignment or legacy defaults.
- Recover execution status and booleans from JSON fields independently of whitespace
  and field order; unrelated text cannot override a stored false value.
- Validate six reproduced defects in one correction commit with all 149 native
  client tests passing; add three regression suites and expand execution recovery tests.

## 1.0.42 — Preserve desktop controls and persisted client data

- Recheck Kangaroo installation availability after confirmation; a status change
  to running, uncertain identity or unavailable status blocks installation.
- Recheck Stop availability after confirmation; a newly idle client receives no
  stale Stop command, while existing retries for occupied slots remain supported.
- Preserve thermal history when any stored entry is malformed, including an
  invalid entry after valid records; block appending until an explicit clear.
- Decode configuration string fields correctly, preserving quoted paths,
  backslashes, control characters and escaped Unicode in current and legacy layouts.
- Escape execution metadata as JSON and decode recovered command strings without
  losing quotes, backslashes or control characters.
- Validate five reproduced defects together in one correction commit with all
  146 native client tests passing; add three regression suites and extend history tests.

## 1.0.41 — Keep pending desktop launches across older status replies

- Ignore status observations from queries started before a successful detached
  launch, preventing an older idle response from re-enabling Start afterward.
- Preserve the pending launch reservation across older query errors, crashes,
  empty or invalid responses, read errors and timeouts.
- Retain last confirmed status and disabled command, execution and thermal
  controls until a query started after the launch settles the reservation.
- Schedule another status query after an older query finishes; keep language
  changes and foreground command reservations independent of query completion.
- Retain established handling for fresh running, idle, unknown-identity and
  failed responses; a timeout terminates only the status subprocess.
- Pass 143 native client tests before applying the release identity, adding
  UiLaunchStatusTests for response ordering and subsequent status recovery.

## 1.0.40 — Keep desktop commands reserved across status updates

- Keep foreground desktop commands reserved until their own process finishes
  or fails to start, preventing background status replies from enabling another
  command or a new search while the first command is still in progress.
- Separate command reservation from the existing pending detached runtime launch.
- Keep command buttons, execution choices and thermal configuration disabled
  across valid status replies, query errors, timeouts and language changes.
- Continue updating visible runtime status while a foreground command is active;
  a query timeout terminates only the status subprocess.
- Release only the matching command's reservation on normal exit, nonzero exit,
  crash or failure to start; restore controls according to the confirmed state.
- Pass 142 native client tests before applying the release identity, adding
  UiCommandBusyTests for held commands, status updates, failures and recovery.

## 1.0.39 — Preserve confirmed desktop state when status queries fail

- Wait for the first valid status response before enabling new searches,
  benchmarks, self-tests, Kangaroo installation or thermal configuration.
- Show an explicit status warning after failed commands, process errors,
  empty or invalid responses and the existing ten-second query timeout.
- Reject partial idle output from failed, crashed or timed-out status commands;
  require successful exit and recognized status for every reported slot.
- Preserve last confirmed slot cards, assignment details, solution state and
  thermal readings/history while blocking new work after a failed query.
- Keep diagnostics and refresh available when the CLI can start; retain stop
  availability for previously confirmed occupied slots and Kangaroo restrictions.
- Preserve the failure reason across all four UI languages; a later valid status
  restores normal controls or the existing process-identity warning.
- Pass 141 native client tests before the release identity, adding
  UiStatusFailureTests for startup, command failures, timeouts and recovery.

## 1.0.38 — Show unavailable execution identity in the desktop interface

- Show an explicit identity warning when an engine or supervisor identity cannot
  be confirmed, instead of displaying stopped or inferring running from a PID.
- Keep affected primary, legacy and dynamic GPU slot cards visible, including
  uncertain supervisors with saved engine state and mixed worker states.
- Disable new searches, benchmarks, self-tests, Kangaroo installation and thermal
  configuration while any execution identity is unavailable.
- Keep refresh, diagnostics, update checks and auditing available; allow retries
  through CLI stop controls while retaining the Kangaroo safe-stop restriction.
- Preserve identity warnings and disabled controls across all four UI languages;
  restore the established controls when a later status confirms running or idle.
- Pass 140 native client tests before applying the release identity, extending
  UiControlTests with uncertain identities, mixed slots, language changes and
  transitions back to confirmed states.

## 1.0.37 — Preserve uncertain identity across runtime controls

- Report temporarily unavailable process identity in status instead of claiming
  that a supervisor is idle or an engine has stopped.
- Distinguish unknown identities from confirmed stale PID controls in doctor,
  including state-only engines and discovered CUDA/OpenCL worker slots.
- Check primary and concurrent workers together during safe stop; report partial
  failure while retaining successful requests for other slots.
- Make repeated safe-stop requests idempotent, preserving existing request bytes
  and retaining a new request if process identity becomes unreadable afterward.
- Block installation and safe-update preparation when a runtime or engine identity
  is uncertain, and include dynamic GPU slots in update checks.
- Pass 140 native client tests before applying the release identity, including
  unreadable boot/start identities, denied probes, dynamic slots, mixed safe-stop
  outcomes, state preservation and confirmed inactive identities.

## 1.0.36 — Preserve occupied slots during unreadable runtime identity

- Refuse a new continuous runtime when an existing slot's complete process
  identity is temporarily unreadable or the current boot ID is unavailable.
- Preserve the existing runtime marker, safe-stop request and assignment state
  instead of treating uncertain identity as evidence that a slot is free.
- Recheck identity after an exclusive-create collision, preserving a runtime
  that appears between the first inspection and the acquisition attempt.
- Keep normal acquisition after a confirmed process exit, a different boot or
  same-boot PID reuse; retain the established incomplete-legacy cleanup.
- Keep read-only running inspection limited to positively verified identities.
- Pass 139 native client tests before applying the release identity, including
  unavailable identity, probe failures, retries, slot isolation, creation
  collisions, stale cleanup and an exit during an identity read.

## 1.0.35 — Runtime control survives failed stop requests

- Preserve a complete runtime control marker when process identity is
  temporarily unreadable or a pidfd stop signal fails.
- Clean only confirmed stale process identities and incomplete legacy markers;
  failed signalling alone no longer discards control of an active runtime.
- Keep duplicate-launch protection for a readable live identity and preserve
  existing safe-stop requests when a failed stop is retried.
- Report runtime stop failures with a non-zero exit code, retaining assignment
  state instead of falling back to stopping the engine behind its supervisor.
- Continue independent stop requests for other GPU slots while reporting a
  partial failure rather than claiming that every runtime is shutting down.
- Pass 138 native client tests before applying the release identity, including
  unavailable/denied signals, retries, unreadable identity, slot isolation,
  assignment preservation and partial-stop fault injection.

## 1.0.34 — Recovery of stale execution identities

- Distinguish a running execution, a confirmed stale process identity and a
  temporarily unreadable identity instead of treating every mismatch alike.
- Recover missing processes, same-boot PID reuse and previous-boot assignments
  even while the recovering OpenPuzzle runtime owns the slot.
- Report interruptions without `exit.code` as `cancelled` with code `-3` and
  the last public progress; never treat them as completed range coverage.
- Preserve uncertain identities without uploading progress or completion,
  including when the engine outlives the main runtime.
- Retain local state on temporary API failures or permanent protocol errors;
  remove only the affected slot after accepted cancellation or explicit server
  rejection, while preserving protected results and unrelated execution slots.
- Extend the existing 137-test client suite with active-runtime cancellation,
  PID reuse, reboot, API failure, rejection and unreadable-identity regressions.

## 1.0.33 — Multi-GPU telemetry recovery and thermal-history safety

- Transfer private GPU heartbeat telemetry collection to a surviving worker
  when the current multi-GPU telemetry owner exits, without restarting a GPU
  worker or interrupting unrelated assignments.
- Keep the shared machine sensor snapshot fresh while remaining GPUs continue;
  the server API, assignment protocol and public telemetry boundary are unchanged.
- Preserve an unreadable local thermal-history file rather than replacing it
  with an empty history, and show an actionable error in the desktop interface.
- Pass all 137 automated client tests, including forked ownership transfer and
  unreadable-history handling. Validate the CUDA ownership handoff on a live
  two-GPU rig: the first worker stopped orderly, the second continued its
  assignment and private telemetry rows received fresh readings.

## 1.0.32 — Local thermal history

- Keep a local history of GPU Warning, Critical, Invalid and recovery
  transitions in the desktop interface.
- Record the local timestamp, affected runtime slot, reported temperature and
  critical-protection action without duplicating unchanged states after an
  interface restart.
- Retain only the newest 200 events in a user-readable JSON file protected by
  owner-only permissions.
- Add a translated Thermal history tab and a confirmed clear action without
  sending history data to the coordination server or public API.
- Pass all 136 automated tests, including persistence, bounded retention,
  deduplication, file permissions, localization and desktop integration.

## 1.0.31 — Desktop thermal alerts

- Show a persistent localized warning in the desktop interface when an active
  GPU enters Warning, Critical or Invalid thermal state.
- Identify every affected runtime slot and its reported temperature directly
  above the runtime dashboard.
- Announce warning, critical, invalid-sensor and recovery transitions once,
  without repeating notifications during three-second status polling.
- State whether a critical condition requested the configured orderly stop or
  remained diagnostic-only.
- Keep alerts local and read-only without changing GPU fans, clocks or power
  limits.
- Pass all 135 automated tests, including alert parsing, transition
  deduplication, recovery, localization and desktop control integration.

## 1.0.30 — Desktop thermal safety controls

- Add desktop controls for enabling or disabling the persisted GPU thermal
  policy and editing its warning and critical temperature thresholds.
- Let operators choose diagnostic-only monitoring or the existing orderly stop
  at the critical threshold directly from the Qt interface.
- Lock thermal settings while an execution is active and clearly state that
  saved changes apply to the next GPU execution.
- Parse persisted decimal thresholds independently of the desktop locale so
  values such as `73.5` remain exact on Portuguese systems.
- Add the thermal state of every active GPU to `openpuzzle status` without
  changing the existing status or telemetry fields.
- Display a localized, colour-coded Normal, Warning, Critical, Invalid,
  Disabled or Unavailable badge inside the matching desktop GPU card.
- Preserve read-only telemetry, disabled-by-default policy, startup protection,
  orderly runtime shutdown and private dashboard boundaries.
- Pass all 134 automated tests, including settings persistence, locale-safe
  round trips, per-GPU state selection, UI presentation and shutdown stability.

## 1.0.29 — Private per-GPU dashboard telemetry

- Add optional physical GPU telemetry snapshots to authenticated client
  heartbeats while preserving the existing assignment and progress protocol.
- Report NVIDIA and AMD temperature, power draw and configured power limit
  without changing clocks, fans or device power settings.
- Keep exactly one supervisor responsible for telemetry collection during
  concurrent and multi-GPU execution.
- Store readings in the private coordination database and display them only in
  the authenticated Admin Nodes dashboard.
- Place temperature and power directly beside the speed of the matching active
  GPU assignment, including dynamic `cuda-N` and legacy `primary` slots.
- Show the same safely matched temperature and power values inside each active
  GPU card in the Qt desktop interface.
- Stop and reap in-flight CLI control processes when the desktop interface
  closes, including an active status refresh.
- Refuse ambiguous physical-device associations instead of showing a reading
  beside the wrong OpenCL or generic GPU slot.
- Keep the public website and public network-status API free of temperatures,
  power values and physical GPU identifiers.
- Retain compatibility with clients up to 1.0.28, which omit the optional
  telemetry heartbeat field.
- Pass all 133 automated client tests, including heartbeat serialization,
  physical-device deduplication, runtime-status selection, desktop presentation,
  supervisor ownership and privacy contracts.

## 1.0.28 — GPU telemetry and thermal safety

- Add read-only NVIDIA and AMD GPU temperature, power draw and power-limit
  telemetry to `openpuzzle doctor`.
- Add a disabled-by-default local thermal policy with configurable warning and
  critical thresholds.
- Add `openpuzzle thermal` commands for querying, enabling, configuring and
  disabling the policy without changing GPU clocks, fans or power limits.
- Monitor active GPU executions every 30 seconds with transition warnings,
  five-minute reminders and recovery reporting.
- Add opt-in `--stop-on-critical` protection using the existing orderly stop,
  progress synchronization and assignment cancellation lifecycle.
- Block new assignments when a selected GPU is already critical and thermal
  protection is enabled.
- Scope CUDA observation to selected devices and resolve OpenCL physical
  sensors conservatively on mixed-vendor systems.
- Add a two-degree recovery margin and retain hot state through temporary
  sensor unavailability to prevent misleading message oscillation.
- Preserve existing execution behaviour and avoid all runtime telemetry calls
  while the policy remains disabled.
- Pass all 131 automated tests, including telemetry parsing, policy,
  configuration, runtime ownership, scope, output, startup and hysteresis
  contracts.

## 1.0.27 — Unlimited multi-CUDA supervisors

- Add `--devices all` to start one independent BitCrack supervisor for every
  detected CUDA GPU, without a fixed client-side GPU limit.
- Add comma-separated explicit selection such as `--devices 0,2,5` with
  duplicate, missing and invalid-device rejection before claiming work.
- Give every selected GPU its own `cuda-N` runtime slot, assignment,
  workspace, state file, PID file and lifecycle.
- Discover dynamic CUDA slots automatically in `status`, `stop` and
  `safestop`.
- Keep workers independent when one assignment finishes or one GPU fails, and
  stop the remaining workers if a possible solution is found.
- Prevent single-runtime and legacy concurrent modes from overlapping an
  active multi-CUDA execution.
- Retain exclusive single-device execution for Pollard Kangaroo and limit the
  new multi-CUDA mode to BitCrack linear puzzles.
- Preserve the existing server coordination protocol, client identity,
  release pipeline, desktop interface and updater contract.
- Pass all 121 automated tests, including CUDA selection, dynamic-slot and
  independent-worker argument contracts.

## 1.0.26 — Reproducible Linux release contract

- Generate the SHA-prefixed portable Debian package required by the updater
  directly from the normal release package.
- Generate identical versioned, stable updater and conventional SHA-256
  manifests as part of the release build.
- Add one command for the complete Linux configure, build, desktop UI, test,
  CPack, manifest and validation pipeline.
- Refuse release builds from a dirty Git worktree.
- Create the source archive directly from the exact release commit.
- Record branch, commit, commit date, tracked file count, automated test count
  and the CUDA, OpenCL and KeyHunt engine hashes in the release manifest.
- Validate all required release artefacts and their updater contract before
  publication.
- Exclude generated CTest runtime state from committed source archives.
- Retain the OpenPuzzle 1.0.25 client, engine and coordination protocol
  behavior while strengthening release production and verification.
- Pass all 117 automated tests, including the release identity contract.

## 1.0.20 — Puzzle-aware routing and resilient solution alerts

  * Added metadata-driven routing for linear and Pollard Kangaroo workloads.
  * Added verified metadata for puzzles 140, 145, 150, 155 and 160 while preserving Puzzle 71's linear path.
  * Added exact power-of-two Kangaroo claim and assignment validation.
  * Added an external, opt-in PSCKangaroo installer and CUDA execution adapter; the executable is not bundled.
  * Added Kangaroo command, progress and protected result-file contracts.
  * Added metadata-only possible-solution reporting that never transmits private-key material.
  * Added automatic 30-second retry after temporary solution-report network failures.
  * Preserved assignment fairness, Rusticl selection and process-identity protections.
  * Passed all 98 automated client tests plus the targeted retry test.


## 1.0.18 — Full Linux process identity

- Bind persisted Linux execution identity to boot ID, PID and process
  start time from `/proc/<pid>/stat`.
- Reject legacy or incomplete process identities as proof of a live
  execution.
- Persist `process.start_time` in execution workspaces.
- Harden execution sync, heartbeat, monitoring and recovery against
  same-boot PID reuse.
- Revalidate process identity throughout stop and escalation paths.
- Extend runtime markers with process start time.
- Use pidfd signalling for runtime SIGTERM delivery after identity
  validation.
- Harden update active-execution detection against same-boot PID reuse.
- Add regression coverage for legacy 1.0.17 markers, same-boot PID reuse
  and pidfd signalling.
- 89 automated tests passing.

## 1.0.17 — Boot-bound process identity

- Bind persisted client execution state to the current Linux `boot_id` in
  addition to the numeric PID.
- Treat state written by OpenPuzzle 1.0.16 or earlier without `boot_id` as
  untrusted for process-liveness decisions.
- Bind runtime-control markers to system boot identity so stale PID files
  cannot stop or block unrelated reused processes after a reboot.
- Bind background engine-supervisor workspaces to `process.boot_id` before
  they are trusted for monitoring or signalling.
- Validate boot identity in recovery, stop, update-safety and client-heartbeat
  paths before accepting a persisted PID as active.
- Preserve direct signalling only for child processes created by the current
  process and therefore not recovered from persistent state.
- Added regression coverage for reused live PIDs, mismatched boot identities
  and legacy PID-only state while retaining all 88 automated tests.

## 1.0.16 — Resilient execution recovery

- Detect executions interrupted by reboot, power loss or abrupt shutdown when
  the stored process is gone and `exit.code` was never written.
- Report interrupted assignments as `cancelled` with internal exit code `-3`.
- Preserve the latest available progress when reporting interrupted work.
- Keep local assignment state when synchronization temporarily fails.
- Remove recovered state only after accepted completion reporting or explicit
  assignment rejection.
- Recover CUDA and OpenCL runtime slots independently without cross-slot state
  removal.
- Added HTTP and dual-slot recovery regression coverage while retaining all 88
  automated tests.

## 1.0.15 — Safe concurrent CUDA and OpenCL GPUs

- Added concurrent CUDA and OpenCL execution from one `openpuzzle run` command.
- Added strict local validation of both GPU selections before any server assignment is requested.
- Reject invalid device indexes with actionable `OP-GPU-001` diagnostics.
- Reject CUDA and OpenCL selections that resolve to the same physical GPU.
- Apply the requested Rusticl driver selection before OpenCL device discovery.
- Keep independent runtime slots, assignments, workspaces and completion reporting for both GPUs.
- Preserve equal assignment access; hardware performance remains limited to range sizing.
- Added focused negative-path coverage and retained all 88 automated tests.

## 1.0.14 — Adaptive GPU calibration

- Added conservative post-assignment calibration for automatically managed CUDA and OpenCL profiles.
- Ignore warm-up readings, require sustained samples and use their median to resist transient spikes.
- Apply a 0.97 planning factor, blend 25% live data with 75% previous history and limit each adjustment to 15%.
- Preserve the selected blocks, threads and points; calibration changes only the speed used to size future work.
- Update only the exact GPU, backend and engine profile after confirmed successful completion.
- Skip CPU runs, manual GPU launches, failures, cancellations and legacy runtime states safely.
- Keep assignment access and scheduling priority equal for every client; performance is used only for range sizing.
- Added focused calibration, profile-update, state-storage and completion regression coverage.

## 1.0.13 — Actionable diagnostics

- Expanded `openpuzzle doctor` into a complete local readiness report.
- Added configuration, private local storage, bundled engine, hardware, backend, profile and runtime-state checks.
- Added a safe coordination-server probe using `HEAD` only; no assignment is requested.
- Added offline diagnostics through `openpuzzle doctor --offline`.
- Report selected and optional GPU profiles separately to avoid false warnings.
- Added stable codes `OP-DOCTOR-001` through `OP-DOCTOR-006` with recovery guidance.
- Extended CLI regression coverage for offline diagnostics and result fields.

## 1.0.12 — Safe automatic updates

- Added `openpuzzle update --safe` for updates while work is active.
- Finish the current range normally and block new assignments before installing.
- Wait for complete runtime shutdown to avoid confusing the old and new client.
- Verify the installed version and resume OpenPuzzle automatically.
- Attempt to resume work after installation or validation failures and provide
  actionable `OP-UPDATE-005`, `OP-UPDATE-006` and `OP-UPDATE-007` errors.
- Preserved the existing `--check`, `--download-only` and guarded default modes.

## 1.0.11 — Clear one-command onboarding

- Kept `openpuzzle run` as the only command required after installation.
- Added explicit first-use stages for hardware readiness, GPU profile creation,
  safe benchmarking and permission to contact the coordination server.
- Confirmed that assignments are not requested when automatic benchmarking
  fails and retained exact recovery commands with stable error codes.
- Added regression coverage for successful and failed onboarding output.
- Preserved automatic profile reuse without repeating onboarding on later runs.

## 1.0.10 — Simpler benchmark, recovery, errors and updates

- Expanded the automatic GPU benchmark matrix across more block and point
  values, with bounded CUDA-only 512-thread candidates.
- Preserved the VRAM safety cap and portable OpenCL thread matrix.
- Added an explicit private-key-found banner, protected wallet export and a
  visible key-found notice without private-key material.
- Added stable actionable error codes to first-use, benchmark, engine,
  configuration and doctor failures.
- Added `openpuzzle update`, `--check` and `--download-only`.
- Added HTTPS manifest retrieval, strict release filename parsing, SHA-256
  verification and Debian package metadata validation.
- Prevented installation while any assignment state or runtime marker is
  active; OpenPuzzle never stops active work automatically.
- Added regression and integration coverage for the new workflows.

## 1.0.2 — CPU assignment sizing and portability

- Changed automatic CPU assignments to target 60 minutes, matching CUDA
  and OpenCL.
- Preserved `--duration-minutes` as an explicit duration override.
- Added the selected backend to assignment requests.
- Added backend-aware CPU sizing for CPU-only clients using the primary
  execution slot.
- Used observed client speed only to size work, without changing
  scheduling priority or assignment fairness.
- Added compatibility with older clients that identify CPU execution
  through the dedicated CPU slot.
- Pinned the bundled KeyHunt executable to a portable
  `x86-64-baseline` build without AVX-512 instructions.
- Added an exact HTTP integration regression test for CPU backend
  assignment requests.
- Validated the release package with all 82 tests passing.
- Verified continuous three-thread CPU execution beyond the previous
  five-minute visibility window.

## 1.0.1 — Installation diagnostics

- Added the local `openpuzzle doctor` command.
- Added validation of the bundled CUDA, OpenCL and CPU engines.
- Added separate CUDA and OpenCL device detection.
- Added logical CPU count and usable-backend reporting.
- Added configuration-path diagnostics without requiring registration.
- Added help output and CLI regression coverage for `doctor`.
- Preserved the 1.0 runtime and engine protocol compatibility.

## 1.0.0 — Continuous client

- Added continuous assignment execution.
- Added automatic client registration, heartbeat and progress synchronization.
- Added assignment completion, failure and cancellation reporting.
- Added recovery of active and finished local executions.
- Added `run`, `status`, `stop`, `--once`, `--help` and `--version` workflows.
- Added protected local WIF export without displaying or uploading private keys.
- Added metadata-only solution notification.
- Added protected local runtime and assignment storage.
- Added BitCrack execution monitoring and progress parsing.
- Added Release-build test coverage for the public client.
- Prepared a client-only source and binary distribution.
- Added a safe, repeatable and stability-aware GPU benchmark.
- Added automatic first-use benchmarking before any server work request.

## 0.10-dev — Foundation/Core

- Added persistent execution model.
- Added `executions` table.
- Added `statistics` table.
- Added richer `ranges` lifecycle.
- Added `list-ranges`.
- Added `complete-job` for manually completing job/range.
- Added `stats` command.

## 0.10.1-dev

- Fixed Boost.Multiprecision expression-template compile error in RangeAllocator.


## 0.11-dev — Execution Engine foundation

- Added `execution_progress` table.
- Added `audit_log` table.
- Added `dashboard` command.
- Added simulated progress checkpoint support for dry-run tests.
- Added audit events for dry-runs and executions.
- Added documentation for the Execution Engine.

## 0.11.1-dev

- Fixed command dispatcher: `dashboard` and `audit` are now registered.
- Updated CLI banner to 0.11.1-dev.

## 0.11.2-dev

- Fixed linker error by adding concrete dashboard/audit implementations.


## 0.13-dev — BitCrack Output Parser

- Added `BitCrackOutputParser`.
- Added `parse-bitcrack-line` command.
- Parser detects speed, start key, end key, count step, found, error and finished lines.
- Added `docs/BITCRACK_PARSER.md`.


## 0.15-dev — ExecutionManager

- Added `ExecutionManager`.
- Added `execution-test` command.
- Added `docs/EXECUTION_MANAGER.md`.
- ExecutionManager runs commands through ProcessRunner and parses BitCrack-style output.


## 0.16-dev — ExecutionSession

- Added `ExecutionSession` model.
- Added `session-test` command.
- Added `docs/EXECUTION_SESSION.md`.
- Prepared the execution lifecycle model for recovery and replay.


## 0.17-dev — EventBus

- Added `EventBus`.
- Added basic execution-related events.
- Added `event-test` command.
- Added `docs/EVENT_BUS.md`.
