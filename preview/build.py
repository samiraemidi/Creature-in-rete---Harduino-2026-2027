#!/usr/bin/env python3
import argparse, base64, functools, os, pathlib, shutil, subprocess, threading, time, http.server
root=pathlib.Path(__file__).resolve().parent.parent; p=root/'preview'
parser=argparse.ArgumentParser();parser.add_argument('--watch',action='store_true');a=parser.parse_args()
# On macOS use Homebrew LLVM + LLD rather than Apple clang.
clang=os.environ.get('CREATURE_CLANG')
if not clang and shutil.which('brew'):
    q=subprocess.run(['brew','--prefix','llvm'],capture_output=True,text=True)
    candidate=pathlib.Path(q.stdout.strip())/'bin/clang++'
    if q.returncode==0 and candidate.exists():clang=str(candidate)
clang=clang or shutil.which('clang++')
if not clang:raise SystemExit('Installare LLVM/LLD o impostare CREATURE_CLANG')
def build():
    cmd=[clang,'--target=wasm32','-O3','-ffreestanding','-fno-exceptions','-fno-rtti','-nostdlib','-I'+str(p/'wasm-include'),str(p/'bridge.cpp'),'-Wl,--no-entry','-Wl,--export-memory','-Wl,--allow-undefined']
    cmd+=['-Wl,--export='+x for x in ('reset','step','gesture','param','get','frame')];cmd+=['-o',str(p/'creature.wasm.tmp')]
    try:subprocess.run(cmd,check=True)
    except (subprocess.CalledProcessError,OSError) as e:print('Build fallita; preview precedente conservata:',e,flush=True);return False
    data=(p/'creature.wasm.tmp').read_bytes();(p/'creature.wasm.tmp').replace(p/'creature.wasm');ident=str(time.time_ns());html=(p/'template.html').read_text().replace('__WASM__',base64.b64encode(data).decode()).replace('__BUILD__',ident)
    (root/'CreatureLab.html.tmp').write_text(html);(root/'CreatureLab.html.tmp').replace(root/'CreatureLab.html');(root/'build-id.txt').write_text(ident);print('Preview ricompilata',flush=True);return True
ok=build()
if not a.watch:raise SystemExit(0 if ok else 1)
handler=functools.partial(http.server.SimpleHTTPRequestHandler,directory=str(root));server=http.server.ThreadingHTTPServer(('127.0.0.1',8765),handler);threading.Thread(target=server.serve_forever,daemon=True).start();print('Aprire http://127.0.0.1:8765/CreatureLab.html',flush=True)
files=[root/'CreatureLab/sveglio3_pcm.h',root/'CreatureLab/control_center.h',root/'CreatureLab/swarm_audio.h',root/'CreatureLab/fireflies.h',root/'CreatureLab/swarm_motion.h',root/'CreatureLab/creature.h',root/'CreatureLab/creature_lab_core.h',p/'bridge.cpp',p/'template.html',p/'wasm-include/math.h']; mt=lambda:tuple(f.stat().st_mtime_ns for f in files);last=mt()
try:
    while True:
        time.sleep(.6);now=mt()
        if now!=last:last=now;build()
except KeyboardInterrupt:server.shutdown()
