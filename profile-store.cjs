'use strict';
const fs = require('node:fs/promises');
const path = require('node:path');
const {randomUUID} = require('node:crypto');
const plain = v => v !== null && typeof v === 'object' && !Array.isArray(v) && (Object.getPrototypeOf(v) === Object.prototype || Object.getPrototypeOf(v) === null);
const validId = id => typeof id === 'string' && /^[a-z0-9_-]{1,40}$/.test(id) && !/^(con|prn|aux|nul|com[0-9]|lpt[0-9])$/i.test(id);
function checkId(id) { if (!validId(id)) throw Error('Invalid local ID (1–40 lowercase letters, digits, hyphens or underscores).'); return id; }
const lookLimits = {skin:4,hair:4,hairColor:4,eyes:4,gender:4,heritage:11,head:3,chest:3,legs:3,shoes:3};
const panelLimits = {Chart:2,Funds:7,Strategy:4,Layout:2};
const routes = {INDIVIDUAL:{Markets:['Stocks','ETFs','Bonds'],Accounts:['Individual brokerage','Joint brokerage'],Funds:['Equity index','Bond fund','Money market']},INSTITUTIONAL:{Markets:['Commercial paper','Corporate bonds','Private credit'],Accounts:['Organizational treasury','Institutional brokerage'],Funds:['Private equity','Venture capital','Interval fund']},PUBLIC:{Markets:['Sovereign debt','Municipal bonds','Reserve assets'],Accounts:['Public treasury','Central bank reserves'],Funds:['Sovereign wealth','Public pension','Infrastructure']}};
function keys(value, allowed) { if (!plain(value) || Object.keys(value).some(k=>!allowed.includes(k))) throw Error('Malformed player profile.'); }
function profile(value) {
  keys(value,['started','look','panels','age','name','stats']);
  if (Buffer.byteLength(JSON.stringify(value),'utf8')>4096) throw Error('Player profile is too large.');
  const out = {started:false,look:{},panels:{},age:18};
  if (Object.hasOwn(value,'started')) { if(typeof value.started!=='boolean')throw Error('Invalid started flag.');out.started=value.started; }
  if (Object.hasOwn(value,'age')) {if(!Number.isInteger(value.age)||value.age<18||value.age>90)throw Error('Age must be 18 to 90.');out.age=value.age;}
  if (Object.hasOwn(value,'name')) {if(typeof value.name!=='string'||(value.name!==''&&!/^[\p{L}][\p{L} .’'-]{1,59}$/u.test(value.name)))throw Error('Invalid character name.');out.name=value.name;}
  if (Object.hasOwn(value,'look')) { keys(value.look,Object.keys(lookLimits));for(const [k,v] of Object.entries(value.look)){if(!Number.isInteger(v)||v<0||v>=lookLimits[k])throw Error('Invalid appearance option: '+k);out.look[k]=v;} }
  if (Object.hasOwn(value,'panels')) {
    keys(value.panels,[...Object.keys(panelLimits),'investment']);
    for(const [k,v] of Object.entries(value.panels)) {
      if(k==='investment') {keys(v,['route','kind','item']);if(!Object.hasOwn(routes,v.route)||!Object.hasOwn(routes[v.route],v.kind)||!routes[v.route][v.kind].includes(v.item))throw Error('Invalid investment selection.');out.panels.investment={route:v.route,kind:v.kind,item:v.item};}
      else {if(!Number.isInteger(v)||v<0||v>=panelLimits[k])throw Error('Invalid panel option: '+k);out.panels[k]=v;}
    }
  }
  if (Object.hasOwn(value,'stats')) {
    const limits={institution:[0,15],employment:[0,3],creditScore:[300,850],team:[0,4],role:[0,3]};
    keys(value.stats,Object.keys(limits));out.stats={};
    for(const [k,v] of Object.entries(value.stats)){
      const [min,max]=limits[k];
      if(!Number.isInteger(v)||(!(k==='creditScore'&&v===0)&&(v<min||v>max)))throw Error('Invalid stats metadata: '+k);
      out.stats[k]=v;
    }
  }
  return out;
}
function createProfileStore(directory) {
  const file=path.join(directory,'players.json');let queue=Promise.resolve();
  const serial=fn=>{const task=queue.then(fn);queue=task.catch(()=>{});return task;};
  async function read() {
    let raw;
    try {raw=await fs.readFile(file,'utf8');}catch(e){if(e.code==='ENOENT')return Object.create(null);throw e;}
    try {const data=JSON.parse(raw);if(!plain(data))throw Error('Expected a player map.');const out=Object.create(null);for(const [id,p] of Object.entries(data)){checkId(id);out[id]=profile(p);}return out;}
    catch(e){throw Error('Player storage is malformed; original file preserved. '+e.message);}
  }
  return {
    ids:()=>serial(async()=>Object.keys(await read())),
    load:id=>{checkId(id);return serial(async()=>{const all=await read();return Object.hasOwn(all,id)?all[id]:null;});},
    save:(id,p,create=false)=>{
      checkId(id);if(typeof create!=='boolean')throw Error('Invalid create flag.');const snapshot=profile(p);
      return serial(async()=>{
        const all=await read();if(create&&Object.hasOwn(all,id))throw Error('ID already used');if(!create&&!Object.hasOwn(all,id))throw Error('ID not found');all[id]=snapshot;
        await fs.mkdir(directory,{recursive:true});const tmp=file+'.'+randomUUID()+'.tmp';let handle;
        try {handle=await fs.open(tmp,'wx',0o600);await handle.writeFile(JSON.stringify(all),'utf8');await handle.sync();await handle.close();handle=null;await fs.rename(tmp,file);}
        finally {if(handle)await handle.close().catch(()=>{});await fs.unlink(tmp).catch(e=>{if(e.code!=='ENOENT')throw e;});}
      });
    },
    drain:()=>queue
  };
}
module.exports={createProfileStore,profile,validId,checkId};
