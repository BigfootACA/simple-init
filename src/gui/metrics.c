/*
 *
 * Copyright (C) 2021 BigfootACA <bigfoot@classfun.cn>
 *
 * SPDX-License-Identifier: LGPL-3.0-or-later
 *
 */

#ifdef ENABLE_GUI
#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include"gui.h"
#include"confd.h"
#include"array.h"
#include"logger.h"
#include"defines.h"
#include"gui/font.h"
#include"gui/metrics.h"
#define TAG "metrics"

struct gui_metrics gui_ui={.dp100=100};

#ifdef ENABLE_FREETYPE2
// src/gui/decoders/freetype.c (font.h declares it as lv_ft_destroy)
extern void lv_ft_font_destroy(lv_font_t*font);
#endif

static int parse_ints(const char*str,int*out,int max){
	int cnt=0;
	const char*p=str;
	char*end=NULL;
	if(!str)return 0;
	while(*p&&cnt<max){
		long v=strtol(p,&end,0);
		if(end==p)break;
		out[cnt++]=(int)v;
		p=end;
		while(*p==','||*p==' ')p++;
	}
	return cnt;
}

lv_coord_t gui_dp(lv_coord_t dp){
	int32_t px=((int32_t)dp*gui_ui.dp100+50)/100;
	if(dp>0&&px<=0)px=1;
	return (lv_coord_t)px;
}

void gui_metrics_init(void){
	int v[4];
	char*str;
	int dpi=gui_dpi>40?gui_dpi:40;
	memset(&gui_ui,0,sizeof(gui_ui));
	gui_ui.dp100=dpi*100/160;
	if(gui_ui.dp100<=0)gui_ui.dp100=100;
	gui_ui.wdp=(lv_coord_t)((int32_t)gui_w*100/gui_ui.dp100);
	gui_ui.hdp=(lv_coord_t)((int32_t)gui_h*100/gui_ui.dp100);
	gui_ui.landscape=gui_w>gui_h;
	if(gui_ui.wdp>=840)gui_ui.size=GUI_SIZE_EXPANDED;
	else if(gui_ui.wdp>=600)gui_ui.size=GUI_SIZE_MEDIUM;
	else gui_ui.size=GUI_SIZE_COMPACT;
	gui_ui.short_height=gui_ui.landscape&&gui_ui.hdp<480;
	gui_ui.tiny=gui_ui.wdp<360;
	gui_ui.rail=gui_ui.short_height&&confd_get_boolean("gui.nav_rail",true);

	// display cutout: "x,y,radius" in pixels of the current orientation
	if((str=confd_get_string("gui.cutout",NULL))){
		if(parse_ints(str,v,3)==3&&v[2]>0)
			gui_ui.cut_x=v[0],gui_ui.cut_y=v[1],gui_ui.cut_r=v[2];
		else tlog_warn("invalid gui.cutout: %s",str);
		free(str);
	}

	// extra insets: "left,top,right,bottom" in pixels
	if((str=confd_get_string("gui.safe_area",NULL))){
		if(parse_ints(str,v,4)==4){
			gui_ui.safe_l=v[0],gui_ui.safe_t=v[1];
			gui_ui.safe_r=v[2],gui_ui.safe_b=v[3];
		}else tlog_warn("invalid gui.safe_area: %s",str);
		free(str);
	}

	// a cutout near a side edge in landscape keeps content off that side
	if(gui_ui.cut_r>0&&gui_ui.landscape){
		lv_coord_t m=gui_dp(4),near=gui_dp(48);
		if(gui_ui.cut_x-gui_ui.cut_r<near)
			gui_ui.safe_l=MAX(gui_ui.safe_l,gui_ui.cut_x+gui_ui.cut_r+m);
		if(gui_w-(gui_ui.cut_x+gui_ui.cut_r)<near)
			gui_ui.safe_r=MAX(gui_ui.safe_r,gui_w-(gui_ui.cut_x-gui_ui.cut_r)+m);
	}
	tlog_debug(
		"%dx%d dpi %d -> %dx%d dp, class %d%s%s%s, cutout %d,%d,%d, safe %d,%d,%d,%d",
		gui_w,gui_h,gui_dpi,gui_ui.wdp,gui_ui.hdp,gui_ui.size,
		gui_ui.short_height?" short":"",
		gui_ui.tiny?" tiny":"",
		gui_ui.rail?" rail":"",
		gui_ui.cut_x,gui_ui.cut_y,gui_ui.cut_r,
		gui_ui.safe_l,gui_ui.safe_t,gui_ui.safe_r,gui_ui.safe_b
	);
}

