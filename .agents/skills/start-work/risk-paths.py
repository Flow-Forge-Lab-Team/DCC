import fnmatch
import json
import re

CONFIG = '.risk-paths.json'


def parse(text):
    try:
        entries = json.loads(text)
    except ValueError as error:
        raise ValueError(f'{CONFIG} on the default branch is not JSON: {error}')
    if not isinstance(entries, list) or not entries or not all(
            isinstance(entry, str) and entry == entry.strip() and entry.strip('/') and not entry.startswith(('/', './'))
            for entry in entries):
        raise ValueError(f'{CONFIG} on the default branch must be a list of paths from the repo root, such as "deploy/"')
    return entries


def risky(entries, changed):
    for path in changed:
        for entry in [CONFIG, *entries]:
            folder = entry.rstrip('/')
            if path == folder or path.startswith(folder + '/') or (
                    re.search(r'[*?\[]', folder) and
                    (fnmatch.fnmatchcase(path, folder) or fnmatch.fnmatchcase(path, folder + '/*'))):
                return path
    return None


def shown(path):
    return re.sub(r'[^A-Za-z0-9._/+-]+', '-', path)[:60]
