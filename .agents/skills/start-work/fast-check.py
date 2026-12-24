#!/usr/bin/env python3
import argparse
import contextlib
import ctypes
import functools
import hashlib
import json
import math
import os
import re
import secrets
import select
import shutil
import signal
import subprocess
import sys
import tempfile
import time

try:
    import fcntl
except ImportError:
    fcntl = None
    import msvcrt

CONFIG = '.fast-check.json'
KEYS = {'setup', 'command'}
LIMIT_SECONDS = 20 * 60
STOP_SECONDS = 10
TAIL_BYTES = 4000
UNCONFINED = 3
REPRODUCED = 86
SCRIPT_SECONDS = 2 * 60
SCRIPTS_SECONDS = 10 * 60
SLOTS = '.fast-check'
PASSED = 'passed'
PASS_TTL_SECONDS = 7 * 24 * 3600
DEFAULT_SLOTS = 2
POLL_SECONDS = 1
REPORT_SECONDS = 60
QUEUE = 'queue'
PAUSED_SECONDS = 60
MERGE_PRIORITY_SECONDS = 300
SLOT_MINUTES = 30
TIMED_OUT = 124
PS = '/bin/ps'
HOLDS_SLOT = 'FAST_CHECK_HOLDS_SLOT'
PR_SET_CHILD_SUBREAPER = 36
CREATE_SUSPENDED = 4
SANDBOX = '/usr/bin/sandbox-exec'
KEPT = {'PATH', 'USER', 'LOGNAME', 'SHELL', 'LANG', 'LANGUAGE', 'TZ', 'TERM', 'DEVELOPER_DIR', 'JAVA_HOME'}
KEPT_WINDOWS = {'SYSTEMROOT', 'SYSTEMDRIVE', 'WINDIR', 'COMSPEC', 'PATHEXT', 'PROGRAMFILES', 'PROGRAMFILES(X86)',
                'PROGRAMDATA', 'NUMBER_OF_PROCESSORS', 'PROCESSOR_ARCHITECTURE', 'OS', 'MSYSTEM'}
TOOL_HOMES = {'NVM_DIR': '.nvm', 'PYENV_ROOT': '.pyenv', 'RBENV_ROOT': '.rbenv', 'RUSTUP_HOME': '.rustup',
              'VOLTA_HOME': '.volta', 'UV_PYTHON_INSTALL_DIR': '.local/share/uv/python'}
TOOL_FOLDERS = ('.local/bin', '.bun/bin', '.cargo/bin', 'go/bin', 'Library/Python', 'Library/pnpm')
HIDDEN = ('/Users/', '/Volumes/', '/private/tmp/', '/private/var/folders/')
MKTEMP = '''#!/bin/sh
case "$*" in
  */*) exec /usr/bin/mktemp "$@" ;;
  *) exec /usr/bin/mktemp -p "$TMPDIR" "$@" ;;
esac
'''
PROFILE = '''(version 1)
(allow default)
(deny file-write*)
(allow file-write* (subpath (param "ROOT")) (literal "/dev/null") (literal "/dev/tty") (literal "/dev/dtracehelper"))
(deny file-write-create file-write-unlink (literal (param "ROOT")))
(deny file-read-data (subpath "/Users") (subpath "/Volumes") (subpath "/Library/Keychains")
  (subpath "/private/tmp") (subpath "/private/var/folders"))
(allow file-read-data (subpath (param "ROOT")) (regex #"^/private/var/folders/[^/]+/[^/]+/T/xcrun_db$") %s)
(deny network-outbound (remote unix-socket))
(allow network-outbound (literal "/private/var/run/mDNSResponder") (subpath (param "ROOT")))
(deny process-info* (target others))
(allow process-info* (target same-sandbox))
(deny signal)
(allow signal (target same-sandbox))
(deny job-creation)
(deny lsopen)
(deny appleevent-send)
(deny mach-lookup)
(allow mach-lookup (global-name (param "MARK"))
  (global-name "com.apple.system.opendirectoryd.libinfo")
  (global-name "com.apple.system.opendirectoryd.membership")
  (global-name "com.apple.system.notification_center")
  (global-name "com.apple.system.logger")
  (global-name "com.apple.SystemConfiguration.configd")
  (global-name "com.apple.SystemConfiguration.DNSConfiguration")
  (global-name "com.apple.trustd")
  (global-name "com.apple.trustd.agent"))
'''
OFFLINE = '''(deny network-outbound (remote ip) (literal "/private/var/run/mDNSResponder"))
(allow network-outbound (remote ip "localhost:*"))
'''


