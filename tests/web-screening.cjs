// Check the local film player using its final MP4s and photographic guide.
// node tests/web-screening.cjs dist/One-Frame-Ahead.html shots/screening
const {chromium}=require('playwright-core')
const assert=require('node:assert/strict')
const {resolve,join}=require('node:path')
const {pathToFileURL}=require('node:url')
const {mkdirSync}=require('node:fs')

async function test(){
 const file=pathToFileURL(resolve(process.argv[2]||'dist/One-Frame-Ahead.html')).href
 const out=resolve(process.argv[3]||'shots/screening')
 mkdirSync(out,{recursive:true})
 const browser=await chromium.launch({executablePath:process.env.CHROMIUM||undefined,
  args:['--disable-dev-shm-usage']})
 const errors=[]
 try{
  const page=await browser.newPage({viewport:{width:1366,height:768}})
  page.context().on('request',req=>{if(/^https?:/.test(req.url()))errors.push(req.url())})
  page.on('pageerror',e=>errors.push(String(e)))
  page.setDefaultTimeout(50000)
  const snap=id=>page.screenshot({path:join(out,id+'.png')})
  const ready=async(name,time,running=false)=>{
   await page.waitForFunction(([name,time,running])=>{
    const v=document.querySelector('video')
    return v.error||v.currentSrc.endsWith('/'+name+'.mp4')&&v.readyState>=1&&!v.seeking&&
     v.currentTime>=time-.05&&(!running||(!v.paused&&v.currentTime>time+.06))
   },[name,time,running])
   const status=await page.evaluate(()=>{
    const v=document.querySelector('video')
    return {error:v.error?.message,duration:v.duration,time:v.currentTime,paused:v.paused}
   })
   assert.ifError(status.error)
   assert.equal(status.duration,name==='Harbour-Walk'?51.5:120)
   assert.equal(status.paused,!running)
   if(!running)assert.ok(Math.abs(status.time-time)<.06,JSON.stringify(status))
   assert.equal(await page.isVisible('#problem'),false)
  }
  const pause=()=>page.evaluate(()=>{const v=document.querySelector('video');v.pause();return v.currentTime})
  const layout=async()=>{
   const issues=await page.evaluate(()=>{
    const issues=[]
    if(document.documentElement.scrollWidth>innerWidth)issues.push('horizontal overflow')
    for(const id of ['screen','catalogue','play','quality','title','movie','score']){
     const el=document.getElementById(id)
     if(!el.offsetWidth)continue
     const {left,right,top,bottom}=el.getBoundingClientRect()
     if(left<-.5||right>innerWidth+.5||top<-.5||bottom>document.documentElement.scrollHeight+.5)issues.push(id)
     if(id==='movie'&&bottom>innerHeight+1)issues.push('native controls below the fold')
     if(el.scrollWidth>el.clientWidth+1)issues.push(id+' clipped')
    }
    for(const img of document.images)if(!img.naturalWidth)issues.push('bad chapter thumbnail')
    return issues
   })
   assert.deepEqual(issues,[])
  }
  await page.goto(file)
  await ready('One-Frame-Ahead',0)
  assert.equal(await page.locator('.item').count(),12)
  await page.waitForFunction(()=>document.querySelector('video').readyState>=2)
  await layout();await snap('open')
  await page.locator('.item').first().focus()
  await page.keyboard.press('End')
  assert.equal(await page.evaluate(()=>document.activeElement.value),'wake')
  await page.locator('button[value=nathan]').click()
  await ready('One-Frame-Ahead',33,true)
  const t=await pause()
  assert.equal(new URL(page.url()).hash,'#film/nathan')
  await page.selectOption('#quality','lite')
  await ready('One-Frame-Ahead-Lite',t)
  await page.evaluate(()=>document.querySelector('video').play())
  await page.selectOption('#quality','source')
  await ready('One-Frame-Ahead',t,true)
  await pause()
  await page.reload()
  await ready('One-Frame-Ahead',33)
  await page.evaluate(()=>{document.querySelector('video').currentTime=36.5})
  await ready('One-Frame-Ahead',36.5)
  await snap('rain')
  const [guide]=await Promise.all([page.waitForEvent('popup'),page.click('#play')])
  await guide.waitForSelector('.item[aria-pressed=true]')
  assert.equal(new URL(guide.url()).hash,'#film/nathan')
  assert.equal(await guide.inputValue('#lens'),'film80')
  assert.equal(await guide.locator('.item[aria-pressed=true]').getAttribute('value'),'nathan')
  await guide.close()
  for(const [width,height] of [[320,568],[390,844],[640,360],[844,390],[1024,768],[1600,900]]){
   await page.setViewportSize({width,height})
   await layout();await snap('width-'+width)
  }
  await page.click('#walk')
  await ready('Harbour-Walk',0)
  assert.equal(await page.locator('.item').count(),10)
  assert.equal(await page.isVisible('#edition'),false)
  await page.click('button[value=flight]')
  await ready('Harbour-Walk',17.5,true)
  await pause()
  assert.equal(await page.getAttribute('#play','href'),'Harbour-Walks.html#flight')
  await snap('walk')
  await page.evaluate(()=>{document.querySelector('video').currentTime=48})
  await page.waitForSelector('button[value=terrace][aria-pressed=true]')
  assert.equal(new URL(page.url()).hash,'#walk/terrace')
  await page.reload()
  await ready('Harbour-Walk',46)
  await page.click('#film');await ready('One-Frame-Ahead',0)
  await page.evaluate(()=>{document.querySelector('video').currentTime=119.65})
  await page.waitForSelector('button[value=wake][aria-pressed=true]')
  await page.evaluate(()=>document.querySelector('video').play())
  await page.waitForFunction(()=>document.querySelector('video').ended)
  assert.deepEqual(errors,[])
  console.log('PASS offline playback, quality handoff, film lens, chapter seeking, last frame and six viewport sizes')
 }finally{await browser.close()}
}
test().catch(error=>{console.error(error);process.exitCode=1})
