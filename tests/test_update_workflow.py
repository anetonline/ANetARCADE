"""Upgrades an installed 1.x through its own updater, with a stand-in for the update site and a key made for the test.
Run util/make_release.sh first.  test_update_workflow.py [ANetARCADE-UPDATE of 1.3.0]: with that updater instead of ours."""
import hashlib,os,re,subprocess,sys,tempfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
VER=re.search(r'ARCADE_VERSION "(.*?)"',(ROOT/'src/version.h').read_text())[1]
with tempfile.TemporaryDirectory() as td:
 d=Path(td);KEY=d/'fixture-private.pem';subprocess.run(['openssl','genpkey','-algorithm','RSA','-pkeyopt','rsa_keygen_bits:3072','-out',str(KEY)],check=True,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL);pub=subprocess.check_output(['openssl','pkey','-in',str(KEY),'-pubout']).decode().strip();site=d/'site';site.mkdir();dest=d/'installed';dest.mkdir();mock=d/'bin';mock.mkdir()
 payload=(ROOT/f'releases/anetarcade_v{VER}/updates/anetarcade-{VER}-linux-x64-setup.sh').read_bytes()
 (site/'setup.sh').write_bytes(payload)
 body=('game=anetarcade\nplatform=linux-x64\nversion='+VER+'\nurl=https://scores.a-net.online/updates/packages/setup.sh\nsize='+str(len(payload))+'\nsha256='+hashlib.sha256(payload).hexdigest()+'\nnotes=Seasonal release\n').encode()
 (site/'linux-x64.txt').write_bytes(body)
 subprocess.run(['openssl','dgst','-sha256','-sign',str(KEY),'-out',str(site/'linux-x64.sig'),str(site/'linux-x64.txt')],check=True)
 (mock/'curl').write_text('#!/usr/bin/env python3\nimport os,sys,shutil\na=sys.argv[1:];out=a[a.index("--output")+1];name=a[-1].rsplit("/",1)[-1];shutil.copyfile(os.path.join(os.environ["FIXTURE"],name),out)\n');(mock/'curl').chmod(0o755)
 updater=Path(sys.argv[1]).read_text() if len(sys.argv)>1 else (ROOT/'updater/ANetARCADE-UPDATE').read_text().replace('__PLATFORM__','linux-x64').replace('__VERSION__',VER).replace('__PUBLIC_KEY__',(ROOT/'updater/release-public.pem').read_text().strip());updater=re.sub(r'-----BEGIN PUBLIC KEY-----.*?-----END PUBLIC KEY-----',pub,updater,flags=re.S);(dest/'ANetARCADE-UPDATE').write_text(updater);(dest/'ANetARCADE-UPDATE').chmod(0o755)
 (dest/'anetarcade.cfg').write_bytes(b'{"bbs_name":"Existing BBS","secret":"keep-config"}\n')
 (dest/'chat.json').write_bytes(b'{"enabled":true,"secret":"keep-chat"}\n')
 (dest/'data').mkdir();(dest/'data/profile.tsv').write_bytes(b'keep-profile\n')
 (dest/'anetarcade').write_bytes(b'OLD GAME');(dest/'release.version').write_text('1.3.0\n')
 originals={f:f.read_bytes() for f in (dest/'anetarcade.cfg',dest/'chat.json',dest/'data/profile.tsv')}
 env=os.environ.copy();env.update(PATH=str(mock)+':'+env['PATH'],FIXTURE=str(site))
 def run(answer='N\n',args=[]):return subprocess.run([str(dest/'ANetARCADE-UPDATE'),*args],input=answer,text=True,env=env,capture_output=True)
 r=run(args=['--check']);assert r.returncode==0 and 'Available: '+VER in r.stdout,r.stdout+r.stderr
 assert (dest/'anetarcade').read_bytes()==b'OLD GAME'
 (site/'linux-x64.txt').write_bytes(body+b'tamper=x\n');r=run('Y\n');assert r.returncode!=0 and 'signature rejected' in (r.stdout+r.stderr).lower(),r.stdout+r.stderr
 (site/'linux-x64.txt').write_bytes(body)
 # A real process with ANetARCADE comm simulates an active caller.
 busy=subprocess.Popen(['python3','-c','import ctypes,time;ctypes.CDLL(None).prctl(15,b"anetarcade",0,0,0);print("ready",flush=True);time.sleep(30)'],stdout=subprocess.PIPE,text=True)
 assert busy.stdout.readline().strip()=='ready'
 try:r=run('Y\n');assert r.returncode!=0 and 'session is active' in r.stdout,r.stdout+r.stderr
 finally:busy.terminate();busy.wait()
 assert not (dest/'.anetarcade-maintenance').exists() and (dest/'anetarcade').read_bytes()==b'OLD GAME'
 (site/'setup.sh').write_bytes(payload+b'tamper');r=run('Y\n');assert r.returncode!=0 and 'mismatch' in (r.stdout+r.stderr),r.stdout+r.stderr
 (site/'setup.sh').write_bytes(payload)
 # Force a late install failure; verify already-replaced binaries roll back.
 (dest/'README.md').mkdir();r=run('Y\n');assert r.returncode!=0 and 'restored previous files' in r.stderr,r.stdout+r.stderr
 assert (dest/'anetarcade').read_bytes()==b'OLD GAME' and (dest/'release.version').read_text()=='1.3.0\n'
 (dest/'README.md').rmdir()
 r=run('Y\n');assert r.returncode==0,r.stdout+r.stderr
 assert (dest/'anetarcade').read_bytes()!=b'OLD GAME' and (dest/'release.version').read_text()==VER+'\n'
 assert (dest/'docs/INTERBBS-SCORES.txt').is_file() and (dest/'docs/ONLINE-UPDATES.txt').is_file()
 for f,b in originals.items():assert f.read_bytes()==b,f
 assert not (dest/'.anetarcade-maintenance').exists()
 r=run(args=['--check']);assert r.returncode==0 and 'Up to date' in r.stdout,r.stdout+r.stderr
 v=subprocess.run([str(dest/'anetarcade'),'--version'],capture_output=True,text=True);assert VER in v.stdout,v
 print('PASS: signed release check, tampered manifest, active caller gate, hash/size rejection, rollback, successful upgrade, preserved data and current-version check')