class Failed(Exception):
    pass


def say(message):
    print(f'fast-check: {message}', file=sys.stderr, flush=True)


def slot_limit(folder):
    path = os.path.join(folder, 'slots')
    if not os.path.exists(path):
        return DEFAULT_SLOTS
    with open(path, encoding='utf-8') as setting:
        text = setting.read().strip()
    if not re.fullmatch('[1-9][0-9]?', text):
        raise Failed(f'{path} must hold a number from 1 to 99')
    return int(text)


def lock(handle):
    try:
        if fcntl:
            fcntl.flock(handle, fcntl.LOCK_EX | fcntl.LOCK_NB)
        else:
            msvcrt.locking(handle.fileno(), msvcrt.LK_NBLCK, 1)
    except (BlockingIOError, PermissionError):
        return False
    return True


def delete(path):
    try:
        os.unlink(path)
    except PermissionError:
        return False
    except OSError:
        pass
    return True


def stamp(path):
    os.utime(path, (time.monotonic(),) * 2)


def publish(new, queue, merge):
    while True:
        with open(f'{queue}.lock', 'a') as order:
            start = time.monotonic()
            while not lock(order) and time.monotonic() - start < PAUSED_SECONDS:
                time.sleep(0.05)
            start = time.monotonic()
            rank = int((start + (0 if merge else MERGE_PRIORITY_SECONDS)) * 1_000_000)
            occupied = set(os.listdir(queue))
            while f'{rank:020}' in occupied:
                rank += 1
            path = os.path.join(queue, f'{rank:020}')
            stamp(new)
            with contextlib.suppress(FileExistsError):
                os.link(new, path)
                if time.monotonic() - start < PAUSED_SECONDS or not delete(path):
                    return path


@contextlib.contextmanager
def place_in_line(queue, *, merge=False):
    new = os.path.join(queue, f'new-{secrets.token_hex(8)}')
    with open(new, 'a') as place:
        if not lock(place):
            raise OSError(f'cannot lock {new}')
        path = publish(new, queue, merge)
        left = [] if delete(new) else [new]
        try:
            yield path
        finally:
            left += [] if delete(path) else [path]
            place.close()
            for name in left:
                delete(name)


def still_waits(path):
    try:
        with open(path, 'r+') as place:
            seen = os.fstat(place.fileno())
            if not lock(place):
                return time.monotonic() - seen.st_mtime < PAUSED_SECONDS
            if not os.path.samestat(seen, os.stat(path)) or delete(path):
                return False
    except (FileNotFoundError, PermissionError):
        return False
    delete(path)
    return False


def count_ahead(path):
    queue, own = os.path.split(path)
    return sum(still_waits(os.path.join(queue, name)) for name in os.listdir(queue) if name.isdigit() and name < own)


def free_slot(folder):
    limit = slot_limit(folder)
    made = [int(name[5:]) for name in os.listdir(folder) if re.fullmatch('slot-[1-9][0-9]?', name)]
    count = max([limit, *made])
    free = []
    for n in range(1, count + 1):
        handle = open(os.path.join(folder, f'slot-{n}'), 'a')
        if lock(handle):
            free.append(handle)
        else:
            handle.close()
    taken = free.pop(0) if count - len(free) < limit else None
    for handle in free:
        handle.close()
    return taken


