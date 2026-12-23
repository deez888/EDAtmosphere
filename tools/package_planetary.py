"""Build the EDPlanetaryFX Windows x64 setup EXE and manual ZIP."""
from pathlib import Path
import argparse
import hashlib
import os
import re
import shutil
import struct
import subprocess
import tempfile
import zipfile


def digest(data):
    return hashlib.sha256(data).hexdigest()


def verify_x64(data):
    if data[:2] != b'MZ' or len(data) < 64:
        raise ValueError('Expected a Windows PE binary')
    offset, = struct.unpack_from('<I', data, 60)
    if data[offset:offset+6] != b'PE\0\0\x64\x86':
        raise ValueError('Expected a Windows x64 binary')
    private = r'[a-z]:[\\/](?:Users|Documents and Settings)[\\/]'
    if any(re.search(private, data.decode(enc, errors='ignore'), re.I) for enc in ('latin1','utf-16le')):
        raise ValueError('Binary contains a user-profile path')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output-dir', type=Path)
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    out = args.output_dir.resolve() if args.output_dir else root/'dist'
    version = (root/'VERSION').read_text(encoding='ascii').strip()
    if not re.fullmatch(r'\d+\.\d+\.\d+(?:-[0-9A-Za-z.-]+)?', version):
        raise SystemExit('Invalid VERSION')
    name = 'EDPlanetaryFX-'+version
    compiler = Path(os.environ['SystemRoot'])/'Microsoft.NET/Framework64/v4.0.30319/csc.exe'
    dll = (root/'build/native/edworld/edworld.dll').read_bytes()
    verify_x64(dll)
    if b'Save to INI' not in dll or version.encode('ascii')+b'\0' not in dll:
        raise SystemExit('Expected the current Release DLL with the settings menu')
    ini = (root/'packaging/edworld.ini').read_bytes().rstrip()
    profile = (b'quality_preset = 1\r\nclouds_mode = 0\r\nclouds_steps = 24\r\n'
               b'clouds_far_steps = 6\r\nclouds_max_steps = 72\r\n'
               b'clouds_detail_range = 300000\r\nclouds_half_resolution = 1\r\n')
    ini = ini+b'\r\n\r\n'+profile
    notices = {key: (root/key).read_bytes() for key in ('LICENSE','NOTICE')}
    for license in sorted((root/'media/licenses').iterdir()):
        if license.is_file():
            notices['licenses/'+license.name] = license.read_bytes()
    files = {'Manual/Standalone/d3d11.dll': dll, 'Manual/Standalone/edworld.ini': ini,
             'Manual/edloader/EDPlanetaryFX.dll': dll, 'Manual/edloader/edworld.ini': ini,
             **notices}
    for doc in ('INSTALL-RU.md','INSTALL-EN.md','SETTINGS-RU.md'):
        files[doc] = (root/'docs'/doc).read_bytes()
    files['VERSION'] = (version+'\n').encode('ascii')
    files['SHA256SUMS.txt'] = ''.join(digest(data)+'  '+path+'\n' for path,data in files.items()).encode('utf-8')

    with tempfile.TemporaryDirectory() as work:
        stage = Path(work)
        resources = {
            'EDPlanetaryFX.dll': dll, 'edworld.ini': ini, 'Version': files['VERSION'],
            'KnownReleases': (root/'packaging/known-release-dlls.txt').read_bytes(),
            'Credits': b'\n\n'.join(path.encode()+b'\n'+data for path,data in notices.items()),
        }
        options = []
        for index,(key,value) in enumerate(resources.items()):
            filename = 'resource-'+str(index)
            (stage/filename).write_bytes(value)
            options.append('/resource:'+filename+','+key)
        setup_name = name+'-Setup-x64.exe'
        (stage/'Version.cs').write_text(
            '[assembly: System.Reflection.AssemblyFileVersion("'+version.split('-')[0]+'.0")]\n'
            '[assembly: System.Reflection.AssemblyInformationalVersion("'+version+'")]\n',
            encoding='ascii')
        subprocess.run([compiler, '/nologo', '/target:winexe', '/platform:x64', '/optimize+',
                        '/codepage:65001', '/out:'+setup_name,
                        '/win32manifest:'+str(root/'packaging/setup.manifest'),
                        '/reference:System.Windows.Forms.dll', '/reference:System.Drawing.dll',
                        '/reference:System.Web.Extensions.dll', *options, stage/'Version.cs',
                        root/'packaging/Installer.cs', root/'packaging/SetupWindow.cs'],
                       cwd=stage, check=True)
        setup = stage/setup_name
        payload = setup.read_bytes()
        verify_x64(payload)
        if dll not in payload or ini not in payload:
            raise SystemExit('Setup resources differ from manual payload')
        archive = stage/(name+'-Manual-Windows-x64.zip')
        with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
            for path,data in files.items():
                entry = zipfile.ZipInfo(name+'/'+path)
                z.writestr(entry,data,compress_type=zipfile.ZIP_DEFLATED)
        with zipfile.ZipFile(archive) as z:
            if z.testzip() is not None or any(z.read(name+'/'+path)!=data for path,data in files.items()):
                raise SystemExit('ZIP integrity check failed')
        out.mkdir(parents=True,exist_ok=True)
        for artifact in (setup,archive):
            target = out/artifact.name
            shutil.copyfile(artifact,target)
            target.with_name(target.name+'.sha256').write_text(
                digest(target.read_bytes())+'  '+target.name+'\n',encoding='ascii')
            print(target)


if __name__ == '__main__':
    main()
