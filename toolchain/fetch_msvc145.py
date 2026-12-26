r"""Downloads the portable Visual C++ 14.52 (Visual Studio 2026 18.13, toolset v145) toolchain for
x86 and x64 with MFC / ATL and the Windows 10.0.26100 SDK into toolchain\msvc145 (nothing is
installed).

    python -I toolchain\fetch_msvc145.py

This is the default compiler of the repository. toolchain\env.cmd takes this folder when it exists
and an installed Visual Studio 2026 otherwise.

14.52 is the newest release toolset of that channel (it also carries 14.53, a preview).

The MSVC packages come from Microsoft's VisualStudio.vsman of the 18 stable channel, pinned by its
SHA-256; every package is checked against the SHA-256 the manifest gives for it (the VSIX packages
are zip files). The SDK comes from the official NuGet packages Microsoft.Windows.SDK.CPP / .CPP.x86
/ .CPP.x64, pinned by version; NuGet's own SHA-512 of each package is checked.
"""
import base64
import hashlib
import io
import json
import os
import shutil
import subprocess
import sys
import urllib.parse
import urllib.request
import zipfile
from concurrent.futures import ThreadPoolExecutor

VSMAN_URL = ('https://download.visualstudio.microsoft.com/download/pr/'
             '9c7f87fc-cb71-46b9-8031-d25fdb20ff5a/'
             'f20d9f1ee37641a79e4ae049ae4fbb8727d65aee2837e5609caf84623d8bb70f/VisualStudio.vsman')
VSMAN_SHA = '3f82f14d31c63915cdf1e3caee5c562bb937727423e0d557abe52594addfc29f'

VSIX = ['Microsoft.VC.14.52.' + name for name in (
    'Tools.HostX64.TargetX86.base', 'Tools.HostX64.TargetX86.Res.base',
    'Tools.HostX64.TargetX64.base', 'Tools.HostX64.TargetX64.Res.base',
    'CRT.Headers.base', 'CRT.Source.base',
    'CRT.x86.Desktop.base', 'CRT.x86.Store.base',     # Store: oldnames.lib, legacy_stdio_*.lib
    'CRT.x64.Desktop.base', 'CRT.x64.Store.base',
    'ATL.Headers.base', 'ATL.X86.base', 'ATL.X64.base',
    'MFC.Headers.base', 'MFC.X86.base', 'MFC.X64.base',
    'MFC.MBCS.base', 'MFC.MBCS.X64.base')]

SDK_VERSION = '10.0.26100.9457'
SDK_DIR = '10.0.26100.0'
NUGET = 'https://api.nuget.org/v3-flatcontainer/%s/%s/%s.%s.nupkg'
NUGET_LEAF = 'https://api.nuget.org/v3/registration5-gz-semver2/%s/%s.json'
SDK_NUPKG = {   # package: {folder in the package: folder below "Windows Kits\10"}
    'microsoft.windows.sdk.cpp': {
        'c/Include/%s/' % SDK_DIR: 'Include/%s/' % SDK_DIR,
        'c/bin/%s/x64/' % SDK_DIR: 'bin/%s/x64/' % SDK_DIR},   # rc.exe, mt.exe
    'microsoft.windows.sdk.cpp.x86': {
        'c/ucrt/x86/': 'Lib/%s/ucrt/x86/' % SDK_DIR, 'c/um/x86/': 'Lib/%s/um/x86/' % SDK_DIR},
    'microsoft.windows.sdk.cpp.x64': {
        'c/ucrt/x64/': 'Lib/%s/ucrt/x64/' % SDK_DIR, 'c/um/x64/': 'Lib/%s/um/x64/' % SDK_DIR},
}

HERE = os.path.dirname(os.path.abspath(__file__))
DST = os.path.join(HERE, 'msvc145')
DL = os.path.join(HERE, '_dl145')


def get(url):
    return urllib.request.urlopen(url, timeout=300).read()


