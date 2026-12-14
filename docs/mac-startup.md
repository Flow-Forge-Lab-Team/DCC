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
| 1 | not retained | direct, via `time` (inferred: `time` recorded the same signal in the same second) | another package was being built |
| 2 | retained, first launch after staging | direct, stdout redirected (inferred: its first test log is empty) | about 30 s after its own package was staged |
| 3 | retained (`a4d8391c…`) | standalone, mode not recorded | seconds after another package finished staging |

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
5. For any outcome other than success, poll for up to 20 s for a new `Undercast-*.ips` not in the step 1 list. Reports land 5 to 7 s after a crash. Attribute a report to the attempt only when its `pid` matches the attempt's PID, or, in app mode where a very early crash can beat `pgrep`, when its `procLaunch` falls within 0.5 s of the launch time and no other `Undercast` process ran. An attributed report makes the attempt a crash. A missing report with exit status 139 counts as a crash without a report. Otherwise the attempt is a timeout or early exit.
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

The crash was the fourth pair's app launch, 0.24 s after launch. Its report's launch time matched the attempt's start within 0.02 s, and no other `Undercast` process was running. Its stack and `GameThread` state match the three reports frame for frame. It happened on a warm package with no build running and load near 2.

## Confirmed and unconfirmed

**Confirmed:**

- All four crashes are the same LLM `PopTag` assertion on the main thread during the first open-application AppleEvent.
- In each crash, `GameThread` was inside `FLLMGlobals::Clear` on the LLM disable path.
- The failure happens before engine initialization and before any gameplay code runs.
- It reproduces on an unmodified package in a quiet machine state.

**Hypotheses, not yet shown:**

- **Direct launches:** reports 1 and 2 were very likely direct launches, so the open-application event also arrives without LaunchServices. The launch mode was inferred from context, not recorded.
- **Cause:** the cross-thread race in step 3. The stacks and source fit it, but no run has shown that removing the disable path removes the crash.
- **Exact interleaving:** whether the pop saw no thread state or an empty tag stack is not traced, nor whether `Clear()` caused it rather than merely coinciding. Thread-state deletion and tracker deletion are the candidate mechanisms.
- **Mode difference:** none is shown. One crash in 30 app launches against none in 30 direct launches is within chance.
- **Load:** reports 1 to 3 fell close to packaging activity, which might widen the window. The matrix crash shows that load is not required.
- **Rate:** about 1 in 60 launches here. Historically about 3 in at least 90 retained test launches, but that count misses deleted packages and launches without logs.

## Next discriminating experiment

Run the same matrix with `-LLM` appended, interleaved with a baseline arm on the same package and session. With `-LLM`, `ProcessCommandLineInner` keeps LLM enabled and never calls `Clear()`, so the race cannot occur.

- **Supports the race:** crashes continue in the baseline arm and the `-LLM` arm records none across enough launches.
- **Rules it out:** the `-LLM` arm crashes with the same main-thread frames.

At the observed rate this needs about 180 launches per arm.

A second, cheaper check forces the interleaving under a debugger.

1. Stop the main thread inside `FMallocBinned3::PushNewPoolToFront` after its LLM scope opens.
2. Let `GameThread` run through `FLLMGlobals::Clear` and return.
3. Resume the main thread and observe whether the scope's `PopTag` fires the assertion.

A breakpoint at the entry of `Clear` alone is too early: tracking is already off there, so a new allocation opens no scope.

## What a fix must show

A fix belongs in a follow-up issue. One candidate, compiling LLM out of Development builds with `LLM_ENABLED_IN_CONFIG=0`, removes the disable path entirely. Any fix must supply:

1. **Same harness:** the same matrix on a fixed package built with the fix, recording build identity, both launch modes, attempts, successes, crashes and timeouts.
2. **Zero crashes across enough launches:** at least 180 launches, split across both modes, all reaching initialization with no crashes or timeouts. With no failures, the 95% upper bound is 3 in N. At 180 it falls below the 1-in-60 rate observed here.
3. **Same-session baseline:** an unfixed package in the same session, so a quiet day is not mistaken for a fix. Ideally it crashes at least once.
4. **Normal behavior intact:** the existing `scripts/mac --test` checks still pass on the fixed package.

Retries, suppressed assertions or launcher changes do not count as a fix.
