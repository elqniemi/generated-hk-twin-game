// One pointer per thumb, plus independent held actions. Touch input never
// synthesizes browser keyboard events or requests a desktop pointer lock.
if(touchMode){
 const root=$('touchUI'), stick=$('stick'), bar=$('padBar'), search=$('padSearch');
 const holds=new Map(), contacts=new Map();
 let axisX=0,axisY=0,pace=0,stickId=null,lookId=null,lastX=0,lastY=0;
 let drive=false,flying=false,firstTouch=null,pinch=0,scroll=0,cancelTap=false;
 root.hidden=false;
 const key=(value,mods=0)=>{
  if(!playing||!Module._harbourKey)return;
  Module._harbourKey(value.length===1?value.charCodeAt(0):Number(value),mods);
 };
 function send(){
  if(!Module._harbourPad)return;
  let flags=pace,forward=axisY;
  for(const action of holds.values()){
   if(drive&&action!=='hand')forward+=action==='up'?1:-1;
   else flags|=action==='down'?4:8;
  }
  Module._harbourPad(axisX,Math.max(-1,Math.min(1,forward)),flags);
 }
 function moveStick(e){
  const r=stick.getBoundingClientRect(),radius=r.width*.36;
  let x=(e.clientX-r.left-r.width/2)/radius;
  let y=drive?0:(e.clientY-r.top-r.height/2)/radius;
  const length=Math.hypot(x,y),amount=Math.max(0,Math.min(1,(length-.12)/.88));
  const scale=length?amount/length:0;
  axisX=x*scale;axisY=-y*scale;
  pace=drive?0:length>1.78?3:length>1.04?1:0;
  $('stickCap').style.transform='translate('+axisX*radius*.8+'px,'+(-axisY*radius*.8)+'px)';
  stick.classList.toggle('fast',!!pace);
  $('pace').textContent=drive?'Steer':pace===3?'Boost':pace?'Sprint':'Move';
  send();
 }
 function neutral(){
  axisX=axisY=pace=0;stickId=null;
  stick.classList.remove('moving','fast');
  $('stickCap').style.transform='';
  $('pace').textContent=drive?'Steer':'Move';
 }
 function reset(){
  neutral();lookId=null;holds.clear();contacts.clear();firstTouch=null;
  root.querySelectorAll('.held').forEach(b=>b.classList.remove('held'));
  send();
 }
 function tray(open){
  reset();$('padTray').hidden=!open;$('padMore').setAttribute('aria-expanded',String(open));
 }
 function capture(el,e){
  try{el.setPointerCapture(e.pointerId)}catch(_){}
 }
 function hold(el,begin,end){
  let active=null;
  el.addEventListener('pointerdown',e=>{
   if(active!==null&&el.hasPointerCapture(active))return;
   e.preventDefault();active=e.pointerId;capture(el,e);begin(e);
  });
  const finish=e=>{if(active===e.pointerId){active=null;end(e)}};
  for(const name of ['pointerup','pointercancel','lostpointercapture'])el.addEventListener(name,finish);
 }
 hold(stick,e=>{stickId=e.pointerId;stick.classList.add('moving');moveStick(e)},e=>{
  if(e.pointerId===stickId){neutral();send()}
 });
 stick.addEventListener('pointermove',e=>{if(e.pointerId===stickId)moveStick(e)});
 for(const b of root.querySelectorAll('[data-hold]')){
  hold(b,e=>{
   const action=b.dataset.hold;
   b.classList.add('held');holds.set(e.pointerId,action);
   if(action==='up'&&!drive&&!flying)key('32');
   send();
  },e=>{holds.delete(e.pointerId);b.classList.remove('held');send()});
 }
 for(const b of root.querySelectorAll('[data-key]')){
  b.addEventListener('click',()=>{
   if(! $('padTray').hidden)tray(false);
   if(b=== $('padGo')&&Module.panel===7&&!search.value){search.focus();return}
   if(b=== $('padGo')||b=== $('padRoute'))search.blur();
   key(b.dataset.key,Number(b.dataset.mod||0));
  });
 }
 $('padMore').onclick=()=>tray(true);
 $('padClose').onclick=()=>tray(false);
 $('padTray').onclick=e=>{if(e.target===$('padTray'))tray(false)};
 Module.touchRide=(next,line,time,speed,progress)=>{
  $('rideNext').textContent=next;
  $('rideLine').textContent=line;
  $('rideTime').textContent=time;
  $('rideRate').textContent=speed?'×'+speed:'';
  $('rideTrack').firstElementChild.style.transform='scaleX('+progress/300+')';
 };
 Module.touchHud=(state,prompt)=>{
  const wasDriving=drive,wasFlying=flying;
  const passenger=!!(state&32),ferry=!!(state&128),view=(state>>8)&3;
  const hideStick=passenger&&(!ferry||view!==0||!!(state&2048));
  drive=!!(state&1);flying=!!(state&2);
  if(wasDriving!==drive||wasFlying!==flying||stick.hidden!==hideStick||(root.dataset.mode==='ferry')!==ferry)reset();
  root.classList.toggle('car',drive);
  root.dataset.mode=ferry?'ferry':drive?'drive':flying?'drone':state&4?'train':state&8?'indoor':'walk';
  stick.hidden=hideStick;
  $('jump').hidden=$('duck').hidden=passenger;
  $('rideView').hidden=$('rideSpeed').hidden=!passenger;
  $('rideInfo').hidden=!passenger||!!(state&4096);
  $('rideView').textContent=(ferry?['Rail','Wake','Deck']:['Side','Chase','Front'])[view];
  $('rideSpeed').textContent=state&1024?'1× speed':'Speed up';
  $('jump').textContent=drive?'Gas':flying?'Rise':'Jump';
  $('duck').textContent=drive?'Brake':flying?'Down':'Slide';
  $('padSeat').textContent=state&64?'Change line':'Sit / stand';
  $('padFly').textContent=flying?'Land':'Drone';
  $('padCar').textContent=state&16?'Leave vehicle':state&32?'Get off':drive?'Park car':'Call car';
  $('park').textContent=state&16?'Doors':'Park';
  $('drift').textContent=state&16?'Hold':'Drift';
  $('padReset').textContent=drive?'Recover':state&32?'Transit':state&8?'Leave':'Return';
  const match=prompt.match(/^([EGTX])\s{2,}(.+?)(?:\s+·\s+|$)/);
  $('use').hidden=ferry&&(!match||!['E','X'].includes(match[1]));
  const title=flying?'Land':match?match[2].replace(/\s+/g,' '):'Use';
  $('use').dataset.key=flying?'F':match?match[1]:'E';
  $('use').textContent=title.length>24?title.slice(0,22)+'…':title;
  $('use').setAttribute('aria-label',title);
 };
 // Keep the search and back row outside the canvas. Pointer conversion uses
 // the canvas bounding rectangle, even after rotation or keyboard resize.
 let screenWidth=0,screenHeight=0;
 function layout(){
  screenWidth=innerWidth;screenHeight=innerHeight;
  // WebKit can keep the old CSS layout viewport for a rotation. Use the
  // same dimensions as the renderer for the scene and both thumb zones.
  document.body.style.setProperty('--pad-width',innerWidth+'px');
  document.body.style.setProperty('--pad-height',innerHeight+'px');
  root.classList.toggle('tall',innerHeight>innerWidth);
  const top=bar.hidden?0:bar.offsetHeight;
  canvas.style.setProperty('--pad-inset',top+'px');
  Module.touchInset=top;dimensions();
 }
 // The Places and building launchers can open a panel before the first frame.
 // Measure the toolbar again when the game becomes visible.
 if(window.ResizeObserver)new ResizeObserver(layout).observe(bar);
 layout();
 Module.clearTransitSearch=()=>{search.value='';search.blur()};
 Module.touchPanel=id=>{
  tray(false);search.blur();search.value='';
  $('playPad').hidden=id!==0;bar.hidden=id===0;
  const canSearch=[1,4,5,7].includes(id);
  $('padGo').textContent=id===7?'Select':'Go';
  search.hidden=$('padGo').hidden=!canSearch;
  $('padRoute').hidden=id!==1&&id!==5;
  $('padTitle').hidden=canSearch;
  $('padTitle').textContent=['','MTR','Settings','Places','Buildings','City map','Floor plan','Transit'][id];
  search.placeholder=id===1?'Station or exit':id===4?'Find a building':id===7?'Stop name or line':'Search the city';
  layout();
 };
 function replaceQuery(){
  if(!searching()||!Module._harbourText)return;
  Module._harbourText(-2);
  if(search.value)inputText(search.value);
  else Module._harbourText(-1);
 }
 search.addEventListener('input',e=>{if(!e.isComposing)replaceQuery()});
 search.addEventListener('compositionend',e=>{e.stopPropagation();replaceQuery()});
 search.addEventListener('paste',e=>e.stopPropagation());
 // Emscripten installs keyboard listeners on window in the capture phase.
 for(const type of ['keydown','keyup','keypress']){
  window.addEventListener(type,e=>{
   if(e.target!==search)return;
   e.stopImmediatePropagation();
   if(type==='keydown'&&!e.isComposing){
    if(e.key==='Enter'){e.preventDefault();search.blur();if(Module.panel!==7||search.value)key('257')}
    else if(e.key==='Escape')search.blur();
   }
  },true);
 }
 function distance(){
  const [a,b]=contacts.values();
  return Math.hypot(a.x-b.x,a.y-b.y);
 }
 function touchPointer(e){
  if(e.pointerType==='mouse'&&Module.panel!==0)return;
  if(!playing)return;
  e.stopImmediatePropagation();
  if(e.cancelable)e.preventDefault();
  const id=e.pointerId;
  if(e.type==='pointerdown'){
   capture(canvas,e);
   if(!Module.panel){
    if(lookId===null){lookId=id;lastX=e.clientX;lastY=e.clientY}
    return;
   }
   search.blur();
   contacts.set(id,{x:e.clientX,y:e.clientY});
   if(contacts.size===1){
    firstTouch=id;cancelTap=false;scroll=0;
    dispatchPointer(1,e);
   }else{
    const first=contacts.get(firstTouch);
    cancelTap=true;
    if(first)dispatchPointer(4,{clientX:first.x,clientY:first.y});
    pinch=distance();
   }
  }else if(e.type==='pointermove'){
   if(!Module.panel){
    if(lookId!==id)return;
    const gain=2.65;
    Module._harbourInput(0,0,0,(e.clientX-lastX)*gain,(e.clientY-lastY)*gain);
    lastX=e.clientX;lastY=e.clientY;return;
   }
   const old=contacts.get(id);if(!old)return;
   contacts.set(id,{x:e.clientX,y:e.clientY});
   if(contacts.size>1){
    const d=distance();
    if(d>2&&pinch>2&&[1,5,6].includes(Module.panel)){
     const [a,b]=contacts.values();
     dispatchPointer(3,{clientX:(a.x+b.x)/2,clientY:(a.y+b.y)/2},Math.max(-3,Math.min(3,Math.log(d/pinch)*5)));
    }
    pinch=d;
   }else if(firstTouch===id){
    const list=Module.panel===4||Module.panel===7||([1,5].includes(Module.panel)&&e.clientX<innerWidth*.26);
    if(list){
     scroll+=e.clientY-old.y;
     if(Math.abs(scroll)>14){
      if(!cancelTap)dispatchPointer(4,e);
      cancelTap=true;dispatchPointer(3,e,Math.sign(scroll));scroll=0;
     }
    }else if(!cancelTap)dispatchPointer(0,e);
   }
  }else{
   if(lookId===id)lookId=null;
   if(contacts.delete(id)&&firstTouch===id){
    dispatchPointer(cancelTap||e.type!=='pointerup'?4:2,e);firstTouch=null;
   }
  }
 }
 for(const event of ['pointerdown','pointermove','pointerup','pointercancel','lostpointercapture'])
  canvas.addEventListener(event,touchPointer,true);
 // This canvas is already driven by pointer events. GLFW's legacy touch
 // bridge also fabricates mouse clicks and tries to cancel touchcancel.
 for(const event of ['touchstart','touchmove','touchend','touchcancel'])
  canvas.addEventListener(event,e=>e.stopImmediatePropagation(),{capture:true,passive:true});
 // Some WebKit hosts rotate without delivering a resize event. Check
 // the cached viewport at the start of the existing frame, with no timer.
 Module.touchViewport=()=>{
  if(screenWidth!==innerWidth||screenHeight!==innerHeight){reset();layout()}
 };
 window.addEventListener('resize',Module.touchViewport);
 window.addEventListener('blur',reset);
 document.addEventListener('visibilitychange',reset);
}
