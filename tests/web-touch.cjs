// Test the shipped launcher, touch gestures and C++ actions in one mobile session.
const {chromium,webkit}=require('playwright-core')
const assert=require('node:assert/strict')
const {mkdirSync}=require('node:fs')
const {join}=require('node:path')
async function check(){
 const url=new URL(process.argv[2]||'http://127.0.0.1:8787/')
 url.searchParams.set('place','macchina')
 url.searchParams.set('enter','1')
 const folder=process.argv[3]||'shots/touch'
 mkdirSync(folder,{recursive:true})
 const useWebKit=process.env.BROWSER==='webkit'
 const browser=useWebKit?await webkit.launch({headless:false,executablePath:process.env.WEBKIT||undefined}):
  await chromium.launch({executablePath:process.env.CHROMIUM||undefined,
  args:['--enable-unsafe-swiftshader','--disable-dev-shm-usage','--enable-webgl']})
 try{
  const p=await browser.newPage({viewport:{width:844,height:390},hasTouch:true,isMobile:true,deviceScaleFactor:2})
  const errors=[]
  p.on('pageerror',e=>errors.push(String(e).slice(0,200)))
  p.on('console',e=>{if(e.type()==='error')errors.push(e.text().slice(0,200))})
  const snap=name=>p.screenshot({path:join(folder,name+'.png'),scale:'css'})
  const state=async wanted=>{
   await p.waitForFunction(w=>document.body.dataset.state===w||window.failed,wanted)
   assert.equal(await p.getAttribute('body','data-state'),wanted,await p.textContent('#activity'))
  }
  p.setDefaultTimeout(155000)
  await p.goto(url.href,{waitUntil:'domcontentloaded'})
  await state('ready')
  assert.equal(await p.getAttribute('body','data-touch'),'1')
  assert.equal(await p.inputValue('#quality'),'0')
  assert.ok(await p.evaluate(()=>document.querySelector('#start').getBoundingClientRect().bottom<=innerHeight))
  await snap('launch')
  await p.tap('#start')
  await state('playing')
  p.setDefaultTimeout(25000)
  const mode=value=>p.waitForFunction(v=>document.querySelector('#touchUI').dataset.mode===v,value)
  const panel=value=>p.waitForFunction(v=>document.body.dataset.panel===v,value)
  const checkToolbar=async()=>{
   const [top,bottom,bar,height]=await p.evaluate(()=>{
    const box=document.querySelector('#canvas').getBoundingClientRect()
    return [box.top,box.bottom,document.querySelector('#padBar').getBoundingClientRect().bottom,innerHeight]
   })
   assert.ok(bar>=44&&Math.abs(top-bar)<1&&Math.abs(bottom-height)<1,'Toolbar must leave the entire map visible')
  }
  await mode('walk')
  assert.equal(await p.evaluate(()=>!!document.pointerLockElement),false)
  assert.match(await p.textContent('#use'),/McLaren/)
  await snap('macchina')
  await p.tap('#use')
  await mode('drive')
  await p.waitForFunction(()=>document.body.dataset.vehicle==='chase')
  await snap('drive')
  await p.tap('#camera')
  await p.waitForFunction(()=>document.body.dataset.vehicle==='cockpit')
  await p.tap('#park')
  await mode('walk')
  console.log('PASS touch driving, camera and parking')
  // Track events at the Wasm boundary without changing the engine responses.
  await p.evaluate(()=>{
   window.gestures=[]
   for(const name of ['_harbourPad','_harbourInput','_harbourKey']){
    let send=Module[name]
    // Emscripten replaces a lazy export with its Wasm function on first use.
    Module[name]=function observe(...args){
     window.gestures.push([name,...args])
     const result=send(...args)
     if(Module[name]!==observe){send=Module[name];Module[name]=observe}
     return result
    }
   }
  })
  // Multi-pointer injection uses Chromium's DevTools protocol.
  let send
  if(!useWebKit){
   const client=await p.context().newCDPSession(p)
   send=(type,touchPoints)=>client.send('Input.dispatchTouchEvent',{type,touchPoints})
   const center=async(selector,id)=>{
    const a=await p.locator(selector).boundingBox()
    return {id,x:a.x+a.width/2,y:a.y+a.height/2}
   }
   const a=await center('#stick',1),b={x:510,y:172,id:2}
   await send('touchStart',[a,b])
   await send('touchMove',[{...a,y:a.y-60},{...b,x:b.x+65}])
   await p.waitForFunction(()=>document.querySelector('#pace').textContent==='Sprint')
   await send('touchMove',[{...a,y:a.y-90},{...b,x:b.x+85}])
   await p.waitForFunction(()=>document.querySelector('#pace').textContent==='Boost')
   await send('touchCancel',[])
   await p.waitForFunction(()=>document.querySelector('#pace').textContent==='Move')
  }
  await p.tap('#jump')
  await p.tap('#duck')
  const events=await p.evaluate(()=>window.gestures)
  if(send){
   assert.ok(events.some(([k,x,y,f])=>k==='_harbourPad'&&y>.9&&f===3))
   assert.ok(events.some(([k,i,x,y,dx])=>k==='_harbourInput'&&i===0&&dx>0))
   console.log('PASS simultaneous stick and look, boost and cancellation')
  }
  assert.ok(events.some(([k,n])=>k==='_harbourKey'&&n===32))
  assert.ok(events.some(([k,x,y,f])=>k==='_harbourPad'&&f===4))
  assert.deepEqual(events.filter(([k])=>k==='_harbourPad').at(-1).slice(1),[0,0,0])
  console.log('PASS jump and slide')
  await p.tap('#padMore')
  await p.tap('#padFly')
  await mode('drone')
  assert.equal(await p.textContent('#jump'),'Rise')
  await p.tap('[data-key="M"]')
  await panel('map')
  if(send){
   await send('touchStart',[{x:430,y:147,id:7},{x:499,y:151,id:8}])
   await send('touchMove',[{x:410,y:148,id:7},{x:550,y:147,id:8}])
   await send('touchEnd',[])
   await p.waitForFunction(()=>window.gestures.some(([k,i,x,y,dx,dy])=>k==='_harbourInput'&&i===3&&dy>0))
  }
  await p.fill('#padSearch','Central')
  await p.waitForFunction(()=>document.body.dataset.selection==='Central')
  await checkToolbar()
  await snap('map')
  await p.tap('#padGo')
  await p.waitForFunction(()=>document.body.dataset.panel==='play'&&document.body.dataset.station==='CEN')
  await p.setViewportSize({width:390,height:844})
  await p.waitForFunction(()=>Module.canvas.height>Module.canvas.width)
  await snap('central')
  await p.tap('[data-key="K"]')
  await panel('rail')
  await p.fill('#padSearch','旺角')
  await p.waitForFunction(()=>document.body.dataset.station==='MOK')
  await checkToolbar()
  await p.tap('#padBack')
  await panel('play')
  await p.tap('[aria-label="Pause"]')
  await panel('menu')
  await p.tap('#padBack')
  await panel('play')
  assert.deepEqual(await p.evaluate(()=>[Module.ctx.isContextLost(),Module.ctx.getError()]),[false,0])
  assert.deepEqual(errors,[])
  console.log('PASS drone, Central, rotation, Chinese MTR search, pause and WebGL')
 }finally{await browser.close()}
}
check().catch(e=>{console.error(e);process.exitCode=1})
