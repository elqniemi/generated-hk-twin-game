// Compile the shipped shaders through WebGL 2 without linking the whole game.
// This catches ES-only reserved words, varying mismatches and precision errors.
const {chromium}=require('playwright-core')
const {readFileSync,readdirSync}=require('node:fs')
const {join}=require('node:path')
const data=join(__dirname,'..','data')
const shader=file=>readFileSync(join(data,file),'utf8')+'\n'
const version='#version 300 es\nprecision highp float;precision highp int;precision highp sampler2D;precision highp sampler2DArray;precision highp sampler3D;precision highp sampler2DShadow;\n'
const programs=readdirSync(join(data,'shaders')).filter(s=>s.endsWith('.frag')).map(name=>{
 const vs=/^(core|lite|world|ozone|cafe|cafe_depth)\./.test(name)?'world.vert':/^(rain|ui|solar)\./.test(name)?name.replace('.frag','.vert'):'full.vert'
 let extra='const float cameraFar=12800.;\n'
 const street=name==='lite.frag'||name==='world.frag'
 if(!['ui.frag','solar.frag','rain.frag','cafe_depth.frag','bloom.frag','meter.frag'].includes(name))extra+=shader('shaders/common.glsl')
 if(name==='core.frag')extra+='#define TRAIL_LITE\n'+['shaders/atmosphere.glsl','shaders/city_surfaces.glsl',
  'station_mask.glsl','shaders/harbour_signs.glsl','shaders/citizens.glsl','shaders/waves.glsl'].map(shader).join('')
 if(street||['sky.frag','distant.frag','ozone.frag','post.frag'].includes(name))extra+=shader('shaders/atmosphere.glsl')
 if(street||name==='post.frag')extra+=shader('shaders/waves.glsl')
 if(street){
  extra+=shader('shaders/city_surfaces.glsl')+shader('shaders/shore.glsl')
  if(name==='lite.frag')extra+='#define TRAIL_LITE\n'
  extra+=['trails.glsl','nature.glsl','fitout.glsl','station_mask.glsl','shaders/harbour_signs.glsl','shaders/city_lights.glsl','shaders/ferry.glsl'].map(shader).join('')
 }
 if(['lite.frag','world.frag','cafe.frag','ozone.frag'].includes(name))extra+=shader('shaders/citizens.glsl')
 if(name==='world.frag')extra+=shader('facade.glsl')
 if(name==='post.frag')extra+=shader('shaders/street_mist.glsl')
 return {name,vs:version+shader('shaders/'+vs),fs:version+extra+shader('shaders/'+name)}
})
// Render the real sign material in isolation so that advancing the scene
// clock cannot be confused with the motion of the viewer, foam or rain.
const board={name:'sign-test',vs:version+shader('shaders/full.vert'),
 fs:version+'const float cameraFar=12800.;\n'+shader('shaders/common.glsl')+
  shader('shaders/atmosphere.glsl')+shader('shaders/harbour_signs.glsl')+`
in vec2 tc;out vec4 frag;
uniform sampler2D sheet;
uniform float mark;
void main(){
 frag=vec4(harbourSign(sheet,tc,mark,vec3(.62,.42,.24),352.,114.),1.);
}`}
async function run(){
 const browser=await chromium.launch({executablePath:process.env.CHROMIUM||undefined,
  args:['--enable-unsafe-swiftshader','--enable-webgl','--disable-dev-shm-usage']})
 try{
  const page=await browser.newPage()
  const failures=await page.evaluate(programs=>{
   const gl=document.createElement('canvas').getContext('webgl2')
   if(!gl)throw Error('WebGL 2 unavailable')
   const failed=[]
   // Exercise the shipped meter on a real WebGL 2 framebuffer. Both
   // inputs and the two-byte exposure history use the fallback format.
   function meter(program){
    gl.useProgram(program)
    gl.viewport(0,0,1,1)
    function image(unit){
     gl.activeTexture(gl.TEXTURE0+unit)
     const tex=gl.createTexture()
     gl.bindTexture(gl.TEXTURE_2D,tex)
     gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MIN_FILTER,gl.NEAREST)
     gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MAG_FILTER,gl.NEAREST)
     gl.texImage2D(gl.TEXTURE_2D,0,gl.RGBA8,1,1,0,gl.RGBA,gl.UNSIGNED_BYTE,null)
     return tex
    }
    const scene=image(6),history=[image(0),image(0)]
    const target=gl.createFramebuffer()
    gl.bindFramebuffer(gl.FRAMEBUFFER,target)
    gl.uniform1i(gl.getUniformLocation(program,'scene'),6)
    gl.uniform1i(gl.getUniformLocation(program,'history'),0)
    let front=0
    function step(value,seconds){
     gl.activeTexture(gl.TEXTURE6)
     gl.bindTexture(gl.TEXTURE_2D,scene)
     gl.texSubImage2D(gl.TEXTURE_2D,0,0,0,1,1,gl.RGBA,gl.UNSIGNED_BYTE,new Uint8Array([value,value,value,255]))
     gl.activeTexture(gl.TEXTURE0)
     gl.bindTexture(gl.TEXTURE_2D,history[front])
     front^=1
     gl.framebufferTexture2D(gl.FRAMEBUFFER,gl.COLOR_ATTACHMENT0,gl.TEXTURE_2D,history[front],0)
     gl.uniform1f(gl.getUniformLocation(program,'elapsed'),seconds)
     gl.drawArrays(gl.TRIANGLES,0,3)
     const pixel=new Uint8Array(4)
     gl.readPixels(0,0,1,1,gl.RGBA,gl.UNSIGNED_BYTE,pixel)
     return (256*pixel[0]+pixel[1])/65535
    }
    if(step(161,-1)>.001)failed.push('meter lifts a bright scene')
    const after=step(10,.25),next=step(10,.25)
    if(after<.32||after>.4||next<after||next>.67)failed.push('dark adaptation timing')
    if(step(160,.25)>after)failed.push('exposure is slow to recover from glare')
    if(step(8,-1)<.999)failed.push('hard cut failed to meter immediately')
    const mid=step(48,-1)
    if(mid<.35||mid>.65)failed.push('partial adaptation')
    gl.bindFramebuffer(gl.FRAMEBUFFER,null)
    gl.deleteFramebuffer(target)
    for(const tex of [scene,...history])gl.deleteTexture(tex)
    gl.useProgram(null)
   }
   function optics(program){
    const W=192,H=96,loc=name=>gl.getUniformLocation(program,name)
    gl.useProgram(program);gl.viewport(0,0,W,H)
    gl.uniform2f(loc('size'),W,H);gl.uniform1i(loc('quality'),3)
    const matrix=new Float32Array([1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1])
    for(const name of ['invVP','previousVP'])gl.uniformMatrix4fv(loc(name),false,matrix)
    const textures=[]
    function setup(name,unit,sample){
     gl.activeTexture(gl.TEXTURE0+unit)
     const tex=gl.createTexture();textures.push(tex);gl.bindTexture(gl.TEXTURE_2D,tex)
     gl.uniform1i(loc(name),unit)
     gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MIN_FILTER,gl.LINEAR)
     gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MAG_FILTER,gl.LINEAR)
     const pixels=new Uint8Array(W*H*4)
     for(let i=0;i<W*H;i++)pixels.fill(sample(i%W),4*i,4*i+4)
     gl.texImage2D(gl.TEXTURE_2D,0,gl.RGBA8,W,H,0,gl.RGBA,gl.UNSIGNED_BYTE,pixels)
    }
    function image(mode,soft,shutter,move=0,time=1){
     gl.uniform1i(loc('lens'),mode);gl.uniform1f(loc('softness'),soft)
     gl.uniform1f(loc('shutter'),shutter);gl.uniform1f(loc('time'),time)
     gl.uniform3f(loc('deltaEye'),2*move/W,0,0)
     gl.drawArrays(gl.TRIANGLES,0,3)
     const pixels=new Uint8Array(W*H*4)
     gl.readPixels(0,0,W,H,gl.RGBA,gl.UNSIGNED_BYTE,pixels)
     return (x,y)=>pixels[4*(x+y*W)+1]
    }
    setup('source',6,x=>x===W/2?228:27);setup('depthTex',7,()=>165)
    const centre=p=>p(W/2,H/2),off=centre(image(0,0,0))
    if(off!==228||centre(image(0,0,1))!==off)failed.push('Static shutter softened the eye camera')
    for(let i=0;i<4;i++){
     const bare=centre(image(i,0,0)),soft=centre(image(i,1,0)),moving=centre(image(i,0,.7,16))
     if(bare-soft<22 || bare-moving<22)failed.push('Missing lens or motion diffusion '+i+' '+[bare,soft,moving])
    }
    // A city moves past a vehicle window. The same transform applied to
    // a nearer seat must leave it sharp. The vehicle origin is inside.
    const cab=new Float32Array(matrix)
    cab[13]=1.7
    gl.uniformMatrix4fv(loc('vehicle'),false,cab)
    gl.uniform3f(loc('cabin'),1,3,1)
    const seat=centre(image(0,0,.7,16))
    gl.uniform3f(loc('cabin'),1,3,.17)
    const passing=centre(image(0,0,.7,16))
    if(seat!==off||seat-passing<22)failed.push('Passenger and passing street motion '+[seat,passing])
    gl.uniform1f(loc('paneRain'),1)
    const shower=image(0,0,0)
    gl.uniform1f(loc('paneRain'),0)
    const dry=image(0,0,0)
    let wetGlass=0
    for(let i=0;i<W;i++)for(let j=0;j<H;j++)wetGlass+=Math.abs(shower(i,j)-dry(i,j))
    if(wetGlass<120)failed.push('Missing rain on transit window '+wetGlass)
    gl.activeTexture(gl.TEXTURE6);gl.bindTexture(gl.TEXTURE_2D,textures[0])
    gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MIN_FILTER,gl.LINEAR_MIPMAP_LINEAR)
    gl.generateMipmap(gl.TEXTURE_2D)
    gl.uniform1f(loc('glassFocus'),1)
    gl.uniform3f(loc('cabin'),1,3,.035)
    const shifted=centre(image(0,0,0))
    gl.uniform3f(loc('cabin'),1,3,1)
    const post=centre(image(0,0,0))
    if(off-shifted<35||post!==off)failed.push('Incorrect window focus or blurred cabin '+[off,shifted,post])
    gl.uniform1f(loc('glassFocus'),0)
    gl.uniform3f(loc('cabin'),0,0,0)
    // A close edge lit from behind must not collect light from the
    // adjacent far background just because the camera moved.
    setup('source',6,x=>x<W/2?27:232)
    const bleed=image(0,0,.95,16)(W/2-1,H/2)
    setup('depthTex',7,x=>x<W/2?26:233)
    const occluded=image(0,0,.95,16)(W/2-1,H/2)
    if(occluded>42||bleed-occluded<45)failed.push('Depth edge shutter rejection '+[bleed,occluded])
    setup('source',6,()=>127)
    const a=image(1,.7,0),b=image(1,.7,0,0,1.08)
    let grain=0,rows=0
    // A flat field should have moving grain without periodic dark rows.
    for(let y=18;y<H-18;y++){
     let row=0
     for(let x=36;x<W-36;x++){
      grain+=Math.abs(a(x,y)-b(x,y))
      row+=a(x,y)-.5*(a(x,y-1)+a(x,y+1))
     }
     rows+=Math.abs(row)
    }
    const n=(W-72)*(H-36)
    if(grain/n<1.6||rows/n>1.8)failed.push('Tape noise or line bias '+[grain/n,rows/n])
    for(const t of textures)gl.deleteTexture(t)
    gl.useProgram(null)
   }
   function signs(program){
    gl.useProgram(program)
    const tex=gl.createTexture()
    gl.activeTexture(gl.TEXTURE0)
    gl.bindTexture(gl.TEXTURE_2D,tex)
    gl.texImage2D(gl.TEXTURE_2D,0,gl.RG8,2,2,0,gl.RG,gl.UNSIGNED_BYTE,new Uint8Array(8).fill(39))
    gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MIN_FILTER,gl.LINEAR)
    gl.viewport(0,0,80,20)
    const when=gl.getUniformLocation(program,'time')
    const mark=gl.getUniformLocation(program,'mark')
    function render(id,phase){
     gl.uniform1f(mark,id)
     gl.uniform1f(when,(23+id)*(phase+3)-id*8.71)
     gl.drawArrays(gl.TRIANGLES,0,3)
     const pixels=new Uint8Array(80*20*4)
     gl.readPixels(0,0,80,20,gl.RGBA,gl.UNSIGNED_BYTE,pixels)
     return pixels
    }
    for(let i=0;i<16;i++){
     const a=render(i,.25),b=render(i,.75)
     const changes=a.reduce((n,x,k)=>n+Number(Math.abs(x-b[k])>4),0)
     if([3,4,6].includes(i)?changes<310:changes!==0)failed.push('Unexpected campaign motion on sign '+i)
    }
    gl.deleteTexture(tex)
    gl.useProgram(null)
   }
   for(const {name,vs,fs} of programs){
    const program=gl.createProgram()
    for(const [type,src] of [[gl.VERTEX_SHADER,vs],[gl.FRAGMENT_SHADER,fs]]){
     const sh=gl.createShader(type)
     gl.shaderSource(sh,src);gl.compileShader(sh)
     if(!gl.getShaderParameter(sh,gl.COMPILE_STATUS))failed.push(name+' '+gl.getShaderInfoLog(sh))
     gl.attachShader(program,sh);gl.deleteShader(sh)
    }
    gl.linkProgram(program)
    if(!gl.getProgramParameter(program,gl.LINK_STATUS))failed.push(name+' '+gl.getProgramInfoLog(program))
    else if(name==='meter.frag')meter(program)
    else if(name==='optics.frag')optics(program)
    else if(name==='sign-test')signs(program)
    gl.deleteProgram(program)
   }
   if(gl.getError()||gl.isContextLost())failed.push('WebGL error or context loss')
   return failed
  },[...programs,board])
  if(failures.length)throw Error(failures.join('\n'))
  console.log(programs.length+' WebGL 2 shader programs compiled and linked, lens diffusion, passenger windows, camera motion, eye adaptation and 16 sign timings verified')
 }finally{await browser.close()}
}
run().catch(e=>{console.error(e);process.exitCode=1})
