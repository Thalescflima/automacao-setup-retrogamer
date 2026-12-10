"""Build the generic edition using an installed Arduino CLI (no personal paths)."""
from pathlib import Path
import argparse,hashlib,json,shutil,subprocess,tempfile
ROOT=Path(__file__).resolve().parents[1]
FOOTER=b'ARPGEN01'
def build(target):
 name={'central':'Central_Generica','reader':'Leitor_Generico'}[target];role={'central':0,'reader':4}[target]
 folder=ROOT/'dist'/name;folder.mkdir(parents=True,exist_ok=True)
 with tempfile.TemporaryDirectory(prefix='arp-generic-') as tmp:
  sketch=Path(tmp)/name;sketch.mkdir();src=ROOT/'Firmware'
  for p in src.glob('*.h'):shutil.copy2(p,sketch/p.name)
  shutil.copy2(src/'partitions.csv',sketch/'partitions.csv')
  (sketch/(name+'.ino')).write_text('#define MODULE_ROLE '+str(role)+'\n#include "Firmware.h"\nvoid setup(){firmwareSetup();}\nvoid loop(){firmwareLoop();}\n',encoding='utf-8')
  cmd=['arduino-cli','compile','--fqbn','esp32:esp32:esp32:PartitionScheme=custom,FlashSize=4M,FlashMode=dio,FlashFreq=40','--output-dir',str(folder),'--build-property','compiler.cpp.extra_flags=-DMODULE_ROLE='+str(role),'--build-property','upload.maximum_size=1441792']
  subprocess.run(cmd+[str(sketch)],check=True)
 raw=(folder/(name+'.ino.bin')).read_bytes();usb=(folder/(name+'.ino.merged.bin')).read_bytes();(folder/(name+'.usb.bin')).write_bytes(usb)
 (folder/(name+('.app.bin' if role==0 else '.ota.bin'))).write_bytes(raw+FOOTER+bytes([role])+bytes(7))
 return {'name':name,'chip':'esp32','role':role,'usb':name+'/'+name+'.usb.bin','usb_bytes':len(usb),'usb_sha256':hashlib.sha256(usb).hexdigest(),'ota_sha256':hashlib.sha256(raw+FOOTER+bytes([role])+bytes(7)).hexdigest(),'build':'generic-alpha5-central' if role==0 else 'generic-alpha4-reader'}
def main():
 parser=argparse.ArgumentParser();parser.add_argument('--target',choices=['central','reader','esp32','all'],default='esp32');args=parser.parse_args()
 subprocess.run([__import__('sys').executable,str(ROOT/'tools/embed_web.py')],check=True)
 targets=['central','reader'] if args.target=='esp32' else ['central','reader'] if args.target=='all' else [args.target]
 results=[build(t) for t in targets];path=ROOT/'dist/manifest.json'
 old=json.loads(path.read_text(encoding='utf-8')) if path.exists() else {}
 previous=old.get('targets',[]) if old.get('version') in ('0.1.0-alpha.4','0.1.0-alpha.5') else []
 merged={t['name']:t for t in previous if t['role'] in [0,4]};merged.update({t['name']:t for t in results})
 path.write_text(json.dumps({'edition':'generic','version':'0.1.0-alpha.5','physical_test_completed':False,'targets':list(merged.values())},indent=2),encoding='utf-8')
if __name__=='__main__':main()
