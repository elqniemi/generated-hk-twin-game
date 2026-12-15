// Compare the playable browser's first frame with the matched native rail stills.
// Run after tools/departure.py --capture. Requires Chromium with WebGL 2 and float targets.
// node tests/web-ferry-frames.cjs dist/Harbour.html shots/ferry dist/Star-Ferry-Comparison.html
const {chromium}=require('playwright-core')
const assert=require('node:assert/strict')
const {resolve,join}=require('node:path')
const {mkdirSync,writeFileSync}=require('node:fs')
const {pathToFileURL}=require('node:url')
const file=pathToFileURL(resolve(process.argv[2]||'dist/Harbour.html'))
const output=resolve(process.argv[3]||'shots/ferry')
const viewer=pathToFileURL(resolve(process.argv[4]||'dist/Star-Ferry-Comparison.html'))

async function compare(browser,reference,quality){
 const name=['Fast','','High','Ultra'][quality]
 await reference.getByRole('button',{name,exact:true}).click()
 const link=new URL(await reference.locator('#open').getAttribute('href'),viewer)
 assert.equal(link.searchParams.get('quality'),String(quality))
 assert.equal(link.searchParams.get('surface-time'),'81')
 const page=await browser.newPage({viewport:{width:1280,height:720},deviceScaleFactor:1})
 const errors=[]
 page.setDefaultTimeout(210000)
 page.on('pageerror',e=>errors.push(e.message))
 page.on('request',req=>{if(/^https?:/.test(req.url()))errors.push('External resource')})
 page.on('console',e=>{
  const line=e.text().slice(0,320)
  if(e.type()==='error'||/WebGL.*(INVALID|out of memory)|GLSL|Error: |link failed/i.test(line))errors.push(line)
  if(/^(Player |Scene )/.test(line))console.log(name,line)
 })
 try{
  await page.goto(file.href+link.search+'&mute&no-hud',{waitUntil:'domcontentloaded'})
  await page.waitForFunction(()=>document.body.dataset.state==='ready'||window.failed)
  assert.equal(await page.inputValue('#quality'),String(quality))
  assert.equal(await page.inputValue('#station'),'ferry-star-1')
  // Capture before the compositor discards the drawing buffer. The viewer
  // launches with Auto 30 and we must sample before it changes the scale.
  await page.evaluate(()=>{
   const show=Module.showGame
   Module.showGame=function(){
    show.call(this)
    const gl=Module.ctx
    window.railFrame={image:gl.canvas.toDataURL(),issue:gl.getError(),lost:gl.isContextLost(),
     size:[gl.drawingBufferWidth,gl.drawingBufferHeight],...document.body.dataset}
   }
  })
  await page.click('#start')
  await page.waitForFunction(()=>window.railFrame||window.failed)
  const frame=await page.evaluate(()=>window.railFrame)
  assert.ok(frame,errors.join('\n'))
  assert.deepEqual(frame.size,[1280,720])
  assert.deepEqual([frame.issue,frame.lost,frame.panel,frame.service,frame.ferry,frame.weather,frame.pace],
                   [0,false,'play','ferry-star-1','rail','0','walk'])
  assert.deepEqual([frame.hdr,frame.adaptive,frame.scale],[quality?'on':'off','on',quality?'100':'64'])
  assert.deepEqual(errors,[])
  writeFileSync(join(output,'web-rail-'+quality+'.png'),Buffer.from(frame.image.split(',')[1],'base64'))
  // Compare averages of 16-pixel squares. The native camera accumulates
  // several samples, so individual ripples, drops and lit windows differ.
  const metrics=await reference.locator('#right').evaluate(async (native,src)=>{
   const web=new Image();web.src=src
   await Promise.all([native.decode(),web.decode()])
   const canvas=document.createElement('canvas')
   canvas.width=1280;canvas.height=720
   const c=canvas.getContext('2d',{willReadFrequently:true})
   const blocks=image=>{
    if(image.naturalWidth!==1280||image.naturalHeight!==720)throw Error('Use full native captures')
    c.drawImage(image,0,0)
    const {data}=c.getImageData(0,0,1280,720),grid=new Float64Array(80*45)
    for(let y=0;y<720;y++)for(let x=0;x<1280;x++){
     const i=(1280*y+x)*4
     grid[80*(y>>4)+(x>>4)]+=(.2126*data[i]+.7152*data[i+1]+.0722*data[i+2])/256
    }
    return grid
   }
   const a=blocks(native),b=blocks(web)
   const errors=Array.from(a,(v,i)=>Math.abs(v-b[i])).sort((x,y)=>x-y)
   return {mean:errors.reduce((x,y)=>x+y)/a.length,p95:errors[Math.floor(a.length*.95)]}
  },frame.image)
  console.log(name,'mean and 95th percentile luma error in 16 px blocks',metrics)
  assert.ok(metrics.mean<13&&metrics.p95<33,'Check the pier, upper rail, clock and reflections in '+name)
 }finally{await page.close()}
}

async function test(){
 mkdirSync(output,{recursive:true})
 const browser=await chromium.launch({executablePath:process.env.CHROMIUM,
  args:['--enable-unsafe-swiftshader','--disable-dev-shm-usage','--enable-webgl','--js-flags=--max_old_space_size=4096']})
 try{
  const reference=await browser.newPage()
  await reference.goto(viewer.href)
  await reference.getByRole('button',{name:'Upper rail'}).click()
  for(const quality of [0,2,3])await compare(browser,reference,quality)
 }finally{await browser.close()}
}
test().catch(error=>{console.error(error);process.exitCode=1})