def wait_for_slot(folder, until=None, *, merge=False):
    start = time.monotonic()
    report = 0
    with place_in_line(os.path.join(folder, QUEUE), merge=merge) as place:
        while True:
            with contextlib.suppress(FileNotFoundError):
                stamp(place)
            ahead = count_ahead(place)
            handle = None if ahead else free_slot(folder)
            waited = time.monotonic() - start
            if handle:
                if report:
                    say(f'got a slot after waiting {waited:.0f}s')
                return handle
            if until and time.monotonic() > until:
                raise Failed(f'no slot came free in {waited:.0f}s')
            if waited >= report:
                say(f'all {slot_limit(folder)} slots on this machine are busy, '
                    f'{f"{ahead} ahead" if ahead else "next in line"}, waited {waited:.0f}s')
                report += REPORT_SECONDS
            time.sleep(POLL_SECONDS)


@contextlib.contextmanager
def slot(until=None, *, merge=False):
    with contextlib.ExitStack() as held:
        if not os.environ.get(HOLDS_SLOT):
            folder = os.path.join(os.path.expanduser('~'), SLOTS)
            try:
                os.makedirs(os.path.join(folder, QUEUE), exist_ok=True)
                held.enter_context(wait_for_slot(folder, until, merge=merge))
            except OSError as error:
                raise Failed(f'cannot use the slots in {folder}: {error}')
        start = time.monotonic()
        try:
            yield
        finally:
            say(f'took {time.monotonic() - start:.0f}s')


def time_left(until):
    if until is not None and time.monotonic() >= until:
        raise Failed('the time for reviewers\' scripts ran out')
    return None if until is None else until - time.monotonic()


def load_config(base, until=None):
    shown = subprocess.run(['git', 'show', f'{base}:{CONFIG}'], capture_output=True, encoding='utf-8',
                           timeout=time_left(until))
    if shown.returncode:
        raise Failed(f'cannot read {CONFIG} at {base}: {shown.stderr.strip()}')
    try:
        config = json.loads(shown.stdout)
    except ValueError as error:
        raise Failed(f'{CONFIG} on the default branch is not JSON: {error}')
    if not (isinstance(config, dict) and 'command' in config and set(config) <= KEYS
            and all(isinstance(value, str) and value.strip() for value in config.values())):
        raise Failed(f'{CONFIG} on the default branch needs a "command" string, '
                     'may have a "setup" string and nothing else')
    return config


def git(*args, cwd=None, until=None):
    done = subprocess.run(['git', '-c', 'core.hooksPath=/dev/null', *args], cwd=cwd, capture_output=True,
                          encoding='utf-8', timeout=time_left(until))
    if done.returncode:
        raise Failed(f'git {args[0]} failed: {done.stderr.strip()}')
    return done.stdout.strip()


def is_ancestor(base_sha, head_sha):
    return not subprocess.run(['git', '-c', 'core.hooksPath=/dev/null', 'merge-base', '--is-ancestor', base_sha, head_sha], capture_output=True).returncode


def canonical_head(head_sha, base_sha):
    parents = git('rev-list', '--parents', '-n', '1', head_sha).split()[1:]
    return parents[1] if len(parents) == 2 and parents[0] == base_sha else head_sha


