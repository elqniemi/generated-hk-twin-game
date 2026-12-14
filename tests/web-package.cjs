// Exercise all three browser decoding paths on the self-contained file.
// npm dependency and Chromium discovery are shared with tests/web.cjs.
const {chromium}=require('playwright-core')
const {resolve,join}=require('node:path')
const {pathToFileURL}=require('node:url')
const {readFileSync}=require('node:fs')
const {createHash}=require('node:crypto')
const assert=require('node:assert/strict')
const file=resolve(process.argv[2]||'dist/Harbour.html')
const assets=process.argv.slice(3)
if(!assets.length)assets.push('terrain.hk','grade.hk','shaders/world.frag','trails.glsl','materials/25.jpg')
const crc=Object.fromEntries(assets.map(name=>[name,createHash('sha256')
 .update(readFileSync(join(__dirname,'..','data',name))).digest('hex')]))
async function verify(mode){
 const browser=await chromium.launch({executablePath:process.env.CHROMIUM||undefined,
  args:['--enable-unsafe-swiftshader','--disable-dev-shm-usage','--enable-webgl']})
 try{
  const page=await browser.newPage()
  const errors=[]
  page.on('pageerror',e=>errors.push(String(e).slice(0,200)))
  page.on('request',req=>{if(/^https?:/.test(req.url()))errors.push('External resource')})
  await page.addInitScript(mode=>{
   if(mode>0)Uint8Array.prototype.setFromBase64=undefined
   if(mode>1)Uint8Array.fromBase64=undefined
  },mode)
  const url=pathToFileURL(file).href+'?ground=4291.8,4148.2,1.57,.1&weather=1&mute'
  await page.goto(url,{waitUntil:'domcontentloaded',timeout:145000})
  assert.deepEqual(errors,[])
  await page.waitForFunction(()=>window.failed||document.body.dataset.state==='ready',null,{timeout:65000})
  const result=await page.evaluate(async names=>{
   const sums={}
   for(const name of names){
    const sample=Module.FS.readFile('data/'+name)
    const digest=new Uint8Array(await crypto.subtle.digest('SHA-256',sample))
    sums[name]=Array.from(digest,x=>x.toString(16).padStart(2,'0')).join('')
   }
   return {state:document.body.dataset.state,blocks:document.querySelectorAll('.pack-data,.pack-wasm').length,
    method:Uint8Array.prototype.setFromBase64?'set':Uint8Array.fromBase64?'from':'atob',sums}
  },assets)
  assert.equal(result.state,'ready')
  assert.deepEqual(result.sums,crc)
  assert.equal(result.blocks,0)
  assert.deepEqual(errors,[])
  console.log(result.method,'verified',assets.length,'packaged assets and released the input blocks')
 }finally{await browser.close()}
}
;(async()=>{for(const mode of [0,1,2])await verify(mode)})()
 .catch(e=>{console.error(e);process.exitCode=1})
