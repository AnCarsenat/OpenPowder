// LD_PRELOAD shim: feeds scripted input to the game, optionally pretending to use an AZERTY layout.
// Script lines: wait N | key SCAN [mods] | down SCAN [mods] | up SCAN [mods] | move X Y | mdown B | mup B | wheel D | quit
//               shot NAME (8 pictures in a row, NAME-0.ppm to NAME-7.ppm)
#define _GNU_SOURCE
#include <SDL2/SDL.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
static FILE *f; static int waitn=30, init, mx, my; static SDL_Keymod mods; static SDL_Event q[8]; static int qn;
static int azerty(void){static int a=-1; if(a<0)a=getenv("SHIM_AZERTY")!=NULL; return a;}
SDL_Keycode SDL_GetKeyFromScancode(SDL_Scancode s){
  static SDL_Keycode (*r)(SDL_Scancode); if(!r) r=dlsym(RTLD_NEXT,"SDL_GetKeyFromScancode");
  if(azerty()) switch(s){
    case SDL_SCANCODE_Q:return 'a';case SDL_SCANCODE_W:return 'z';case SDL_SCANCODE_A:return 'q';case SDL_SCANCODE_Z:return 'w';
    case SDL_SCANCODE_SEMICOLON:return 'm';case SDL_SCANCODE_M:return ',';case SDL_SCANCODE_COMMA:return ';';case SDL_SCANCODE_PERIOD:return ':';
    case SDL_SCANCODE_SLASH:return '!';case SDL_SCANCODE_LEFTBRACKET:return '^';case SDL_SCANCODE_RIGHTBRACKET:return '$';case SDL_SCANCODE_APOSTROPHE:return 0xf9;
    case SDL_SCANCODE_GRAVE:return 0xb2;case SDL_SCANCODE_MINUS:return ')';case SDL_SCANCODE_BACKSLASH:return '*';
    case SDL_SCANCODE_1:return '&';case SDL_SCANCODE_2:return 0xe9;case SDL_SCANCODE_3:return '"';case SDL_SCANCODE_4:return '\'';case SDL_SCANCODE_5:return '(';
    case SDL_SCANCODE_6:return '-';case SDL_SCANCODE_7:return 0xe8;case SDL_SCANCODE_8:return '_';case SDL_SCANCODE_9:return 0xe7;case SDL_SCANCODE_0:return 0xe0; default:break;}
  return r(s);
}
// The game seeds its random numbers with the time, so glowing elements would look different every second.
time_t time(time_t*t){
  static time_t (*r)(time_t*); if(getenv("SHIM_TIME")){time_t v=atoll(getenv("SHIM_TIME")); if(t)*t=v; return v;}
  if(!r) r=dlsym(RTLD_NEXT,"time");
  return r(t);
}
enum{SHOTS=8}; static char shot[256]; static int shotn=SHOTS;
int SDL_UpdateTexture(SDL_Texture*t,const SDL_Rect*r,const void*p,int pitch){static int(*o)(SDL_Texture*,const SDL_Rect*,const void*,int);if(!o)o=dlsym(RTLD_NEXT,"SDL_UpdateTexture");
 if(shotn<SHOTS&&pitch==629*4){char n[300];snprintf(n,300,"%s-%d.ppm",shot,shotn++);FILE*g=fopen(n,"wb");fprintf(g,"P6 629 424 255\n");const unsigned*u=p;for(int i=0;i<629*424;i++){fputc(u[i]>>16,g);fputc(u[i]>>8,g);fputc(u[i],g);}fclose(g);}
 return o(t,r,p,pitch);}
SDL_Keymod SDL_GetModState(void){return mods;}
static void pk(int down,int s,SDL_Keymod m){SDL_Event e;memset(&e,0,sizeof e);e.type=down?SDL_KEYDOWN:SDL_KEYUP;e.key.keysym.scancode=s;e.key.keysym.sym=SDL_GetKeyFromScancode(s);e.key.keysym.mod=m;q[qn++]=e;}
int SDL_PollEvent(SDL_Event *out){
  static int (*r)(SDL_Event*); static int calls; if(!r) r=dlsym(RTLD_NEXT,"SDL_PollEvent");
  if(!init){init=1;f=fopen(getenv("SHIM_SCRIPT"),"r");}
  if(qn){*out=q[0];memmove(q,q+1,sizeof(q[0])*--qn);return 1;}
  if(r(out)){ if(out->type==SDL_WINDOWEVENT) return 1; return SDL_PollEvent(out);}
  if(waitn>0){waitn--;return 0;}
  char l[256]; if(!f||!fgets(l,256,f)) return 0;
  char c[32]="",a[64]="",b[64]=""; sscanf(l,"%31s %63s %63[^\n]",c,a,b);
  if(!strcmp(c,"wait")){waitn=atoi(a);return 0;}
  if(!strcmp(c,"quit")){_exit(0);}
  if(!strcmp(c,"close")){memset(out,0,sizeof *out);out->type=SDL_QUIT;return 1;}
  waitn=2;
  if(!strcmp(c,"shot")){snprintf(shot,256,"%s",a);shotn=0;waitn=SHOTS+6;return 0;}
  SDL_Keymod m=0; if(strstr(b,"ctrl"))m|=KMOD_LCTRL; if(strstr(b,"shift"))m|=KMOD_LSHIFT; if(strstr(b,"alt"))m|=KMOD_LALT;
  if(!strcmp(c,"mod")){ // press/release modifiers for mouse use: mod ctrl|none
    SDL_Keymod o=mods; char t[130]; snprintf(t,130,"%s %s",a,b); m=0; if(strstr(t,"ctrl"))m|=KMOD_LCTRL; if(strstr(t,"shift"))m|=KMOD_LSHIFT; if(strstr(t,"alt"))m|=KMOD_LALT;
    mods=m; if((m^o)&KMOD_LCTRL)pk(!!(m&KMOD_LCTRL),SDL_SCANCODE_LCTRL,m); if((m^o)&KMOD_LSHIFT)pk(!!(m&KMOD_LSHIFT),SDL_SCANCODE_LSHIFT,m); if((m^o)&KMOD_LALT)pk(!!(m&KMOD_LALT),SDL_SCANCODE_LALT,m); return SDL_PollEvent(out);}
  if(!strcmp(c,"key")){int s=SDL_GetScancodeFromName(a);if(!s)fprintf(stderr,"SHIM bad key %s\n",a);pk(1,s,m);pk(0,s,m);return SDL_PollEvent(out);}
  if(!strcmp(c,"down")||!strcmp(c,"up")){pk(c[0]=='d',SDL_GetScancodeFromName(a),m);return SDL_PollEvent(out);}
  memset(out,0,sizeof *out);
  if(!strcmp(c,"move")){mx=atoi(a);my=atoi(b);out->type=SDL_MOUSEMOTION;out->motion.x=mx;out->motion.y=my;return 1;}
  if(!strcmp(c,"mdown")||!strcmp(c,"mup")){out->type=c[1]=='d'?SDL_MOUSEBUTTONDOWN:SDL_MOUSEBUTTONUP;out->button.button=atoi(a);out->button.x=mx;out->button.y=my;return 1;}
  if(!strcmp(c,"wheel")){out->type=SDL_MOUSEWHEEL;out->wheel.y=atoi(a);return 1;}
  if(!strcmp(c,"text")){out->type=SDL_TEXTINPUT;l[strcspn(l,"\n")]=0;snprintf(out->text.text,32,"%s",l+5);return 1;}
  return 0;
}