def fetch(url, digest, kind='sha256'):
    """The bytes of url, cached in DL by their hash; a wrong hash stops the script."""
    path = os.path.join(DL, digest.lower()[:64])
    if not os.path.exists(path):
        data = get(url)
        with open(path + '.part', 'wb') as f:
            f.write(data)
        os.replace(path + '.part', path)
    with open(path, 'rb') as f:
        data = f.read()
    got = hashlib.new(kind, data).hexdigest()
    if got != digest.lower():
        os.remove(path)
        raise SystemExit('fetch_msvc145: %s mismatch for %s: %s' % (kind, url, got))
    return data


def unzip(data, folders, unquote=False):
    """Writes the members of the zip below each folder of folders to its folder below DST."""
    with zipfile.ZipFile(io.BytesIO(data)) as z:
        for member in z.namelist():
            if member.endswith('/'):
                continue
            name = urllib.parse.unquote(member) if unquote else member
            for src, dst in folders.items():
                if name.startswith(src):
                    out = os.path.normpath(os.path.join(DST, *(dst + name[len(src):]).split('/')))
                    if not out.startswith(DST + os.sep):
                        raise SystemExit('fetch_msvc145: unsafe path %s' % member)
                    os.makedirs(os.path.dirname(out), exist_ok=True)
                    with open(out, 'wb') as f:
                        f.write(z.read(member))
                    break


def nuget_sha512(package):
    """The SHA-512 nuget.org publishes for the pinned version (its catalog entry)."""
    import gzip

    def load(url):
        data = get(url)
        return json.loads(gzip.decompress(data) if data[:2] == b'\x1f\x8b' else data)
    entry = load(load(NUGET_LEAF % (package, SDK_VERSION))['catalogEntry'])
    if entry['packageHashAlgorithm'] != 'SHA512':
        raise SystemExit('fetch_msvc145: no SHA512 for %s' % package)
    return base64.b64decode(entry['packageHash']).hex()


def main():
    os.makedirs(DL, exist_ok=True)
    os.makedirs(DST, exist_ok=True)
    packages = {}
    for p in json.loads(fetch(VSMAN_URL, VSMAN_SHA))['packages']:
        if p.get('language') in (None, 'neutral', 'en-US'):
            packages.setdefault(p['id'].lower(), p)

    def vsix(pid):
        for pay in packages[pid.lower()]['payloads']:
            unzip(fetch(pay['url'], pay['sha256']), {'Contents/': ''}, unquote=True)
        print('vsix ', pid, flush=True)

    def sdk(package):
        data = fetch(NUGET % (package, SDK_VERSION, package, SDK_VERSION), nuget_sha512(package), 'sha512')
        unzip(data, {src: 'Windows Kits/10/' + dst for src, dst in SDK_NUPKG[package].items()})
        print('nuget', package, SDK_VERSION, flush=True)

    with ThreadPoolExecutor(6) as pool:
        jobs = [pool.submit(vsix, pid) for pid in VSIX] + [pool.submit(sdk, p) for p in SDK_NUPKG]
        for job in jobs:
            job.result()

    # vctip.exe is the telemetry tool cl starts in the background; the build does not need it
    for root, _, names in os.walk(DST):
        for n in names:
            if n.lower() == 'vctip.exe':
                os.remove(os.path.join(root, n))

    tools = os.path.join(DST, 'VC', 'Tools', 'MSVC')
    version = max(os.listdir(tools), key=lambda v: [int(x) for x in v.split('.')])
    with open(os.path.join(DST, 'version.txt'), 'w') as f:   # read by toolchain\env.cmd
        f.write(version + '\n')
    for arch in ('x86', 'x64'):
        cl = os.path.join(tools, version, 'bin', 'Hostx64', arch, 'cl.exe')
        print(subprocess.run([cl], capture_output=True, text=True).stderr.splitlines()[0])
    shutil.rmtree(DL)
    print('OK: toolchain in', DST)


if __name__ == '__main__':
    main()
