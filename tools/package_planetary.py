"""Package a Windows preview without installing it."""
from pathlib import Path
import argparse
import hashlib
import os
import re
import shutil
import subprocess
import tempfile
import zipfile

def sign_copy(source, thumbprint):
    """Sign only a disposable copy using a specific CurrentUser/My certificate."""
    if not re.fullmatch(r'[0-9a-fA-F]{40}', thumbprint):
        raise SystemExit('Expected the 40 hex digits of a code signing certificate thumbprint')
    sdk = Path(os.environ['ProgramFiles(x86)']) / 'Windows Kits/10/bin'
    tools = sorted(sdk.glob('10.0.*/x64/signtool.exe'), reverse=True)
    if not tools:
        raise SystemExit('Windows SDK x64 SignTool is required')
    with tempfile.TemporaryDirectory() as tmp:
        target = Path(tmp) / 'd3d11.dll'
        shutil.copyfile(source, target)
        try:
            subprocess.run([tools[0], 'sign', '/sha1', thumbprint, '/fd', 'SHA256',
                            '/tr', 'http://timestamp.digicert.com', '/td', 'SHA256', target],
                           check=True)
            subprocess.run([tools[0], 'verify', '/pa', '/all', '/tw', target], check=True)
        except subprocess.CalledProcessError as err:
            raise SystemExit(f'SignTool {err.cmd[1]} failed. No package was written.') from err
        return target.read_bytes()

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--sign', metavar='THUMBPRINT', help='Require trusted Windows signing and a timestamp')
args = parser.parse_args()
root=Path(__file__).resolve().parents[1]
out=root/'dist'
name='EDPlanetary-Effects-Preview-4'
dll=root/'build/native/edworld/edworld.dll'
if not dll.is_file():
    raise SystemExit('Build the project first')
if args.sign is not None:
    dll_data = sign_copy(dll, args.sign)
    out = out / 'signed'
else:
    dll_data = dll.read_bytes()
out.mkdir(exist_ok=True)
files={'START.html':root/'START.html', 'd3d11.dll':dll, 'edworld.ini':root/'packaging/edworld.ini',
       'SCIENCE-RU.md':root/'docs/SCIENCE-RU.md',
       'SCIENCE-EN.md':root/'docs/SCIENCE-EN.md',
       'preview.html':root/'docs/preview.html',
       'INSTALL-RU.md':root/'docs/INSTALL-RU.md','LICENSE':root/'LICENSE','NOTICE':root/'NOTICE'}
for f in sorted((root/'docs/preview').glob('*.png')):
    files['preview/'+f.name]=f
for f in (root/'media/licenses').rglob('*'):
    if f.is_file(): files['licenses/'+f.relative_to(root/'media/licenses').as_posix()]=f
def digest(b): return hashlib.sha256(b).hexdigest()
archive=out/(name+'-Windows.zip')
with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
    sums=''
    for dest,src in files.items():
        data=dll_data if dest=='d3d11.dll' else src.read_bytes()
        z.writestr(name+'/'+dest,data)
        sums+=digest(data)+'  '+dest+'\n'
    guide=(root/'README-EN.md').read_text(encoding='utf-8')
    instructions=guide[guide.index('## Install or update'):guide.index('## Contributors')]
    data=('# EDPlanetary Effects · Preview 4\n\n'+instructions.rstrip()+'\n').encode('utf-8')
    z.writestr(name+'/INSTALL-EN.md',data)
    sums+=digest(data)+'  INSTALL-EN.md\n'
    z.writestr(name+'/SHA256SUMS.txt',sums)
with zipfile.ZipFile(archive) as z:
    if z.testzip() is not None:
        raise SystemExit('ZIP integrity check failed')
    for dest,src in files.items():
        expected=dll_data if dest=='d3d11.dll' else src.read_bytes()
        if z.read(name+'/'+dest)!=expected:
            raise SystemExit('ZIP content mismatch: '+dest)
archive.with_suffix('.zip.sha256').write_text(digest(archive.read_bytes())+'  '+archive.name+'\n',encoding='ascii')
print(archive)