def copy_tree(root, base, branch, commit='HEAD', until=None, canonical=False):
    tree = os.path.join(root, 'tree')
    run_git = functools.partial(git, until=until)
    head = run_git('rev-parse', commit)
    base = run_git('rev-parse', base)
    slug = re.search(r'([\w.-]+/[\w.-]+?)(?:\.git)?/?$', run_git('config', '--default', '', 'remote.origin.url'))
    repo = os.environ.get('GH_REPO') or (slug and slug.group(1))
    run_git('clone', '--quiet', '--shared', '--no-checkout', '--template=', os.getcwd(), tree)
    run_git('remote', 'remove', 'origin', cwd=tree)
    if repo:
        run_git('remote', 'add', 'origin', f'https://github.com/{repo}.git', cwd=tree)
    run_git('update-ref', f'refs/remotes/origin/{branch}', base, cwd=tree)
    if canonical and head != base:
        parents = run_git('rev-list', '--parents', '-n', '1', head, cwd=tree).split()[1:]
        second = parents[1] if len(parents) == 2 and parents[0] == base else head
        target = run_git('-c', 'user.name=fast-check', '-c', 'user.email=fast-check@local',
                         'commit-tree', f'{head}^{{tree}}', '-p', base, '-p', second, '-m', 'fast-check', cwd=tree)
    else:
        target = head
    run_git('checkout', '--quiet', '--detach', target, cwd=tree)
    return tree


def processes(mark=''):
    found = {}
    if os.path.isdir('/proc/self'):
        for name in filter(str.isdigit, os.listdir('/proc')):
            try:
                with open(f'/proc/{name}/stat', 'rb') as stat:
                    state, parent, group = stat.read().rpartition(b')')[2].split()[:3]
            except OSError:
                continue
            if state not in (b'Z', b'X'):
                found[int(name)] = int(parent), int(group), False
        return found
    with contextlib.suppress(OSError), subprocess.Popen(
            [PS, '-axwwE', '-o', 'pid=,ppid=,pgid=,stat=,command='], stdout=subprocess.PIPE, stderr=subprocess.DEVNULL,
            text=True, errors='replace') as listing:
        for line in listing.stdout:
            pid, parent, group, state = line.split()[:4]
            if not state.startswith('Z') and int(pid) != listing.pid:
                found[int(pid)] = int(parent), int(group), bool(mark) and mark in line
    return found


def descendants():
    table = processes()
    found = {os.getpid()}
    while new := {pid for pid, (parent, *_) in table.items() if parent in found} - found:
        found |= new
    return found - {os.getpid()}


def adopt_orphans():
    if sys.platform == 'linux':
        ctypes.CDLL(None).prctl(PR_SET_CHILD_SUBREAPER, 1, 0, 0, 0)


def running(started, mark):
    table = processes(mark)
    found, groups = set(started), set(started)
    if sys.platform == 'linux':
        found |= {pid for pid, (parent, *_) in table.items() if parent == os.getpid()}
    while new := {pid for pid, (parent, group, marked) in table.items()
                  if marked or parent in found or group in groups} - found:
        found |= new
        groups |= {table[pid][1] for pid in new}
    return found & set(table)


