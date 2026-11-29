'use strict';
const {app,BrowserWindow,ipcMain}=require('electron');
const path=require('node:path');
const {pathToFileURL}=require('node:url');
const {createProfileStore}=require('./profile-store.cjs');
const {createFinance}=require('./finance.cjs');
app.setName('PROLEGO Prototype');
const testMode=app.commandLine.hasSwitch('prolego-test');
let userData=path.join(app.getPath('appData'),'PROLEGO Prototype');
if(testMode&&process.env.PROLEGO_TEST_USERDATA){if(!path.isAbsolute(process.env.PROLEGO_TEST_USERDATA))throw Error('Test userData must be absolute.');userData=path.normalize(process.env.PROLEGO_TEST_USERDATA);}
app.setPath('userData',userData);
const indexFile=path.join(__dirname,'index.html'),indexURL=pathToFileURL(indexFile).href;
const windowOptions={titleBarStyle:'hidden',titleBarOverlay:{color:'#000000',symbolColor:'#ffffff',height:40},width:1120,height:800,minWidth:760,minHeight:600,webPreferences:{preload:path.join(__dirname,'preload.cjs'),contextIsolation:true,sandbox:true,nodeIntegration:false}};
function trustedFrame(e,win){return Boolean(win&&!win.isDestroyed()&&e.sender===win.webContents&&e.senderFrame&&e.senderFrame===e.sender.mainFrame&&e.senderFrame.url===indexURL);}
module.exports={windowOptions,trustedFrame};
if(!app.requestSingleInstanceLock()) {app.quit();}
else {
  let win,stopping=false,allowQuit=false;const pending=new Set();
  const store=createProfileStore(userData);
  const finance=createFinance({userData,assertPlayer:async id=>{if(!await store.load(id))throw Error('ID not found');}});
  function handle(channel,fn){ipcMain.handle(channel,(event,...args)=>{
    if(!trustedFrame(event,win))throw Error('Untrusted IPC sender.');
    if(stopping)throw Error('Application is closing; please restart before making changes.');
    const task=Promise.resolve().then(()=>fn(event,...args));pending.add(task);task.then(()=>pending.delete(task),()=>pending.delete(task));return task;
  });}
  handle('players',()=>store.ids());
  handle('load',(_e,id)=>store.load(id));
  handle('save',(_e,id,p,create)=>store.save(id,p,create));
  handle('finance',(_e,id,portfolio,command,args)=>finance.finance(id,portfolio,command,args));
  handle('portfolios',(_e,id)=>finance.portfolios(id));
  handle('create-portfolio',(_e,id,name)=>finance.createPortfolio(id,name));
  handle('quit',()=>{app.quit();return true;});
  handle('window-control',(_e,action)=>{if(action==='min')win.minimize();else if(action==='max'){if(win.isMaximized())win.unmaximize();else win.maximize();}else if(action==='close')app.quit();else throw Error('Invalid window action.');});
  app.on('before-quit',event=>{
    if(allowQuit)return;event.preventDefault();if(stopping)return;stopping=true;
    (async()=>{await Promise.allSettled([...pending]);await finance.drain();await store.drain();allowQuit=true;app.quit();})().catch(error=>{console.error('Could not finish pending writes:',error);stopping=false;});
  });
  app.on('second-instance',()=>{if(win&&!win.isDestroyed()){if(win.isMinimized())win.restore();win.show();win.focus();}});
  app.whenReady().then(async()=>{
    if(stopping)return;
    win=new BrowserWindow(windowOptions);
    win.on('close',event=>{if(!allowQuit){event.preventDefault();app.quit();}});
    win.webContents.setWindowOpenHandler(()=>({action:'deny'}));
    win.webContents.on('will-navigate',event=>event.preventDefault());
    win.webContents.on('will-attach-webview',event=>event.preventDefault());
    win.setMenuBarVisibility(false);await win.loadFile(indexFile);
  }).catch(error=>{console.error('Unable to start PROLEGO:',error);app.quit();});
  app.on('window-all-closed',()=>app.quit());
}
