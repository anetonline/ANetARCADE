import importlib.util,json,os,shutil,sqlite3,subprocess,tempfile,threading
from pathlib import Path
import argparse
p=argparse.ArgumentParser();p.add_argument('driver');p.add_argument('hub');args=p.parse_args()
spec=importlib.util.spec_from_file_location('hub',args.hub);hub=importlib.util.module_from_spec(spec);spec.loader.exec_module(hub)
with tempfile.TemporaryDirectory() as td:
 d=Path(td);key='a'*64;peers=d/'peers.json';peers.write_text(json.dumps({'Test BBS':{'secret':key,'games':['anetarcade']}}));cfg={'database':str(d/'scores.sqlite'),'enrollment_database':str(peers),'listen':'127.0.0.1','port':0,'auto_games':True}
 server=hub.make_server(cfg);thread=threading.Thread(target=server.serve_forever,daemon=True);thread.start()
 client=d/'client';client.mkdir();(client/'chat.json').write_text(json.dumps({'enabled':True,'bbs':'Test BBS','secret':key,'url':'https://chat.a-net.online'}));(client/'chat.json').chmod(0o640)
 fake=d/'bin';fake.mkdir();curl=shutil.which('curl');(fake/'curl').write_text('#!/usr/bin/env python3\nimport os,sys\na=sys.argv[1:];a[a.index("--proto")+1]="=http"\na=[s.replace("https://scores.a-net.online","http://127.0.0.1:'+str(server.server_port)+'") for s in a]\nos.execv('+repr(curl)+',['+repr(curl)+']+a)\n');(fake/'curl').chmod(0o755)
 try:
  result=subprocess.run([str(Path(args.driver).resolve())],cwd=client,env={**os.environ,'PATH':str(fake)+':'+os.environ['PATH']},input='Y\n',text=True,capture_output=True,timeout=30);print(result.stdout);assert result.returncode==0,result.stderr
  assert (client/'scores.json').stat().st_mode&0o777==0o640
  with sqlite3.connect(d/'scores.sqlite') as db:
   rows=db.execute('select game,player,score from scores where mode="story" order by game').fetchall();assert len(rows)==6;assert all(r[1]=='TestPlayer' for r in rows);assert db.execute('select count(*) from events').fetchone()[0]==8,'events';assert db.execute('select game,score from daily_scores').fetchall()==[('anetarcade-pong',77)]
  # Offline replay stays queued rather than discarding the new scores.
  (fake/'curl').write_text('#!/bin/sh\nexit 7\n')
  result=subprocess.run([str(Path(args.driver).resolve())],cwd=client,env={**os.environ,'PATH':str(fake)+':'+os.environ['PATH']},input='Y\n',text=True,capture_output=True,timeout=10);assert result.returncode==3,result.returncode
  assert len(list((client/'data/interbbs-queue').glob('*.json')))==8
  print('PASS: hub stores separate game boards; offline scores retained; credential file permissions preserved')
 finally:server.shutdown();server.server_close();thread.join()