int gui_metrics_guess_dpi(int dpi){
	// firmware has no physical panel size, so a phone shaped panel
	// (19:9 or taller) is taken as about 400dp wide on its short side
	lv_coord_t s=MIN(gui_w,gui_h),l=MAX(gui_w,gui_h);
	if(!confd_get_boolean("gui.dpi_auto",true))return dpi;
	if(s<600||(int32_t)l*10<(int32_t)s*19)return dpi;
	int d=(int)((int32_t)s*160/400);
	tlog_info("no dpi configured, guess %d for a %dx%d phone panel",d,gui_w,gui_h);
	return d;
}

lv_coord_t gui_ui_status_height(void){
	lv_coord_t h=gui_dp(gui_ui.short_height?24:28);
	if(gui_ui.cut_r>0&&!gui_ui.landscape&&gui_ui.cut_y-gui_ui.cut_r<h){
		lv_coord_t c=gui_ui.cut_y+gui_ui.cut_r+gui_dp(4);
		if(c>h)h=c;
	}
	return h+gui_ui.safe_t;
}

lv_coord_t gui_ui_status_left(void){
	lv_coord_t x=gui_ui.safe_l+gui_dp(20);
	if(
		gui_ui.cut_r>0&&!gui_ui.landscape&&
		gui_ui.cut_x-gui_ui.cut_r<x+gui_dp(48)
	)x=MAX(x,gui_ui.cut_x+gui_ui.cut_r+gui_dp(16));
	return x;
}

lv_color_t gui_ui_color(enum gui_ui_color c){
	uint32_t v;
	switch(c){
		case GUI_COLOR_BG:        v=gui_dark?0x000000:0xFFFFFF;break;
		case GUI_COLOR_TEXT:      v=gui_dark?0xF5F5F7:0x111111;break;
		case GUI_COLOR_TEXT2:     v=gui_dark?0x98989D:0x6E6E73;break;
		case GUI_COLOR_HAIR:      v=gui_dark?0x1C1C1E:0xECECEE;break;
		case GUI_COLOR_FILL:      v=gui_dark?0x1C1C1E:0xF4F4F5;break;
		case GUI_COLOR_DANGER:    v=gui_dark?0xFF453A:0xD70015;break;
		case GUI_COLOR_ACCENT:    v=gui_dark?0xF5F5F7:0x111111;break;
		case GUI_COLOR_ON_ACCENT: v=gui_dark?0x000000:0xFFFFFF;break;
		case GUI_COLOR_SURFACE:   v=gui_dark?0x121214:0xFFFFFF;break;
		default:                  v=gui_dark?0xFFFFFF:0x000000;break;
	}
	return lv_color_hex(v);
}

bool gui_ui_color_by_name(const char*name,lv_color_t*color){
	static const struct{const char*name;enum gui_ui_color c;}names[]={
		{"bg",GUI_COLOR_BG},{"text",GUI_COLOR_TEXT},{"text2",GUI_COLOR_TEXT2},
		{"hair",GUI_COLOR_HAIR},{"fill",GUI_COLOR_FILL},{"danger",GUI_COLOR_DANGER},
		{"accent",GUI_COLOR_ACCENT},{"on_accent",GUI_COLOR_ON_ACCENT},
		{"surface",GUI_COLOR_SURFACE},{NULL,0}
	};
	if(!name||!color)return false;
	for(size_t i=0;names[i].name;i++){
		if(strcmp(names[i].name,name)!=0)continue;
		*color=gui_ui_color(names[i].c);
		return true;
	}
	return false;
}

const lv_font_t*gui_symbol_font(int px){
	static struct{int px;lv_font_t*font;}cache[4];
	static size_t next=0;
	if(px<=0)px=gui_font_size;
	for(size_t i=0;i<ARRLEN(cache);i++)
		if(cache[i].font&&cache[i].px==px)
			return cache[i].font;
	#ifdef ENABLE_FREETYPE2
	lv_font_t*f=NULL;
	#ifndef ENABLE_UEFI
	f=lv_ft_init(getenv("FONT_SYMBOL"),px,0);
	#endif
	if(!f)f=lv_ft_init_rootfs(_PATH_ETC"/symbols.ttf",px,0);
	if(!f)return symbol_font;
	size_t i=next++%ARRLEN(cache);
	if(cache[i].font)lv_ft_font_destroy(cache[i].font);
	cache[i].px=px,cache[i].font=f;
	return f;
	#else
	return symbol_font;
	#endif
}
#endif
