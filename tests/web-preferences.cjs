// Run the small pure launcher decisions without decoding the full map or
// relying on the particular GPU installed on the test machine.
const {strict:assert}=require('node:assert')
const {readFileSync}=require('node:fs')
const {join}=require('node:path')
const {runInNewContext}=require('node:vm')
const shell=readFileSync(join(__dirname,'..','web','shell.html'),'utf8')
function launcher(name,context){
 const first=shell.indexOf('function '+name+'(')
 const last=shell.indexOf('\n}',first)+2
 assert(first>=0&&last>first,'missing '+name)
 return runInNewContext('('+shell.slice(first,last)+')',context)
}
function view(url){
 const query=new URLSearchParams(url)
 const args=launcher('sharedView',{query})()
 return args&&Array.from(args)
}
assert.deepEqual(view('ground=4291.8,4148.2,1.57,.1&weather=1'),['--ground','4291.8','4148.2','1.57','0.1'])
assert.deepEqual(view('at=468.92413,4.16669,420.03110,-.18379,.12'),
 ['--at','468.92413','4.16669','420.0311','-0.18379','0.12'])
for(const q of ['','ground=1,2,3','ground=0,0,--places,1','at=1,2.4,3,4,','ground=Infinity,1,1,1',
 'ground=0,-28900,0,.7','at=0,0,0,1,91','ground=1,2,0,0&place=cecil','ground=0,0,0,0&find=seven'])
 assert.equal(view(q),null,q)
const escalator=q=>Array.from(launcher('escalatorStart',{})(new URLSearchParams(q)))
for(const mode of ['auto','up','down','off'])
 assert.deepEqual(escalator('escalator='+mode),['--escalator',mode])
for(const q of ['','escalator=DOWN','escalator=--find','escalator=faster'])assert.deepEqual(escalator(q),[])
const clock=q=>Array.from(launcher('startClock',{})(new URLSearchParams(q)))
assert.deepEqual(clock('time=68.38'),['--time','68.38'])
assert.deepEqual(clock('time=0'),['--time','0'])
for(const q of ['','time=-1','time=NaN','time=86400.1','time=1e2','time=0,--foo'])assert.deepEqual(clock(q),[])
const trip=q=>launcher('drivingFromLink',{})(new URLSearchParams(q))
for(const id of ['bus-2-2','tram-kt-skw-2','bus-5b-1','gmb-27m-1','lrt-761p-1']){
 const ride=trip('surface='+id+'&mode=ride&view=1&yaw=-.235&surface-time=120')
 assert.equal(ride.id,id)
 assert.deepEqual(Array.from(ride.args),['--car-view','1','--surface-time','120','--yaw','-0.235'])
 const drive=trip('surface='+id+'&mode=drive&surface-time=123&surface-stop=3&view=1')
 assert.deepEqual(Array.from(drive.args),['--surface-stop','3','--car-view','1'])
 assert.deepEqual(Array.from(trip('surface='+id+'&mode=ride&view=3&yaw=--bad&pitch=6&surface-time=9000&surface-stop=-7').args),[])
}
for(const bad of ['bus-2-3','tram-unknown-1','--quality','__proto__','constructor'])assert.equal(trip('surface='+bad),null)
assert.deepEqual(Array.from(trip('surface=bus-2-2&mode=ride&focus=glass').args),['--window-focus','glass'])
assert.deepEqual(Array.from(trip('surface=bus-2-2&mode=drive&focus=glass').args),[])
assert.deepEqual(Array.from(trip('surface=bus-2-2&mode=ride&view=2&focus=glass').args),['--car-view','2'])
assert.deepEqual(Array.from(trip('surface=bus-2-2&mode=ride&focus=pull').args),[])
assert.deepEqual(Array.from(trip('surface=bus-2-2&mode=ride&focus=--drone').args),[])
const boat=q=>launcher('sailingFromLink',{})(new URLSearchParams(q))
for(const [id,pier,endpoint] of [['cheung-chau',5,'Cheung Chau'],['peng-chau',6,'Peng Chau'],['star',7,'Tsim Sha Tsui']]){
 const outbound=boat('surface=ferry-'+id+'-1&surface-time=295&view=2')
 assert.equal(outbound.title,'Central Pier '+pier+' → '+endpoint)
 assert.deepEqual(Array.from(outbound.args),['--surface-time','295','--car-view','2'])
 const back=boat('surface=ferry-'+id+'-2&surface-time=9000&view=--places')
 assert.equal(back.title,endpoint+' → Central Pier '+pier)
 assert.equal(back.args.length,0)
}
assert.deepEqual(Array.from(boat('surface=ferry-star-1&mode=ride&surface-time=235&view=2&yaw=-.864&pitch=-.322').args),
 ['--surface-time','235','--car-view','2','--yaw','-0.864','--pitch','-0.322'])
for(const q of ['mode=ride&yaw=8&pitch=2','mode=ride&yaw=NaN&pitch=--places','mode=visit&yaw=-.8&pitch=.1'])
 assert.deepEqual(Array.from(boat('surface=ferry-star-1&'+q).args),[])
for(const bad of ['ferry-star-3','ferry-unknown-1','--no-hud','ferry-star-2--places'])
 assert.equal(boat('surface='+bad),null)
function preset(name,limit=16384,floats=true,touchMode=false,safe=false){
 return launcher('graphicsPreset',{touchMode,safe})(name,limit,floats)
}
for(const name of ['ANGLE (NVIDIA, NVIDIA GeForce RTX 4070 Ti)','AMD Radeon RX 7900 XTX','Apple M4 Pro'])
 assert.equal(preset(name),3,name)
assert.equal(preset('ANGLE (NVIDIA, NVIDIA GeForce GTX 1080)'),2)
assert.equal(preset('WebKit WebGL'),2)
assert.equal(preset('Apple GPU',8192,false),1)
assert.equal(preset('Intel UHD Graphics 630'),1)
assert.equal(preset('ANGLE (Google, Vulkan 1.3.0 SwiftShader Device)'),0)
assert.equal(preset('Apple M4 Pro',16384,true,true),0)
assert.equal(preset('RTX 4080',16384,true,false,true),0)
console.log('Shared view validation, automatic GPU presets and conservative fallbacks passed')
