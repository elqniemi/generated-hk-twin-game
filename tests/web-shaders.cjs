// Compile the shipped shaders through WebGL 2 without linking the whole game.
// This catches ES-only reserved words, varying mismatches and precision errors.
const {chromium}=require('playwright-core')
const {readFileSync,readdirSync}=require('node:fs')
const {join}=require('node:path')
const data=join(__dirname,'..','data')
const shader=file=>readFileSync(join(data,file),'utf8')+'\n'
const version='#version 300 es\nprecision highp float;precision highp int;precision highp sampler2D;precision highp sampler2DArray;precision highp sampler3D;precision highp sampler2DShadow;\n'
const programs=readdirSync(join(data,'shaders')).filter(s=>s.endsWith('.frag')).map(name=>{
 const vs=/^(lite|world|ozone|cafe|cafe_depth)\./.test(name)?'world.vert':/^(rain|ui|solar)\./.test(name)?name.replace('.frag','.vert'):'full.vert'
 let extra='const float cameraFar=12800.;\n'
 if(!['ui.frag','solar.frag'].includes(name))extra+=shader('shaders/common.glsl')
 if(name==='lite.frag')extra+='#define TRAIL_LITE\n'
 if(['lite.frag','world.frag'].includes(name))extra+=['trails.glsl','nature.glsl','fitout.glsl','station_mask.glsl','shaders/harbour_signs.glsl'].map(shader).join('')
 if(name==='world.frag')extra+=shader('facade.glsl')
 if(name==='post.frag')extra+=shader('shaders/street_mist.glsl')
 return {name,vs:version+shader('shaders/'+vs),fs:version+extra+shader('shaders/'+name)}
})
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
    gl.deleteProgram(program)
   }
   if(gl.getError()||gl.isContextLost())failed.push('WebGL error or context loss')
   return failed
  },programs)
  if(failures.length)throw Error(failures.join('\n'))
  console.log(programs.length+' WebGL 2 shader programs compiled and linked, eye adaptation verified')
 }finally{await browser.close()}
}
run().catch(e=>{console.error(e);process.exitCode=1})
