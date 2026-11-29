'use strict';
const {contextBridge,ipcRenderer}=require('electron');
contextBridge.exposeInMainWorld('game',Object.freeze({
  window:action=>ipcRenderer.invoke('window-control',action),
  ids:()=>ipcRenderer.invoke('players'),
  load:id=>ipcRenderer.invoke('load',id),
  save:(id,p,create=false)=>ipcRenderer.invoke('save',id,p,create),
  finance:(id,portfolio,command,args=[])=>ipcRenderer.invoke('finance',id,portfolio,command,args),
  portfolios:id=>ipcRenderer.invoke('portfolios',id),
  createPortfolio:(id,name)=>ipcRenderer.invoke('create-portfolio',id,name),
  quit:()=>ipcRenderer.invoke('quit')
}));
