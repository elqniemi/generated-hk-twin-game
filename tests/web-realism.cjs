// Exercise the packaged offline renderer through real WebGL, keyboard and
// pointer events. Usage: web-realism.cjs FILE OUTPUT [manual|auto|fallback|optics|glass].
const {chromium}=require('playwright-core')
const {resolve,join}=require('node:path')
const {pathToFileURL}=require('node:url')
const {mkdirSync}=require('node:fs')
const assert=require('node:assert/strict')
const file=resolve(process.argv[2]||'dist/Harbour.html')
const folder=resolve(process.argv[3]||'shots/realism')
const mode=process.argv[4]||'manual'
const manual=mode==='manual',fallback=mode==='fallback',optics=mode==='optics',glass=mode==='glass'
async function test(){
 mkdirSync(folder,{recursive:true})
 const browser=await chromium.launch({executablePath:process.env.CHROMIUM||undefined,
  args:['--enable-unsafe-swiftshader','--disable-dev-shm-usage','--enable-webgl','--js-flags=--max_old_space_size=4096']})
 try{
  const page=await browser.newPage({viewport:glass?{width:744,height:438}:{width:960,height:564}})
  page.setDefaultTimeout(175000)
  const errors=[]
  page.on('pageerror',e=>errors.push(String(e).slice(0,320)))
  page.on('console',e=>{
   const s=e.text().slice(0,320)
   if(e.type()==='error'||/WebGL.*(INVALID|out of memory)|GLSL|Error: |link failed/i.test(s))errors.push(s)
   if(/Renderer:|Scene |Player |Loaded |^Error:/.test(s))console.log(s)
  })
  page.on('request',req=>{if(/^https?:/.test(req.url()))errors.push('External resource')})
  await page.addInitScript(disableFloat=>{
   const p=WebGL2RenderingContext.prototype,ext=p.getExtension,allocate=p.texImage2D
   window.renderTargets=[]
   const mip=p.generateMipmap,param=p.texParameteri,bind=p.bindTexture,active=p.activeTexture
   const optics=new WeakSet()
   let unit=0x84c0, current=null
   window.focusLayers=0
   p.activeTexture=function(v){
    unit=v
    return active.call(this,v)
   }
   p.bindTexture=function(t,tex){
    if(unit===this.TEXTURE6&&t===this.TEXTURE_2D)current=tex
    return bind.call(this,t,tex)
   }
   p.texParameteri=function(t,k,v){
    if(unit===this.TEXTURE6&&t===this.TEXTURE_2D&&k===this.TEXTURE_MAX_LEVEL&&v===5&&current)optics.add(current)
    return param.call(this,t,k,v)
   }
   p.generateMipmap=function(...args){
    if(unit===this.TEXTURE6&&args[0]===this.TEXTURE_2D&&optics.has(current))window.focusLayers++
    return mip.apply(this,args)
   }
   p.getExtension=function(name){
    if(disableFloat&&/color_buffer|anisotropic/.test(name))return null
    return ext.apply(this,arguments)
   }
   p.texImage2D=function(...v){
    if(v[8]===null&&(v[2]===this.RGBA16F||v[2]===this.RGBA8))renderTargets.push(v.slice(2,5))
    return allocate.apply(this,v)
   }
  },fallback)
  const snap=async label=>{
   await page.screenshot({path:join(folder,mode+'-'+label+'.png')})
   console.log(label,await page.evaluate(()=>({...document.body.dataset})))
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
  const query='?quality=2&scale=0.63&mute'+(manual?'&doors=use':fallback?'&lens=film80':
   optics?'&place=seven&lens=camcorder':glass?'&surface=bus-2-2&mode=ride&surface-time=453.5&yaw=-.089&pitch=-.055&fov=47&focus=glass':'&place=seven')
  await page.goto(pathToFileURL(file).href+query,{waitUntil:'domcontentloaded'})
  await wait('state','ready')
  if(manual){
   await page.selectOption('#station','seven')
   assert.match(await page.textContent('#label'),/7-Eleven/)
  }
  await page.click('#start')
  await wait('state','playing');await wait('hdr',fallback?'off':'on')
  await wait('weather','5');await wait('pace','jog')
  await wait('doors',manual?'use':'auto')
  assert.equal(await page.evaluate(()=>renderTargets.some(v=>v[0]===Module.ctx.RGBA16F)),!fallback)
  await snap('arrival')
  if(glass){
   await wait('service','bus-2-2')
   await wait('focus','glass')
   await page.waitForFunction(()=>window.focusLayers>1)
   console.log('Cabin mip chain generated for near focus')
   await page.keyboard.press('2');await wait('focus','street')
   console.log('Manual focus on street')
   await page.keyboard.press('2');await wait('focus','glass')
   console.log('Manual focus on glass')
   await page.keyboard.press('c');await wait('focus','glass')
   await page.keyboard.press('c');await wait('focus','off')
   await snap('exterior')
   await page.keyboard.press('c');await wait('focus','street')
   await page.keyboard.press('v');await wait('weather','0')
   await wait('focus','street') // blue hour also has rain
   await page.keyboard.press('v');await wait('weather','1')
   await wait('focus','off')
   await snap('dried')
  }else if(optics){
   const filter=async(lens,blur,angle)=>{
    await wait('lens',lens);await wait('softness',String(blur));await wait('shutter',String(angle))
   }
   await filter('tape',70,135)
   await page.keyboard.press('Escape');await wait('panel','menu')
   const click=async(dx,dy)=>{
    const [x,y]=await page.evaluate(([dx,dy])=>{
     const c=Module.canvas,r=c.getBoundingClientRect()
     const scale=Math.min(1.6,Math.max(.3,Math.min(c.width/1060,c.height/683)))
     return [r.left+(.5+dx*scale/c.width)*r.width,r.top+(.5+dy*scale/c.height)*r.height]
    },[dx,dy])
    await page.mouse.click(x,y)
   }
   await click(105,203);await filter('tape',80,135)
   await click(271,203);await filter('tape',80,150)
   await snap('settings')
   await click(183,117);await filter('bodycam',30,90)
   await click(108,117);await filter('tape',80,150)
   await click(297,-249);await wait('panel','play')
   await page.keyboard.press('h')
   await snap('clean')
  }else if(fallback){
   await wait('lens','film80')
   await page.keyboard.press('b');await wait('lens','eyes')
   await page.keyboard.press('v');await wait('weather','0')
   await snap('blue-hour')
  }else{
   await wait('entry','street')
   const walkTo=async(key,entry)=>{
    await page.keyboard.down(key)
    try{await wait('entry',entry)}finally{await page.keyboard.up(key)}
   }
   if(manual){
    await walkTo('w','closed')
    await snap('closed')
    assert.match(await page.getAttribute('body','data-store'),/7-?11|7-Eleven/i)
    await page.keyboard.press('e');await wait('entry','open')
    await snap('open')
   }
   await walkTo('w','inside')
   assert.match(await page.getAttribute('body','data-store'),/7-?11|7-Eleven/i)
   await snap('inside')
   await page.keyboard.press('1');await wait('pace','walk')
   await walkTo('s','street')
   await snap('outside')
   for(const lens of ['tape','bodycam','film80','eyes']){
    await page.keyboard.press('b');await wait('lens',lens)
    const [soft,angle]={tape:[70,135],bodycam:[30,90],film80:[20,150],eyes:[0,0]}[lens]
    await wait('softness',String(soft));await wait('shutter',String(angle))
    if(lens!=='eyes')await snap(lens)
   }
  }
  assert.deepEqual(await page.evaluate(()=>[Module.ctx.getError(),Module.ctx.isContextLost()]),[0,false])
  assert.deepEqual(errors,[])
 }finally{await browser.close()}
}
test().catch(error=>{console.error(error);process.exitCode=1})
