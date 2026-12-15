// Exercise Windows startup with real WebGL draws, including a driver that
// never finishes the detailed link. Works with a packaged file or live URL.
// node tests/web-material-start.cjs dist/Harbour.html [pending quick serial rejected reload]
const {chromium}=require('playwright-core')
const assert=require('node:assert/strict')
const {resolve}=require('node:path')
const {pathToFileURL}=require('node:url')
const [input='dist/Harbour.html',...cases]=process.argv.slice(2)
const game=/^https?:/.test(input)?input:pathToFileURL(resolve(input)).href

async function run(browser,mode){
 const page=await browser.newPage({viewport:{width:800,height:450}})
 const errors=[]
 page.setDefaultTimeout(155000)
 page.on('pageerror',e=>errors.push(e.message))
 try{
  await page.addInitScript(mode=>{
   Object.defineProperty(navigator,'platform',{value:'Win32'})
   Object.defineProperty(navigator,'userAgentData',{value:undefined})
   const proto=WebGL2RenderingContext.prototype
   const target=new WeakMap(),contexts=new Set()
   const t=window.probe={links:[],polls:0,early:0,frames:0,contexts:0,release:!['pending','reload'].includes(mode)}
   const wrap=(key,fn)=>{
    const original=proto[key]
    proto[key]=function(...args){return fn.call(this,original.bind(this),...args)}
   }
   wrap('getParameter',function(read,key){
    if(key===this.MAX_TEXTURE_SIZE||key===this.MAX_RENDERBUFFER_SIZE)return 16384
    if(key===0x9246||key===this.RENDERER)return mode==='serial'?'WebKit WebGL':
     'ANGLE (NVIDIA, NVIDIA GeForce RTX 4070 Laptop GPU Direct3D11)'
    return read(key)
   })
   let parallel
   wrap('getExtension',function(read,name){
    if(mode==='serial'&&name==='WEBGL_debug_renderer_info')return null
    if(name!=='KHR_parallel_shader_compile')return read(name)
    if(mode==='serial')return null
    parallel=read(name)
    return parallel||{COMPLETION_STATUS_KHR:0x91b1}
   })
   wrap('shaderSource',function(set,s,code){
    const kind=code.includes('vec3 paneWater(')?'full':code.includes('void streetReturn(')?'lite':
     code.includes('vec3 lightField(')?'core':''
    if(kind)target.set(s,kind)
    return set(s,code)
   })
   wrap('attachShader',function(attach,p,s){
    if(target.has(s))target.set(p,target.get(s))
    return attach(p,s)
   })
   wrap('linkProgram',function(link,p){
    contexts.add(this);t.contexts=contexts.size
    if(target.has(p))t.links.push([target.get(p),document.body.dataset.state])
    return link(p)
   })
   wrap('getProgramParameter',function(read,p,key){
    if(target.get(p)==='full'){
     if(key===0x91b1){
      t.polls++
      return t.release&&(!parallel||read(p,key))
     }
     if(!t.release)t.early++
     if(mode==='rejected'&&key===this.LINK_STATUS)return false
    }
    return read(p,key)
   })
   if(mode==='rejected')Object.defineProperty(window,'sessionStorage',{get(){throw new DOMException('Unavailable','SecurityError')}})
   const frame=()=>{
    if(document.body?.dataset.state==='playing')t.frames++
    requestAnimationFrame(frame)
   }
   requestAnimationFrame(frame)
  },mode)
  const url=new URL(game)
  url.search='?mute&scale=.5'+(mode==='quick'?'&shaders=quick':'')
  await page.goto(url.href,{waitUntil:'domcontentloaded'})
  await page.waitForFunction(()=>document.body?.dataset.state==='ready'||window.failed)
  const start=Date.now()
  await page.click('#start')
  const wait=async(key,value)=>{
   await page.waitForFunction(([k,v])=>document.body.dataset[k]===v||window.failed,[key,value])
   assert.equal(await page.evaluate(k=>document.body.dataset[k],key),value)
  }
  await wait('state','playing')
  console.log(mode,'first presentation in',Date.now()-start,'ms')
  assert.equal(await page.inputValue('#quality'),mode==='serial'?'2':'3')
  if(mode==='reload'){
   await page.waitForFunction(()=>probe.polls>0)
   assert.ok(await page.evaluate(()=>sessionStorage.getItem('harbour.materialStart')))
   await page.reload({waitUntil:'domcontentloaded'})
   await wait('state','ready')
   await page.click('#start')
   await wait('state','playing')
   assert.equal(await page.evaluate(()=>sessionStorage.getItem('harbour.materialStart')),null)
  }
  if(mode==='pending'){
   await page.waitForFunction(()=>probe.polls>0)
   console.log(mode,'driver pending')
   await wait('material','warming')
   // Advance the clock beyond the former 20-second synchronous fallback.
   await page.evaluate(()=>{
    const clock=performance.now.bind(performance)
    Object.defineProperty(performance,'now',{configurable:true,value:()=>clock()+25000})
   })
   await page.waitForFunction(()=>probe.polls>=3)
   console.log(mode,'past 20 seconds')
  }else await wait('material','core')
  await page.keyboard.press('1')
  await wait('pace','walk')
  console.log(mode,'movement accepted')
  if(mode==='pending'){
   await wait('material','warming')
   await page.evaluate(()=>{probe.release=true})
   await wait('material','full')
   await page.waitForFunction(()=>!sessionStorage.getItem('harbour.materialStart'))
  }
  const result=await page.evaluate(()=>({...probe,gl:Module.ctx.getError(),lost:Module.ctx.isContextLost(),
   pace:document.body.dataset.pace,material:document.body.dataset.material}))
  console.log(mode,JSON.stringify(result))
  assert.equal(result.early,0)
  assert.equal(result.contexts,1)
  assert.equal(result.lost,false)
  assert.equal(result.gl,0)
  assert.ok(result.frames>0)
  assert.equal(result.pace,'walk')
  assert.equal(result.material,mode==='pending'?'full':'core')
  const links=[['core','starting']]
  if(mode==='pending'||mode==='rejected')links.push(['full','playing'])
  assert.deepEqual(result.links,links)
  assert.deepEqual(errors,[])
 }finally{await page.close()}
}
;(async()=>{
 const b=await chromium.launch({executablePath:process.env.CHROMIUM||undefined,
  args:['--enable-unsafe-swiftshader','--disable-dev-shm-usage','--enable-webgl']})
 try{for(const mode of cases.length?cases:['pending','quick','serial','rejected','reload'])await run(b,mode)}
 finally{await b.close()}
})().catch(e=>{console.error(e);process.exitCode=1})
