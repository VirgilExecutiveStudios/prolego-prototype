import {lettering} from './type.mjs';
export function createWidgets(root){
function node(tag,text,where=root){const e=document.createElement(tag);if(text)e.textContent=text;where.append(e);return e;}
function btn(label,fn,where=root){const b=node('button',label,where);b.type='button';b.addEventListener('click',async()=>{b.disabled=true;try{await fn();}catch(e){node('p',e.message,where).className='status';}finally{b.disabled=false;}});return b;}
function select(list,value,parent,fn){const s=node('select','',parent);for(const [i,x] of list.entries()){const o=node('option',x,s);o.value=i;}s.value=value||0;s.onchange=()=>fn(+s.value);return s;}

function heading(tag,text,where=root){const e=node(tag,text,where),art=lettering(text);if(art){const label=node('span',text,e);e.firstChild.remove();label.className='screen-reader';e.append(art);}return e;}
function screen(title){root.replaceChildren();if(title)heading('h1',title);} 
function status(text,where=root){const e=node('p',text,where);e.className='status';e.setAttribute('role','status');return e;}
function panel(title,where,collapsible=false){const container=node(collapsible?'details':'article','',where);heading(collapsible?'summary':'h2',title,container);return container;}return {node,btn,select,panel,heading,screen,status};}
