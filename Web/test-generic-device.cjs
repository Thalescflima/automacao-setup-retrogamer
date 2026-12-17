const fs=require('node:fs'),vm=require('node:vm'),assert=require('node:assert/strict');const nodes=new Map(),handlers=[],requests=[];
const element=()=>({innerHTML:'',textContent:'',style:{},className:'',children:[],open:false,showModal(){this.open=true},close(){this.open=false},click(){},appendChild(x){this.children.push(x)},prepend(x){this.children.unshift(x)},remove(){},querySelector(){return null}});
class Form {constructor(target){this.fields=target.fields}get(k){return this.fields[k]??null}has(k){return Object.hasOwn(this.fields,k)}}
const c=vm.createContext({console,structuredClone,FormData:Form,localStorage:{getItem:()=>null,setItem(){}},document:{title:'',querySelector(s){if(!nodes.has(s))nodes.set(s,element());return nodes.get(s)},querySelectorAll(){return[]},createElement:element,addEventListener(name,h){if(name==='click')handlers.push(h)}},window:{addEventListener(){}},location:{hash:'#dispositivos'},setTimeout:()=>0,clearTimeout(){},Date,Blob,URL,confirm:()=>true});
for(const f of ['logos.js','app.js','generic.js'])vm.runInContext(fs.readFileSync(__dirname+'/'+f,'utf8'),c);
const initial=vm.runInContext('defaults()',c);let current=structuredClone(initial);
c.fetch=async(url,options={})=>{requests.push({url,options});let data;if(url==='/api/config'){if(options.method==='POST'){current=JSON.parse(options.body);data={saved:true}}else data={config:current}}else if(url==='/api/login'){assert.equal(JSON.parse(options.body).key,'usb-test');data={token:'fake-token'}}else if(url==='/api/status')data={connected:true,ap:false,ip:'192.0.2.10',ssid:'Example',mode:1,paused:false,selectedId:0,modules:[{id:1,online:true,mask:0,paired:true}],discovered:[{mac:'AA:BB:CC:DD:EE:FF',role:4,board:'ESP32'}],events:[]};else data={saved:true};return{ok:true,json:async()=>data}};
let loginBox;
c.document.body={appendChild(box){loginBox=box;const fields={input:{value:'usb-test'},form:{},output:{}};box.querySelector=k=>fields[k];box.remove=()=>{};}};
vm.runInContext(fs.readFileSync(__dirname+'/device.js','utf8'),c);
(async()=>{await new Promise(r=>setImmediate(r));assert(loginBox.open);assert(!vm.runInContext('deviceReady',c));
 await loginBox.querySelector('form').onsubmit({preventDefault(){}});await new Promise(r=>setImmediate(r));
 assert(!loginBox.open);assert(vm.runInContext('deviceReady&&state.version===2',c));assert(nodes.get('#content').children.some(n=>n.innerHTML.includes('AA:BB:CC:DD:EE:FF')));console.log('PASS interface embarcada recebe configuracao v2 e descoberta real via API');
 vm.runInContext('state.automationName="Sala de Teste";',c);await vm.runInContext('storeDevice()',c);assert.equal(current.automationName,'Sala de Teste');let posted=requests.find(x=>x.url==='/api/config'&&x.options.method==='POST');assert.equal(posted.options.headers['X-Setup-Token'],'fake-token');assert(!posted.options.body.includes('fake-token'));console.log('PASS nome personalizado persistido na API sem token no backup');
 const button={dataset:{action:'pairDiscovered',mac:'AA:BB:CC:DD:EE:FF',role:'4'}};for(const h of handlers)await h({target:{closest:()=>button},preventDefault(){},stopImmediatePropagation(){}});
 const form={fields:{target:'new',name:'Leitor da Sala',model:'SCART10',activeHigh:'on',thresholdMv:'1700'}};await nodes.get('#editor').onsubmit({preventDefault(){},target:form});
 assert.equal(current.modules[1].model,'SCART10');assert.equal(current.modules[1].thresholdMv,1700);let pair=requests.findIndex(x=>x.url==='/api/action'&&JSON.parse(x.options.body).action==='pair');assert(pair>0);assert.equal(JSON.parse(requests[pair].options.body).id,2);assert(requests.slice(0,pair).some(x=>x.url==='/api/config'&&x.options.method==='POST'&&JSON.parse(x.options.body).modules.length===2));assert(vm.runInContext('pendingPair===null',c));console.log('PASS associacao pelo formulario salva o modelo antes de vincular o identificador');
 const configVga={dataset:{action:'vgaSettings'}};
 for(const handler of handlers)await handler({target:{closest:()=>configVga},preventDefault(){},stopImmediatePropagation(){}});
 for(const enabled of [true,false]){
  await nodes.get('#editor').onsubmit({preventDefault(){},target:{fields:enabled?{vgaEnabled:'on'}:{}}});
  assert.equal(current.vgaEnabled,enabled);
  assert.equal(current.modules[0].ports.length,Number(enabled));
  assert.equal(current.modules[1].ports.length,10);
 }
 const validateImage=vm.runInContext('validateFirmwareImage',c);
 for(const role of [0,1,2,3,4,5]){
  const bytes=new Uint8Array(40);bytes[0]=0xe9;bytes[1]=1;bytes.set(Buffer.from('ARPGEN01'),24);bytes[32]=role;
  const file=Object.assign(new Blob([bytes]),{name:'Leitor_Generico.ota.bin'});
  if(role===4)await validateImage(file,4,'.ota.bin');
  else await assert.rejects(validateImage(file,4,'.ota.bin'));
  if(role===3)await assert.rejects(validateImage(file,3,'.ota.bin'));
 }
 console.log('PASS OTA aceita somente leitor genérico com papel 4');
 console.log('PASS configuração VGA é gravada na central e preserva o leitor');
})().catch(e=>{console.error(e);process.exitCode=1});
