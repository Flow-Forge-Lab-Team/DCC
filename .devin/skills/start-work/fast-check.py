#!/usr/bin/env python3
import argparse
import contextlib
import ctypes
import functools
import json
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
DEFAULT_SLOTS = 2
POLL_SECONDS = 1
REPORT_SECONDS = 60
HOLDS_SLOT = 'FAST_CHECK_HOLDS_SLOT'
PR_SET_CHILD_SUBREAPER = 36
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


def wait_for_slot(handles, until=None):
    start = time.monotonic()
    report = 0
    while not any(map(lock, handles)):
        waited = time.monotonic() - start
        if until and time.monotonic() > until:
            raise Failed(f'no slot came free in {waited:.0f}s')
        if waited >= report:
            say(f'all {len(handles)} slots on this machine are busy, waited {waited:.0f}s')
            report += REPORT_SECONDS
        time.sleep(POLL_SECONDS)
    if report:
        say(f'got a slot after waiting {time.monotonic() - start:.0f}s')


@contextlib.contextmanager
def slot(until=None):
    with contextlib.ExitStack() as held:
        if not os.environ.get(HOLDS_SLOT):
            folder = os.path.join(os.path.expanduser('~'), SLOTS)
            try:
                os.makedirs(folder, exist_ok=True)
                handles = [held.enter_context(open(os.path.join(folder, f'slot-{n}'), 'a'))
                           for n in range(1, slot_limit(folder) + 1)]
                wait_for_slot(handles, until)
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
                     'and may have a "setup" string and nothing else')
    return config


def git(*args, cwd=None, until=None):
    done = subprocess.run(['git', '-c', 'core.hooksPath=/dev/null', *args], cwd=cwd, capture_output=True,
                          encoding='utf-8', timeout=time_left(until))
    if done.returncode:
        raise Failed(f'git {args[0]} failed: {done.stderr.strip()}')
    return done.stdout.strip()


def copy_tree(root, base, branch, commit='HEAD', until=None):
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
    run_git('checkout', '--quiet', '--detach', head, cwd=tree)
    return tree


def descendants():
    children = {}
    for name in os.listdir('/proc') if os.path.isdir('/proc/self') else ():
        try:
            with open(f'/proc/{name}/stat', 'rb') as stat:
                state, parent = stat.read().rpartition(b')')[2].split()[:2]
        except OSError:
            continue
        if name.isdigit() and state not in (b'Z', b'X'):
            children.setdefault(int(parent), []).append(int(name))
    found, waiting = set(), [os.getpid()]
    while waiting:
        new = children.get(waiting.pop(), [])
        found.update(new)
        waiting += new
    return found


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
        if sys.platform == 'linux':
            ctypes.CDLL(None).prctl(PR_SET_CHILD_SUBREAPER, 1, 0, 0, 0)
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


def stop_tree(process):
    if os.name == 'nt':
        subprocess.run(['taskkill', '/T', '/F', '/PID', str(process.pid)], capture_output=True)
    else:
        try:
            os.killpg(process.pid, signal.SIGKILL)
        except (ProcessLookupError, PermissionError):
            pass
    process.wait()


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


def run_command(argv):
    process = subprocess.Popen([shutil.which(argv[0]) or argv[0], *argv[1:]],
                               env={**os.environ, HOLDS_SLOT: '1'}, start_new_session=os.name != 'nt')
    try:
        code = process.wait()
    except BaseException:
        stop_tree(process)
        raise
    return code if code >= 0 else 128 - code


def run(config, args, root):
    sandbox = Sandbox(root)
    if not sandbox.available:
        if args.require_confined:
            print('fast-check: not run: this machine cannot confine it', file=sys.stderr)
            return UNCONFINED
        print('fast-check: running without a sandbox: it can reach your files, and only Linux '
              'stops processes that detach', file=sys.stderr)
    tree = copy_tree(root, args.base, args.branch)
    deadline = time.monotonic() + LIMIT_SECONDS
    try:
        for name in ('setup', 'command'):
            if name in config:
                run_step(name, config[name], tree, sandbox, deadline)
    finally:
        sandbox.stop_left()
    return 0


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


def run_check(args):
    with throwaway() as root:
        code = run(load_config(args.base), args, root)
    if code == 0:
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


def main(argv=None):
    parser = argparse.ArgumentParser(
        description=f"Run the fast check that {CONFIG} at --base declares, on a copy of the current folder's HEAD, "
                    'or with --slot any command here as it is. Either way it first takes one of this '
                    f"machine's slots: {DEFAULT_SLOTS}, or the number in ~/{SLOTS}/slots.")
    parser.add_argument('--base')
    parser.add_argument('--branch', default='main', help='the default branch, which --base stands for in the copy')
    parser.add_argument('--require-confined', action='store_true',
                        help=f'exit {UNCONFINED} without running anything where macOS cannot confine the check')
    parser.add_argument('--slot', action='store_true', help='run the command after -- in a slot, without a copy or limit')
    parser.add_argument('command', nargs='*')
    args = parser.parse_args(argv)
    if args.slot != bool(args.command) or args.slot == bool(args.base):
        parser.error('give either --base <commit> or --slot -- <command>')
    try:
        with slot():
            return run_command(args.command) if args.slot else run_check(args)
    except (Failed, OSError) as failure:
        say(failure)
        return 1


if __name__ == '__main__':
    signal.signal(signal.SIGTERM, lambda *_: sys.exit(128 + signal.SIGTERM))
    sys.exit(main())
