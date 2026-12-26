r"""Downloads D3DX 9 for the 64-bit client (build.cmd ARCH=x64 client) into toolchain\d3dx:

    python -I toolchain\fetch_d3dx.py

The static d3dx9.lib of the 32-bit client comes from the DirectX 9.0 SDK, which has no 64-bit
libraries. The last D3DX 9 (d3dx9_43.dll, DirectX SDK of June 2010) does. Microsoft publishes its
headers, import libraries and DLLs as the NuGet package Microsoft.DXSDK.D3DX, pinned here by its
version and SHA-256. The other DirectX headers and libraries are in the Windows SDK.

    toolchain\d3dx\Include       d3dx9*.h
    toolchain\d3dx\Lib\x64       d3dx9.lib
    toolchain\d3dx\bin\x64       D3DX9_43.dll, which the 64-bit client needs next to it
"""
import hashlib
import io
import os
import sys
import urllib.request
import zipfile

URL = ('https://api.nuget.org/v3-flatcontainer/microsoft.dxsdk.d3dx/9.29.952.8/'
       'microsoft.dxsdk.d3dx.9.29.952.8.nupkg')
SHA256 = 'ead0906ae8a26c18a7525da7490127a2110f7c58f18293738283e30e97c6ea4b'
FOLDERS = {'build/native/include/': 'Include', 'build/native/release/lib/x64/': 'Lib/x64',
           'build/native/release/bin/x64/': 'bin/x64'}
DST = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'd3dx')


def main():
    data = urllib.request.urlopen(URL, timeout=300).read()
    got = hashlib.sha256(data).hexdigest()
    if got != SHA256:
        sys.exit('fetch_d3dx: SHA-256 mismatch: %s' % got)
    count = 0
    with zipfile.ZipFile(io.BytesIO(data)) as z:
        for member in z.namelist():
            folder, name = member.rsplit('/', 1) if '/' in member else ('', member)
            target = FOLDERS.get(folder + '/')
            if not target or not name.lower().startswith(('d3dx9', 'rmxf')):
                continue
            os.makedirs(os.path.join(DST, target), exist_ok=True)
            with open(os.path.join(DST, target, name), 'wb') as f:
                f.write(z.read(member))
            count += 1
    print('OK: %d files in %s' % (count, DST))


if __name__ == '__main__':
    main()
