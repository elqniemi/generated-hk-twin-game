// A HEAD request for a newer verified live release never changes the
// current game. No such request goes out from a standalone copy.
const {strict:assert}=require('node:assert')
const {readFileSync}=require('node:fs')
const {join}=require('node:path')
const {runInNewContext}=require('node:vm')
const shell=readFileSync(join(__dirname,'..','web','shell.html'),'utf8')
const begin=shell.indexOf('function checkLiveVersion(')
assert.ok(begin>0)
const src='('+shell.slice(begin,shell.indexOf('\n}',begin)+2)+')()'
async function check(protocol,live){
 const href='https://test.example/prefix/?place=mid-levels&escalator=up'
 const location={href,pathname:'/prefix/',protocol}
 const link={hidden:true}, events={},requests=[]
 let time=1000000, latest='abcd1234efab5678', ok=true
 const listen=(e,h)=>events[e]=h
 const ctx={location,window:{addEventListener:listen},AbortController,URL,Date:{now:()=>time},
  document:{querySelector:s=>s==='header small'?live:{src:'https://test.example/prefix/harbour.js?build=abcd1234efab5678'},
   getElementById:()=>link,body:{dataset:{}},addEventListener:listen},
  MutationObserver:class{constructor(f){events.mutation=f}observe(){}},
  setTimeout:()=>0,clearTimeout(){},setInterval:cb=>events.interval=cb,
  fetch:async(path,options)=>{
   requests.push([path,options.method,options.cache])
   return {ok,headers:{get:key=>key==='x-harbour-build'?latest:null}}
  }}
 runInNewContext(src,ctx)
 if(protocol==='file:'||!live){
  assert.deepEqual(events,{})
  return
 }
 await events.focus()
 assert.deepEqual(requests,[['/prefix/','HEAD','no-store']]);assert.equal(link.hidden,true)
 await events.visibilitychange();assert.equal(requests.length,1)
 time+=80000;ctx.document.hidden=true
 await events.focus();assert.equal(requests.length,1)
 ctx.document.hidden=false;latest='deadbeef';await events.focus();assert.equal(link.hidden,true)
 time+=20001;latest='aba14ffca749815b';ok=false;await events.focus();assert.equal(link.hidden,true)
 time+=21000;ok=true;await events.focus();assert.equal(link.hidden,false)
 assert.equal(link.href,href);assert.equal(location.href,href)
 const n=requests.length;time+=100000;await events.focus();assert.equal(requests.length,n)
}
Promise.all([check('file:',true),check('https:',false),check('https:',true)])
 .then(()=>console.log('Live reload is opt-in. Offline, static, stale, interrupted and upgraded launchers verified.'))
 .catch(e=>{console.error(e);process.exitCode=1})
