/* Integração embarcada. Não é carregada na prévia local. */
let remoteUploadBusy=false,readerOtaTarget=0;
let setupToken='',deviceRuntime=null,deviceReady=false,saving=false,saveAgain=false,editBusy=false;
const previewRender=render;
async function api(url,body){const options={headers:{'X-Setup-Token':setupToken}};if(body!==undefined){options.method='POST';options.headers['Content-Type']='application/json';options.body=JSON.stringify(body);}let r=await fetch(url,options);let d=await r.json();if(!r.ok)throw Error(d.error||'Falha na central');return d;}
async function storeDevice(){validate(state);await api('/api/config',state);}
save=function(){if(!deviceReady)return;if(saving){saveAgain=true;return;}saving=true;storeDevice().catch(e=>toast('Não foi possível salvar: '+e.message)).finally(()=>{saving=false;if(saveAgain){saveAgain=false;save();}});};
log=function(){};
send=function(){};
render=function(){previewRender();if(!deviceReady)return;const banner=document.querySelector('.demo');banner.textContent='CENTRAL GENÉRICA · '+(deviceRuntime?.connected?'Rede doméstica · '+deviceRuntime.ip:'Wi-Fi de configuração · 192.168.4.1');document.querySelector('.sidebottom').innerHTML='<span class="dot"></span> ESP32 · Central<br><small>ESP-NOW · conexão local</small>';
 document.querySelectorAll('[data-action=signal],[data-action=off],[data-action=offVga],[data-action=physical],[data-action=netConnected],[data-action=netLost]').forEach(b=>b.remove());
 document.querySelectorAll('.chip').forEach(el=>{if(el.textContent==='Simulado'){let card=el.closest('.card');const link=card?.querySelector('a[href^="#m"]');const id=Number(link?.getAttribute('href').slice(2));const rt=deviceRuntime?.modules?.find(m=>m.id===id);el.textContent=rt?.online?'Conectado':'Desconectado';}});
 const note=document.querySelector('.notice');if(note?.textContent.startsWith('Escolha um switch'))note.textContent='Os estados são recebidos automaticamente dos leitores e das entradas da central.';
 if($('#physicalNote'))$('#physicalNote').textContent=state.button?'Interface e botão podem alternar o perfil. Cada mudança de posição troca o perfil atual.':'A escolha vale para todos os videogames e fica salva na central.';
 if($('#now'))$('#now').innerHTML=current()?'<small class="muted">ÚLTIMA SELEÇÃO · COMANDO SERIAL</small><h3>'+esc(current().p.name)+'</h3><p class="muted">Último SVS enviado: '+(deviceRuntime?.lastSent||'nenhum')+'</p><button data-action="resend">Reenviar perfil</button>':'<p class="muted">Nenhum console selecionado.</p>';
 const notes=document.querySelectorAll('.settings .panel');for(const n of notes){if(n.querySelector('h3')?.textContent==='Manutenção')n.innerHTML='<h3>Manutenção da central</h3><p>A atualização preserva as configurações. Use exclusivamente a imagem da central para ESP32-WROOM-32.</p><label>Atualização de firmware<input type="file" id="otaFile" accept=".bin"></label><div class="buttonrow"><button data-action="restart">Reiniciar central</button><button data-action="factory" class="danger">Restaurar fábrica</button><button data-action="boot">Ver apresentação OLED</button></div>';}
 document.querySelectorAll('[data-action=reset]').forEach(b=>b.remove());
 if(location.hash==='#config'){
  const readers=state.modules.filter(m=>m.id>1);
  const hasReadyReader=readers.some(m=>deviceRuntime.modules.some(rt=>rt.id===m.id&&rt.online&&rt.supportsOta));
  const panel=document.createElement('section');panel.className='panel';
  panel.innerHTML='<h3>Atualizar leitores</h3><p>Escolha o dispositivo e o arquivo .ota.bin fornecido para ele. A central transmite a atualização; mantenha os dois ligados até terminar.</p><label>Dispositivo<select id="readerOtaTarget">'+readers.map(m=>{const rt=deviceRuntime.modules.find(r=>r.id===m.id);return '<option value="'+m.id+'" '+(m.id===readerOtaTarget?'selected ':'')+(!rt?.online||!rt?.supportsOta?'disabled':'')+'>'+esc(m.name)+' · '+(!rt?.online?'Desconectado':rt.supportsOta?'Pronto':'Precisa habilitar por USB')+'</option>';}).join('')+'</select></label><label>Arquivo do leitor<input type="file" id="readerOtaFile" accept=".bin" '+(hasReadyReader?'':'disabled')+'></label><p id="readerOtaProgress" role="status">Use leitores da edição genérica. A primeira instalação é feita por USB.</p>';
  document.querySelector('.settings')?.appendChild(panel);
 }

 if(location.hash==='#dispositivos'){document.querySelectorAll('#content .port').forEach(el=>{const button=el.querySelector('[data-action=editModule]');if(button&&Number(button.dataset.id)>1){let b=document.createElement('button');b.textContent='Substituir ESP';b.dataset.action='replace';b.dataset.id=button.dataset.id;el.appendChild(b);}});document.querySelector('#content .notice').textContent='Ligue o leitor após cadastrar um módulo. A janela de descoberta permanece aberta por dois minutos.';}
 $('#events').innerHTML=(deviceRuntime?.events||[]).map(t=>'<div class="event">'+esc(t)+'</div>').join('')||'<p class="muted">Nenhum evento.</p>';
 if(deviceRuntime?.resetArmed)$('#oled').innerHTML='<b>RESET DE FÁBRICA</b>Alterne mais duas vezes<br>em 10 segundos para confirmar';
};
networkPanel=function(){return '<section class="panel"><h3>Rede e acesso</h3><div class="networksteps"><div><small>PRIMEIRO ACESSO / RECUPERAÇÃO</small><h3>Automacao-Setup</h3><p>Senha: Setup1234<br>http://192.168.4.1</p><span class="chip">'+(deviceRuntime?.ap?'Disponível':'Desligado')+'</span></div><div><small>REDE DOMÉSTICA</small><h3>'+esc(deviceRuntime?.ssid||'Não configurada')+'</h3><p>'+(deviceRuntime?.connected?'Conectada · '+esc(deviceRuntime.ip):'Aguardando conexão')+'<br>http://automacao-setup.local</p></div></div><p>Conectada ao roteador, a central desliga seu Wi-Fi próprio. Se a rede doméstica não estiver disponível por 20 segundos, oferece novamente o acesso de recuperação. ESP-NOW permanece ativo.</p><button data-action="network">Buscar e configurar rede</button></section>';};
scanNetworks=async function(){const list=$('#wifiResults');list.innerHTML='<p>Buscando redes… A comunicação dos leitores pode sofrer uma breve pausa durante a busca.</p>';try{let result;for(let i=0;i<20;i++){result=await api('/api/wifi/scan');if(!result.scanning)break;await new Promise(r=>setTimeout(r,800));}if(result.scanning)throw Error('Busca demorou demais; tente novamente.');previewNetworks.splice(0,previewNetworks.length,...result.networks.filter(n=>n.ssid));list.innerHTML=previewNetworks.map((n,i)=>'<button type="button" data-action="chooseWifi" data-network="'+i+'" style="display:block;width:100%;text-align:left;margin:8px 0">📶 '+esc(n.ssid)+' · '+n.rssi+' dBm · '+(n.open?'Aberta':'Protegida')+'</button>').join('')||'<p>Nenhuma rede encontrada. Tente novamente.</p>';}catch(e){list.textContent=e.message;}};
$('#editor').onsubmit=async e=>{e.preventDefault();if(editBusy)return;editBusy=true;const backup=structuredClone(state);try{const f=new FormData(e.target);if($('#dialogTitle').textContent==='Conectar à rede doméstica'){await api('/api/wifi',{ssid:f.get('ssid'),password:f.get('homePassword')});state.ssid=f.get('ssid');toast('Rede salva. A central está tentando conectar.');}else{await editorSubmit(f);await storeDevice();if(pendingPair){await api('/api/action',{action:'pair',id:pendingPair.id,mac:pendingPair.mac});pendingPair=null;}if($('#dialogTitle').textContent.includes('Adicionar'))await api('/api/action',{action:'enroll',id:state.modules[state.modules.length-1].id});toast('Configuração salva na central.');}$('#dialog').close();render();}catch(err){state=backup;$('#formError').textContent=err.message;}finally{editBusy=false;}};
$('#importFile').onchange=async e=>{const file=e.target.files[0];if(!file)return;try{if(file.size>100000)throw Error('Arquivo muito grande');const data=validate(JSON.parse(await file.text()));if(confirm('Restaurar esta configuração na central?')){await api('/api/config',data);state=data;toast('Backup restaurado na central.');render();}}catch(err){toast(err.message);}e.target.value='';};
document.addEventListener('click',async e=>{const b=e.target.closest('button');if(!b)return;const a=b.dataset.action;if(!['resend','restart','factory','replace','boot'].includes(a))return;e.preventDefault();e.stopImmediatePropagation();try{if(a==='factory'&&!confirm('Apagar configurações e Wi-Fi da central? Leitores conectados também terão seus vínculos apagados. Leitores desligados precisarão ser regravados ou limpos separadamente.'))return;if(a==='replace'&&!confirm('Desvincular o ESP antigo e abrir cadastro para substituição, mantendo as entradas e perfis?'))return;await api('/api/action',{action:a,id:Number(b.dataset.id),confirm:a==='factory'?'RESTAURAR':undefined});toast(a==='resend'?'Reenvio solicitado.':'Ação solicitada à central.');}catch(err){toast(err.message);}},true);
document.addEventListener('change',async e=>{if(e.target.id!=='otaFile')return;const file=e.target.files[0];if(!file)return;if(!confirm('Atualizar a central com '+file.name+'? Ela reiniciará ao concluir.'))return;try{await validateFirmwareImage(file,0,'.app.bin');const body=new FormData();body.append('firmware',file);let r=await fetch('/api/update',{method:'POST',headers:{'X-Setup-Token':setupToken},body});let d=await r.json();if(!r.ok)throw Error(d.error);toast('Atualização recebida. Central reiniciando.');}catch(err){toast('Falha: '+err.message);}});
async function pollDevice(){if(remoteUploadBusy){setTimeout(pollDevice,1000);return;}try{deviceRuntime=await api('/api/status');homeConnected=deviceRuntime.connected;if(!saving&&!editBusy){state.mode=deviceRuntime.mode;state.paused=deviceRuntime.paused;}selected=deviceRuntime.selectedId?{id:deviceRuntime.selectedId,index:deviceRuntime.selectedPort}:null;signals={};for(const rt of deviceRuntime.modules){if(!rt.online)continue;let mask=rt.mask;for(let i=0;i<11;i++)if(mask&(1<<i))signals[rt.id]=i;}if(!$('#dialog').open&&!document.activeElement?.matches('input[type=file],#readerOtaTarget'))render();}catch(e){document.querySelector('.demo').textContent='Central indisponível · tentando reconectar…';}setTimeout(pollDevice,1000);}
(async()=>{try{let data=await api('/api/config');setupToken=data.token;state=validate(data.config);deviceReady=true;await pollDevice();}catch(err){document.querySelector('.demo').textContent='Falha ao carregar a central: '+err.message;}})();