class Sandbox:
    def __init__(self, root, until=None):
        self.root = root
        self.until = until
        self.mark = 'review-gate.' + secrets.token_hex(16)
        home = os.path.realpath(os.path.expanduser('~'))
        self.tools = {name: os.path.realpath(os.environ.get(name) or os.path.join(home, folder))
                      for name, folder in TOOL_HOMES.items()}
        self.tools = {name: path for name, path in self.tools.items() if os.path.isdir(path) and path != home}
        self.readable = [*self.tools.values(), *(os.path.join(home, folder) for folder in TOOL_FOLDERS),
                         os.path.realpath(git('rev-parse', '--path-format=absolute', '--git-path', 'objects',
                                              until=until))]
        self.available = sys.platform == 'darwin' and self.works()
        adopt_orphans()
        self.before = descendants()
        self.env = self.environment()

    def wrap(self, argv, offline=False):
        params = {'ROOT': self.root, 'MARK': self.mark, **{f'READ{n}': path for n, path in enumerate(self.readable)}}
        reads = ' '.join(f'(subpath (param "READ{n}"))' for n in range(len(self.readable)))
        return [SANDBOX, *(f'-D{name}={value}' for name, value in params.items()),
                '-p', PROFILE % reads + (OFFLINE if offline else ''), *argv]

    def holds(self, pid):
        check = ctypes.CDLL(None).sandbox_check
        check.argtypes, check.restype = [ctypes.c_int, ctypes.c_char_p, ctypes.c_int], ctypes.c_int

        def denied(name):
            return check(pid, b'mach-lookup', 2, ctypes.c_char_p(name.encode()))
        return denied(self.mark) == 0 and denied(self.mark + '.other') == 1

    def works(self):
        try:
            with subprocess.Popen(self.wrap(['/bin/cat']), stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                  stderr=subprocess.DEVNULL) as probe:
                try:
                    probe.stdin.write(b'ready\n')
                    probe.stdin.flush()
                    ready = select.select([probe.stdout], [], [], time_left(self.until))[0]
                    return bool(ready and probe.stdout.readline()) and self.holds(probe.pid) \
                        and not self.holds(os.getpid())
                finally:
                    probe.kill()
        except (OSError, AttributeError):
            return False

    def environment(self):
        kept = KEPT | KEPT_WINDOWS if os.name == 'nt' else KEPT
        env = {key: value for key, value in os.environ.items() if key.upper() in kept or key.startswith('LC_')}
        home, temp = (os.path.join(self.root, name) for name in ('home', 'tmp'))
        for folder in (home, temp):
            os.makedirs(folder, exist_ok=True)
        if self.available:
            env['PATH'] = self.path(env.get('PATH', os.defpath))
        return {**env, **self.tools, 'HOME': home, 'USERPROFILE': home, 'TMPDIR': temp, 'TEMP': temp, 'TMP': temp}

    def path(self, path):
        own = os.path.join(self.root, 'bin')
        os.makedirs(own, exist_ok=True)
        wrapper = os.path.join(own, 'mktemp')
        with open(wrapper, 'w') as script:
            script.write(MKTEMP)
        os.chmod(wrapper, 0o755)
        folders = [own]
        for folder in path.split(os.pathsep):
            real = os.path.realpath(folder)
            if folder == '/usr/bin':
                chosen = subprocess.run(['/usr/bin/xcode-select', '-p'], capture_output=True, text=True,
                                        timeout=time_left(self.until)).stdout.strip()
                folders += [os.path.join(chosen, 'usr/bin')] if chosen else []
            if not real.startswith(HIDDEN) or any((real + '/').startswith(allowed + '/') for allowed in self.readable):
                folders.append(folder)
        return os.pathsep.join(folders)

    def left(self):
        if self.available:
            listed = subprocess.run(['/bin/ps', '-axo', 'pid='], capture_output=True, text=True, check=True).stdout
            return [pid for pid in map(int, listed.split()) if self.holds(pid)]
        return sorted(descendants() - self.before)

    def stop_left(self):
        deadline = time.monotonic() + STOP_SECONDS
        while pids := self.left():
            if time.monotonic() > deadline:
                raise Failed(f'processes it started are still running: {pids}')
            for pid in pids:
                try:
                    os.kill(pid, signal.SIGKILL)
                except ProcessLookupError:
                    pass
            time.sleep(0.05)


def windows_job(process):
    if os.name != 'nt':
        return None
    kernel = ctypes.WinDLL('kernel32')
    kernel.CreateJobObjectW.restype = ctypes.c_void_p
    kernel.CreateJobObjectW.argtypes = [ctypes.c_void_p, ctypes.c_wchar_p]
    kernel.AssignProcessToJobObject.argtypes = [ctypes.c_void_p, ctypes.c_void_p]
    kernel.TerminateJobObject.argtypes = [ctypes.c_void_p, ctypes.c_uint]
    job = kernel.CreateJobObjectW(None, None)
    if not kernel.AssignProcessToJobObject(job, int(process._handle)):
        raise Failed('Windows cannot tie the command to a job, so its processes could outlive the limit')
    resume = ctypes.WinDLL('ntdll').NtResumeProcess
    resume.argtypes = [ctypes.c_void_p]
    resume(int(process._handle))
    return functools.partial(kernel.TerminateJobObject, job, TIMED_OUT)


