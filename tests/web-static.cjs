// Exercise the Cloudflare package through HTTP, including a failed and corrupt
// first transfer. Only the test page's fetch is modified, never the served data.
const {chromium,firefox}=require('playwright-core')
const assert=require('node:assert/strict')
const {resolve,join}=require('node:path')
const {mkdirSync}=require('node:fs')

async function check(){
 const url=new URL(process.argv[2]||'http://127.0.0.1:8787/?safe=1')
 const folder=resolve(process.argv[3]||'shots/cloudflare')
 const faults=process.argv.includes('--faults')
 const gecko=process.env.BROWSER==='firefox'
 mkdirSync(folder,{recursive:true})
 const browser=gecko?await firefox.launch({
  headless:false,executablePath:process.env.FIREFOX||undefined,firefoxUserPrefs:{'webgl.force-enabled':true}
 }):await chromium.launch({
  executablePath:process.env.CHROMIUM||undefined,
  args:['--enable-unsafe-swiftshader','--disable-dev-shm-usage','--enable-webgl']
 })
 try{
  const page=await browser.newPage({viewport:{width:1366,height:768}})
  page.setDefaultTimeout(155000)
  const errors=[],blocks=new Set()
  let scripts=0,wasm=0
  page.on('pageerror',e=>errors.push(String(e).slice(0,200)))
  page.on('response',r=>{
   const {origin,pathname}=new URL(r.url())
   if(origin!==url.origin||r.status()>=400)errors.push([r.status(),pathname])
   if(!pathname.startsWith('/assets/'))return
   if(!r.headers()['cache-control']?.includes('immutable'))errors.push('Unversioned cache '+pathname)
   if(pathname.endsWith('.bin'))blocks.add(pathname)
   if(pathname.endsWith('/harbour.js'))scripts++
   if(pathname.endsWith('.wasm')){
    wasm++
    if(!r.headers()['content-type']?.startsWith('application/wasm'))errors.push('Wrong Wasm MIME')
   }
  })
  page.on('console',e=>{
   const text=e.text().slice(0,180)
   if(e.type()==='error'||/WebGL.*(INVALID|out of memory)|GLSL|Error: |link failed/i.test(text))errors.push(text)
  })
  if(faults)await page.addInitScript(()=>{
   const fetch=window.fetch
   let first
   window.retries=0
   window.fetch=async (path,options)=>{
    if(typeof path==='string'&&path.endsWith('.bin')){
     first??=path
     if(path===first){
      if(++window.retries===1)return new Response('Interrupted',{status:503})
      if(window.retries===2)return new Response(new Uint8Array(4*1024*1024))
     }
    }
    return fetch.call(window,path,options)
   }
  })
  const state=async wanted=>{
   await page.waitForFunction(w=>document.body?.dataset.state===w||window.failed,wanted)
   const result=await page.evaluate(()=>[document.body.dataset.state,document.querySelector('#activity')?.textContent])
   assert.equal(result[0],wanted,result[1])
  }
  const response=await page.goto(url.href,{waitUntil:'domcontentloaded'})
  assert.equal(response.status(),200)
  assert.ok(!response.headers()['cache-control']?.includes('immutable'))
  assert.match(await page.title(),/hongkongtwinthegame/)
  await state('ready')
  if(faults)assert.equal(await page.evaluate(()=>window.retries),3)
  const html=await page.content()
  const expected=new Set(html.match(/'[0-9a-f]{64}'/g).map(s=>'/assets/world/'+s.slice(1,-1)+'.bin'))
  assert.ok(expected.size>1)
  assert.deepEqual(blocks,expected)
  assert.equal(scripts,1)
  assert.equal(wasm,1)
  const station=page.locator('#station')
  assert.equal(await station.locator('optgroup[label^="MTR"] option').count(),98)
  const services=station.locator('optgroup[label="Trams and buses"] option')
  assert.deepEqual(await services.evaluateAll(options=>options.map(o=>o.value)),
   ['tram-kt-skw-1','lrt-761p-1','gmb-27m-1','bus-2-1'])
  console.log(browser.version(),blocks.size,'unique blocks',faults?'including retry after HTTP 503 and incorrect SHA-256':'')
  await page.screenshot({path:join(folder,'launch.png')})
  for(const width of [320,390,720,1366]){
   await page.setViewportSize({width,height:768})
   assert.ok(await page.evaluate(()=>document.querySelector('main').scrollWidth<=innerWidth),'Overflow at '+width)
   if(width===390)await page.screenshot({path:join(folder,'small.png')})
  }
  await page.click('#start')
  await state('playing')
  await page.keyboard.down('w')
  await page.waitForTimeout(800)
  await page.keyboard.up('w')
  await page.screenshot({path:join(folder,'play.png')})
  await page.keyboard.press('m')
  await page.waitForFunction(()=>document.body.dataset.panel==='map')
  await page.keyboard.type('Central')
  await page.waitForFunction(()=>document.body.dataset.selection==='Central')
  await page.keyboard.press('Enter')
  await page.waitForFunction(()=>document.body.dataset.panel==='play'&&document.body.dataset.station==='CEN')
  await page.screenshot({path:join(folder,'central.png')})
  assert.deepEqual(await page.evaluate(()=>[Module.ctx.isContextLost(),Module.ctx.getError()]),[false,0])
  assert.deepEqual(errors,[])
  console.log('PASS scene, walking input, city map and Central without graphics errors')
 }finally{await browser.close()}
}
check().catch(e=>{console.error(e);process.exitCode=1})
