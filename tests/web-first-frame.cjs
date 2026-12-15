// Neither the last animation-frame yield nor lazy compilation of the first
// draw can move the passenger. Compare the actual WebGL uniforms.
// node tests/web-first-frame.cjs dist/Harbour.html
const {chromium}=require('playwright-core')
const assert=require('node:assert/strict')
const {resolve}=require('node:path')
const {pathToFileURL}=require('node:url')
const game=pathToFileURL(resolve(process.argv[2]||'dist/Harbour.html')).href
async function arrival(browser,delay){
 const page=await browser.newPage({viewport:{width:720,height:405}})
 try{
  page.setDefaultTimeout(155000)
  const errors=[]
  page.on('pageerror',e=>errors.push(e.message))
  await page.goto(game+'?surface=bus-2-2&mode=ride&surface-time=450&yaw=-.258&pitch=-.119&fov=49&weather=5&quality=0&mute&no-hud',
                  {waitUntil:'domcontentloaded'})
  await page.waitForFunction(()=>document.body.dataset.state==='ready'||window.failed)
  await page.evaluate(delay=>{
   const locations=new WeakMap()
   const gl=WebGL2RenderingContext.prototype
   const locate=gl.getUniformLocation,scalar=gl.uniform1f,vector=gl.uniform3fv
   const shot={}
   gl.getUniformLocation=function(program,key){
    const location=locate.call(this,program,key)
    if(location)locations.set(location,key)
    return location
   }
   gl.uniform1f=function(location,value){
    if(locations.get(location)==='time')shot.time??=value
    return scalar.apply(this,arguments)
   }
   gl.uniform3fv=function(location,values,offset=0){
    if(locations.get(location)==='eye')shot.eye??=Array.from(values.subarray(offset,offset+3))
    return vector.apply(this,arguments)
   }
   const alive=Module.graphicsAlive,show=Module.showGame
   // Only the two launcher callbacks use a controlled clock. The same
   // Wasm code still places, simulates and draws the bus in every run.
   if(delay!==null)Module.graphicsAlive=function(step){
    if(step===stages.length-2){
     const t=performance.now()
     Object.defineProperty(performance,'now',{configurable:true,value:()=>t})
    }
    if(step===stages.length-1){
     const t=performance.now()+delay
     // Even two consecutive clock reads can straddle cold compilation.
     // Bound the extra time so clocks inside later setup stay realistic.
     let reads=0
     const now=()=>t+(delay>0&&reads++>0?42:0)
     Object.defineProperty(performance,'now',{configurable:true,value:now})
     shot.adjusted=true
    }
    return alive.call(this,step)
   }
   Module.showGame=function(){
    if(delay!==null)delete performance.now
    show.call(this)
    window.firstView={...shot,service:document.body.dataset.service,error:Module.ctx.getError()}
   }
  },delay)
  await page.click('#start')
  await page.waitForFunction(()=>window.firstView||window.failed)
  const result=await page.evaluate(()=>window.firstView)
  assert.deepEqual(errors,[])
  if(delay!==null)assert.equal(result?.adjusted,true)
  assert.equal(result?.service,'bus-2-2')
  assert.equal(result?.error,0)
  assert.ok(Number.isFinite(result.time)&&result.eye?.length===3&&result.eye.every(Number.isFinite))
  console.log(delay===null?'Real clock':delay+' ms at launch',result.time,result.eye)
  return {time:result.time,eye:result.eye}
 }finally{await page.close()}
}
async function test(){
 const browser=await chromium.launch({executablePath:process.env.CHROMIUM,
  args:['--enable-unsafe-swiftshader','--disable-dev-shm-usage','--enable-webgl']})
 try{
  const live=await arrival(browser,null)
  const a=await arrival(browser,0),b=await arrival(browser,150)
  assert.deepEqual(b,a,'The bus advanced while the launcher was still open')
  assert.deepEqual(live,a,'The first real-time frame moved during startup')
 }finally{await browser.close()}
}
test().catch(error=>{console.error(error);process.exitCode=1})
