# Mac startup crash

Packaged Development builds sometimes crash about a quarter of a second after launch, before any log line, menu or gameplay. Three such crashes were recorded on 2026-12-13 ([rescue](rescue.md#sources-and-recovery), [sump](sump.md)). A bounded launch matrix reproduced a fourth with the same stack. All four are a deliberate engine assertion in Unreal's low-level memory tracker (LLM), not heap corruption. The likely trigger is a race between the main thread and the game thread while LLM switches itself off at startup. This note records the evidence, the open questions and what a fix must show. No launcher, gameplay or engine code changed.

## Environment

UE 5.8.2 Development packages on macOS 27.0 with Apple silicon. The crash reports, launch logs and scripts used here stay outside the repository.

## The three reported crashes

All three reports carry the same signature:

- **Exception:** `EXC_BAD_ACCESS` (`SIGSEGV`), a byte write to address `0x3`. That is the deliberate write in `FGenericPlatformMisc::RaiseException`, so this is an assertion that fired.
- **Timing:** 0.20 to 0.26 s from process launch to crash capture.
- **Faulting thread:** the main thread (`com.apple.main-thread`), with these frames from the top:

```
FGenericPlatformMisc::RaiseException
UE::LLMPrivate::FLLMTracker::PopTag
FLLMScope::DestructInTheOpen
FMallocBinned3::PushNewPoolToFront
FMallocBinned3::Malloc
FMallocPoisonProxy::Malloc
operator new
LaunchServices asString / copyApplicationInformationDictionaryGivenASNUsingLocalCache / _LSCopyApplicationInformation
AppKit -[NSRunningApplication activationPolicy]
AppKit -[NSApplication _switchToSpaceIfNeeded]
AppKit -[NSApplication _handleAEOpenEvent:]
... AppleEvent dispatch ...
AppKit -[NSApplication run]
tchar_main / main
```

- **GameThread:** at the same moment it is in `FEngineLoop::PreInitPreStartupScreen` → `FLLMGlobals::ProcessCommandLineInner` → `FLLMGlobals::Clear` → `FLLMTracker::Clear`, freeing LLM tables.

| Report | Executable | Launch | Context |
| --- | --- | --- | --- |
| 1 | not retained | direct: parent not launchd; `time` recorded the same signal in the same second | another package was being built |
| 2 | retained, first launch after staging | direct: parent not launchd; its first test log is empty | about 30 s after its own package was staged |
| 3 | retained (`a4d8391c…`) | direct: parent not launchd | seconds after another package finished staging |

## What the engine source shows

The UE 5.8.2 source shows steps 1, 2 and 4. Step 3 is the proposed link between them and is not confirmed. Source references are in `Engine/Source/Runtime/Core`.

1. With the default `LLM_COMMANDLINE_ENABLES_FUNCTIONALITY 1` (`Private/HAL/LLM/LLMPrivateDefines.h`), LLM starts on and stays on only when the command line contains `-LLM`. Development builds compile it in (`LLM_ENABLED_IN_CONFIG`). Every normal launch therefore takes the disable path.
2. On that path, `ProcessCommandLineInner` sets `EnabledState = Disabled` under `EnableStateLock` and then calls `Clear()` (`Private/HAL/LLM/LLM.cpp`). `FLLMTracker::Clear` deletes every thread's state and empties the thread-id map. `FLLMGlobals::Clear` then deletes the trackers. The lock guards only the enabled flag. It does not cover an `FLLMScope` that is already open on another thread.
3. `FMallocBinned3::PushNewPoolToFront` opens an LLM scope, and its destructor calls `PopTag`. Two assertions can fire under the `PopTag` frame. `FLLMTracker::PopTag` checks that the thread has state, and `FLLMThreadState::PopTag`, which may be inlined, checks that its tag stack is not empty. The reports do not show which fired, or which state the main thread saw. `GetState()` reads thread-local storage before the thread-id map that `Clear()` empties. The hypothesis is that the scope opened before the disable and `Clear()` invalidated its state before the pop. The stacks show only that the two happened at the same time.
4. On Mac the engine runs on `GameThread` while the main thread services AppKit. The first `NSApplication run` handles the open-application AppleEvent, and LaunchServices allocates through the engine's allocator during that window.

## Launch matrix

### Procedure

A disposable shell script ran each attempt as follows. Every launch carries a unique tag argument such as `-r4app`, which the engine ignores.

1. Wait while any `UnrealEditor`, `RunUAT`, `Build.sh`, `UnrealBuildTool` or `ShaderCompileWorker` process runs. Record the one-minute load average and list the existing `Undercast-*.ips` reports in `~/Library/Logs/DiagnosticReports`.
2. Launch:
   - direct: `Undercast.app/Contents/MacOS/Undercast <args> -UserDir=<scratch> -<tag> > <log> 2>&1 &`, keeping the shell's PID;
   - app: `open -n -g --stdout <log> --stderr <log> Undercast.app --args <args> -UserDir=<scratch> -<tag> &`, then poll `pgrep -f "MacOS/Undercast .*-<tag>$"` every 0.1 s for up to 5 s to find the PID. A launch that never yields a PID is recorded as an early exit, and the step 5 report check still runs. The log must be on the internal disk: `open` fails with error -10810 when `--stdout` points at an external volume.
3. Poll every 0.1 s for up to 60 s. Stop at `Engine is initialized` in the log (success) or when the PID exits.
4. Fix the outcome first. Then, if the PID is still alive and its command line still contains the tag, send SIGTERM, wait up to 10 s, and SIGKILL only that tagged PID.
5. For any outcome other than success, poll for up to 20 s for a new `Undercast-*.ips` not in the step 1 list. Reports land 5 to 7 s after a crash. The script took any such new report as the attempt's crash. It did not check the report's `pid` or `procLaunch`, nor look for other `Undercast` processes. A repeat run should attribute a report only when its `pid` matches the attempt's PID or, if the PID was never found, when its `procLaunch` falls within 0.5 s of the launch time. A missing report with exit status 139 counts as a crash without a report. Otherwise the attempt is a timeout or early exit.
6. Write one row: pair, mode, start time, outcome, seconds, exit status, load and report name. Pause 2 s.

### Run

The matrix used one fixed existing Development package: the retained executable from report 3. It is unmarked, so its exact Git revision is unknown.

- **Build identity:** executable UUID `a4d8391c-33ba-30a2-86d3-28211f0a3e31`, bundle version `56702186.0.4`.
- **Arguments:** `-windowed -ResX=960 -ResY=540 -NoSound -NoSplash -unattended -stdout`, plus a separate user directory and a unique run tag.
- **Modes:** each pair ran one launch of each mode, alternating which came first:
  - direct runs `Contents/MacOS/Undercast` from a shell;
  - app runs `open -n -g` through LaunchServices.
- **Outcomes:**
  - **success:** the log reaches `Engine is initialized` within 60 s, and the harness then stops that process with SIGTERM;
  - **crash:** a new crash report appears for the process;
  - **timeout:** neither happens within 60 s.
- **Conditions:** no packaging, editor or build process was running, and the harness waited for any to finish. One-minute load average was 1.9 to 5.8. The harness stopped only processes carrying its own run tag. No settings changed and no existing game session was touched.
- **Harness check:** a stand-in executable that segfaults after launch was recorded as a crash with a report in both modes before the real run.

| Mode | Attempts | Successes | Crashes | Timeouts | Mean time to initialized |
| --- | ---: | ---: | ---: | ---: | ---: |
| direct | 30 | 30 | 0 | 0 | 1.38 s |
| app | 30 | 29 | 1 | 0 | 1.41 s |
| total | 60 | 59 | 1 | 0 | |

The crash was the fourth pair's app launch, 0.24 s after launch. Checked by hand afterwards, its report's launch time matched the attempt's start within 0.02 s, its executable UUID matched the fixed package and its parent was launchd, as `open` launches are. Its stack and `GameThread` state match the three reports frame for frame. It happened on a warm package with no build running and load near 2.

## Disable-path experiment

This run tested whether the LLM disable path causes the crash, on 2026-12-14. It used the same fixed package as the launch matrix (executable UUID `a4d8391c-33ba-30a2-86d3-28211f0a3e31`, bundle version `56702186.0.4`) and the same arguments. Two arms ran in one session:

- **baseline:** the arguments as above;
- **`-LLM`:** the same arguments with `-LLM` added. LLM then stays on and `ProcessCommandLineInner` never calls `Clear()`.

### Procedure

A disposable script ran 150 blocks. Each block launched all four combinations of arm and mode once, in an order shuffled with a fixed seed. That gave 300 launches per arm and 150 per arm and mode. The launch count, the analysis and the decision rule below were fixed before the first counted launch. Smoke and check runs are not counted.

The steps follow the launch matrix procedure, with these changes:

- **Preflight wait:** it waits for packaging or editor activity for at most 15 minutes. If the deadline passes, it records a `blocked` row and stops. No run was blocked.
- **Crash attribution:** a new report counts only when its `pid` matches the launch's PID. When no PID was found, it counts if the report's `procLaunch` is within 0.5 s of the launch time. Every other new report is kept as unattributed. A SIGSEGV, SIGBUS or SIGABRT exit with no report counts as a crash without a report.
- **Signature check:** each report is checked for `PopTag` at the top of the main thread, the open-application AppleEvent below it, and `GameThread` in `FLLMTracker::Clear` or `FLLMGlobals::Clear`.
- **Process safety:**
  - The script stops a process only when its command line carries that launch's tag, and only after the outcome is recorded.
  - It halts if any tagged process is still alive before the next launch.
  - It never touches untagged processes.
- **Checks before the run:**
  - A stand-in executable was attributed correctly in both modes, by PID and, when no PID was found, by launch time (0.02 s apart).
  - An untagged stand-in crash during a run was left unattributed.
  - With verbose stdout, both `-LLM` modes logged `LLM enabled CsvWriter: off TraceWriter: off` and baseline did not, so the flag took effect.
- **Flags on every launch:** every counted log's command-line line shows `-LLM` in all 300 `-LLM` launches and in none of the 296 baseline launches that wrote one. The four crashed launches wrote no log.

### Results

No packaging, editor or build process ran. The one-minute load average was 4.1 to 8.6, mostly from the launches themselves. Every row carries the fixed UUID, which stayed unchanged. All four crash reports matched their launch by PID and carry the fixed UUID. The run found no unattributed reports, no timeouts and no halts.

| Arm | Mode | Launches | Successes | Crashes | Timeouts | Mean time to initialized |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| baseline | direct | 150 | 149 | 1 | 0 | 1.39 s |
| baseline | app | 150 | 147 | 3 | 0 | 1.47 s |
| `-LLM` | direct | 150 | 150 | 0 | 0 | 1.68 s |
| `-LLM` | app | 150 | 150 | 0 | 0 | 1.73 s |

| Arm | Crash rate | Exact two-sided 95% interval |
| --- | ---: | ---: |
| baseline | 4 / 300 (1.3%) | 0.36% to 3.4% |
| `-LLM` | 0 / 300 (0%) | 0% to 1.2% |

- **Crash signature:** all four baseline crashes came 0.22 to 0.27 s after launch. Each has the full signature, at load averages from 4.3 to 7.6.
- **Excluded smoke crash:** a smoke block before the counted run also crashed in baseline app mode with the same signature.
- **Statistical test:** the one-sided Fisher exact test that baseline crashes more often than `-LLM` gives p = 0.062.
- **Pre-registered rule:**
  - any `-LLM` crash with the signature would rule the cause out;
  - zero `-LLM` crashes with p < 0.05 would support it;
  - zero with p ≥ 0.05 is consistent but not shown.
- **Matrix result:** consistent with the disable path as the cause, but not shown at the 5% level.

`-LLM` also keeps tracking on, which slows startup by about 0.3 s. This alone cannot separate removing `Clear()` from changing the timing.

### Debugger check

The corrected debugger check under [Next discriminating experiment](#next-discriminating-experiment) used `lldb` on tagged baseline launches of the same package, with no other launches running. Two earlier attempts stopped on script errors before reaching the pause. The next three reached it, and each went the same way:

1. `GameThread` was held at the entry of `FLLMGlobals::ProcessCommandLineInner`, with LLM still on.
2. The main thread stopped in `FLLMTracker::PopTag` with this stack, under an open LLM scope:
   - `FLLMScope::DestructInTheOpen`
   - `FMallocBinned3::PushNewPoolToFront`
   - `operator new`
   - LaunchServices `asString` and `_LSCopyApplicationInformation`
   - `-[NSRunningApplication activationPolicy]`

   That is the same path the crash reports show.
3. With the main thread held, `GameThread` ran into `FLLMGlobals::Clear`. It stopped when the Platform tracker's `FLLMTracker::Clear` returned, before that tracker was deleted.
4. Only the main thread was resumed. In all 3 runs it stopped in the LLM assertion handler under `FLLMTracker::PopTag`. Each run logged `LLM check failed: TagStack[...].Num() > 0` and `Called FLLMThreadState::PopTag without a matching Push (stack was empty on pop)`.

The assertion that fires is therefore the empty tag stack in `FLLMThreadState::PopTag`, which is inlined into `FLLMTracker::PopTag`. It is not the missing-state check. `GetState()` reads the thread-local pointer first. That pointer still names the main thread's state, which `FLLMTracker::Clear` has already deleted, so the pop reads an emptied stack from freed state. The crash reports lack the log line, so they do not show which of the two checks fired there. They do show the same frames.

`LLMCheckf` calls the handler and then `FPlatformMisc::RaiseException`. Under a debugger the handler breaks first with `EXC_BREAKPOINT`. Without one, it ends in the write to `0x3` that the reports show.

### Conclusion

The result supports the LLM disable path as the cause. By the rule fixed beforehand, the launch matrix alone is only consistent with it. The support comes from adding the debugger check, which sits outside that rule.

- **Debugger check:** the forced interleaving reproduces the `PopTag` assertion on the reported stack every time. `FLLMTracker::Clear` deleting the main thread's state while its Platform scope is open is enough to fire it.
- **Launch matrix:** the crash occurred only in the arm that takes the disable path, 4 of 300 against 0 of 300.
- **What is not shown:**
  - The matrix alone falls short of significance, p = 0.062.
  - The `-LLM` interval (0% to 1.2%) still overlaps the low end of the baseline interval.
  - The debugger forces the window rather than showing how often it opens unaided.

Nothing observed points to another cause. A crash under `-LLM` with this signature would have ruled the cause out.

## Confirmed and unconfirmed

**Confirmed:**

- **Same assertion:** the four crashes above and the four in the disable-path experiment are the same LLM `PopTag` assertion. Each fired on the main thread during the first open-application AppleEvent.
- **GameThread state:** in each crash, `GameThread` was inside `FLLMGlobals::Clear` on the LLM disable path.
- **Timing:** the failure happens before engine initialization and before any gameplay code runs.
- **Quiet machine:** it reproduces on an unmodified package in a quiet machine state.
- **Both launch paths:** it occurs on both. Reports 1 to 3 have a parent other than launchd, so they were not launched through LaunchServices. The matrix crash has a launchd parent from `open`. The disable-path experiment crashed once in direct mode and three times in app mode.
- **Mechanism:**
  - The disable path's `FLLMTracker::Clear` deletes the main thread's state while that thread has a Platform scope open in `PushNewPoolToFront`.
  - The scope's pop then finds the deleted state through thread-local storage and fails the empty tag stack check in `FLLMThreadState::PopTag`.
  - The debugger check forced this interleaving and reproduced the assertion in all 3 runs that reached the pause.
- **Disable path in every crash:** across 300 baseline and 300 `-LLM` launches in one session, every crash took the disable path. No `-LLM` launch crashed.

**Not yet shown:**

- **Which check fired in the field crashes:** the reports show only `PopTag` frames and no log. Whether they hit the empty-stack check, as under the debugger, or the missing-state check is not shown.
- **Cause, by statistics:** 4 of 300 against 0 of 300 has a one-sided p of 0.062. The `-LLM` upper bound of 1.2% does not exclude a lower crash rate with LLM kept on. The debugger result makes the cause well supported, but it is not proven by launch counts alone.
- **Mode difference:** none is shown. Baseline crashed once in 150 direct launches and three times in 150 app launches. With the earlier matrix, 4 of 180 app launches crashed against 1 of 180 direct. That is within chance.
- **Load:** reports 1 to 3 fell close to packaging activity, which might widen the window. The matrix crash shows that load is not required. Crashes here came at load averages from 4.3 to 7.6, within the run's range of 4.1 to 8.6.
- **Rate:** baseline 4 in 300 here, 1.3% (0.36% to 3.4%). The earlier matrix had 1 in 60. Historically about 3 in at least 90 retained test launches, but that count misses deleted packages and launches without logs.

## Next discriminating experiment

This experiment ran on 2026-12-14; the results are under [Disable-path experiment](#disable-path-experiment). Run the same matrix with `-LLM` appended, interleaved with a baseline arm on the same package and session. With `-LLM`, `ProcessCommandLineInner` keeps LLM enabled and never calls `Clear()`, so the race cannot occur.

- **Supports the race:** crashes continue in the baseline arm and the `-LLM` arm records none across enough launches.
- **Rules it out:** the `-LLM` arm crashes with the same main-thread frames.

At the observed rate this needs at least 180 launches per arm. The run used 300.

A second, cheaper check forces the interleaving under a debugger. It reproduced the assertion in all 3 runs that reached the pause. The outcome is under [Debugger check](#debugger-check).

1. Stop the main thread inside `FMallocBinned3::PushNewPoolToFront` after its LLM scope opens. `PushNewPoolToFront` opens an `LLM_PLATFORM_SCOPE`, so the scope uses the Platform tracker. A breakpoint on `FLLMTracker::PopTag`, limited to the main thread and set while `GameThread` waits at the entry of `ProcessCommandLineInner`, stops there.
2. Let `GameThread` run into `FLLMGlobals::Clear`. That function loops over the trackers, Platform first. For each one it calls `FLLMTracker::Clear` and then deletes the tracker. Stop `GameThread` when the Platform tracker's `FLLMTracker::Clear` returns. That is after it has removed every thread's state and before `FLLMGlobals::Clear` deletes that tracker.
3. With `GameThread` still stopped, resume only the main thread and observe whether the scope's `PopTag` fires the assertion.

Pausing at the entry of `Clear` is too early, because thread state still exists there. Letting `FLLMGlobals::Clear` return is too late, because the tracker has already been deleted and its pointer cleared. A pop at that point faults on the missing tracker before it can reach the assertion that the reports show.

## What a fix must show

The goal is to remove the LLM disable path from packaged Mac Development builds. Check that path in the staged executable before counting launches. A successful build alone can be misleading, as the [game target experiment](#game-target-experiment) shows.

1. **Same harness:** the same matrix on a fixed package built with the fix. It records build identity, both launch modes, attempts, successes, crashes and timeouts, and attributes reports as in the disable-path experiment.
2. **Zero crashes across enough launches:** at least 300 launches, 150 per mode, all reaching initialization with no crashes or timeouts. With no failures, the exact two-sided 95% upper bound at 300 is 1.2%. That is below the baseline's 1.3% here.
3. **Same-session baseline:** at least 300 launches of the unfixed package, interleaved in the same session, so a quiet day is not mistaken for a fix. Ideally it crashes at least once.
4. **Disable path gone:** under the debugger, `GameThread` never reaches `FLLMGlobals::Clear` on the fixed package. If LLM stays compiled in, the forced interleaving above no longer reaches the assertion.
5. **Normal behavior intact:** `scripts/mac --test` passes on the fixed package and `scripts/check` passes.

Retries, suppressed assertions or launcher changes do not count as a fix.

## Game target experiment

**The race remains.** The only variant that built still reached `Clear()` and reproduced the empty-stack assertion. No target change was retained.

On 2026-12-14, FLO-5239 tested `GlobalDefinitions.Add("LLM_ENABLED_IN_CONFIG=0")` in scratch copies of `UndercastTarget` at `a7d05cd`, limited to Mac Development. The editor target and installed UE 5.8.2 engine (CL 56702186) were unchanged.

| Build environment | Result |
| --- | --- |
| Default (shared) | UnrealBuildTool rejected the change to `GlobalDefinitions` because Undercast shares build products with `UnrealGame`. |
| `BuildEnvironment = TargetBuildEnvironment.Unique` | UnrealBuildTool rejected unique environments on an installed engine. |
| `bOverrideBuildEnvironment = true` | The game compiled with the define. The linker still used the installed engine's Development objects. |

The override skips the shared settings check in `TargetRules.RequiresUniqueEnvironment`. For a monolithic game, `UEBuildModuleCPP.Compile` still reads the installed modules' precompiled manifests. The generated project header defined `LLM_ENABLED_IN_CONFIG` as `0`, but `Undercast.rsp` linked these objects from `UnrealGame/Development`:

- `Launch/Module.Launch.cpp.o` calls `FLowLevelMemTracker::ProcessCommandLine`.
- `Core/Module.Core.5.cpp.o` defines `ProcessCommandLineInner`, `FLLMGlobals::Clear`, `FLLMTracker::PopTag` and `FMallocBinned3::PushNewPoolToFront`, as verified with `nm`.

`ProjectDefinitions` only affects project modules. The switches to keep tracking on (`LLM_AUTO_ENABLE=1` or `LLM_COMMANDLINE_ENABLES_FUNCTIONALITY=0`) are evaluated inside Core's `LLM.cpp`, so those defines would also require recompiling Core.

### Staged results

`scripts/mac --test` packaged the override (arm64 executable UUID `eb57ffdd-7b78-39fe-9fef-30cfd4d74bf7`, bundle version `56702186.0.2`). All six smoke tests passed. `scripts/check` also passed.

Two separate LLDB launches of that package used the [matrix arguments](#run) without `-LLM`:

1. The breakpoint on `FLLMGlobals::Clear` fired on `GameThread` during `FEngineLoop::PreInitPreStartupScreen`, called through `ProcessCommandLineInner`.
2. The [forced interleaving](#next-discriminating-experiment) held the main thread in `PopTag` under `PushNewPoolToFront` during AppleEvent processing. Resuming it after the Platform tracker cleared its state reproduced the empty-stack assertion in `LLM.cpp:6631` on the one attempt.

Neither launch counts toward a crash rate. With no fixed package, the paired matrix stopped before launch sampling (zero attempts in either arm, no new confidence intervals). The earlier 300 launches with `-LLM` tested a command-line flag, not this build.

### Options

- To keep normal launches unchanged, test a source build that recompiles the engine and game together with `LLM_ENABLED_IN_CONFIG=0`, or evaluate an engine release that fixes the race.
- If the installed engine must stay, a separately approved workaround could pass `-LLM` on every launch. It leaves tracking on, added about 0.3 s in the earlier experiment and only covers launches that supply the flag.

## Temporary launcher workaround

As a temporary workaround (not a fix for the underlying UE 5.8.2 race), `scripts/mac` and `scripts/try` now pass `-LLM` on scripted Mac Development launches:

- `scripts/mac --test` passes `-LLM` on all six test invocations (`SnowTest`, `RescueTest`, `ApartmentTest`, `PortraitTest`, `NightTest`, `PumpTest`).
- `scripts/mac --play` and both launch paths in `scripts/try` (cached `--reuse` and fresh builds) launch the staged bundle with `open "$app" --args -LLM`.

At the observed 1.3% baseline crash rate, a six-launch `scripts/mac --test` run carried an estimated ~7.5% chance of an unrelated startup crash. Keeping LLM enabled skips `FLLMGlobals::Clear()` (0 crashes in 300 launches in the [disable-path experiment](#disable-path-experiment)).

### Limits

- **Not a fix:** the race remains in the packaged executable whenever it launches without `-LLM`.
- **Scripted launches only:** Finder or Dock double-clicks and manual launches without `-LLM` stay uncovered.
- **Plain `open` reuse:** `open "$app" --args -LLM` only applies `--args` when spawning a new process; if that app bundle is already running, macOS reuses the existing process and ignores `--args`.
- **Runtime overhead:** LLM stays active for the session, adding ~0.3 s to startup in the earlier experiment plus memory-tracking overhead, and running smoke tests slightly differently from an unflagged launch.

### Verification

On 2026-12-14, `scripts/check` and `scripts/mac --test` passed on the updated scripts. All six test logs (`snow.log`, `test.log`, `apartment.log`, `portrait.log`, `night.log`, `pump.log`) recorded `-LLM` in `commandline` and `Metadata set : llm="1"`. A separate `open --args -LLM` launch with `-stdout -FullStdOutLogOutput` recorded `-LLM`, `llm="1"`, `LogInit: LLM enabled CsvWriter: off TraceWriter: off`, and `Engine is initialized`.

## Pre-main disable experiment

**The pre-`main()` route is not viable on stock UE 5.8.2.** Calling `FLowLevelMemTracker::Get().ProcessCommandLine(TEXT(""))` from a C++ static constructor fails immediately before `main()` inside `FCsvProfiler::FCsvProfiler()` -> `FCommandLine::Get()`. No C++ hook was retained, and the temporary `-LLM` launcher workaround stays in place.

On 2026-12-14, FLO-5242 tested a Mac-only, non-editor (`#if PLATFORM_MAC && !WITH_EDITOR && ENABLE_LOW_LEVEL_MEM_TRACKER`) `__attribute__((constructor))` in a scratch `Source/Undercast/MacLlmPreMain.cpp`. The hook inspected `_NSGetArgc()`/`_NSGetArgv()`, skipped disabling when `-LLM`, `-LLMCSV`, or `-trace` was present, and otherwise called `FLowLevelMemTracker::Get().BootstrapInitialise()` followed by `ProcessCommandLine(TEXT(""))` while the process was still single-threaded.

### Build and debugger gate

- **Build:** `scripts/check` and `scripts/mac` compiled, cooked (with `UndercastEditor` unaffected), and staged a Development package against stock UE 5.8.2 (arm64 executable UUID `bfc8755d-52eb-348d-83c6-f6f86ea7f49c`).
- **Unflagged LLDB launch:** with `nthreads = 1` before `main()`, `dyld4::LibSystemHelpers::callInitializer` ran the constructor into `UE::LLMPrivate::FLLMGlobals::ProcessCommandLineInner`. Its first statement (`LLM.cpp:2311`) is `CSV_METADATA(TEXT("LLM"), TEXT("0"))`, which constructs `FCsvProfiler::Get()`. `FCsvProfiler::FCsvProfiler()` (`CsvProfiler.cpp:3784`) calls `FCommandLine::Get()`, triggering a fatal error before `bShouldDisable` or `Clear()` is ever reached:
  - `Fatal error: [File:./Runtime/Core/Private/Misc/CommandLine.cpp] [Line: 63] Attempting to get the command line but it hasn't been initialized yet.`
  - Top frames: `BasicFatalLog` → `FCommandLine::Get` → `FCsvProfiler::FCsvProfiler` → `FCsvProfiler::SetMetadata` → `FLLMGlobals::ProcessCommandLineInner` → `dyld4::LibSystemHelpers::callInitializer`.
- **Why pre-initializing `FCommandLine::Set()` is unsafe:** `FCsvProfiler::FCsvProfiler()` (`CsvProfiler.cpp:3758-3838`) also acquires a sync event from `FPlatformProcess::GetSynchEventFromPool()`, binds five `FCoreDelegates` static callbacks (`OnBeginFrame`, `OnEndFrame`, `OnBeginFrameRT`, `OnEndFrameRT`, `OnSystemResolutionChanged`), and queries `FEngineVersion` and platform/device APIs during dyld image initialization; `FCommandLine::Set()` (`CommandLine.cpp:87-91`) also permanently latches `OriginalCmdLine` on first call before `LaunchMac.cpp` constructs `GSavedCommandLine`.
- **No narrower public API:** `FLowLevelMemTracker::EnabledState` is `private` (`LowLevelMemTracker.h:736`), and `ProcessCommandLine` is the only public `CORE_API` method that disables LLM. After `main()` begins, `LaunchMac.cpp` enters `[NSApp run]` before game modules load.

Because the spike failed the debugger gate, the C++ hook was removed and neither unflagged smoke tests nor the 600-launch matrix were run (zero attempts in either arm). The remaining permanent fixes are an upstream UE 5.8.x fix from Epic or a source-built engine.
