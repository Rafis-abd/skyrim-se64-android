#ifndef SE64_PLAYER_INPUT_SDL64_H
#define SE64_PLAYER_INPUT_SDL64_H
#include "player_input64.h"
#include <SDL3/SDL.h>
/* Host SDL events are marshalled as values, never as SDL pointers/ABI blobs. */
static inline int se_player_from_sdl64(const SDL_Event*e,SePlayerEvent64*out){
 SePlayerEvent64 v={0};switch(e->type){
 case SDL_EVENT_KEY_DOWN:case SDL_EVENT_KEY_UP:v.kind=SE_PLAYER_KEY64;v.code=(uint32_t)e->key.scancode;v.a=e->type==SDL_EVENT_KEY_DOWN;v.b=e->key.mod;if(!v.code||v.code>=SDL_NUM_SCANCODES)return 0;break;
 case SDL_EVENT_MOUSE_MOTION:if(e->motion.which==SDL_TOUCH_MOUSEID)return 0;v.kind=SE_PLAYER_MOTION64;v.a=e->motion.xrel;v.b=e->motion.yrel;break;
 case SDL_EVENT_MOUSE_BUTTON_DOWN:case SDL_EVENT_MOUSE_BUTTON_UP:if(e->button.which==SDL_TOUCH_MOUSEID||e->button.button<1||e->button.button>8)return 0;v.kind=SE_PLAYER_BUTTON64;v.code=e->button.button;v.a=e->type==SDL_EVENT_MOUSE_BUTTON_DOWN;break;
 case SDL_EVENT_MOUSE_WHEEL:if(e->wheel.which==SDL_TOUCH_MOUSEID)return 0;v.kind=SE_PLAYER_WHEEL64;v.a=e->wheel.x;v.b=e->wheel.y;if(e->wheel.direction==SDL_MOUSEWHEEL_FLIPPED){v.a=(int32_t)(0u-(uint32_t)v.a);v.b=(int32_t)(0u-(uint32_t)v.b);}break;
 default:return 0;
 }*out=v;return 1;
}
static inline int se_player_to_sdl64(const SePlayerEvent64*v,SDL_Event*out){
 SDL_Event e;memset(&e,0,sizeof e);switch(v->kind){
 case SE_PLAYER_KEY64:if(!v->code||v->code>=SDL_NUM_SCANCODES||v->a<0||v->a>1||((uint32_t)v->b&~UINT32_C(0xffff)))return 0;e.type=v->a?SDL_EVENT_KEY_DOWN:SDL_EVENT_KEY_UP;e.key.down=!!v->a;e.key.scancode=(SDL_Scancode)v->code;e.key.key=SDL_GetKeyFromScancode((SDL_Scancode)v->code,SDL_KMOD_NONE,true);e.key.mod=(SDL_Keymod)v->b;break;
 case SE_PLAYER_MOTION64:if(v->code)return 0;e.type=SDL_EVENT_MOUSE_MOTION;e.motion.xrel=v->a;e.motion.yrel=v->b;break;
 case SE_PLAYER_BUTTON64:if(v->code<1||v->code>8||v->a<0||v->a>1||v->b)return 0;e.type=v->a?SDL_EVENT_MOUSE_BUTTON_DOWN:SDL_EVENT_MOUSE_BUTTON_UP;e.button.button=(Uint8)v->code;e.button.down=!!v->a;break;
 case SE_PLAYER_WHEEL64:if(v->code)return 0;e.type=SDL_EVENT_MOUSE_WHEEL;e.wheel.x=v->a;e.wheel.y=v->b;e.wheel.direction=SDL_MOUSEWHEEL_NORMAL;break;
 default:return 0;
 }*out=e;return 1;
}
static inline void se_player_controller64(SDL_Gamepad*g,uint8_t out[12]){
 static const struct{SDL_GamepadButton s;uint16_t x;} map[]={
 {SDL_GAMEPAD_BUTTON_SOUTH,0x1000},{SDL_GAMEPAD_BUTTON_EAST,0x2000},{SDL_GAMEPAD_BUTTON_WEST,0x4000},{SDL_GAMEPAD_BUTTON_NORTH,0x8000},
 {SDL_GAMEPAD_BUTTON_BACK,0x20},{SDL_GAMEPAD_BUTTON_START,0x10},{SDL_GAMEPAD_BUTTON_LEFT_STICK,0x40},{SDL_GAMEPAD_BUTTON_RIGHT_STICK,0x80},
 {SDL_GAMEPAD_BUTTON_LEFT_SHOULDER,0x100},{SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER,0x200},{SDL_GAMEPAD_BUTTON_DPAD_UP,1},{SDL_GAMEPAD_BUTTON_DPAD_DOWN,2},{SDL_GAMEPAD_BUTTON_DPAD_LEFT,4},{SDL_GAMEPAD_BUTTON_DPAD_RIGHT,8}};
 uint16_t buttons=0;for(unsigned i=0;i<sizeof map/sizeof *map;++i)if(SDL_GetGamepadButton(g,map[i].s))buttons|=map[i].x;
 memcpy(out,&buttons,2);out[2]=se_player_trigger64(SDL_GetGamepadAxis(g,SDL_GAMEPAD_AXIS_LEFT_TRIGGER));out[3]=se_player_trigger64(SDL_GetGamepadAxis(g,SDL_GAMEPAD_AXIS_RIGHT_TRIGGER));
 int16_t axes[4]={SDL_GetGamepadAxis(g,SDL_GAMEPAD_AXIS_LEFTX),se_player_invert64(SDL_GetGamepadAxis(g,SDL_GAMEPAD_AXIS_LEFTY)),SDL_GetGamepadAxis(g,SDL_GAMEPAD_AXIS_RIGHTX),se_player_invert64(SDL_GetGamepadAxis(g,SDL_GAMEPAD_AXIS_RIGHTY))};memcpy(out+4,axes,8);
}
#endif
