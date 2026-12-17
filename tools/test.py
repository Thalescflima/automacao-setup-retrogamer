"""Testes locais/CI, sem rede, portas seriais ou acesso aos equipamentos."""
from pathlib import Path
import argparse, datetime, gzip, hashlib, json, os, re, shutil, subprocess, sys, tempfile
ROOT=Path(__file__).resolve().parents[1]
def sha(data): return hashlib.sha256(data).hexdigest()
def embedded():
    header=(ROOT/'Firmware/WebResources.h').read_text(encoding='utf-8')
    files=['index.html','app.js','generic.js','device.js','logos.js','style.css']
    entries=re.findall(r'GENERIC_WEB_(\d+)\[\] PROGMEM=\{([^}]+)\}',header)
    assert len(entries)==6,'Quantidade de recursos incorporados incorreta'
    for i,body in entries:
        name=files[int(i)]; expected=(ROOT/'Web'/name).read_bytes()
        if name=='index.html': expected=expected.replace(b'</body>',b'<script src="device.js"></script></body>')
        assert gzip.decompress(bytes(map(int,body.split(','))))==expected,name+' precisa ser reincorporado'
    return '6 recursos incorporados correspondem às fontes'
def release():
    manifest=json.loads((ROOT/'dist/manifest.json').read_text(encoding='utf-8'))
    assert manifest['edition']=='generic'
    assert {t['role'] for t in manifest['targets']}=={0,4}
    assert len(manifest['targets'])==2 and all(t['chip']=='esp32' for t in manifest['targets'])
    for t in manifest['targets']:
        usb=(ROOT/'dist'/t['usb']).read_bytes()
        suffix='.app.bin' if t['role']==0 else '.ota.bin'
        ota=(ROOT/'dist'/t['name']/(t['name']+suffix)).read_bytes()
        assert sha(usb)==t['usb_sha256'] and len(usb)==t['usb_bytes']
        assert sha(ota)==t['ota_sha256']
        assert ota[-16:]==b'ARPGEN01'+bytes([t['role']])+bytes(7)
        raw=ota[:-16]
        assert raw[0]==0xe9 and t['build'].encode() in raw
        assert (usb[0x10000:0x10000+len(raw)] if t['chip']=='esp32' else usb)==raw
    return '2 imagens USB/OTA: hashes, papel, identificação e conteúdo conferidos'
def architecture():
    central=(ROOT/'Firmware/Firmware.h').read_text(encoding='utf-8')
    reader=(ROOT/'Firmware/ReaderFirmware.h').read_text(encoding='utf-8')
    build=(ROOT/'tools/build.py').read_text(encoding='utf-8')
    assert '#if MODULE_ROLE!=0\n#include "ReaderFirmware.h"\n#else' in central
    assert 'Adafruit_SSD1306' in central
    assert 'SSD1306' not in reader and 'Wire.begin' not in reader and 'screen.' not in reader
    assert "'hdmi8266'" not in build and "'esp8266'" not in build
    assert "'reader':4" in build and "'central':0" in build
    remote=(ROOT/'Firmware/CentralRemoteUpdate.h').read_text(encoding='utf-8')
    access=(ROOT/'Firmware/Access.h').read_text(encoding='utf-8')
    assert 'RemoteUpdate::acceptsReader(readerOtaCapable[id-1],readerFirmwareRole[id-1])' in remote
    assert 'd["token"]' not in central and 'd["token"]=adminToken' in access
    assert 'resetGesture' not in central and 'clearFactory' not in central.split('void serviceButton(){')[1].split('void serviceSelection')[0]
    assert 'readerSend(' not in central and 'case 3:return "SCART10"' in reader
    return 'Somente duas firmwares ESP32; OLED exclusivo da central'
def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--suite',choices=['web','all'],default='all')
    ap.add_argument('--release',action='store_true',help='Também verificar dist/ (pacote de firmwares extraído na raiz)')
    args=ap.parse_args(); results=[]
    def check(name,fn):
        try: detail=fn();results.append(dict(name=name,status='passed',detail=detail));print('PASS',name,flush=True)
        except Exception as e:results.append(dict(name=name,status='failed',detail=str(e)));print('FAIL',name,str(e),flush=True)
    def command(cmd):
        proc=subprocess.run(cmd,cwd=ROOT,capture_output=True,text=True,encoding='utf-8',errors='replace')
        if proc.returncode:raise RuntimeError(proc.stdout+proc.stderr)
        print(proc.stdout,end='');return proc.stdout
    check('architecture_esp32',architecture)
    check('embedded_web',embedded)
    for name in ['test-generic.cjs','test-generic-device.cjs']:
        check(name,lambda name=name:command(['node',str(ROOT/'Web'/name)]))
    if args.suite=='all':
        def native():
            compiler=shutil.which('g++');inc=os.environ.get('ARDUINOJSON_INCLUDE','')
            if not compiler or not (Path(inc)/'ArduinoJson.h').is_file():
                raise RuntimeError('Instale g++ e defina ARDUINOJSON_INCLUDE para ArduinoJson 7.4.2/src. No GitHub, o CI prepara essas dependências.')
            output=[]
            with tempfile.TemporaryDirectory(prefix='automacao-tests-') as tmp:
                for name in ['generic_reader_test','generic_core_test','config_validation_test','remote_update_test']:
                    exe=str(Path(tmp)/(name+('.exe' if os.name=='nt' else '')))
                    command([compiler,'-std=c++17','-Wall','-Wextra','-Wno-misleading-indentation','-DMODULE_ROLE=4','-I'+inc,'-ITests/reader_stubs','Tests/'+name+'.cpp','-o',exe])
                    output.append(command([exe]))
            return ''.join(output)
        check('native_cpp',native)
    else:results.append(dict(name='native_cpp',status='not_run',detail='Suíte web solicitada; não valida C++'))
    if args.release:check('release_images',release)
    else:results.append(dict(name='release_images',status='not_run',detail='Use --release com dist/ disponível'))
    stamp=datetime.datetime.now(datetime.timezone.utc).strftime('%Y%m%dT%H%M%S%fZ')
    sources={p.relative_to(ROOT).as_posix():sha(p.read_bytes()) for folder in ['Firmware','Web','Tests'] for p in (ROOT/folder).rglob('*') if p.is_file() and p.suffix in ['.h','.ino','.cpp','.js','.cjs','.html','.css'] and 'data' not in p.relative_to(ROOT).parts}
    report=dict(timestamp_utc=stamp,suite=args.suite,source_sha256=sources,results=results,physical_test_completed=False)
    dest=ROOT/'test-results';dest.mkdir(exist_ok=True)
    (dest/(stamp+'.json')).write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
    print('Relatório:',dest/(stamp+'.json'))
    return int(any(r['status']=='failed' for r in results))
if __name__=='__main__':sys.exit(main())
