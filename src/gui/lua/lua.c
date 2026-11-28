/*
 *
 * Copyright (C) 2021 BigfootACA <bigfoot@classfun.cn>
 *
 * SPDX-License-Identifier: LGPL-3.0-or-later
 *
 */

#ifdef ENABLE_GUI
#ifdef ENABLE_LUA
#include"gui/lua.h"
#include"gui/metrics.h"

// dp(n): convert dp to pixels
static int lua_gui_dp(lua_State*L){
	lua_pushinteger(L,gui_dp((lv_coord_t)luaL_checkinteger(L,1)));
	return 1;
}

// ui_sheet(): menus open as a bottom sheet (compact portrait)
static int lua_gui_ui_sheet(lua_State*L){
	lua_pushboolean(L,!gui_ui.landscape&&gui_ui.size==GUI_SIZE_COMPACT);
	return 1;
}

// ui_short(): landscape screen lower than 480dp
static int lua_gui_ui_short(lua_State*L){
	lua_pushboolean(L,gui_ui.short_height);
	return 1;
}

// ui_color(name): palette color as "#RRGGBB"
static int lua_gui_ui_color(lua_State*L){
	char buf[16];
	lv_color_t c;
	if(!gui_ui_color_by_name(luaL_checkstring(L,1),&c))
		return luaL_error(L,"unknown color %s",lua_tostring(L,1));
	snprintf(buf,sizeof(buf),"#%06X",(unsigned)(lv_color_to32(c)&0xFFFFFF));
	lua_pushstring(L,buf);
	return 1;
}

void lua_gui_init(lua_State*L){
	lua_register(L,"dp",lua_gui_dp);
	lua_register(L,"ui_color",lua_gui_ui_color);
	lua_register(L,"ui_sheet",lua_gui_ui_sheet);
	lua_register(L,"ui_short",lua_gui_ui_short);
	lua_pushinteger(L,gui_dpi);
	lua_setglobal(L,"gui_dpi");
	lua_pushinteger(L,gui_dpi_force);
	lua_setglobal(L,"gui_dpi_force");
	lua_pushinteger(L,gui_dpi_def);
	lua_setglobal(L,"gui_dpi_def");
	lua_pushinteger(L,gui_font_size);
	lua_setglobal(L,"gui_font_size");
	lua_pushinteger(L,gui_w);
	lua_setglobal(L,"gui_w");
	lua_pushinteger(L,gui_h);
	lua_setglobal(L,"gui_h");
	lua_pushinteger(L,gui_sw);
	lua_setglobal(L,"gui_sw");
	lua_pushinteger(L,gui_sh);
	lua_setglobal(L,"gui_sh");
	lua_pushinteger(L,gui_sx);
	lua_setglobal(L,"gui_sx");
	lua_pushinteger(L,gui_sy);
	lua_setglobal(L,"gui_sy");
	lua_pushboolean(L,gui_run);
	lua_setglobal(L,"gui_run");
	lua_pushboolean(L,gui_dark);
	lua_setglobal(L,"gui_dark");
	#ifndef ENABLE_UEFI
	lua_pushboolean(L,gui_sleep);
	lua_setglobal(L,"gui_sleep");
	#endif
}

#endif
#endif
