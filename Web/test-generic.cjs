const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict');
const nodes=new Map(),handlers=[],saved=new Map();function node(){return{innerHTML:'',textContent:'',style:{},children:[],className:'',showModal(){this.open=true},close(){this.open=false},click(){},prepend(x){this.children.unshift(x)},appendChild(x){this.children.push(x)},remove(){this.removed=true},querySelector(){return null}}}
const c=vm.createContext({console,structuredClone,localStorage:{getItem:k=>saved.get(k)||null,setItem:(k,v)=>saved.set(k,v)},document:{querySelector(s){if(!nodes.has(s))nodes.set(s,node());return nodes.get(s)},querySelectorAll(){return[]},createElement:node,addEventListener(name,h){if(name==='click')handlers.push(h)}},location:{hash:'#config'},window:{addEventListener(){}},setTimeout:()=>0,clearTimeout(){},Date,Blob,URL,confirm:()=>true});
for(const f of ['logos.js','app.js','generic.js'])vm.runInContext(fs.readFileSync(__dirname+'/'+f,'utf8'),c);
c.assert=assert;c.form=values=>new Map(Object.entries(values));let count=0;function test(name,code){vm.runInContext('{'+code+'}',c);console.log('PASS '+name);count++}
test('padrao preserva nome do autor, sem cadastro pessoal','assert.equal(state.automationName,"Thales Câmara");assert.equal(state.modules.length,1);assert.equal(state.modules[0].model,"NONE");assert.equal(state.modules[0].ports.length,0);validate(state)');
const button={dataset:{action:'automationName'}};for(const h of handlers)h({target:{closest:()=>button}});
test('botao real edita e persiste o nome', 'editorSubmit(form({automationName:"  Sala Retrô  "}));validate(state);save();render();assert.equal(state.automationName,"Sala Retrô");');assert.equal(nodes.get('header h1').textContent,'Sala Retrô');assert(nodes.get('#oled').innerHTML.includes('Sala Retrô'));assert.equal(JSON.parse([...saved.values()][0]).automationName,'Sala Retrô');
test('nome vazio ou longo recusado', 'assert.throws(()=>editorSubmit(form({automationName:"  "})));let x=defaults();x.automationName="x".repeat(61);assert.throws(()=>validate(x));');
test('nome protegido de HTML e inclui backup', 'state.automationName="<script>alert(1)</script>";render();assert.equal(esc(state.automationName),"&lt;script&gt;alert(1)&lt;/script&gt;");assert(JSON.stringify(validate(state)).includes("automationName"));');assert(!nodes.get('#oled').innerHTML.includes('<script>'));
test('todos os modelos locais com e sem VGA', 'for(const model of Object.keys(models)){for(const vga of [false,true]){state=defaults();let m=state.modules[0];applyModuleFields(m,form({name:"Central",model,activeHigh:"on",thresholdMv:"1650"}));setVgaEnabled(vga);validate(state);assert.equal(m.ports.length,models[model]+Number(vga));if(vga)assert(isVga(m,m.ports.length-1));}}');
test('SCART10 com VGA separada e perfis 111/161', 'state=defaults();let m=state.modules[0];applyModuleFields(m,form({name:"Central",model:"SCART10",activeHigh:"on",thresholdMv:"1650"}));setVgaEnabled(true);assert.equal(m.ports.length,11);assert.equal(m.ports[10].p1,11);assert.equal(m.ports[10].p2,61);assert(!isVga(m,6));assert(isVga(m,10));validate(state);');
test('leitor pode trocar de SCART6 para GComp pela interface', 'let m=moduleData(2,"Leitor","SCART6");state.modules.push(m);applyModuleFields(m,form({name:"Componente",model:"GCOMP",activeHigh:"on",thresholdMv:"1700"}));assert.equal(m.ports.length,8);assert.equal(m.thresholdMv,1700);validate(state);');
test('faixas SVS e esquema pessoal recusados', 'let x=defaults();x.version=1;assert.throws(()=>validate(x));x=defaults();x.modules.push(moduleData(2,"Leitor","SCART6"));x.modules[1].ports[0].p1=50;assert.throws(()=>validate(x));');

test('VGA desligada fica fora do painel, da navegação e do atalho direto', `
 state=defaults();location.hash='#vga';render();
 assert(!$('#nav').innerHTML.includes('href="#vga"'));
 assert(!$('#content').innerHTML.includes('Conexão independente'));
 assert(!$('#content').innerHTML.includes('data-vga-card'));
 assert($('#content').innerHTML.includes('NONE · 0 entradas'));
 assert(!moduleFields(state.modules[0],true).includes('vgaEnabled'));
 location.hash='#config';render();assert($('#content').innerHTML.includes('data-action="vgaSettings"'));
`);
const vgaSettingsButton={dataset:{action:'vgaSettings'}};
for(const handler of handlers)handler({target:{closest:()=>vgaSettingsButton}});
test('configuração VGA conserva entradas SCART, seleção e perfil ao desligar e religar', `
 const m=state.modules[0];
 const fields=form({name:'Central',model:'SCART10',activeHigh:'on',thresholdMv:'1650'});
 applyModuleFields(m,fields);
 const scart=JSON.parse(JSON.stringify(m.ports));
 editorSubmit(form({vgaEnabled:'on'}));validate(state);
 Object.assign(centralVgaPort(),{name:'Dreamcast',p1:31,p2:81});
 applyModuleFields(m,fields);assert.equal(m.ports.length,11);assert.equal(centralVgaPort().name,'Dreamcast');
 location.hash='#inicio';render();assert($('#content').innerHTML.includes('data-vga-card'));assert($('#nav').innerHTML.includes('href="#vga"'));
 selected={id:1,index:6};signals[1]=6;
 editorSubmit(form({}));save();assert.equal(current().index,6);assert.equal(signals[1],6);assert.deepEqual(m.ports,scart);
 state=validate(JSON.parse(localStorage.getItem(key)));render();assert(!$('#nav').innerHTML.includes('href="#vga"'));assert($('#content').innerHTML.includes('SCART10 · 10 entradas'));
 editorSubmit(form({vgaEnabled:'on'}));assert.equal(centralVgaPort().p2,81);assert.equal(centralVgaPort().name,'Dreamcast');
 activate(1,10);editorSubmit(form({}));assert.equal(current(),null);assert.equal(signals[1],undefined);validate(state);
`);
console.log(count+' testes Web genericos aprovados');
