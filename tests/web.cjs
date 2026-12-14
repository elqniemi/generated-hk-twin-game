// Test the offline single file from disk. No HTTP server or external requests.
const {chromium} = require('playwright-core')
const {join,resolve} = require('node:path')
const {pathToFileURL} = require('node:url')
const {mkdirSync} = require('node:fs')
const assert = require('node:assert/strict')
const input=resolve(process.argv[2]||'dist/Harbour.html')
const folder=resolve(process.argv[3]||'shots/web')
const params=process.argv[4]||'?quality=1&place=macchina&enter'
async function check(){
 mkdirSync(folder,{recursive:true})
 const browser=await chromium.launch({
  executablePath:process.env.CHROMIUM || undefined,
  args:['--enable-unsafe-swiftshader','--disable-dev-shm-usage','--enable-webgl','--js-flags=--max_old_space_size=4096']
 })
 try{
  const page=await browser.newPage({viewport:{width:1080,height:687},deviceScaleFactor:2})
  const errors=[]
  page.setDefaultTimeout(155000)
  page.on('pageerror',e=>errors.push(String(e).slice(0,480)))
  page.on('console',e=>{
   const s=e.text().slice(0,450)
   if(e.type()==='error'||/WebGL.*(INVALID|out of memory)|GLSL|Error: |link failed/i.test(s))errors.push(s)
   console.log(e.type(),s)
  })
  page.on('request',req=>{if(/^https?:/.test(req.url()))errors.push('External resource '+req.url().slice(0,256))})
  await page.addInitScript(()=>{
   window.testMix={sources:0,volume:0,peak:0,stereo:0,samples:0}
   const start=AudioBufferSourceNode.prototype.start
   AudioBufferSourceNode.prototype.start=function(...args){
    const t=window.testMix
    const a=this.buffer
    if(a?.sampleRate===48000&&a.numberOfChannels===2){
     const l=a.getChannelData(0),r=a.getChannelData(1)
     t.sources++
     for(let i=0;i<l.length;i++){
      t.volume+=l[i]*l[i]+r[i]*r[i];t.peak=Math.max(t.peak,Math.abs(l[i]),Math.abs(r[i]))
      t.stereo+=Math.abs(l[i]-r[i]);t.samples++
     }
    }
    return start.apply(this,args)
   }
  })
  const frame=async (name,n=3)=>{
   await page.evaluate(n=>new Promise(resolve=>{
    function tick(){if(--n<=0)resolve();else requestAnimationFrame(tick)}
    requestAnimationFrame(tick)
   }),n)
   await page.screenshot({path:join(folder,name+'.png')})
   console.log('captured',name)
  }
  await page.goto(pathToFileURL(input).href+params,{waitUntil:'domcontentloaded'})
  await page.waitForFunction(()=>document.body.dataset.state==='ready'||window.failed)
  assert.equal(await page.evaluate(()=>!!window.failed),false)
  const station=page.locator('#station')
  assert.equal(await station.locator('optgroup[label^="MTR"] option').count(),98)
  const start=await station.inputValue()
  const arrival=page.locator('#arrival')
  const initialArrival=await arrival.inputValue()
  await station.selectOption('lrt-761p-1')
  assert.match(await page.locator('#label').textContent(),/Start transit/)
  assert.deepEqual(await arrival.locator('option').evaluateAll(all=>all.map(o=>o.value)),
   ['planner','visit','ride','drive'])
  await station.selectOption('CEN')
  assert.match(await page.locator('#label').textContent(),/Central/)
  assert.equal(await arrival.locator('option').count(),16)
  await arrival.selectOption('J3')
  await station.selectOption('SYP')
  assert.deepEqual(await page.locator('#arrival option').evaluateAll(all=>all.slice(2).map(o=>o.value)),['A1','A2','B1','B2','B3','C'])
  await station.selectOption(start)
  if(start)await arrival.selectOption(initialArrival)
  await frame('cover',1)
  await page.evaluate(()=>{
   window.testTurns=[]
   const dispatch=Module._harbourInput
   Module._harbourInput=(kind,x,y,dx,dy)=>{
    if(kind===0&&Module.panel===0&&(dx||dy))window.testTurns.push([dx,dy])
    return dispatch(kind,x,y,dx,dy)
   }
  })
  await page.locator('#start').click()
  await page.waitForFunction(()=>document.body.dataset.state==='playing'||window.failed)
  assert.equal(await page.evaluate(()=>!!window.failed),false)
  await frame('launch',4)
  assert.deepEqual(await page.evaluate(()=>window.testTurns),[],'pointer lock rotated the arrival camera')
  const mix=await page.evaluate(()=>[Module.mixer?.state,window.testMix])
  console.log('48 kHz buffers',JSON.stringify(mix))
  assert.equal(mix[0],'running')
  assert.ok(mix[1].sources>=1&&mix[1].volume>0&&mix[1].stereo>0&&mix[1].peak<1.01)
  const state=async(field,value)=>{
   try{await page.waitForFunction(([k,v])=>document.body.dataset[k]===v,[field,value])}
   catch(e){
    console.error('Waiting for',field,value,'saw',await page.evaluate(()=>({...document.body.dataset})))
    await page.screenshot({path:join(folder,'failure.png')});throw e
   }
  }
  const waitPanel=p=>state('panel',p)
  const at=s=>state('station',s)
  const paste=text=>page.evaluate(s=>{
   const data=new DataTransfer()
   data.setData('text/plain',s)
   document.dispatchEvent(new ClipboardEvent('paste',{bubbles:true,cancelable:true,clipboardData:data}))
  },text)
  if(params.includes('macchina')&&params.includes('enter')){
   await state('vehicle','ready')
   assert.match(await page.evaluate(()=>localStorage.getItem('harbour.hk.profile.2')),/^HK2 1 /)
   await page.keyboard.press('e');await state('vehicle','chase');await frame('drive',2)
   await page.keyboard.press('c');await state('vehicle','cockpit');await frame('cockpit',2)
   await page.keyboard.press('c');await state('vehicle','nose')
   await page.keyboard.press('e');await state('vehicle','parked')
   // Re-entering a parked car preserves the last driving viewpoint.
   await page.keyboard.press('e');await state('vehicle','nose')
   await page.keyboard.press('e');await state('vehicle','parked')
  }
  const clickUi=async(x,y)=>{
   const [px,py]=await page.evaluate(([x,y])=>{
    const c=Module.canvas,r=c.getBoundingClientRect()
    const scale=Math.min(1.6,Math.max(.3,Math.min(c.width/1060,c.height/683)))
    if(x<0)x+=c.width/scale
    if(y<0)y+=c.height/scale
    return [r.left+x*scale*r.width/c.width,r.top+y*scale*r.height/c.height]
   },[x,y])
   await page.mouse.click(px,py)
  }
  // Changing quality reallocates the drawing buffer. Exercise both the
  // settings menu and the city map with the new size and device scale.
  if(params.includes('settings-test')){
   const clickPref=async(dx,dy)=>{
    const [x,y]=await page.evaluate(([dx,dy])=>{
     const c=Module.canvas,r=c.getBoundingClientRect()
     const scale=Math.min(1.6,Math.max(.3,Math.min(c.width/1060,c.height/683)))
     return [r.left+(.5+dx*scale/c.width)*r.width,r.top+(.5+dy*scale/c.height)*r.height]
    },[dx,dy])
    await page.mouse.click(x,y)
   }
   await page.setViewportSize({width:692,height:440})
   await page.waitForFunction(()=>Module.canvas.width===Module.width&&Module.canvas.height===Module.height)
   await page.keyboard.press('Escape');await waitPanel('menu')
   const quality=async(q,x)=>{
    await clickPref(x,47)
    await page.waitForFunction(level=>document.querySelector('#quality').value===level&&
     Module.canvas.width===Module.width&&Module.canvas.height===Module.height, String(q))
   }
   await quality(3,317);await state('scale','100')
   await clickPref(174,14);await state('adaptive','on')
   await clickPref(291,14);await state('adaptive','off');await state('scale','84')
   await clickPref(291,14);await state('scale','67')
   await clickPref(291,14);await state('scale','50')
   await clickPref(291,14);await state('scale','100')
   await frame('ultra-menu',2)
   // The geometry and shadow paths stay at Ultra. Exercise the manual
   // world resolution independently on software WebGL test machines.
   await clickPref(291,14);await state('scale','84')
   await clickPref(291,14);await state('scale','67')
   await clickPref(291,14);await state('scale','50')
   await clickPref(297,-249);await waitPanel('play');await frame('ultra-play',3)
   await page.keyboard.press('Escape');await waitPanel('menu')
   await quality(0,61);await state('scale','64')
   await clickPref(150,-249);await waitPanel('map')
   await page.keyboard.type('Central');await at('CEN');await state('selection','Central')
   await page.keyboard.press('Enter');await waitPanel('play');await at('CEN')
   await frame('from-settings',3)
   assert.equal(await page.evaluate(()=>!!window.failed),false)
   assert.deepEqual(errors,[])
   return
  }
  await page.keyboard.press('b');await frame('camcorder')
  await page.keyboard.press('b');await page.keyboard.press('l')
  await page.keyboard.type('Mikiki');await frame('directory',5)
  await page.keyboard.press('Enter');await frame('mall',5)
  await page.keyboard.press('i');await waitPanel('floor')
  await clickUi(137,148);await clickUi(102,202);await frame('floor-mall',2)
  await page.keyboard.press('Escape');await waitPanel('play')
  await page.keyboard.press('k');await waitPanel('rail')
  for(const [w,h] of [[1600,910],[985,640],[2060,1150]]){
   await page.setViewportSize({width:w,height:h})
   await page.waitForFunction(()=>Module.canvas.width===Module.width&&Module.canvas.height===Module.height)
   await clickUi(116,246);await at('ADM')
   await clickUi(116,466);await at('CEN')
   console.log('Selected Admiralty and Central at',w,h)
  }
  await frame('central')
  await page.keyboard.type('TST');await at('TST');await frame('map')
  await page.keyboard.press('Enter');await frame('station',5)
  await waitPanel('play');await at('TST')
  await page.keyboard.press('m');await waitPanel('map')
  await paste('西營盤站出口A2');await state('selection','Sai Ying Pun  /  A2')
  await page.keyboard.press('Delete');await state('selection','')
  await page.keyboard.type('SYP A2');await state('selection','Sai Ying Pun  /  A2')
  await frame('atlas',2)
  await clickUi(-399,-74);await state('saved','1')
  await clickUi(-87,-74);await waitPanel('play');await frame('syp-a2',3)
  await page.keyboard.press('m');await waitPanel('map')
  await page.keyboard.type('Central');await at('CEN');await state('selection','Central')
  await frame('city-central',2)
  await clickUi(338+68+45*11+19,-143);await state('selection','Central  /  J3')
  await frame('city-j3',2)
  await clickUi(-124,41);await waitPanel('floor');await frame('floor-j3',2)
  await page.keyboard.press('Escape');await waitPanel('map');await state('selection','Central  /  J3')
  await clickUi(806,42);await state('directions','mtr');await frame('plan-rail',2)
  await clickUi(91,106);await state('directions','walk')
  await clickUi(117,258);await frame('plan-walk',2)
  await page.keyboard.press('ArrowRight');await state('directions','mtr')
  await page.keyboard.press('Escape');await state('directions','none')
  await page.keyboard.press('Delete');await state('selection','')
  await paste('Central');await state('selection','Central')
  await clickUi(-218,-74);await waitPanel('play');await state('waypoint','Central')
  await frame('guide',3)
  await page.keyboard.press('j');await state('waypoint','')
  await page.keyboard.press('m');await waitPanel('map')
  await page.keyboard.type('Central');await at('CEN')
  await clickUi(-328,-74);await waitPanel('play');await at('CEN')
  await frame('central-platform',3)
  await page.keyboard.press('i');await waitPanel('floor');await frame('floor-central',2)
  await clickUi(239,149);await clickUi(151,199)
  await clickUi(-252,-62);await waitPanel('play');await at('CEN')
  await frame('guide-exit',3)
  if(params.includes('macchina')&&params.includes('enter')){
   await page.keyboard.press('m');await waitPanel('map')
   await paste('McLaren');await state('selection','McLaren')
   await clickUi(-87,-74);await waitPanel('play');await state('vehicle','nose')
   await frame('back-to-car',2)
   await page.keyboard.press('m');await waitPanel('map');await clickUi(235,-53)
   await state('selection','Cross-Harbour    /    Hung Hom');await frame('drives')
   await clickUi(-208,-74);await state('selection','Cross-Harbour    /    Wan Chai')
   await clickUi(-87,-74);await waitPanel('play');await state('waypoint','Wan Chai');await frame('tunnel-start')
  }
  await page.setViewportSize({width:980,height:642})
  await page.keyboard.press('p');await frame('places')
  await waitPanel('places')
  assert.equal(await page.evaluate(()=>!!window.failed),false)
  assert.deepEqual(errors,[])
 }finally{await browser.close()}
}
check().catch(e=>{console.error(e);process.exitCode=1})
