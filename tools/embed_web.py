from pathlib import Path
import gzip
root=Path(__file__).resolve().parents[1]
files=['index.html','app.js','generic.js','device.js','logos.js','style.css']
head=['#pragma once'];routes=[]
for i,name in enumerate(files):
 data=(root/'Web'/name).read_bytes()
 if name=='index.html':data=data.replace(b'</body>',b'<script src="device.js"></script></body>')
 data=gzip.compress(data,mtime=0);head.append('const uint8_t GENERIC_WEB_'+str(i)+'[] PROGMEM={'+','.join(map(str,data))+'};')
 mime='text/html; charset=utf-8' if name.endswith('.html') else 'text/css; charset=utf-8' if name.endswith('.css') else 'text/javascript; charset=utf-8'
 for route in (['/','/index.html'] if name=='index.html' else ['/'+name]):routes.append('web.on("'+route+'",HTTP_GET,[]{web.sendHeader("Cache-Control","no-store");web.sendHeader("Content-Encoding","gzip");web.send_P(200,"'+mime+'",reinterpret_cast<const char*>(GENERIC_WEB_'+str(i)+'),sizeof(GENERIC_WEB_'+str(i)+'));});')
(root/'Firmware/WebResources.h').write_text('\n'.join(head+['void registerWebResources(){']+routes+['}'])+'\n',encoding='utf-8')
(root/'Firmware/DeviceWeb.h').write_text('#pragma once\n',encoding='utf-8')
