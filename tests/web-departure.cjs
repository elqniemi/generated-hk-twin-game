// Browser checks for the offline Star Ferry viewer. No game download is required.
const {chromium}=require('playwright-core')
const assert=require('node:assert/strict')
const {resolve}=require('node:path')
const {pathToFileURL}=require('node:url')
async function test(){
 const browser=await chromium.launch({executablePath:process.env.CHROMIUM})
 try{
  const page=await browser.newPage()
  const errors=[]
  page.on('pageerror',e=>errors.push(e.message))
  page.on('request',r=>{if(/^https?:/.test(r.url()))errors.push(r.url())})
  await page.goto(pathToFileURL(resolve(process.argv[2]||'dist/Star-Ferry-Comparison.html')).href)
  const compact=await page.locator('html').evaluate(x=>x.classList.contains('inline'))
  const buttons=page.locator('#angles button')
  const labels=['Fast','High','Ultra']
  const q=['0','2','3']
  const amount=compact?3:6
  assert.equal(await buttons.count(),amount)
  assert.equal(await page.locator('#angles [aria-pressed=true]').textContent(),'Upper rail')
  for(let i=0;i<amount;i++){
   await buttons.nth(i).click()
   const title=await buttons.nth(i).textContent()
   let route=null
   for(let j=0;j<labels.length;j++){
    await page.locator('#levels button').nth(j).click()
    assert.equal(await page.locator('#left').isVisible(),false)
    assert.equal(await page.locator('#right').getAttribute('alt'),title+' · '+labels[j])
    const url=new URL(await page.locator('#open').getAttribute('href'),page.url())
    assert.equal(url.searchParams.get('surface'),'ferry-star-1')
    assert.equal(url.searchParams.get('mode'),'ride')
    assert.equal(url.searchParams.get('quality'),q[j])
    url.searchParams.delete('quality')
    if(route)assert.equal(url.search,route)
    route=url.search
    await page.click('#split')
    assert.equal(await page.locator('#left').isVisible(),true)
    for(const k of [0,1,2].filter(k=>k!==j)){
     await page.locator('#opponent').selectOption(String(k))
     const sources=await page.locator('img').evaluateAll(async images=>{
      await Promise.all(images.map(image=>image.decode()))
      return images.map(img=>[img.alt,img.naturalWidth,img.naturalHeight])
     })
     const size=compact?[880,495]:[1280,720]
     assert.deepEqual(sources,[[title+' · '+labels[j],...size],[title+' · '+labels[k],...size]])
    }
   }
  }
  for(const width of [1440,728,390,360,320]){
   await page.setViewportSize({width,height:820})
   assert.equal(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth),true)
   const slider=page.locator('#slide')
   await slider.press('Home')
   assert.equal(await page.locator('#tagL').isVisible(),false)
   await slider.press('End')
   assert.equal(await page.locator('#tagR').isVisible(),false)
   const rect=await slider.boundingBox()
   await page.mouse.click(rect.x+rect.width/2,rect.y+rect.height/2)
   assert.ok(Math.abs(Number(await slider.inputValue())-50)<2)
  }
  assert.deepEqual(errors,[])
  console.log(amount+' ferry views, all paired presets, local ride links, keyboard, mouse and five screen widths passed')
 }finally{await browser.close()}
}
test().catch(error=>{console.error(error);process.exitCode=1})
