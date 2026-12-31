// Fake wheel for the real game: axis 0 steers, axis 1 accelerates. Logs forces.
#include <SDL2/SDL.h>
#include <stdio.h>
#include <math.h>
static FILE*f; static Uint32 t0; static int throttle_from=0;
static void rec(int l){ if(!f){f=fopen("/tmp/force.csv","w");t0=SDL_GetTicks();} fprintf(f,"%u,%d\n",SDL_GetTicks()-t0,l); fflush(f);}
int SDL_NumJoysticks(void){return 3;}
static int ord(int i){static int o[3]={-1};if(o[0]<0){o[0]=0;o[1]=1;o[2]=2;FILE*g=fopen("/tmp/order","r");if(g){fscanf(g,"%d %d %d",o,o+1,o+2);fclose(g);}}return o[i];}
static const char*NM[3]={"Fanatec ClubSport Pedals","Thrustmaster T300RS Racing wheel","Fanatec Handbrake"};
const char*SDL_JoystickNameForIndex(int i){return NM[ord(i)];} Uint16 SDL_JoystickGetDeviceVendor(int i){return 0x0eb7;} Uint16 SDL_JoystickGetDeviceProduct(int i){return 0x100+ord(i);}
SDL_Joystick*SDL_JoystickOpen(int i){return (SDL_Joystick*)(long)(ord(i)+1);} void SDL_JoystickClose(SDL_Joystick*j){}
const char*SDL_JoystickName(SDL_Joystick*j){return NM[(long)j-1];} SDL_JoystickType SDL_JoystickGetType(SDL_Joystick*j){return SDL_JOYSTICK_TYPE_WHEEL;}
Uint16 SDL_JoystickGetVendor(SDL_Joystick*j){return 0x044f;} Uint16 SDL_JoystickGetProduct(SDL_Joystick*j){return 0xb66e;}
int SDL_JoystickNumAxes(SDL_Joystick*j){return 6;} int SDL_JoystickNumButtons(SDL_Joystick*j){return 12;} int SDL_JoystickNumHats(SDL_Joystick*j){return 0;}
void SDL_JoystickUpdate(void){} Uint8 SDL_JoystickGetButton(SDL_Joystick*j,int b){int v=-1;FILE*g=fopen("/tmp/btn","r");if(g){fscanf(g,"%d",&v);fclose(g);}return (long)j==2&&b==v;}
static float AX[5]={1,1,1,0,-1};
static void rd(void){ static Uint32 last=0; Uint32 t=SDL_GetTicks(); if(last&&t-last<30)return; last=t; FILE*g=fopen("/tmp/axes","r"); float b[5]; if(g){ if(fscanf(g,"%f %f %f %f %f",b,b+1,b+2,b+3,b+4)==5)for(int k=0;k<5;k++)AX[k]=b[k]; fclose(g);} }
Sint16 SDL_JoystickGetAxis(SDL_Joystick*j,int a){ rd(); if((long)j==1)return a<3?(Sint16)(AX[a]*32767):32767; if((long)j==2) return a==0?(Sint16)(AX[3]*32767):0; return a==0?(Sint16)(AX[4]*32767):-32768;}
SDL_Haptic*SDL_HapticOpenFromJoystick(SDL_Joystick*j){return (long)j==2?(SDL_Haptic*)j:0;} void SDL_HapticClose(SDL_Haptic*h){}
unsigned SDL_HapticQuery(SDL_Haptic*h){return SDL_HAPTIC_CONSTANT;} int SDL_HapticRumbleSupported(SDL_Haptic*h){return 0;}
int SDL_HapticNewEffect(SDL_Haptic*h,SDL_HapticEffect*e){rec(e->constant.level);return 0;} int SDL_HapticUpdateEffect(SDL_Haptic*h,int i,SDL_HapticEffect*e){rec(e->constant.level);return 0;} int SDL_HapticRunEffect(SDL_Haptic*h,int i,Uint32 n){return 0;}
int SDL_NumHaptics(void){return 0;} int SDL_HapticGetEffectStatus(SDL_Haptic*h,int i){return 1;} void SDL_HapticDestroyEffect(SDL_Haptic*h,int i){} int SDL_JoystickIsHaptic(SDL_Joystick*j){return (long)j==2;}
