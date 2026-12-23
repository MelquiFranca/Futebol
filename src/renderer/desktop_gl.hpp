#pragma once
#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>
#include <SDL3/SDL_opengl_glext.h>
#include "renderer/environment/varzea.hpp"
#include <stdexcept>
namespace futebol::render {
class DesktopRenderer {
#define GLFN(T,N) T N = nullptr
 GLFN(PFNGLCREATESHADERPROC,createShader); GLFN(PFNGLSHADERSOURCEPROC,shaderSource); GLFN(PFNGLCOMPILESHADERPROC,compileShader); GLFN(PFNGLGETSHADERIVPROC,getShaderiv); GLFN(PFNGLGETSHADERINFOLOGPROC,getShaderInfoLog); GLFN(PFNGLDELETESHADERPROC,deleteShader);
 GLFN(PFNGLCREATEPROGRAMPROC,createProgram); GLFN(PFNGLATTACHSHADERPROC,attachShader); GLFN(PFNGLLINKPROGRAMPROC,linkProgram); GLFN(PFNGLGETPROGRAMIVPROC,getProgramiv); GLFN(PFNGLGETPROGRAMINFOLOGPROC,getProgramInfoLog); GLFN(PFNGLDELETEPROGRAMPROC,deleteProgram); GLFN(PFNGLUSEPROGRAMPROC,useProgram);
 GLFN(PFNGLGETUNIFORMLOCATIONPROC,getUniformLocation); GLFN(PFNGLUNIFORMMATRIX4FVPROC,uniformMatrix4fv);
 GLFN(PFNGLGENVERTEXARRAYSPROC,genVertexArrays); GLFN(PFNGLBINDVERTEXARRAYPROC,bindVertexArray); GLFN(PFNGLDELETEVERTEXARRAYSPROC,deleteVertexArrays); GLFN(PFNGLGENBUFFERSPROC,genBuffers); GLFN(PFNGLBINDBUFFERPROC,bindBuffer); GLFN(PFNGLBUFFERDATAPROC,bufferData); GLFN(PFNGLDELETEBUFFERSPROC,deleteBuffers); GLFN(PFNGLENABLEVERTEXATTRIBARRAYPROC,enableVertexAttribArray); GLFN(PFNGLVERTEXATTRIBPOINTERPROC,vertexAttribPointer);
#undef GLFN
 using Viewport=void(APIENTRY*)(GLint,GLint,GLsizei,GLsizei); using ClearColor=void(APIENTRY*)(GLfloat,GLfloat,GLfloat,GLfloat); using Clear=void(APIENTRY*)(GLbitfield); using Enable=void(APIENTRY*)(GLenum); using Draw=void(APIENTRY*)(GLenum,GLint,GLsizei);
 Viewport viewport{};ClearColor clearColor{};Clear clear{};Enable enable{};Draw drawArrays{};
 GLuint program=0;GLint matrix=-1;struct Buffer{GLuint vao=0,vbo=0;GLsizei count=0;} fixed,moving,environment;
 Mesh field{},actors{};
 CameraRig rig{};
 template<class T> void load(T& p,const char* name){p=reinterpret_cast<T>(SDL_GL_GetProcAddress(name));if(!p)throw std::runtime_error(name);}
 GLuint shader(GLenum type,const char* source){GLuint s=createShader(type);shaderSource(s,1,&source,nullptr);compileShader(s);GLint ok=0;getShaderiv(s,GL_COMPILE_STATUS,&ok);if(!ok){char log[1024]{};getShaderInfoLog(s,1024,nullptr,log);deleteShader(s);throw std::runtime_error(log);}return s;}
 void initBuffer(Buffer& b){genVertexArrays(1,&b.vao);genBuffers(1,&b.vbo);bindVertexArray(b.vao);bindBuffer(GL_ARRAY_BUFFER,b.vbo);for(unsigned i=0;i<2;++i){enableVertexAttribArray(i);vertexAttribPointer(i,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<const void*>(static_cast<size_t>(i)*3*sizeof(float)));}bindVertexArray(0);}
 template<unsigned N> void upload(Buffer& b,const MeshBuffer<N>& m,GLenum usage){bindBuffer(GL_ARRAY_BUFFER,b.vbo);bufferData(GL_ARRAY_BUFFER,m.count*sizeof(Vertex),m.data,usage);b.count=static_cast<GLsizei>(m.count);}
 void release(){if(deleteBuffers){if(fixed.vbo)deleteBuffers(1,&fixed.vbo);if(moving.vbo)deleteBuffers(1,&moving.vbo);if(environment.vbo)deleteBuffers(1,&environment.vbo);}if(deleteVertexArrays){if(fixed.vao)deleteVertexArrays(1,&fixed.vao);if(moving.vao)deleteVertexArrays(1,&moving.vao);if(environment.vao)deleteVertexArrays(1,&environment.vao);}if(program&&deleteProgram)deleteProgram(program);}
public:
 DesktopRenderer()=default;DesktopRenderer(const DesktopRenderer&)=delete;DesktopRenderer& operator=(const DesktopRenderer&)=delete;
 ~DesktopRenderer(){release();}
 void init(){
#define LOAD(n,N) load(n,"gl" #N)
 LOAD(createShader,CreateShader);LOAD(shaderSource,ShaderSource);LOAD(compileShader,CompileShader);LOAD(getShaderiv,GetShaderiv);LOAD(getShaderInfoLog,GetShaderInfoLog);LOAD(deleteShader,DeleteShader);
 LOAD(createProgram,CreateProgram);LOAD(attachShader,AttachShader);LOAD(linkProgram,LinkProgram);LOAD(getProgramiv,GetProgramiv);LOAD(getProgramInfoLog,GetProgramInfoLog);LOAD(deleteProgram,DeleteProgram);LOAD(useProgram,UseProgram);LOAD(getUniformLocation,GetUniformLocation);LOAD(uniformMatrix4fv,UniformMatrix4fv);
 LOAD(genVertexArrays,GenVertexArrays);LOAD(bindVertexArray,BindVertexArray);LOAD(deleteVertexArrays,DeleteVertexArrays);LOAD(genBuffers,GenBuffers);LOAD(bindBuffer,BindBuffer);LOAD(bufferData,BufferData);LOAD(deleteBuffers,DeleteBuffers);LOAD(enableVertexAttribArray,EnableVertexAttribArray);LOAD(vertexAttribPointer,VertexAttribPointer);
 LOAD(viewport,Viewport);LOAD(clearColor,ClearColor);LOAD(clear,Clear);LOAD(enable,Enable);LOAD(drawArrays,DrawArrays);
#undef LOAD
 GLuint vs=shader(GL_VERTEX_SHADER,"#version 330 core\nlayout(location=0) in vec3 pos;layout(location=1) in vec3 color;uniform mat4 vp;out vec3 tint;void main(){gl_Position=vp*vec4(pos,1);tint=color;}");
 GLuint fs=0;try{fs=shader(GL_FRAGMENT_SHADER,"#version 330 core\nin vec3 tint;out vec4 outColor;void main(){outColor=vec4(tint,1);}");}catch(...){deleteShader(vs);throw;}
 program=createProgram();attachShader(program,vs);attachShader(program,fs);linkProgram(program);deleteShader(vs);deleteShader(fs);GLint ok=0;getProgramiv(program,GL_LINK_STATUS,&ok);if(!ok){char log[1024]{};getProgramInfoLog(program,1024,nullptr,log);throw std::runtime_error(log);}matrix=getUniformLocation(program,"vp");
 initBuffer(fixed);initBuffer(moving);initBuffer(environment);static varzea::EnvironmentMesh scene;varzea::build(scene);upload(environment,scene,GL_STATIC_DRAW);build_field(field);finish_field(field);upload(fixed,field,GL_STATIC_DRAW);enable(GL_DEPTH_TEST);clearColor(varzea::sky.r,varzea::sky.g,varzea::sky.b,1);
 }
 void draw(int w,int h,float x,float z,int mode,float zoom,const physics::Ball& ball,double alpha,bool trail,Vec2 facing,Vec2 velocity,bool debug,bool controlled,const gameplay::Duel* duel,const gameplay::Team* team,const State& state,float dt){if(w<=0||h<=0)return;build_dynamic(actors,x,z,{},&ball,alpha,trail,facing,velocity,debug,controlled,duel,team,&state);upload(moving,actors,GL_DYNAMIC_DRAW);auto bp=ball.interpolated(alpha);auto vp=rig.update(float(w)/h,mode,x,z,float(bp.x),float(bp.z),zoom,dt);viewport(0,0,w,h);clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);useProgram(program);uniformMatrix4fv(matrix,1,GL_FALSE,vp.m);bindVertexArray(environment.vao);drawArrays(GL_TRIANGLES,0,environment.count);bindVertexArray(fixed.vao);drawArrays(GL_TRIANGLES,0,fixed.count);bindVertexArray(moving.vao);drawArrays(GL_TRIANGLES,0,moving.count);bindVertexArray(0);}
};
}
