let pendingPair=null;
const genericBaseRender=render;
render=function(){genericBaseRender();
 document.title='Automação Setup · '+state.automationName;
 const title=document.querySelector('header h1');if(title)title.textContent=state.automationName;
 const mark=document.querySelector('.brand b');if(mark)mark.textContent=state.automationName.trim().split(/\s+/).slice(0,2).map(n=>n[0]).join('').toUpperCase();
 if(location.hash==='#config'){
  const panel=document.createElement('section');panel.className='panel';panel.innerHTML='<h3>Nome da automação</h3><p>'+esc(state.automationName)+'</p><button data-action="automationName">Alterar nome da automação</button><p class="muted">Aparece na interface e na apresentação do OLED. Fica salvo no backup.</p>';
  document.querySelector('.settings')?.prepend(panel);
 }
 if(location.hash==='#dispositivos'){
  const panel=document.createElement('section');panel.className='panel';let list=typeof deviceRuntime!=='undefined'?deviceRuntime?.discovered||[]:[];
  panel.innerHTML='<h3>Leitores encontrados</h3><p>Ligue um leitor com a firmware genérica e escolha Vincular. Não é necessário digitar endereços.</p>'+list.map(x=>'<div class="port"><div class="portinfo"><b>'+esc(x.board)+'</b><small>Identificador '+esc(x.mac)+'</small></div><button data-action="pairDiscovered" data-mac="'+esc(x.mac)+'" data-role="'+x.role+'">Vincular</button></div>').join('')+(list.length?'':'<p class="muted">Nenhum leitor novo encontrado. Na prévia não há rádio real.</p>');document.querySelector('#content')?.appendChild(panel);
 }
};
function modelOptions(selected,central,role=4){return Object.keys(models).filter(n=>(central||n!=='NONE')).map(n=>'<option value="'+n+'" '+(n===selected?'selected':'')+'>'+({NONE:'Somente central (sem switch local)',GCOMP:'GComp — 8 entradas codificadas',GSCART:'GSCART — 8 entradas codificadas',HDMI5:'HDMI — 5 entradas (experimental)'}[n]||n)+'</option>').join('');}
function moduleFields(m,central,role=4){return input('Nome do dispositivo','name',m.name,'text','required maxlength="60"')+'<label>Tipo de switch<select name="model">'+modelOptions(m.model,central,role)+'</select></label>'+check('Sinal ativo em nível alto (entradas digitais)','activeHigh',m.activeHigh)+input('Limiar das linhas codificadas GComp/GSCART (mV)','thresholdMv',m.thresholdMv,'number','required min="100" max="3300"')+check('Pausar automação deste dispositivo','paused',m.paused)+'<p class="notice">Ao trocar o tipo de switch, as entradas são recriadas. Confira o mapa de ligação antes de conectar os fios. Mudar o limiar analógico não altera o limite elétrico das entradas digitais.</p>';}
function clearVgaSignal(central){
 const index=vgaIndex(central);
 if(selected?.id===1&&selected.index===index)selected=null;
 if(signals[1]===index)delete signals[1];
}
function setVgaEnabled(enabled){
 if(state.vgaEnabled===enabled)return;
 const central=state.modules.find(m=>m.id===1);
 if(enabled){
  const port=state.savedVgaPort||{...makePort(central.model,vgaIndex(central)),name:'VGA',signal:'RGBHV (VGA)'};
  central.ports.push(port);
  delete state.savedVgaPort;
 }else{
  clearVgaSignal(central);
  state.savedVgaPort=central.ports.pop();
 }
 state.vgaEnabled=enabled;
}
function applyModuleFields(m,f){
 const model=f.get('model');
 if(m.model!==model){
  const vga=m.id===1&&state.vgaEnabled?m.ports[vgaIndex(m)]:null;
  m.ports=moduleData(m.id,m.name,model).ports;
  if(vga)m.ports.push(vga);
 }
 m.model=model;m.name=f.get('name').trim();m.paused=f.has('paused');m.activeHigh=f.has('activeHigh');m.thresholdMv=Number(f.get('thresholdMv'));
 if(selected?.id===m.id)selected=null;delete signals[m.id];
}
editModule=function(id){const m=state.modules.find(m=>m.id===id);const rt=typeof deviceRuntime!=='undefined'?deviceRuntime?.modules.find(x=>x.id===id):null;openEditor('Configurar dispositivo',moduleFields(m,id===1,rt?.firmwareRole||4),f=>applyModuleFields(m,f));};
document.addEventListener('click',e=>{const b=e.target.closest('button');if(!b)return;
 if(b.dataset.action==='vgaSettings'){
  openEditor('Entrada VGA independente',check('Ativar entrada VGA','vgaEnabled',state.vgaEnabled),f=>setVgaEnabled(f.has('vgaEnabled')));
 }
 if(b.dataset.action==='automationName'){openEditor('Nome da automação',input('Nome exibido','automationName',state.automationName,'text','required maxlength="60"')+'<p>Nome padrão: Thales Câmara. O endereço de rede continua automacao-setup.local.</p>',f=>{let name=f.get('automationName').trim();if(!name)throw Error('Informe um nome.');state.automationName=name;});}
 if(b.dataset.action==='pairDiscovered'){
  const mac=b.dataset.mac,role=Number(b.dataset.role),unpaired=state.modules.filter(m=>m.id>1&&!deviceRuntime?.modules.find(x=>x.id===m.id)?.paired);
  let next=2;while(state.modules.some(m=>m.id===next))next++;
  if(next>9&&!unpaired.length){toast('Limite de oito leitores atingido. Desvincule um dispositivo para substituição.');return;}
  const first=unpaired[0]||moduleData(next,'Novo leitor','SCART6');
  let targets='<label>Destino do leitor<select name="target" id="pairTarget">'+unpaired.map(m=>'<option value="'+m.id+'">'+esc(m.name)+' · módulo '+m.id+'</option>').join('')+(next<=9?'<option value="new">Criar novo dispositivo</option>':'')+'</select></label>';
  openEditor('Vincular leitor encontrado',targets+moduleFields(first,false,role),f=>{const target=f.get('target'),id=target==='new'?next:Number(target);let m=state.modules.find(m=>m.id===id);if(!m){m=moduleData(id,'Novo leitor',f.get('model'));state.modules.push(m);}applyModuleFields(m,f);pendingPair={id,mac};});
  document.querySelector('#pairTarget').onchange=e=>{const m=e.target.value==='new'?moduleData(next,'Novo leitor','SCART6'):state.modules.find(x=>x.id===Number(e.target.value));for(const field of ['name','thresholdMv'])document.querySelector('#fields [name="'+field+'"]').value=m[field];document.querySelector('#fields [name="model"]').innerHTML=modelOptions(m.model,false,role);document.querySelector('#fields [name="activeHigh"]').checked=m.activeHigh;document.querySelector('#fields [name="paused"]').checked=m.paused;};

 }
});
render();
