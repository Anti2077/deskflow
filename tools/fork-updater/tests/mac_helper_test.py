#!/usr/bin/env python3
# SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
# SPDX-License-Identifier: MIT
# Uses a tiny fixture app in a temporary directory, never the installed Deskflow.
import hashlib,json,os,pathlib,plistlib,shutil,subprocess,tempfile
root=pathlib.Path(tempfile.mkdtemp(prefix='deskflow-updater-regression-'))
shutil.copy2(pathlib.Path(__file__).resolve().parents[1]/'deskflow-updater', root/'helper.sh')
def run(*args, **kwargs):
 return subprocess.run([str(a) for a in args],check=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,**kwargs).stdout.decode()
(root/'fixture.c').write_text('int main(void) { return 0; }\n')
run('/usr/bin/clang',root/'fixture.c','-o',root/'fixture')
def app(path, version):
 (path/'Contents/MacOS').mkdir(parents=True)
 shutil.copy2(root/'fixture',path/'Contents/MacOS/Deskflow')
 (path/'Contents/Info.plist').write_bytes(plistlib.dumps(dict(CFBundleIdentifier='org.deskflow.deskflow',CFBundleExecutable='Deskflow',CFBundlePackageType='APPL',CFBundleVersion=version,CFBundleShortVersionString=version)))
 run('/usr/bin/codesign','--force','--deep','--sign','-',path)
volume=root/'volume'; app(volume/'Deskflow.app','1.27.0.36')
package=root/'fixture update.dmg'
run('/usr/bin/hdiutil','create','-volname','Deskflow Updater Fixture','-srcfolder',volume,'-ov','-format','UDZO',package)
digest=hashlib.sha256(package.read_bytes()).hexdigest()
results=[]
for name,expected,digest_arg,version,rollback in [
 ('verified replacement',True,digest,'1.27.0.36',False),
 ('wrong digest keeps old app',False,'0'*64,'1.27.0.36',False),
 ('wrong bundle version keeps old app',False,digest,'1.27.0.37',False),
 ('launch failure rolls back',False,digest,'1.27.0.36',True)]:
 case=root/name; case.mkdir()
 target=case/'Deskflow.app'; app(target,'1.27.0.35')
 env=os.environ.copy(); env['HOME']=str(case/'home')
 helper=root/'helper.sh'
 if rollback:
  helper=case/'injected-open-failure.sh'
  text=(root/'helper.sh').read_text()
  old='/usr/bin/open -n "$target"\nsuccess=true'
  assert old in text
  helper.write_text(text.replace(old,'/usr/bin/false\nsuccess=true'))
 result=subprocess.run(['/bin/sh',str(helper),'--package',str(package),'--sha256',digest_arg,'--version',version,'--pid','2147483647','--target',str(target)],env=env,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=60)
 actual=plistlib.loads((target/'Contents/Info.plist').read_bytes())['CFBundleVersion']
 assert (result.returncode==0)==expected,(name,result.returncode,result.stdout)
 assert actual==('1.27.0.36' if expected else '1.27.0.35'),(name,actual)
 results.append(dict(name=name,exit_code=result.returncode,installed_version=actual))
# Reject mounted DMG and non-app targets before shutdown.
result=subprocess.run(['/bin/sh',str(root/'helper.sh'),'--preflight','--target','/Volumes/Fixture/Deskflow.app'],stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
assert result.returncode != 0
results.append(dict(name='mounted volume rejected',exit_code=result.returncode))
(root/'results.json').write_text(json.dumps(results,indent=2))
print(json.dumps(results,indent=2))