def stop_tree(process):
    if os.name == 'nt':
        subprocess.run(['taskkill', '/T', '/F', '/PID', str(process.pid)], capture_output=True)
    else:
        try:
            os.killpg(process.pid, signal.SIGKILL)
        except (ProcessLookupError, PermissionError):
            pass
    process.wait()


def send(number, pids):
    for pid in pids:
        with contextlib.suppress(ProcessLookupError, PermissionError):
            os.kill(pid, number)


def stop_command(process, mark, grace=0, stop_job=None):
    if stop_job:
        stop_job()
    if os.name != 'nt':
        started = {process.pid} | running({process.pid}, mark)
        if grace:
            send(signal.SIGTERM, started)
        for number, seconds in ((None, grace), (signal.SIGKILL, STOP_SECONDS)):
            until = time.monotonic() + seconds
            while time.monotonic() < until and (left := running(started, mark)):
                started |= left
                if number:
                    send(number, left)
                process.poll()
                time.sleep(0.05)
        if left := running(started, mark):
            say(f'processes it started are still running: {sorted(left)}')
    stop_tree(process)


def tail(output):
    size = output.seek(0, os.SEEK_END)
    output.seek(max(0, size - TAIL_BYTES))
    return output.read().decode('utf-8', 'replace').strip()


def run_bash(options, command, tree, sandbox, deadline, offline=False):
    if time.monotonic() >= deadline:
        return None, ''
    bash = shutil.which('bash')
    if not bash:
        raise Failed('bash not found')
    argv = [bash, options, command]
    with tempfile.TemporaryFile() as output:
        process = subprocess.Popen(sandbox.wrap(argv, offline) if sandbox.available else argv, cwd=tree,
                                   env=sandbox.env, stdin=subprocess.DEVNULL,
                                   stdout=output, stderr=subprocess.STDOUT,
                                   start_new_session=os.name != 'nt')
        try:
            code = process.wait(timeout=max(0, deadline - time.monotonic()))
        except subprocess.TimeoutExpired:
            stop_tree(process)
            code = None
        except BaseException:
            stop_tree(process)
            raise
        return code, tail(output)


def run_step(name, command, tree, sandbox, deadline):
    code, said = run_bash('-ec', command, tree, sandbox, deadline)
    if code is None:
        raise Failed(f'{name} ran out of time:\n{said}')
    if code:
        raise Failed(f'{name} exited {code}:\n{said}')


def run_command(argv, minutes):
    mark = secrets.token_hex(16)
    adopt_orphans()
    process = subprocess.Popen([shutil.which(argv[0]) or argv[0], *argv[1:]],
                               env={**os.environ, HOLDS_SLOT: f'{os.environ.get(HOLDS_SLOT, "")} {mark}'},
                               creationflags=CREATE_SUSPENDED if os.name == 'nt' else 0,
                               start_new_session=os.name != 'nt')
    stop_job = None
    try:
        stop_job = windows_job(process)
        try:
            code = process.wait(timeout=minutes * 60)
        except subprocess.TimeoutExpired:
            say(f'NOT PASSED: stopped at the {minutes:g}-minute limit, so other runs can go on. Find what hangs, '
                'or give a longer --limit if it only needs more time')
            stop_command(process, mark, STOP_SECONDS, stop_job)
            return TIMED_OUT
    except BaseException:
        stop_command(process, mark, stop_job=stop_job)
        raise
    return code if code >= 0 else 128 - code


