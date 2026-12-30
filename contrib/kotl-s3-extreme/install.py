#!/usr/bin/env python3
"""Install the Kotl driver into an existing Win3.1 directory, with rollback."""
import argparse,datetime,json,shutil,sys
from pathlib import Path
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
from progman_groups import plan as plan_groups
FILES=('KOTLS3.DRV','WINVBE.386','VDDVGA30.386','WVB30.3GR','WVBCOLOR.2GR')
def child(parent,name):
 return next((p for p in parent.iterdir() if p.name.casefold()==name.casefold()),parent/name)
def set_keys(text,section,values,extra_device=None):
 lines=text.splitlines(); start=None;end=len(lines)
 for i,line in enumerate(lines):
  if line.strip().lower()=='['+section.lower()+']':start=i+1;break
 if start is None:
  lines+=['','['+section+']'];start=len(lines);end=start
 else:
  for i in range(start,len(lines)):
   if lines[i].strip().startswith('['):end=i;break
 body=lines[start:end];seen=set();new=[]
 for line in body:
  key=line.split('=',1)[0].strip().lower() if '=' in line and not line.lstrip().startswith(';') else None
  if key in values:
   if key not in seen:new.append(key+'='+values[key]);seen.add(key)
  else:new.append(line)
 for key,value in values.items():
  if key not in seen:new.append(key+'='+value)
 if extra_device and not any(l.strip().lower()=='device='+extra_device.lower() for l in new):new.append('device='+extra_device)
 return '\n'.join(lines[:start]+new+lines[end:])+'\n'
def install(root):
 root=root.resolve();win=child(root,'WINDOWS');system=child(win,'SYSTEM');ini=child(win,'SYSTEM.INI')
 if not ini.is_file():raise SystemExit('Windows SYSTEM.INI not found: '+str(ini))
 if not all((HERE/'driver'/f).is_file() for f in FILES):raise SystemExit('Incomplete driver package')
 group_writes,group_report=plan_groups(root,32)
 backup=root/'KOTLBAK'/datetime.datetime.now().strftime('%Y%m%d-%H%M%S-%f');backup.mkdir(parents=True)
 targets=[ini]+[child(system,f) for f in FILES]
 # Program Manager can rewrite group icons when the display driver changes.
 targets += [p for p in win.iterdir() if p.suffix.casefold()=='.grp' or p.name.casefold()=='progman.ini']
 targets += [p for p in group_writes if p not in targets]
 manifest=[]
 for i,p in enumerate(targets):
  existed=p.exists();saved=str(i)+'-'+p.name
  if existed:shutil.copy2(p,backup/saved)
  manifest.append({'path':str(p),'existed':existed,'saved':saved})
 (backup/'manifest.json').write_text(json.dumps(manifest,indent=2))
 text=ini.read_bytes().decode('cp1252')
 text=set_keys(text,'boot',{'display.drv':'KOTLS3.DRV','386grabber':'WVB30.3GR'})
 text=set_keys(text,'boot.description',{'display.drv':'Kotl S3 Extreme 1920x1080 32-bit','aspect':'100,96,96'})
 text=set_keys(text,'386Enh',{'display':'VDDVGA30.386'},'WINVBE.386')
 text=set_keys(text,'WINVBE',{'width':'1920','height':'1080','depth':'32','mode':'0','access':'1','dpi':'96','rotate':'0','scale':'0','vgareserve':'1','vddmode':'1','debug':'0'})
 try:
  for f,p in zip(FILES,targets[1:]):shutil.copy2(HERE/'driver'/f,p)
  ini.write_bytes(text.replace('\r\n','\n').replace('\n','\r\n').encode('cp1252'))
  for path,data in group_writes.items():path.write_bytes(data)
 except Exception:
  restore(backup);raise
 (HERE/'last-install.txt').write_text(str(backup)+'\n')
 for line in group_report:print(line)
 print('Installed Kotl S3 Extreme at 1920x1080x32. Backup: '+str(backup))
 return backup
def restore(backup):
 backup=backup.resolve()
 for item in json.loads((backup/'manifest.json').read_text()):
  p=Path(item['path'])
  if item['existed']:shutil.copy2(backup/item['saved'],p)
  elif p.exists():p.unlink()
 print('Restored: '+str(backup))
if __name__=='__main__':
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--dos',type=Path,default=None);p.add_argument('--restore',type=Path);a=p.parse_args()
 if a.restore:restore(a.restore)
 else:
  if a.dos is None:p.error("--dos is required when installing")
  install(a.dos)
