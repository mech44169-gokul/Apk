#include <android_native_app_glue.h>
#include <android/log.h>
#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO,"StreetFreedom",__VA_ARGS__)
typedef struct { EGLDisplay d; EGLSurface s; EGLContext c; int w,h; } Graphics;
static Graphics g;
static float px=0, py=0, camx=0, camy=0, vx=0, vy=0;
static int down=0; static float tx=0,ty=0;
static const char *vs="attribute vec2 p; uniform vec2 scale; uniform vec2 offset; void main(){gl_Position=vec4((p+offset)*scale,0.0,1.0);}";
static const char *fs="precision mediump float; uniform vec4 color; void main(){gl_FragColor=color;}";
static GLuint prog; static GLint ap,us,uo,uc;
static GLuint shader(GLenum t,const char*s){GLuint x=glCreateShader(t);glShaderSource(x,1,&s,0);glCompileShader(x);return x;}
static void setup_gl(){g.d=eglGetDisplay(EGL_DEFAULT_DISPLAY);eglInitialize(g.d,0,0);EGLint a[]={EGL_RENDERABLE_TYPE,EGL_OPENGL_ES2_BIT,EGL_SURFACE_TYPE,EGL_WINDOW_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_NONE};EGLConfig cf;EGLint n;eglChooseConfig(g.d,a,&cf,1,&n);EGLint ca[]={EGL_CONTEXT_CLIENT_VERSION,2,EGL_NONE};g.c=eglCreateContext(g.d,cf,EGL_NO_CONTEXT,ca);g.s=eglCreateWindowSurface(g.d,cf,(EGLNativeWindowType)0,0);}
static void draw(float x,float y,float w,float h,float r,float gr,float b){float v[]={x,y,x+w,y,x,y+h,x+w,y+h};glUseProgram(prog);glUniform2f(us,2.0f/(float)g.w,2.0f/(float)g.h);glUniform2f(uo,-1.0f,-1.0f);glUniform4f(uc,r,gr,b,1);glVertexAttribPointer(ap,2,GL_FLOAT,GL_FALSE,0,v);glEnableVertexAttribArray(ap);glDrawArrays(GL_TRIANGLE_STRIP,0,4);}
static void rect(float x,float y,float w,float h,float r,float gr,float b){draw(x,y,w,h,r,gr,b);}
static void render(){if(!g.s)return;eglMakeCurrent(g.d,g.s,g.s,g.c);eglQuerySurface(g.d,g.s,EGL_WIDTH,&g.w);eglQuerySurface(g.d,g.s,EGL_HEIGHT,&g.h);glViewport(0,0,g.w,g.h);glClearColor(.24f,.48f,.27f,1);glClear(GL_COLOR_BUFFER_BIT);
 float sx=g.w/1000.f, sy=g.h/600.f; // world tiles
 // ground and road grid
 for(int i=-2;i<8;i++){float x=(i*220-camx)*sx+g.w*.5f;rect(x,0,70*sx,g.h,.17f,.18f,.19f);}
 for(int j=-2;j<8;j++){float y=(j*190-camy)*sy+g.h*.5f;rect(0,y,g.w,62*sy,.17f,.18f,.19f);}
 // road lane markings
 for(int i=-2;i<8;i++){float x=(i*220-camx)*sx+g.w*.5f+34*sx;for(int k=0;k<8;k++)rect(x,(k*90-camy)*sy+g.h*.5f,3*sx,34*sy,.88f,.82f,.55f);}
 // buildings
 for(int i=-2;i<8;i++)for(int j=-2;j<8;j++){float x=(i*220-camx)*sx+g.w*.5f+92*sx;float y=(j*190-camy)*sy+g.h*.5f+75*sy;rect(x,y,95*sx,75*sy,.42f,.43f,.48f);rect(x+8*sx,y+8*sy,79*sx,59*sy,.55f,.56f,.61f);}
 // parked and traffic cars
 for(int i=0;i<7;i++){float x=fmodf(i*151.f+camx*.2f+300, g.w+100)-50;float y=(i%2?g.h*.32f:g.h*.68f);rect(x,y,38*sx,20*sy,.12f,.35f,.85f);rect(x+8*sx,y+4*sy,21*sx,12*sy,.65f,.82f,.95f);}
 // player avatar centered
 rect(g.w*.5f-12*sx,g.h*.5f-12*sy,24*sx,24*sy,.95f,.72f,.25f);
 // touch joystick and action button
 rect(35*sx,g.h-115*sy,90*sx,90*sy,.10f,.12f,.14f);rect((35+45+vx*30)*sx,g.h-(115+45-vy*30)*sy,22*sx,22*sy,.85f,.88f,.92f);
 rect(g.w-115*sx,g.h-115*sy,80*sx,80*sy,.12f,.35f,.75f);rect(g.w-91*sx,g.h-91*sy,32*sx,32*sy,.9f,.9f,.95f);
 eglSwapBuffers(g.d,g.s);}