def run(config, args, root, head_sha=None, base_sha=None, canonical=False):
    sandbox = Sandbox(root)
    if not sandbox.available:
        if args.require_confined:
            print('fast-check: not run: this machine cannot confine it', file=sys.stderr)
            return UNCONFINED, False
        print('fast-check: running without a sandbox: it can reach your files, and only Linux '
              'stops processes that detach', file=sys.stderr)
    tree = copy_tree(root, base_sha or args.base, args.branch, commit=head_sha or 'HEAD', canonical=canonical)
    deadline = time.monotonic() + LIMIT_SECONDS
    try:
        for name in ('setup', 'command'):
            if name in config:
                run_step(name, config[name], tree, sandbox, deadline)
    finally:
        sandbox.stop_left()
    return 0, sandbox.available


@contextlib.contextmanager
def throwaway():
    root = None
    if sys.platform == 'darwin':
        try:
            root = tempfile.mkdtemp(prefix='fc.', dir='/tmp')
        except PermissionError:
            pass
    if root is None:
        root = tempfile.mkdtemp(prefix='fc.')
    root = os.path.realpath(root)
    try:
        yield root
    finally:
        if os.name != 'nt':
            subprocess.run(['chmod', '-R', 'u+rwX', root], capture_output=True)
        shutil.rmtree(root, ignore_errors=True)


def passed_dir():
    return os.path.join(os.path.expanduser('~'), SLOTS, PASSED)


def pass_key(head_sha, base_sha, branch, config):
    tree_sha = git('rev-parse', f'{head_sha}^{{tree}}')
    payload = json.dumps({'v': 2, 'tree': tree_sha, 'base': base_sha, 'head': canonical_head(head_sha, base_sha),
                          'branch': branch, 'config': config}, sort_keys=True, separators=(',', ':'))
    return hashlib.sha256(payload.encode('utf-8')).hexdigest()


def has_pass(key, require_confined):
    path = os.path.join(passed_dir(), f'{key}.json')
    try:
        if os.path.islink(path):
            return False
        with open(path, encoding='utf-8') as handle:
            data = json.load(handle)
    except (OSError, ValueError):
        return False
    at = data.get('at') if isinstance(data, dict) else None
    return (isinstance(data, dict) and data.get('v') == 2 and data.get('key') == key
            and isinstance(data.get('confined'), bool) and isinstance(at, (int, float))
            and not isinstance(at, bool) and math.isfinite(at)
            and (not require_confined or data['confined']) and 0 <= time.time() - at <= PASS_TTL_SECONDS)


def record_pass(key, confined):
    folder, now = passed_dir(), time.time()
    payload = json.dumps({'v': 2, 'key': key, 'confined': bool(confined), 'at': now}, sort_keys=True)
    with contextlib.suppress(OSError):
        os.makedirs(folder, exist_ok=True)
        temp = os.path.join(folder, f'.tmp-{secrets.token_hex(8)}')
        try:
            open(temp, 'w', encoding='utf-8').write(payload)
            os.replace(temp, os.path.join(folder, f'{key}.json'))
        except OSError:
            with contextlib.suppress(OSError):
                os.unlink(temp)
            raise
        for name in (n for n in os.listdir(folder) if n.endswith('.json')):
            with contextlib.suppress(OSError):
                entry = os.path.join(folder, name)
                if now - os.stat(entry).st_mtime > PASS_TTL_SECONDS:
                    os.unlink(entry)


def run_check(args, config=None, key=None, head_sha=None, base_sha=None, canonical=None):
    head_sha, base_sha = head_sha or git('rev-parse', 'HEAD'), base_sha or git('rev-parse', args.base)
    config = load_config(base_sha) if config is None else config
    canonical = is_ancestor(base_sha, head_sha) if canonical is None else canonical
    key = pass_key(head_sha, base_sha, args.branch, config) if canonical and key is None else key
    with throwaway() as root:
        code, confined = run(config, args, root, head_sha, base_sha, canonical)
    if code == 0:
        if canonical and key:
            record_pass(key, confined)
        say('passed')
    return code


