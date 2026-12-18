"""Package a Windows preview without installing it."""
from pathlib import Path
import hashlib
import zipfile

root=Path(__file__).resolve().parents[1]
out=root/'dist'
out.mkdir(exist_ok=True)
name='EDPlanetary-Effects-Preview-4'
dll=root/'build/native/edworld/edworld.dll'
if not dll.is_file():
    raise SystemExit('Build the project first')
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
        data=src.read_bytes()
        z.writestr(name+'/'+dest,data)
        sums+=digest(data)+'  '+dest+'\n'
    guide=(root/'README-EN.md').read_text(encoding='utf-8')
    instructions=guide[guide.index('## Install or update'):guide.index('## Contributors')]
    data=('# EDPlanetary Effects · Preview 4\n\n'+instructions.rstrip()+'\n').encode('utf-8')
    z.writestr(name+'/INSTALL-EN.md',data)
    sums+=digest(data)+'  INSTALL-EN.md\n'
    z.writestr(name+'/SHA256SUMS.txt',sums)
with zipfile.ZipFile(archive) as z:
    assert z.testzip() is None
    for dest,src in files.items():
        assert digest(z.read(name+'/'+dest))==digest(src.read_bytes())
archive.with_suffix('.zip.sha256').write_text(digest(archive.read_bytes())+'  '+archive.name+'\n',encoding='ascii')
print(archive)
