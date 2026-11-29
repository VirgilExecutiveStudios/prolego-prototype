'use strict';
const {test}=require('node:test');
const assert=require('node:assert/strict');
const fs=require('node:fs/promises');
const path=require('node:path');
const vm=require('node:vm');
const {EventEmitter}=require('node:events');
const {createProfileStore,profile}=require('./profile-store.cjs');
const {createFinance}=require('./finance.cjs');
async function fixture(fn){const dir=await fs.mkdtemp(path.join(__dirname,'.main-test-'));try{return await fn(dir);}finally{await fs.rm(dir,{recursive:true,force:true});}}
const state=(extra={})=>({ok:true,bank:null,month:0,schedules:[],portfolio:null,...extra});
test('profile defaults and malformed schema rejection',()=>{
 assert.deepEqual(profile({}),{started:false,look:{},panels:{},age:18});
 assert.equal(profile({name:'Élodie',age:21}).name,'Élodie');
 assert.deepEqual(profile({stats:{institution:15,employment:3,creditScore:850,team:4,role:3}}).stats,{institution:15,employment:3,creditScore:850,team:4,role:3});
 assert.equal(profile({stats:{creditScore:0}}).stats.creditScore,0);
 assert.equal(profile({stats:{creditScore:300}}).stats.creditScore,300);
 assert.equal(Object.hasOwn(profile({}),'stats'),false);
 for(const stats of [null,[],{institution:16},{employment:-1},{creditScore:299},{creditScore:851},{team:5},{role:4},{role:1.5},{unknown:0}])assert.throws(()=>profile({stats}));
 for(const value of [null,[],{look:null},{panels:[]},{age:17},{look:{skin:99}},{started:1},{panels:{investment:{route:'bad',kind:'Markets',item:'Stocks'}}},{unexpected:true}])assert.throws(()=>profile(value));
});
test('serialized atomic saves, read-after-write and duplicate rejection',()=>fixture(async dir=>{
 const store=createProfileStore(dir);await Promise.all(Array.from({length:12},(_,i)=>store.save('p'+i,{},true)));
 assert.equal((await store.ids()).length,12);await assert.rejects(store.save('p0',{},true),/already used/);
 const a=store.save('p0',{name:'First'},false),b=store.save('p0',{name:'Second'},false);await Promise.all([a,b]);assert.equal((await store.load('p0')).name,'Second');
 await store.drain();assert.deepEqual((await fs.readdir(dir)),['players.json']);
 assert.throws(()=>store.save('../escape',{},true));
}));
test('corrupt storage is preserved, never reset or overwritten',()=>fixture(async dir=>{
 const file=path.join(dir,'players.json');const store=createProfileStore(dir);
 for(const raw of ['{broken','null','[]','{"one":{"panels":null}}']){await fs.writeFile(file,raw);await assert.rejects(store.ids(),/malformed/);await assert.rejects(store.save('fresh',{},true),/preserved/);assert.equal(await fs.readFile(file,'utf8'),raw);}
}));
test('finance command allowlist, root ownership, options, aggregation, preview',()=>fixture(async dir=>{
 const calls=[];const bridge=createFinance({userData:dir,run:async(exe,argv,options)=>{calls.push({exe,argv,options});return {stdout:JSON.stringify(state(argv[1].endsWith('bank')?{bank:{checkingCents:7},month:3,schedules:[{id:1}],...(argv[2]==='budget-preview'?{preview:{report:'preview'}}:{})}:{portfolio:{cash:12}}))};}});
 const s=await bridge.finance('alice','demo','state');assert.equal(s.bank.checkingCents,7);assert.equal(s.portfolio.cash,12);assert.equal(s.month,3);assert.equal(calls.length,2);
 assert.equal(calls[0].argv[1],path.join(dir,'finance','alice','bank'));assert.equal(calls[1].argv[1],path.join(dir,'finance','alice','portfolios','demo'));
 assert.equal(calls[0].options.shell,false);assert.equal(calls[0].options.windowsHide,true);assert.equal(calls[0].options.timeout,15000);assert.equal(calls[0].options.maxBuffer,1048576);
 const preview=await bridge.finance('alice','demo','budget-preview');assert.equal(preview.preview.report,'preview');assert.equal(preview.bank.checkingCents,7);
 assert.throws(()=>bridge.finance('alice','../bad','state'));assert.throws(()=>bridge.finance('alice','demo','unknown'));assert.throws(()=>bridge.finance('alice','demo','bank-init',['0']));assert.throws(()=>bridge.finance('alice','demo','bank-post',['bill','1\u0000']));
 assert.deepEqual(await bridge.portfolios('alice'),['main']);assert.equal(await bridge.createPortfolio('alice','demo'),'demo');assert.deepEqual(await bridge.portfolios('alice'),['demo']);await assert.rejects(bridge.createPortfolio('alice','demo'),/EEXIST/);
}));
test('finance serializes per player but allows separate players; drain waits',()=>fixture(async dir=>{
 let release,entered=0;const held=new Promise(r=>release=r);
 const bridge=createFinance({userData:dir,run:async()=>{entered++;if(entered===1)await held;return {stdout:JSON.stringify(state())};}});
 const first=bridge.finance('alice','main','bank-post',['paycheck','1']);const second=bridge.finance('alice','main','bank-post',['bill','1']);
 await new Promise(r=>setImmediate(r));assert.equal(entered,1);await bridge.finance('bob','main','portfolio-init',['100','4']);assert.equal(entered,2);
 let done=false;const drained=bridge.drain().then(()=>done=true);await new Promise(r=>setImmediate(r));assert.equal(done,false);release();await Promise.all([first,second,drained]);assert.equal(entered,3);
}));
test('finance reports protocol, JSON, timeout and output errors',()=>fixture(async dir=>{
 for(const [run,pattern] of [
 [async()=>({stdout:'not json'}),/invalid JSON/],
 [async()=>({stdout:'{"ok":true}'}),/invalid state/],
 [async()=>{throw {code:1,stdout:'{"ok":false,"error":"Insufficient checking"}'};},/Insufficient checking/],
 [async()=>{throw {killed:true};},/limit/],
 [async()=>{throw {code:'ERR_CHILD_PROCESS_STDIO_MAXBUFFER'};},/limit/]
 ]){const bridge=createFinance({userData:dir,run});await assert.rejects(bridge.finance('alice','main','portfolio-status'),pattern);}
}));
async function bootMain(dir,{testMode=false,envPath,lock=true,saveGate}={}){
 const handlers=new Map();const app=new EventEmitter();let current=dir,locks=0,exited=false;
 Object.assign(app,{setName(){},commandLine:{hasSwitch:s=>testMode&&s==='prolego-test'},getPath:()=>dir,setPath:(_k,v)=>current=v,requestSingleInstanceLock:()=>{locks++;return lock;},whenReady:()=>Promise.resolve(),quit(){const event={preventDefault(){this.prevented=true;}};app.emit('before-quit',event);if(!event.prevented)exited=true;}});
 class Window extends EventEmitter {constructor(options){super();this.options=options;this.webContents=new EventEmitter();this.webContents.mainFrame={url:require('node:url').pathToFileURL(path.join(__dirname,'index.html')).href};this.webContents.setWindowOpenHandler=()=>{};Window.latest=this;}isDestroyed(){return false;}setMenuBarVisibility(){}loadFile(){return Promise.resolve();}}
 const fakeStore={ids:async()=>[],load:async()=>({}),save:async()=>{if(saveGate)await saveGate;},drain:async()=>{}};
 const fakeFinance={finance:async()=>state(),portfolios:async()=>['main'],createPortfolio:async()=> 'demo',drain:async()=>{}};
 const source=await fs.readFile(path.join(__dirname,'main.cjs'),'utf8');const exported={exports:{}};
 vm.runInNewContext(source,{require:name=>name==='electron'?{app,BrowserWindow:Window,ipcMain:{handle:(k,f)=>handlers.set(k,f)}}:name==='./profile-store.cjs'?{createProfileStore:()=>fakeStore}:name==='./finance.cjs'?{createFinance:()=>fakeFinance}:require(name),__dirname,module:exported,process:{env:{PROLEGO_TEST_USERDATA:envPath}},console});
 await new Promise(r=>setImmediate(r));const win=Window.latest;const event=win?{sender:win.webContents,senderFrame:win.webContents.mainFrame}:null;
 return {app,handlers,event,get exited(){return exited;},get userData(){return current;},locks,exports:exported.exports};
}
test('main IPC trusts only exact app main frame; test override is opt-in',()=>fixture(async dir=>{
 const normal=await bootMain(dir,{envPath:path.join(dir,'ignored')});assert.equal(normal.userData,path.join(dir,'PROLEGO Prototype'));assert.equal(normal.locks,1);
 const testApp=await bootMain(dir,{testMode:true,envPath:path.join(dir,'isolated')});assert.equal(testApp.userData,path.join(dir,'isolated'));
 const trusted=testApp.handlers.get('players');assert.deepEqual(await trusted(testApp.event),[]);
 assert.throws(()=>trusted({...testApp.event,senderFrame:{url:testApp.event.senderFrame.url}}),/Untrusted/);
 assert.throws(()=>trusted({...testApp.event,sender:{mainFrame:testApp.event.senderFrame}}),/Untrusted/);
 const frame=testApp.event.senderFrame;frame.url='https://example.com';assert.throws(()=>trusted(testApp.event),/Untrusted/);
 const secondary=await bootMain(dir,{lock:false});assert.equal(secondary.handlers.size,0);assert.equal(secondary.exited,true);
}));
test('quit rejects new work and waits for in-flight save',()=>fixture(async dir=>{
 let release;const gate=new Promise(r=>release=r);const running=await bootMain(dir,{saveGate:gate});
 const save=running.handlers.get('save')(running.event,'alice',{},false);await new Promise(r=>setImmediate(r));running.app.quit();assert.equal(running.exited,false);
 assert.throws(()=>running.handlers.get('players')(running.event),/closing/);release();await save;await new Promise(r=>setImmediate(r));assert.equal(running.exited,true);
}));
test('real ARM64 engine: isolated bank, two portfolios, preview and rejection',()=>fixture(async dir=>{
 const store=createProfileStore(dir);await store.save('nativecheck',{},true);
 const bridge=createFinance({userData:dir,assertPlayer:async id=>{assert(await store.load(id));}});
 const initial=await bridge.finance('nativecheck','main','state');assert.equal(initial.bank,null);assert.equal(initial.portfolio,null);
 await bridge.finance('nativecheck','main','bank-init',['100','50','20']);await bridge.finance('nativecheck','main','portfolio-init',['1000','5']);
 await bridge.createPortfolio('nativecheck','second');await bridge.finance('nativecheck','second','portfolio-init',['250','2']);
 const combined=await bridge.finance('nativecheck','second','state');assert.equal(combined.bank.checkingCents,10000);assert.equal(combined.portfolio.cash,250);
 assert.equal((await bridge.finance('nativecheck','main','state')).portfolio.cash,1000);
 const preview=await bridge.finance('nativecheck','main','budget-preview');assert.equal(typeof preview.preview.report,'string');assert.equal(preview.month,0);
 await assert.rejects(bridge.finance('nativecheck','main','bank-post',['bill','99999']));assert.equal((await bridge.finance('nativecheck','main','state')).bank.checkingCents,10000);
 await bridge.drain();await store.drain();
}));