async function uploadReaderFirmware(file,id,onProgress){
 const rt=deviceRuntime.modules.find(m=>m.id===id);
 if(!rt?.online||!rt?.supportsOta)throw Error('Leitor indisponível ou ainda sem suporte remoto.');
 if(!file.name.endsWith('.ota.bin')||file.size<40||file.size>0x160000)throw Error('Selecione o arquivo .ota.bin do leitor.');
 await validateFirmwareImage(file,rt.firmwareRole,'.ota.bin');
 const body=new FormData();body.append('firmware',file);
 return new Promise((resolve,reject)=>{
  const xhr=new XMLHttpRequest();xhr.open('POST','/api/readers/update?id='+id+'&size='+file.size);xhr.setRequestHeader('X-Setup-Token',setupToken);xhr.timeout=600000;
  xhr.upload.onprogress=e=>{if(e.lengthComputable)onProgress(Math.floor(e.loaded*100/e.total));};
  xhr.onerror=()=>reject(Error('Conexão interrompida. Confira o estado do leitor antes de repetir.'));
  xhr.ontimeout=()=>reject(Error('Tempo de atualização excedido.'));
  xhr.onload=()=>{try{const data=JSON.parse(xhr.responseText);if(xhr.status!==200||!data.updated)throw Error(data.error||'O leitor não confirmou a atualização.');resolve(data);}catch(e){reject(e);}};
  xhr.send(body);
 });
}
document.addEventListener('change',async e=>{
 if(e.target.id==='readerOtaTarget'){readerOtaTarget=Number(e.target.value);return;}
 if(e.target.id!=='readerOtaFile')return;const file=e.target.files[0];if(!file)return;
 const id=Number(document.querySelector('#readerOtaTarget').value),module=state.modules.find(m=>m.id===id);if(!module)return;
 if(!confirm('Atualizar '+module.name+' com '+file.name+'?'))return;
 remoteUploadBusy=true;const progress=document.querySelector('#readerOtaProgress');
 try{progress.textContent='Enviando. Aguarde a confirmação do leitor…';await uploadReaderFirmware(file,id,p=>progress.textContent=p<100?'Enviando arquivo: '+p+'%':'Conferindo a imagem no leitor…');progress.textContent='Imagem verificada pelo leitor. Aguardando reinício e reconexão.';toast('Atualização verificada. O leitor vai reiniciar.');}
 catch(err){progress.textContent='Falha: '+err.message;toast(err.message);}
 finally{remoteUploadBusy=false;e.target.value='';}
});

async function validateFirmwareImage(file,role,extension){
 if(!file.name.endsWith(extension)||file.size<40||file.size>0x160000)throw Error('Selecione o arquivo '+extension+' preparado para este dispositivo.');
 const header=new Uint8Array(await file.slice(0,24).arrayBuffer()),footer=new Uint8Array(await file.slice(-16).arrayBuffer());
 const entry=(header[4]|header[5]<<8|header[6]<<16|header[7]<<24)>>>0;const chipValid=role===3?entry>=0x40100000&&entry<0x40110000:header[12]===0&&header[13]===0;
 if(header[0]!==0xe9||header[1]<1||header[1]>16||!chipValid||String.fromCharCode(...footer.slice(0,8))!=='ARPGEN01'||footer[8]!==role||footer.slice(9).some(b=>b!==0))throw Error('Arquivo incompatível com este dispositivo.');
}
