'use strict';
const fs=require('node:fs/promises');
const path=require('node:path');
const {execFile}=require('node:child_process');
const {promisify}=require('node:util');
const {checkId,validId}=require('./profile-store.cjs');
const commands=Object.freeze({'state':0,'bank-init':3,'bank-post':2,'schedule-set':6,'budget-preview':0,'budget-advance':0,'portfolio-init':2,'portfolio-status':0,'portfolio-buy':1,'portfolio-sell':1,'portfolio-advance':1,'portfolio-deposit':1,'portfolio-withdraw':1,'portfolio-set-apy':1});
function createFinance({userData,executable=path.join(__dirname,'native','bin','prolego-engine.exe'),run=promisify(execFile),assertPlayer=async()=>{}}) {
  if(!path.isAbsolute(userData)||!path.isAbsolute(executable))throw Error('Finance paths must be absolute.');
  const queues=new Map();
  function serial(id,fn){checkId(id);const task=(queues.get(id)||Promise.resolve()).then(async()=>{await assertPlayer(id);return fn();});const settled=task.catch(()=>{});queues.set(id,settled);settled.then(()=>{if(queues.get(id)===settled)queues.delete(id);});return task;}
  const playerRoot=id=>path.join(userData,'finance',checkId(id));
  const portfolioRoot=(id,p)=>path.join(playerRoot(id),'portfolios',checkId(p));
  async function native(root,command,args=[]) {
    let result;
    try {result=await run(executable,['--root',root,command,...args],{shell:false,windowsHide:true,encoding:'utf8',timeout:15000,maxBuffer:1024*1024});}
    catch(e){
      if(e.killed||e.code==='ERR_CHILD_PROCESS_STDIO_MAXBUFFER')throw Error('Finance engine exceeded its time or output limit.');
      let detail;try{const j=JSON.parse(e.stdout);if(j&&j.ok===false&&typeof j.error==='string')detail=j.error;}catch{}
      throw Error(detail||'Finance engine failed: '+(e.code||e.message));
    }
    let parsed;try{parsed=JSON.parse(result.stdout);}catch{throw Error('Finance engine returned invalid JSON.');}
    if(!parsed||parsed.ok!==true||!Object.hasOwn(parsed,'bank')||!Object.hasOwn(parsed,'portfolio')||!Number.isInteger(parsed.month)||!Array.isArray(parsed.schedules))throw Error('Finance engine returned an invalid state.');
    return parsed;
  }
  // Never follow a renderer-supplied path. Also reject links before JS directory operations.
  async function safeDirectories(target,create=false){
    const relative=path.relative(userData,target);if(relative.startsWith('..')||path.isAbsolute(relative))throw Error('Invalid finance root.');
    let current=userData;
    for(const part of ['',...relative.split(path.sep).filter(Boolean)]){
      if(part)current=path.join(current,part);
      let stat;try{stat=await fs.lstat(current);}catch(e){if(e.code!=='ENOENT')throw e;if(!create)return false;try{await fs.mkdir(current);}catch(m){if(m.code!=='EEXIST')throw m;}stat=await fs.lstat(current);}
      if(stat.isSymbolicLink()||!stat.isDirectory())throw Error('Linked or non-directory finance root rejected.');
    }
    return true;
  }
  async function list(id){
    const base=path.join(playerRoot(id),'portfolios');if(!await safeDirectories(base))return ['main'];
    const entries=await fs.readdir(base,{withFileTypes:true});const ids=[];
    for(const entry of entries){if(entry.isSymbolicLink())throw Error('Linked portfolio directory rejected.');if(entry.isDirectory()&&validId(entry.name))ids.push(entry.name);}
    return ids.length?ids.sort():['main'];
  }
  return {
    portfolios:id=>serial(id,()=>list(id)),
    createPortfolio:(id,name)=>{checkId(name);return serial(id,async()=>{const target=portfolioRoot(id,name);await safeDirectories(path.dirname(target),true);await fs.mkdir(target);return name;});},
    finance:(id,portfolio='main',command,args=[])=>{
      checkId(id);checkId(portfolio);
      if(typeof command!=='string'||!Object.hasOwn(commands,command)||!Array.isArray(args)||args.length!==commands[command])throw Error('Unsupported finance command or argument count.');
      const argv=args.map(value=>{if((typeof value!=='string'&&typeof value!=='number')||(typeof value==='number'&&!Number.isFinite(value)))throw Error('Invalid finance argument.');const s=String(value);if(Buffer.byteLength(s,'utf8')>256||/[\u0000-\u001f\u007f]/u.test(s))throw Error('Invalid finance argument.');return s;});
      return serial(id,async()=>{
        const bank=path.join(playerRoot(id),'bank'),selected=portfolioRoot(id,portfolio);
        if(command==='state'){
          const b=await native(bank,'state');const p=await native(selected,'state');return {ok:true,bank:b.bank,month:b.month,schedules:b.schedules,portfolio:p.portfolio};
        }
        return native(command.startsWith('portfolio-')?selected:bank,command,argv);
      });
    },
    drain:async()=>{await Promise.all([...queues.values()]);}
  };
}
module.exports={createFinance,commands};
