// Test the packed offline guide with no network. Selecting a take should
// be instantaneous and never instantiate a second copy of the game.
const {chromium}=require('playwright-core')
const {resolve,join}=require('node:path')
const {pathToFileURL}=require('node:url')
const {mkdirSync,readFileSync}=require('node:fs')
const assert=require('node:assert/strict')
const file=resolve(process.argv[2]||'dist/Harbour-Walks.html')
const folder=resolve(process.argv[3]||'shots/walks')
async function test(){
 mkdirSync(folder,{recursive:true})
 const browser=await chromium.launch({executablePath:process.env.CHROMIUM||undefined})
 try{
  const page=await browser.newPage({viewport:{width:1586,height:992}})
  page.setDefaultTimeout(7500)
  const errors=[]
  page.on('pageerror',e=>errors.push(String(e).slice(0,200)))
  page.on('request',req=>{if(/^https?:/.test(req.url()))errors.push('External resource')})
  const contents=readFileSync(file,'utf8')
  const prefix=contents.indexOf('<script>installPhoto(')
  assert.ok(prefix>0&&Buffer.byteLength(contents.slice(0,prefix))<640*1024,
            'The menu and route controls must arrive before the full gallery')
  // Stop before any large photograph. The selector must already work
  // without a network round trip, including the last route in the list.
  await page.setContent(contents.slice(0,prefix)+'</body></html>')
  await page.locator('button.item').last().click()
  assert.equal(await page.locator('.item[aria-pressed=true]').getAttribute('value'),'shop')
  assert.ok(await page.locator('#photograph').evaluate(async img=>{
   await img.decode()
   return img.naturalWidth===288&&img.naturalHeight===162
  }))
  await page.goto(pathToFileURL(file).href)
  const shot=async label=>page.screenshot({path:join(folder,label+'.png')})
  const title=()=>page.locator('#title').textContent()
  const launch=async()=>new URL(await page.locator('#play').evaluate(e=>e.href))
  const rows=page.locator('button.item')
  const active=()=>page.locator('.item[aria-pressed=true]').getAttribute('value')
  assert.equal(await rows.count(),33)
  assert.ok(await rows.locator('img').evaluateAll(async images=>{
   await Promise.all(images.map(image=>image.decode()))
   return images.every(image=>image.naturalWidth===288&&image.naturalHeight===162)
  }))
  assert.equal(await title(),'Victoria Harbour')
  assert.equal((await launch()).searchParams.get('weather'),'0')
  await shot('desktop')
  const urls=new Set()
  for(let i=0;i<33;i++){
   await rows.nth(i).click()
   const id=await active()
   if(i<3)assert.equal(id,['harbour','nathan','uphill'][i])
   if(id==='departure'){
    const params=(await launch()).searchParams
    assert.equal(params.get('surface'),'ferry-star-1')
    assert.equal(params.get('view'),'1')
    assert.equal(params.get('surface-time'),'81')
    assert.equal(params.get('weather'),'0')
   }
   if(id==='uphill'){
    const params=(await launch()).searchParams
    assert.ok(params.has('walk'))
    assert.equal(params.get('ground'),'-904.6004,4171.6377,-2.198,.06')
    assert.equal(params.get('weather'),'5')
   }
   assert.equal(new URL(page.url()).hash,'#'+id)
   assert.ok(await page.locator('#photograph').evaluate(async img=>{
    await img.decode()
    return img.naturalWidth===1440&&img.naturalHeight===810
   }))
   const link=await launch()
   assert.ok(link.pathname.endsWith(process.argv.includes('--hosted')?'/':'/Harbour.html'))
   assert.ok(['ground','at','surface','place'].some(k=>link.searchParams.has(k)),id)
   urls.add(link.search)
  }
  assert.equal(urls.size,33)
  await page.selectOption('#lens','bodycam')
  await page.getByRole('button',{name:'Film',exact:true}).click()
  assert.equal(await rows.count(),12)
  for(let shot=0;shot<12;shot++){
   await rows.nth(shot).click()
   assert.equal((await launch()).searchParams.get('lens'),'film80')
   assert.equal(new URL(page.url()).hash,'#film/'+await active())
  }
  await rows.nth(3).click()
  assert.equal(await active(),'nathan')
  assert.equal((await launch()).searchParams.get('surface'),'bus-2-2')
  assert.equal((await launch()).searchParams.get('surface-time'),'450')
  assert.equal((await launch()).searchParams.get('lens'),'film80')
  assert.equal((await launch()).searchParams.has('focus'),false)
  assert.equal(await rows.nth(3).locator('.number').textContent(),'0:33')
  await shot('nathan')
  await page.reload()
  assert.equal(await rows.count(),12)
  assert.equal(await active(),'nathan')
  assert.equal((await launch()).searchParams.get('lens'),'film80')
  await page.selectOption('#lens','')
  await rows.nth(4).click()
  await page.reload()
  assert.equal(await active(),'tram')
  assert.equal((await launch()).searchParams.get('lens'),null)
  await page.getByRole('button',{name:'All',exact:true}).click()
  assert.equal((await launch()).searchParams.get('lens'),'bodycam')
  await page.selectOption('#lens','')
  await rows.last().click()
  await page.locator('#next').click()
  assert.equal(await title(),'Victoria Harbour')
  await page.locator('#prev').click()
  assert.equal(await active(),'shop')
  for(const [section,start] of [['Film','minibus'],['Streets','nathan'],['Hills','flight'],['Harbour','harbour']]){
   await page.getByRole('button',{name:section,exact:true}).click()
   assert.equal(await active(),start)
   assert.equal(new URL(page.url()).hash,(section==='Film'?'#film/':'#')+start)
   await page.keyboard.press('ArrowDown')
   assert.notEqual(await active(),start)
   await page.keyboard.press('ArrowUp')
   assert.equal(await active(),start)
  }
  await page.locator('[value="star"].item').click()
  assert.equal((await launch()).searchParams.get('surface'),'ferry-star-1')
  for(const mode of ['film80','bodycam','camcorder','']){
   await page.selectOption('#lens',mode)
   assert.equal((await launch()).searchParams.get('lens'),mode||null)
  }
  await page.locator('#tools').click()
  assert.equal(await page.locator('#help').isVisible(),true)
  await page.keyboard.press('Escape')
  assert.equal(await page.locator('#help').isVisible(),false)
  await page.goto('about:blank')
  await page.goto(pathToFileURL(file).href+'#film')
  assert.equal(await active(),'minibus')
  assert.equal((await launch()).searchParams.get('lens'),'film80')
  await page.evaluate(()=>location.hash='film/nathan')
  await page.waitForFunction(()=>document.querySelector('.item[aria-pressed=true]').value==='nathan')
  assert.equal(await rows.count(),12)
  assert.equal((await launch()).searchParams.get('lens'),'film80')
  assert.equal((await launch()).searchParams.has('focus'),false)
  await page.evaluate(()=>location.hash='harbour')
  await page.waitForFunction(()=>document.querySelector('#title').textContent==='Victoria Harbour')
  for(const [width,height] of [[390,844],[320,568],[844,390],[1024,768],[640,480]]){
   await page.setViewportSize({width,height})
   await shot('device-'+width)
   assert.ok(await page.locator('nav').evaluate(e=>e.scrollWidth<=e.clientWidth+1),'clipped guide filters at '+width)
   for(const selector of ['#play','#lens','#prev','#next','#tools']){
    const b=await page.locator(selector).boundingBox()
    assert.ok(b&&b.x>=0&&b.x+b.width<=width+1&&b.y>=0&&b.y+b.height<=height+1,
              width+' '+selector+' '+JSON.stringify(b))
   }
   await page.locator('#tools').click()
   if(width===390)await shot('controls')
   await page.locator('#close').click()
  }
  assert.deepEqual(errors,[])
  console.log('33 local pictures, routes, filters, scene hashes, all lenses, keyboard, controls and five responsive sizes passed')
 }finally{await browser.close()}
}
test().catch(e=>{console.error(e);process.exitCode=1})