def exit_code(script, commit, base, deadline):
    time_left(deadline)
    with throwaway() as root:
        sandbox = Sandbox(root, deadline)
        if not sandbox.available:
            raise Failed('this machine cannot confine a reviewer\'s script, so it did not run')
        setup = load_config(base, deadline).get('setup') if git('ls-tree', '--name-only', base, CONFIG, until=deadline) else None
        tree = copy_tree(root, base, 'main', commit, deadline)
        try:
            if setup:
                run_step('setup', setup, tree, sandbox, deadline)
            until = min(deadline, time.monotonic() + SCRIPT_SECONDS)
            return run_bash('-c', script, tree, sandbox, until, offline=True)[0]
        finally:
            sandbox.stop_left()


def reproduce(scripts, head, base):
    results = [{'head': None, 'base': None, 'result': 'not-run'} for _ in scripts]
    deadline = time.monotonic() + SCRIPTS_SECONDS
    try:
        with slot(deadline):
            for script, result in zip(scripts, results):
                try:
                    code = result['head'] = exit_code(script, head, base, deadline)
                    if code != REPRODUCED:
                        result['result'] = 'timed-out' if code is None else 'not-seen'
                        continue
                    code = result['base'] = exit_code(script, base, base, deadline)
                    result['result'] = ('timed-out' if code is None else 'on-base' if code == REPRODUCED else
                                        'confirmed' if code >= 0 else 'not-run')
                except (Failed, OSError, ValueError, subprocess.TimeoutExpired) as failure:
                    say(failure)
    except Failed as failure:
        say(failure)
    return results


def limit_minutes(text):
    minutes = float(text)
    if not 0 < minutes <= 24 * 60:
        raise ValueError
    return minutes


def main(argv=None):
    parser = argparse.ArgumentParser(
        description=f"Run the fast check that {CONFIG} at --base declares, on a copy of the current folder's HEAD, "
                    'or with --slot any command here as it is. Either way it first takes one of this '
                    f"machine's slots (--base has {MERGE_PRIORITY_SECONDS}s priority): {DEFAULT_SLOTS}, or the number in ~/{SLOTS}/slots.")
    parser.add_argument('--base')
    parser.add_argument('--branch', default='main', help='the default branch, which --base stands for in the copy')
    parser.add_argument('--require-confined', action='store_true',
                        help=f'exit {UNCONFINED} without running anything where macOS cannot confine the check')
    parser.add_argument('--slot', action='store_true', help='run the command after -- in a slot, without a copy')
    parser.add_argument('--limit', type=limit_minutes, metavar='MINUTES',
                        help=f'with --slot: stop the command after this long and exit {TIMED_OUT}; {SLOT_MINUTES} if not given')
    parser.add_argument('command', nargs='*')
    args = parser.parse_args(argv)
    if args.slot != bool(args.command) or args.slot == bool(args.base):
        parser.error('give either --base <commit> or --slot -- <command>')
    if args.limit and not args.slot:
        parser.error('--limit goes with --slot')
    try:
        if args.slot:
            with slot(merge=False):
                return run_command(args.command, args.limit or SLOT_MINUTES)
        head_sha, base_sha = git('rev-parse', 'HEAD'), git('rev-parse', args.base)
        config = load_config(base_sha)
        canonical = is_ancestor(base_sha, head_sha)
        key = pass_key(head_sha, base_sha, args.branch, config) if canonical else None
        if key and has_pass(key, args.require_confined):
            say(f'already passed ({key[:12]})')
            return 0
        with slot(merge=True):
            if key and has_pass(key, args.require_confined):
                say(f'already passed ({key[:12]})')
                return 0
            return run_check(args, config, key, head_sha, base_sha, canonical)
    except (Failed, OSError) as failure:
        say(failure)
        return 1


if __name__ == '__main__':
    signal.signal(signal.SIGTERM, lambda *_: sys.exit(128 + signal.SIGTERM))
    sys.exit(main())