static int32_t input(struct android_app*app,AInputEvent*e){if(AInputEvent_getType(e)==AINPUT_EVENT_TYPE_MOTION){int act=AMotionEvent_getAction(e)&AMOTION_EVENT_ACTION_MASK;float x=AMotionEvent_getX(e,0),y=AMotionEvent_getY(e,0);if(act==AMOTION_EVENT_ACTION_DOWN||act==AMOTION_EVENT_ACTION_MOVE){if(x<g.w*.45f){down=1;tx=x;ty=y;vx=fmaxf(-1,fminf(1,(x-g.w*.08f)/(g.w*.09f)-1));vy=fmaxf(-1,fminf(1,1-y/(g.h*.9f)));}return 1;}if(act==AMOTION_EVENT_ACTION_UP||act==AMOTION_EVENT_ACTION_CANCEL){down=0;vx=vy=0;return 1;}}return 0;}
static void cmd(struct android_app*app,int32_t c){if(c==APP_CMD_INIT_WINDOW&&app->window){g.d=eglGetDisplay(EGL_DEFAULT_DISPLAY);eglInitialize(g.d,0,0);EGLint a[]={EGL_RENDERABLE_TYPE,EGL_OPENGL_ES2_BIT,EGL_SURFACE_TYPE,EGL_WINDOW_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_NONE};EGLConfig cf;EGLint n;eglChooseConfig(g.d,a,&cf,1,&n);EGLint ca[]={EGL_CONTEXT_CLIENT_VERSION,2,EGL_NONE};g.c=eglCreateContext(g.d,cf,EGL_NO_CONTEXT,ca);g.s=eglCreateWindowSurface(g.d,cf,app->window,0);eglMakeCurrent(g.d,g.s,g.s,g.c);GLint v=shader(GL_VERTEX_SHADER,vs),f=shader(GL_FRAGMENT_SHADER,fs);prog=glCreateProgram();glAttachShader(prog,v);glAttachShader(prog,f);glLinkProgram(prog);ap=glGetAttribLocation(prog,"p");us=glGetUniformLocation(prog,"scale");uo=glGetUniformLocation(prog,"offset");uc=glGetUniformLocation(prog,"color");eglQuerySurface(g.d,g.s,EGL_WIDTH,&g.w);eglQuerySurface(g.d,g.s,EGL_HEIGHT,&g.h);}if(c==APP_CMD_TERM_WINDOW&&g.d){eglMakeCurrent(g.d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);if(g.s)eglDestroySurface(g.d,g.s);if(g.c)eglDestroyContext(g.d,g.c);eglTerminate(g.d);g.s=0;}}
void android_main(struct android_app*app){app->onAppCmd=cmd;app->onInputEvent=input;while(1){int events;struct android_poll_source*src;while(ALooper_pollOnce(0,0,&events,(void**)&src)>=0){if(src)src->process(app,src);if(app->destroyRequested)return;}if(down){px+=vx*2.4f;py+=vy*2.4f;}camx=px;camy=py;if(g.s)render();}}
