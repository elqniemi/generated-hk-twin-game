// Real WebGL 2 context loss during the first texture upload and during play.
// Run against the packaged game without the tunnel, network or GPU telemetry.
const {chromium,firefox}=require('playwright-core')
const assert=require('node:assert/strict')
const {mkdirSync,readFileSync}=require('node:fs')
const {join,resolve}=require('node:path')
const {pathToFileURL}=require('node:url')
const input=pathToFileURL(resolve(process.argv[2]||'dist/Harbour.html')).href
const folder=resolve(process.argv[3]||'shots/web-graphics')
mkdirSync(folder,{recursive:true})

async function check(){
 const gecko=process.env.BROWSER==='firefox'
 const browser=gecko?await firefox.launch({executablePath:process.env.FIREFOX||undefined,
  headless:false,firefoxUserPrefs:{'webgl.force-enabled':true}}):
  await chromium.launch({executablePath:process.env.CHROMIUM||undefined,
   args:['--enable-unsafe-swiftshader','--disable-dev-shm-usage','--enable-webgl']})
 try{
  const page=await browser.newPage({viewport:{width:1140,height:695}})
  page.setDefaultTimeout(125000)
  const errors=[]
  let visits=0
  page.on('pageerror',e=>{
   const message=String(e).slice(0,320)
   console.error(message)
   errors.push(message)
  })
  // replaceState removes the one-shot resume parameter without reloading.
  page.on('domcontentloaded',()=>{if(page.url().startsWith(input))visits++})
  page.on('request',req=>{if(/^https?:/.test(req.url()))errors.push('External resource')})
  page.on('console',e=>{
   const message=e.text().slice(0,240)
   console.log(e.type(),message)
   if(message.includes('WebGL 2 is unavailable.'))return
   if(e.type()==='error'||/WebGL.*(INVALID|out of memory)|GLSL|Error: |link failed/i.test(message))errors.push(message)
  })
  // Compare the actual material programs. Common declarations, water and
  // lighting helpers can change size independently of the selected preset.
  const fragment=name=>readFileSync(resolve(__dirname,'..','data','shaders',name+'.frag'),'utf8').trim()
  await page.addInitScript(({core,lite,full})=>{
   const p=new URLSearchParams(location.search)
   // Exercise Windows preset selection independently of the test host OS.
   Object.defineProperty(navigator,'platform',{value:'Win32'})
   Object.defineProperty(navigator,'userAgentData',{value:undefined})
   if(p.has('blocked')){
    Object.defineProperty(window,'WebGL2RenderingContext',{value:undefined})
    return
   }
   const canvas=HTMLCanvasElement.prototype,context=canvas.getContext
   window.testContexts=new Set()
   canvas.getContext=function(name,...args){
    const gl=context.call(this,name,...args)
    if(gl&&name==='webgl2')testContexts.add(this)
    return gl
   }
   const gl=WebGL2RenderingContext.prototype,upload=gl.texImage3D,compile=gl.shaderSource
   if(p.has('memory')){
    const read=gl.getError,extension=gl.getExtension
    // Lack of the optional shader extension must not prevent launch.
    gl.getExtension=function(name){
     return name==='KHR_parallel_shader_compile'?null:extension.call(this,name)
    }
    let injected=false
    gl.getError=function(){
     if(!p.has('safe')&&!injected&&window.testShaders.length){
      injected=true
      return this.OUT_OF_MEMORY
     }
     return read.call(this)
    }
   }
   window.testShaders=[]
   window.earlyStatusReads=0
   const parameter=gl.getShaderParameter
   gl.getShaderParameter=function(s,key){
    if(key===this.COMPILE_STATUS)earlyStatusReads++
    return parameter.apply(this,arguments)
   }
   gl.shaderSource=function(shader,source){
    testShaders.push({core:source.includes(core),lite:source.includes(lite),full:source.includes(full),
      ferry:source.includes('vec3 starFinish('),characters:source.length})
    return compile.apply(this,arguments)
   }
   let fault=p.has('reset')&&!p.has('safe')
   gl.texImage3D=function(...args){
    const result=upload.apply(this,args)
    if(fault){
     fault=false
     this.getExtension('WEBGL_lose_context').loseContext()
    }
    return result
   }
  },{core:fragment('core'),lite:fragment('lite'),full:fragment('world')})
  const state=async v=>{
   await page.waitForFunction(v=>document.body?.dataset.state===v||window.failed,v)
   const result=await page.evaluate(()=>[document.body.dataset.state,document.getElementById('activity')?.textContent])
   console.log(...result)
   assert.equal(result[0],v,result[1])
  }
  const shot=name=>page.screenshot({path:join(folder,name+'.png')})
  await page.goto(input+'?station=CEN&quality=3&scale=1&reset',{waitUntil:'domcontentloaded'})
  await state('ready')
  assert.match(await page.title(),/Harbour/)
  assert.equal(await page.inputValue('#quality'),'3')
  await page.selectOption('#station','SYP')
  await page.selectOption('#arrival','A2')
  await page.fill('#seed','91852')
  await page.click('#start')
  await page.waitForURL(url=>url.searchParams.get('safe')==='1',{waitUntil:'domcontentloaded'})
  await state('playing')
  assert.equal(await page.inputValue('#station'),'SYP')
  assert.equal(await page.inputValue('#arrival'),'A2')
  assert.equal(await page.inputValue('#seed'),'91852')
  assert.equal(await page.inputValue('#quality'),'0')
  assert.ok(!new URL(page.url()).searchParams.has('scale'))
  assert.equal(await page.evaluate(()=>document.body.dataset.adaptive),'on')
  assert.equal(await page.evaluate(()=>testContexts.size),1)
  assert.equal(await page.evaluate(()=>Module.ctx.isContextLost()),false)
  assert.ok(await page.evaluate(()=>Module.canvas.width<=1024))
  const parallel=await page.evaluate(()=>!!Module.ctx.getExtension('KHR_parallel_shader_compile'))
  await page.waitForFunction(mode=>document.body.dataset.material===mode,parallel?'lite':'core')
  const passes=await page.evaluate(()=>testShaders)
  assert.ok(passes.some(s=>s.core),'Missing Windows startup program')
  assert.equal(passes.some(s=>s.lite),parallel,'Fast may only upgrade asynchronously on Windows')
  assert.ok(!passes.some(s=>s.full),'Fast compiled the full material shader')
  assert.ok(passes.every(s=>s.lite===s.ferry),'Ferry materials leaked into an unrelated shader')
  assert.equal(await page.evaluate(()=>earlyStatusReads),0,'Startup waited for individual shader stages')
  console.log('Fast shader source characters',passes.reduce((sum,s)=>sum+s.characters,0))
  const attrs=await page.evaluate(()=>Module.ctx.getContextAttributes())
  for(const key of ['antialias','depth','stencil'])assert.equal(attrs[key],false,key)
  await page.locator('#canvas').click()
  await shot('recovered')
  await page.evaluate(()=>Module.ctx.getExtension('WEBGL_lose_context').loseContext())
  await state('failed')
  await page.locator('#diagnostics summary').click()
  assert.match(await page.inputValue('#report'),/lost.*Gameplay/)
  assert.equal(await page.evaluate(()=>playing||!!Module.mixer||!!document.pointerLockElement||$('intro').inert),false)
  await page.setViewportSize({width:390,height:844})
  await shot('failed')
  assert.equal(await page.evaluate(()=>document.documentElement.scrollWidth>innerWidth),false)
  assert.ok(await page.locator('#start').isEnabled())
  // The actual retry timer is 1.2 seconds. A second loss must stay put.
  await page.waitForTimeout(1700)
  assert.equal(visits,2)
  await page.click('#start')
  await state('ready')
  assert.equal(await page.inputValue('#quality'),'0')
  assert.equal(visits,3)
  await page.setViewportSize({width:1024,height:690})
  await page.goto(input+'?station=CEN&memory',{waitUntil:'domcontentloaded'})
  await state('ready')
  assert.equal(await page.inputValue('#quality'),'auto','automatic Windows graphics preset')
  await page.click('#start')
  await page.waitForURL(url=>url.searchParams.get('safe')==='1',{waitUntil:'domcontentloaded'})
  await state('playing')
  assert.equal(await page.evaluate(()=>document.body.dataset.station),'CEN')
  assert.equal(await page.evaluate(()=>document.body.dataset.material),'core')
  assert.equal(await page.evaluate(()=>testShaders.some(s=>s.full||s.lite)),false)
  await shot('low-memory')
  await page.goto(input+'?blocked',{waitUntil:'domcontentloaded'})
  await state('failed')
  assert.match(await page.textContent('#activity'),/WebGL 2 is unavailable/)
  assert.equal(await page.evaluate(()=>$('intro').inert),false)
  assert.equal(await page.textContent('#label'),'Reload Harbour')
  await shot('unavailable')
  assert.deepEqual(errors,[])
  console.log('PASS startup loss, bounded automatic recovery, gameplay loss, manual retry, memory pressure and unavailable WebGL')
 }finally{await browser.close()}
}
check().catch(e=>{console.error(e);process.exitCode=1})
