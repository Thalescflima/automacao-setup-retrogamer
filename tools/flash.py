"""Install an initial USB image, then verify every byte. No automatic port choice."""
from pathlib import Path
import argparse,hashlib,json,re,subprocess,sys
ROOT=Path(__file__).resolve().parents[1]
def main():
 p=argparse.ArgumentParser();p.add_argument('--target',required=True,choices=['central','reader']);p.add_argument('--port');p.add_argument('--check-only',action='store_true');a=p.parse_args()
 name={'central':'Central_Generica','reader':'Leitor_Generico'}[a.target]
 manifest=json.loads((ROOT/'dist/manifest.json').read_text(encoding='utf-8'));entry=next(t for t in manifest['targets'] if t['name']==name)
 image=ROOT/'dist'/entry['usb'];data=image.read_bytes();assert hashlib.sha256(data).hexdigest()==entry['usb_sha256'],'Imagem alterada';assert len(data)==entry['usb_bytes'],'Tamanho alterado'
 if a.check_only:print('PASS: imagem conferida; nenhuma porta aberta.');return
 if not a.port:p.error('Informe --port explicitamente (por exemplo COM4).')
 if entry['chip']=='esp32':assert len(data)==4194304,'A imagem ESP32 inicial deve cobrir Flash de 4MB'
 cmd=[sys.executable,'-m','esptool','--chip',entry['chip'],'--port',a.port]
 print('Instalacao inicial: substitui as configuracoes da placa escolhida. Chip:',entry['chip'],'Porta:',a.port,flush=True)
 proc=subprocess.run(cmd+['flash-id'],capture_output=True,text=True);print(proc.stdout,flush=True)
 if proc.returncode or not re.search(r'Detected flash size:\s*4MB',proc.stdout):raise RuntimeError('Chip/Flash nao confirmados. Nenhuma gravacao iniciada.')
 subprocess.run(cmd+['--baud','115200','--after','no-reset','write-flash','0x0',str(image)],check=True)
 subprocess.run(cmd+['--after','hard-reset','verify-flash','0x0',str(image)],check=True)
 print('PASS: gravacao e comparacao de bytes concluidas. Teste o funcionamento e o vinculo na central.')
if __name__=='__main__':main()
