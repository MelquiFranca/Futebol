// WebGL 2 presentation; C++ owns world-space vertices and the camera matrix.
function createPlayground(canvas,api){
 const gl=canvas.getContext('webgl2',{depth:true,antialias:true,alpha:false,preserveDrawingBuffer:false});
 if(!gl)throw Error('WebGL 2 indisponível neste navegador.');
 let program,staticMesh,dynamicMesh,environmentMesh,matrixLoc,lost=false,scale=1.5,slow=0,fast=0;
 const shader=(kind,src)=>{const s=gl.createShader(kind);gl.shaderSource(s,src);gl.compileShader(s);if(!gl.getShaderParameter(s,gl.COMPILE_STATUS)){const msg=gl.getShaderInfoLog(s);gl.deleteShader(s);throw Error(msg)}return s};
 function mesh(){const vao=gl.createVertexArray(),vbo=gl.createBuffer();gl.bindVertexArray(vao);gl.bindBuffer(gl.ARRAY_BUFFER,vbo);for(let i=0;i<2;i++){gl.enableVertexAttribArray(i);gl.vertexAttribPointer(i,3,gl.FLOAT,false,24,i*12)}gl.bindVertexArray(null);return {vao,vbo,count:0}}
 function upload(m,ptr,count,usage){gl.bindBuffer(gl.ARRAY_BUFFER,m.vbo);gl.bufferData(gl.ARRAY_BUFFER,new Float32Array(api.memory.buffer,ptr,count*6),usage);m.count=count}
 function init(){
   const vs=shader(gl.VERTEX_SHADER,'#version 300 es\nlayout(location=0) in vec3 pos;layout(location=1) in vec3 color;uniform mat4 vp;out vec3 tint;void main(){gl_Position=vp*vec4(pos,1.0);tint=color;}');
   const fs=shader(gl.FRAGMENT_SHADER,'#version 300 es\nprecision mediump float;in vec3 tint;out vec4 outColor;void main(){outColor=vec4(tint,1.0);}');
   program=gl.createProgram();gl.attachShader(program,vs);gl.attachShader(program,fs);gl.linkProgram(program);gl.deleteShader(vs);gl.deleteShader(fs);if(!gl.getProgramParameter(program,gl.LINK_STATUS))throw Error(gl.getProgramInfoLog(program));
   matrixLoc=gl.getUniformLocation(program,'vp');staticMesh=mesh();dynamicMesh=mesh();environmentMesh=mesh();const e=api.game_environment();upload(environmentMesh,e,api.game_environment_count(),gl.STATIC_DRAW);const p=api.game_field();upload(staticMesh,p,api.game_field_count(),gl.STATIC_DRAW);gl.enable(gl.DEPTH_TEST);gl.depthFunc(gl.LEQUAL);gl.clearColor(.037,.075,.135,1);canvas.dataset.renderer='WebGL2';
 }
 canvas.addEventListener('webglcontextlost',e=>{e.preventDefault();lost=true;canvas.dataset.renderer='lost';document.getElementById('status').textContent='Contexto gráfico perdido; aguardando recuperação.'});
 canvas.addEventListener('webglcontextrestored',()=>{try{init();lost=false;document.getElementById('status').textContent='Núcleo C++ / WASM ativo · WebGL 2';}catch(e){document.getElementById('status').textContent='Falha gráfica: '+e.message;}});
 init();
 return {draw(x,z,mode,zoom,trail,debug,dt=0,quality='auto'){
   if(lost||gl.isContextLost())return;
   if(quality==='auto'&&dt>0&&dt<.15){if(dt>1/42){slow++;fast=0}else if(dt<1/55){fast++;slow=0}else{slow=fast=0}if(slow>=45){scale=Math.max(.8,scale-.25);slow=0}if(fast>=240){scale=Math.min(1.5,scale+.25);fast=0}}const cap=quality==='low'?.8:quality==='high'?2:scale;const dpr=Math.min(devicePixelRatio||1,cap),w=Math.max(1,Math.round(canvas.clientWidth*dpr)),h=Math.max(1,Math.round(canvas.clientHeight*dpr));
   if(canvas.width!==w||canvas.height!==h){canvas.width=w;canvas.height=h}
   const p=api.game_actors(x,z,trail?1:0,debug?1:0);upload(dynamicMesh,p,api.game_actors_count(),gl.DYNAMIC_DRAW);
   const matrix=api.game_camera(w/h,mode,x,z,zoom,Math.min(Math.max(dt,0),.1));
   gl.viewport(0,0,w,h);gl.clear(gl.COLOR_BUFFER_BIT|gl.DEPTH_BUFFER_BIT);gl.useProgram(program);gl.uniformMatrix4fv(matrixLoc,false,new Float32Array(api.memory.buffer,matrix,16));
   for(const m of [environmentMesh,staticMesh,dynamicMesh]){gl.bindVertexArray(m.vao);gl.drawArrays(gl.TRIANGLES,0,m.count)}
   gl.bindVertexArray(null);canvas.dataset.vertices=String(environmentMesh.count+staticMesh.count+dynamicMesh.count);canvas.dataset.environmentVertices=String(environmentMesh.count);canvas.dataset.camera=String(mode);canvas.dataset.quality=quality;canvas.dataset.pixelRatio=String(dpr);canvas.dataset.glError=String(gl.getError());
 }};
}
