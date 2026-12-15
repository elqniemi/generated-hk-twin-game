// Use the packaged game exactly as a keyboard player would. Check the ICC
// street transfer, bar service and the three ferry choices in the Y planner.
// node tests/web-crossings.cjs dist/Harbour.html shots/crossings [lounge|sailing|touch|bus|both]
const {chromium}=require('playwright-core')
const {resolve,join}=require('node:path')
const {pathToFileURL}=require('node:url')
const {mkdirSync}=require('node:fs')
const assert=require('node:assert/strict')
const file=resolve(process.argv[2]||'dist/Harbour.html')
const folder=resolve(process.argv[3]||'shots/crossings')
const mode=process.argv[4]||'both'
async function test(){
 assert.ok(['lounge','sailing','touch','bus','both'].includes(mode))
 const bus=mode==='bus',touch=mode==='touch'||bus,sailing=mode==='sailing'||mode==='touch'
 mkdirSync(folder,{recursive:true})
 const browser=await chromium.launch({executablePath:process.env.CHROMIUM||undefined,
  args:['--enable-unsafe-swiftshader','--disable-dev-shm-usage','--enable-webgl','--js-flags=--max_old_space_size=4096']})
 try{
  const page=await browser.newPage(touch?
   {viewport:{width:844,height:390},hasTouch:true,isMobile:true,deviceScaleFactor:1}:
   {viewport:{width:960,height:564}})
  page.setDefaultTimeout(175000)
  const errors=[]
  page.on('pageerror',e=>errors.push(String(e).slice(0,320)))
  page.on('console',e=>{
   const s=e.text().slice(0,320)
   if(e.type()==='error'||/WebGL.*(INVALID|out of memory)|GLSL|Error: |link failed/i.test(s))errors.push(s)
   if(/Renderer:|Scene |Player |Loaded |^Error:/.test(s))console.log(s)
  })
  page.on('request',req=>{if(/^https?:/.test(req.url()))errors.push('External resource')})
  const snap=async label=>{
   await page.screenshot({path:join(folder,mode+'-'+label+'.png')})
   console.log(label,await page.evaluate(()=>{
    const {panel,service,ferry,speed,ozone,order,seated,weather}=document.body.dataset
    return [panel,service,ferry,speed,ozone,order,seated,weather].join(' ')
   }))
  }
  async function wait(key,value){
   try{
    await page.waitForFunction(([k,v])=>document.body?.dataset[k]===v||window.failed,[key,value])
    assert.equal(await page.evaluate(()=>window.failed||false),false)
   }catch(error){
    console.error('Waiting for',key,value,errors)
    await snap('failure');throw error
   }
  }
  async function press(key,field,expected){
   await page.keyboard.press(key)
   await wait(field,expected)
  }
  async function checkReadout(){
   await page.waitForSelector('#rideInfo')
   const card=await page.locator('#rideInfo').boundingBox()
   const buttons=await page.locator('#padTop').boundingBox()
   assert.ok(card.y>=buttons.y+buttons.height)
   assert.ok(card.width>=210&&card.x+card.width<=page.viewportSize().width)
   assert.equal(await page.evaluate(()=>innerWidth),page.viewportSize().width)
   assert.ok(await page.evaluate(()=>Math.abs(visualViewport.scale-1)<.01))
   assert.match(await page.textContent('#rideTime'),/\d\d:\d\d/)
   assert.ok(await page.textContent('#rideNext'))
  }
  const query=bus?'surface=bus-2-2&mode=ride&surface-time=450&yaw=-.258&pitch=-.119&fov=49&weather=5':
    sailing?'surface=ferry-star-1&mode=ride&surface-time=227&weather=0':
    'at=-448.213,490,1746.342,-.066108,-.264&weather=0'
  const preset=touch&&!bus?'?quality=0&scale=.58':'?quality=2&scale=.65'
  await page.goto(pathToFileURL(file).href+preset+'&mute&'+query,{waitUntil:'domcontentloaded'})
  await wait('state','ready')
  if(sailing){
   assert.equal(await page.inputValue('#station'),'ferry-star-1')
   assert.equal(await page.inputValue('#arrival'),'ride')
   assert.equal(await page.locator('#arrival option[value=drive]').count(),0)
  }
  if(touch)await page.tap('#start')
  else await page.click('#start')
  await wait('state','playing')
  if(!touch||bus)await wait('hdr','on')
  if(bus){
   await wait('service','bus-2-2');await wait('focus','street')
   console.log('Nathan Road, looking through the glass')
   await checkReadout()
   for(const id of ['stick','duck','jump'])assert.equal(await page.isVisible('#'+id),false)
   assert.equal(await page.textContent('#rideView'),'Side')
   assert.ok(await page.isVisible('#use'))
   await page.tap('#padMore');await page.tap('#padFocus');await wait('focus','glass')
   console.log('Manual focus on rain')
   await snap('glass')
   for(const [label,focus] of [['Chase','glass'],['Front','off'],['Side','street']]){
    await page.tap('#rideView')
    await page.waitForFunction(label=>document.querySelector('#rideView').textContent===label,label)
    await wait('focus',focus)
    console.log('Next camera',label,'current focus',focus)
   }
   await snap('street')
  }else if(!sailing){
   await wait('ozone','lounge')
   await press('x','seated','yes')
   await press('e','order','preparing')
   await wait('order','ready');await snap('drink')
   await press('e','order','off')
   await press('x','seated','no')
   await press('r','ozone','lift')
   await wait('weather','5');await snap('icc')
   await press('e','ozone','lounge')
   await wait('weather','0');await snap('lounge')
  }
  if(mode==='both'){
   await press('y','panel','transit')
   await press('5','service','ferry-cheung-chau-1')
   await press('ArrowRight','service','ferry-peng-chau-1')
   await press('r','service','ferry-peng-chau-2')
   await press('ArrowRight','service','ferry-star-1')
   await snap('planner')
   await press('Enter','panel','play')
  }
  if(sailing||mode==='both'){
   await wait('service','ferry-star-1')
   await wait('ferry','deck');await snap('board')
   if(touch){
    await page.waitForSelector('#touchUI[data-mode="ferry"] #rideSpeed')
    await checkReadout()
    assert.equal(await page.textContent('#rideNext'),'Tsim Sha Tsui')
    assert.match(await page.textContent('#rideLine'),/Star Ferry/)
    for(const id of ['duck','jump','padFocus'])assert.equal(await page.isVisible('#'+id),false)
    assert.ok(await page.isVisible('#stick'))
    assert.equal(await page.textContent('#rideView'),'Rail')
    await page.tap('#rideSpeed');await wait('speed','12')
    assert.equal(await page.textContent('#rideRate'),'×12')
    assert.equal(await page.textContent('#rideSpeed'),'1× speed')
    await page.tap('#rideSpeed');await wait('speed','1')
    assert.equal(await page.textContent('#rideSpeed'),'Speed up')
    for(const [name,next] of [['rail','Wake'],['exterior','Deck'],['deck','Rail']]){
     await page.tap('#rideView');await wait('ferry',name)
     assert.equal(await page.isVisible('#stick'),name==='deck')
     assert.equal(await page.textContent('#rideView'),next)
     await snap(name)
    }
    await page.setViewportSize({width:390,height:844})
    await page.waitForSelector('#touchUI.tall')
    await page.tap('#rideView');await wait('ferry','rail')
    await checkReadout()
    await snap('portrait')
   }else{
    await press('1','pace','walk')
    await press('t','speed',sailing?'12':'6')
    await press('t','speed','1')
    await press('c','ferry','rail');await snap('rail')
    await press('c','ferry','exterior');await snap('wake')
    await press('c','ferry','deck')
    await wait('pace','walk')
   }
  }
  assert.deepEqual(await page.evaluate(()=>[Module.ctx.getError(),Module.ctx.isContextLost()]),[0,false])
  assert.deepEqual(errors,[])
 }finally{await browser.close()}
}
test().catch(error=>{console.error(error);process.exitCode=1})
