// Compile the shipped shaders through WebGL 2 without linking the whole game.
// This catches ES-only reserved words, varying mismatches and precision errors.
const {chromium}=require('playwright-core')
const {readFileSync,readdirSync}=require('node:fs')
const {join}=require('node:path')
const data=join(__dirname,'..','data')
const shader=file=>readFileSync(join(data,file),'utf8')+'\n'
const version='#version 300 es\nprecision highp float;precision highp int;precision highp sampler2D;precision highp sampler2DArray;precision highp sampler3D;precision highp sampler2DShadow;\n'
const programs=readdirSync(join(data,'shaders')).filter(s=>s.endsWith('.frag')).map(name=>{
 const vs=/^(lite|world|cafe|cafe_depth)\./.test(name)?'world.vert':/^(rain|ui|solar)\./.test(name)?name.replace('.frag','.vert'):'full.vert'
 let extra='const float cameraFar=12800.;\n'
 if(!['ui.frag','solar.frag'].includes(name))extra+=shader('shaders/common.glsl')
 if(name==='lite.frag')extra+='#define TRAIL_LITE\n'
 if(['lite.frag','world.frag'].includes(name))extra+=['trails.glsl','nature.glsl','fitout.glsl','station_mask.glsl'].map(shader).join('')
 if(name==='world.frag')extra+=shader('facade.glsl')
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
    gl.deleteProgram(program)
   }
   if(gl.getError()||gl.isContextLost())failed.push('WebGL error or context loss')
   return failed
  },programs)
  if(failures.length)throw Error(failures.join('\n'))
  console.log(programs.length+' WebGL 2 shader programs compiled and linked')
 }finally{await browser.close()}
}
run().catch(e=>{console.error(e);process.exitCode=1})
