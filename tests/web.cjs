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
  const page=await browser.newPage({viewport:{width:1080,height:687}})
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
  await frame('cover',1)
  await page.locator('#start').click()
  await page.waitForFunction(()=>document.body.dataset.state==='playing'||window.failed)
  assert.equal(await page.evaluate(()=>!!window.failed),false)
  await frame('launch',4)
  const mix=await page.evaluate(()=>[Module.mixer?.state,window.testMix])
  console.log('48 kHz buffers',JSON.stringify(mix))
  assert.equal(mix[0],'running')
  assert.ok(mix[1].sources>=1&&mix[1].volume>0&&mix[1].stereo>0&&mix[1].peak<1.01)
  await page.keyboard.press('b');await frame('camcorder')
  await page.keyboard.press('b');await page.keyboard.press('l')
  await page.keyboard.type('Mikiki');await frame('directory',5)
  await page.keyboard.press('Enter');await frame('mall',5)
  await page.keyboard.press('m');await page.keyboard.type('TST');await frame('map')
  await page.keyboard.press('Enter');await frame('station',5)
  await page.setViewportSize({width:980,height:642})
  await page.keyboard.press('p');await frame('places')
  assert.equal(await page.evaluate(()=>!!window.failed),false)
  assert.deepEqual(errors,[])
 }finally{await browser.close()}
}
check().catch(e=>{console.error(e);process.exitCode=1})
