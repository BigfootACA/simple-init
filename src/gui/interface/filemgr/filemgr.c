/*
 *
 * Copyright (C) 2021 BigfootACA <bigfoot@classfun.cn>
 *
 * SPDX-License-Identifier: LGPL-3.0-or-later
 *
 */

#ifdef ENABLE_GUI
#include<stdlib.h>
#include"str.h"
#include"gui.h"
#include"confd.h"
#include"array.h"
#include"logger.h"
#include"gui/tools.h"
#include"gui/msgbox.h"
#include"gui/filetab.h"
#include"gui/fileopen.h"
#include"gui/inputbox.h"
#include"gui/activity.h"
#include"gui/metrics.h"
#define TAG "filemgr"
static lv_obj_t*btn_prev,*btn_refresh,*btn_edit,*btn_home,*btn_info,*btn_next;
static lv_obj_t*btn_paste,*btn_copy,*btn_delete,*btn_new,*btn_cut,*btn_back;
static lv_obj_t*btn_more;
static lv_obj_t*tabview,*scr,*path;

// wide screens show two tabviews side by side: tabs 1-2 and 3-4
static lv_obj_t*views[2];
static int view_cnt=1,active_view=0;
static struct filetab*tabs[4],*active=NULL;

static void group_btn(lv_obj_t*btn,bool add){
	if(!btn)return;
	if(!add||lv_obj_has_flag(btn,LV_OBJ_FLAG_HIDDEN))lv_group_remove_obj(btn);
	else lv_group_add_obj(gui_grp,btn);
}

static void group_btns(bool add){
	lv_obj_t*btns[]={
		btn_prev,btn_refresh,btn_edit,btn_home,btn_info,btn_next,
		btn_paste,btn_copy,btn_delete,btn_new,btn_cut,btn_back,btn_more,
	};
	for(size_t i=0;i<ARRLEN(btns);i++)group_btn(btns[i],add);
}

static int filemgr_get_focus(struct gui_activity*d __attribute__((unused))){
	if(active)filetab_add_group(active,gui_grp);
	group_btns(true);
	return 0;
}

static int filemgr_lost_focus(struct gui_activity*d __attribute__((unused))){
	if(active)filetab_remove_group(active);
	group_btns(false);
	return 0;
}

static void update_active(){
	char*np;
	struct filetab*old=active;
	filetab_remove_group(active);
	active=NULL;
	for(size_t i=0;i<ARRLEN(tabs);i++){
		if(!filetab_is_active(tabs[i]))continue;
		if(filetab_get_view(tabs[i])!=views[active_view])continue;
		active=tabs[i];
		filetab_add_group(active,gui_grp);
		if((np=filetab_get_path(active))){
			lv_label_set_text(path,np);
			free(np);
		}
		uint16_t id=(uint16_t)i;
		confd_set_integer("gui.filemgr.active",id);
		if(old!=active)tlog_debug("switch to tab %d",id);
		break;
	}
}

int do_cleanup(struct gui_activity*d __attribute__((unused))){
	active=NULL;
	for(size_t i=0;i<ARRLEN(tabs);i++){
		if(tabs[i])filetab_free(tabs[i]);
		tabs[i]=NULL;
	}
	return 0;
}

// make the pane that holds a filetab the one in use
static void use_view_of(lv_obj_t*view){
	for(int i=0;i<view_cnt;i++)if(views[i]==view&&active_view!=i){
		active_view=i;
		update_active();
	}
}

static void tabview_cb(lv_event_t*e){
	use_view_of(lv_event_get_current_target(e));
	update_active();
}

static void pane_pressed_cb(lv_event_t*e){
	use_view_of(lv_event_get_user_data(e));
}

// select a tab by its index 0-3 over all panes
static void select_tab(int idx,lv_anim_enable_t anim){
	idx=((idx%4)+4)%4;
	int per=4/view_cnt;
	active_view=idx/per;
	lv_tabview_set_act(views[active_view],idx%per,anim);
	update_active();
}

static void on_change_dir(struct filetab*fv,url*old __attribute__((unused)),url*new){
	char*str;
	size_t tab=0;
	if(!filetab_is_active(fv))return;
	if(fv!=active)return;
	for(tab=0;tab<ARRLEN(tabs);tab++)if(tabs[tab]==fv)break;
	if(new){
		if(!(str=url_generate_alloc(new)))return;
		lv_label_set_text(path,str);
		confd_set_string_array("gui.filemgr.tab",(int)tab,"dir",str);
		free(str);
	}else{
		lv_label_set_text(path,"/");
		confd_delete_array("gui.filemgr.tab",(int)tab,"dir");
	}
}

static bool on_item_click(struct filetab*fv,char*item,fs_type type){
	fsh*f=NULL,*nf=NULL;
	if(!filetab_is_active(fv))return true;
	use_view_of(filetab_get_view(fv));
	if(!fs_has_type(type,FS_TYPE_FILE))return true;
	if(fs_has_type(type,FS_TYPE_FILE_FOLDER))return true;
	if(!(nf=filetab_get_fsh(fv)))return true;
	if(fs_open(nf,&f,item,FILE_FLAG_READ)!=0)return true;
	fileopen_open_fsh(f);
	fs_close(&f);
	return true;
}

static void on_item_select(
	struct filetab*fv,
	char*name __attribute__((unused)),
	fs_type type __attribute__((unused)),
	bool checked __attribute__((unused)),
	uint16_t cnt
){
	use_view_of(filetab_get_view(fv));
	if(fv!=active)return;
	if(filetab_is_top(fv))return;
	if(cnt==1){
		lv_obj_set_enabled(btn_edit,true);
		lv_obj_set_enabled(btn_info,true);
	}else{
		lv_obj_set_enabled(btn_edit,false);
		lv_obj_set_enabled(btn_info,false);
	}
	if(cnt>0){
		lv_obj_set_enabled(btn_cut,true);
		lv_obj_set_enabled(btn_copy,true);
		lv_obj_set_enabled(btn_delete,true);
	}else{
		lv_obj_set_enabled(btn_cut,false);
		lv_obj_set_enabled(btn_copy,false);
		lv_obj_set_enabled(btn_delete,false);
	}
}

static void tabview_create(){
	char title[8];
	for(size_t i=0;i<ARRLEN(tabs);i++){
		if(tabs[i])continue;
		snprintf(title,sizeof(title),"%d",(int)i+1);
		if(!(tabs[i]=filetab_create_titled(views[i/(4/view_cnt)],NULL,title))){
			tlog_error("cannot allocate filetab");
			abort();
		}
		filetab_set_on_item_select(tabs[i],on_item_select);
		filetab_set_on_item_click(tabs[i],on_item_click);
		filetab_set_on_change_dir(tabs[i],on_change_dir);
		filetab_set_show_parent(tabs[i],false);
		char*p=confd_get_string_array("gui.filemgr.tab",(int)i,"dir",NULL);
		filetab_set_path(tabs[i],p?p:"/");
		if(p)free(p);
	}
	select_tab(confd_get_integer("gui.filemgr.active",0),LV_ANIM_OFF);
}

static int do_back(struct gui_activity*d __attribute__((unused))){
	lv_obj_t*tab=filetab_get_tab(active);
	if(!tab)return 0;
	if(lv_obj_get_scroll_y(tab)!=0){
		lv_obj_scroll_to_y(tab,0,LV_ANIM_ON);
		return 1;
	}
	if(!filetab_is_top(active)){
		filetab_go_back(active);
		return 1;
	}
	return 0;
}

static bool create_name_cb(bool ok,const char*name,void*user_data){
	int r=0;
	fsh*f=NULL,*pf=NULL;
	fs_file_flag flag=FILE_FLAG_CREATE;
	if(!ok)return false;
	if(!(pf=filetab_get_fsh(active)))return false;
	switch(*(uint16_t*)user_data){
		case 0:flag|=0644;break;//file
		case 1:flag|=0755|FILE_FLAG_FOLDER;break;//folder
		default:return false;
	}
	r=fs_open(pf,&f,name,flag);
	if(f)fs_close(&f);
	filetab_set_path(active,NULL);
	if(r!=LV_FS_RES_OK)msgbox_alert(
		"Create '%s' failed: %s",
		name,strerror(r)
	);
	return false;
}

static bool create_cb(uint16_t id,const char*text __attribute__((unused)),void*user_data __attribute__((unused))){
	static uint16_t xid;
	xid=id;
	struct inputbox*in=inputbox_create(create_name_cb,"Create item name");
	inputbox_set_user_data(in,&xid);
	return false;
}

static bool rename_cb(bool ok,const char*name,void*user_data __attribute__((unused))){
	fsh*f=filetab_get_fsh(active);
	if(!f||!ok||filetab_get_checked_count(active)!=1)return false;
	char**sel=filetab_get_checked(active);
	if(!sel||!sel[0]||sel[1]){
		if(sel)free(sel);
		msgbox_alert("File select invalid");
		return true;
	}
	int r=fs_rename_at(f,sel[0],name);
	filetab_set_path(active,NULL);
	if(r!=0)msgbox_alert(
		"Rename '%s' to '%s' failed: %s",
		sel[0],name,strerror(r)
	);
	free(sel);
	return false;
}

static int active_index(void){
	for(int i=0;i<(int)ARRLEN(tabs);i++)if(tabs[i]==active)return i;
	return 0;
}

static void do_action(const char*btn);

// the less used actions behind "more" on compact screens
static const char*more_names[]={"refresh","edit","info","paste","copy","delete","cut",NULL};
static bool more_cb(uint16_t id,const char*text __attribute__((unused)),void*user_data __attribute__((unused))){
	if(id<ARRLEN(more_names)-1)do_action(more_names[id]);
	return false;
}

static void btns_cb(lv_event_t*e){
	if(strcmp(guiact_get_last()->name,"file-manager")!=0)return;
	do_action((char*)e->user_data);
}

static void do_action(const char*btn){
	tlog_info("click button %s",btn);
	if(strcmp(btn,"more")==0){
		static const char*items[]={
			LV_SYMBOL_REFRESH"  Refresh",
			LV_SYMBOL_EDIT"  Rename",
			LV_SYMBOL_LIST"  Details",
			LV_SYMBOL_PASTE"  Paste",
			LV_SYMBOL_COPY"  Copy",
			LV_SYMBOL_TRASH"  Delete",
			LV_SYMBOL_CUT"  Cut",
			""
		};
		msgbox_create_custom(more_cb,items,"More");
	}else if(strcmp(btn,"prev")==0){
		select_tab(active_index()-1,LV_ANIM_ON);
	}else if(strcmp(btn,"refresh")==0){
		filetab_set_path(active,NULL);
	}else if(strcmp(btn,"edit")==0){
		if(filetab_get_checked_count(active)!=1)return;
		struct inputbox*in=inputbox_create(rename_cb,"Item rename");
		char**sel=filetab_get_checked(active);
		if(!sel||!sel[0]||sel[1]){
			if(sel)free(sel);
			msgbox_alert("File select invalid");
			return;
		}
		inputbox_set_content(in,"%s",sel[0]);
		free(sel);
	}else if(strcmp(btn,"home")==0){
		filetab_set_path(active,"/");
	}else if(strcmp(btn,"info")==0){
		msgbox_alert("This function does not implemented");
	}else if(strcmp(btn,"next")==0){
		select_tab(active_index()+1,LV_ANIM_ON);
	}else if(strcmp(btn,"paste")==0){
		msgbox_alert("This function does not implemented");
	}else if(strcmp(btn,"copy")==0){
		msgbox_alert("This function does not implemented");
	}else if(strcmp(btn,"delete")==0){
		msgbox_alert("This function does not implemented");
	}else if(strcmp(btn,"new")==0){
		static const char*types[]={
			LV_SYMBOL_FILE,
			LV_SYMBOL_DIRECTORY,
			""
		};
		if(filetab_is_top(active))return;
		msgbox_create_custom(create_cb,types,"Choose type to create");
	}else if(strcmp(btn,"cut")==0){
		msgbox_alert("This function does not implemented");
	}else if(strcmp(btn,"back")==0){
		if(!filetab_is_top(active)){
			lv_obj_t*tab=filetab_get_tab(active);
			if(tab&&lv_obj_get_scroll_y(tab)!=0)
				lv_obj_scroll_to_y(tab,0,LV_ANIM_OFF);
			filetab_go_back(active);
		}
	}
}

static lv_obj_t*tool_btn(lv_obj_t*parent,lv_obj_t**tgt,const char*sym,bool en,const char*name){
	lv_obj_t*btn=lv_btn_create(parent);
	lv_obj_set_size(btn,gui_dp(44),gui_dp(44));
	lv_obj_set_style_radius(btn,gui_dp(12),0);
	lv_obj_set_style_shadow_width(btn,0,0);
	lv_obj_set_style_border_width(btn,0,0);
	lv_obj_set_style_pad_all(btn,0,0);
	lv_obj_set_style_bg_color(btn,gui_ui_color(GUI_COLOR_FILL),0);
	lv_obj_set_style_bg_opa(btn,LV_OPA_TRANSP,0);
	lv_obj_set_style_bg_opa(btn,LV_OPA_COVER,LV_STATE_PRESSED);
	lv_obj_set_style_bg_opa(btn,LV_OPA_COVER,LV_STATE_FOCUS_KEY);
	lv_obj_set_style_bg_opa(btn,LV_OPA_TRANSP,LV_STATE_DISABLED);
	lv_obj_set_style_outline_width(btn,0,LV_STATE_FOCUS_KEY);
	lv_obj_set_style_text_color(btn,gui_ui_color(GUI_COLOR_TEXT),0);
	lv_obj_set_style_text_opa(btn,LV_OPA_30,LV_STATE_DISABLED);
	lv_obj_t*lbl=lv_label_create(btn);
	lv_label_set_text(lbl,sym);
	lv_obj_set_style_text_font(lbl,gui_symbol_font(gui_dp(16)),0);
	lv_obj_center(lbl);
	lv_obj_add_event_cb(btn,btns_cb,LV_EVENT_CLICKED,(void*)name);
	lv_obj_set_enabled(btn,en);
	if(tgt)*tgt=btn;
	return btn;
}

static void tool_gap(lv_obj_t*parent){
	lv_obj_t*g=lv_obj_create(parent);
	lv_obj_remove_style_all(g);
	lv_obj_set_size(g,gui_dp(16),1);
}

static lv_obj_t*pane_create(lv_obj_t*parent){
	lv_obj_t*v=lv_tabview_create(parent,LV_DIR_TOP,gui_dp(40));
	lv_obj_set_style_bg_opa(v,LV_OPA_TRANSP,0);
	lv_obj_add_event_cb(v,tabview_cb,LV_EVENT_VALUE_CHANGED,NULL);
	lv_obj_set_flex_grow(v,1);
	lv_obj_set_height(v,lv_pct(100));
	lv_obj_t*b=lv_tabview_get_tab_btns(v);
	lv_obj_set_width(b,gui_dp(44)*(4/view_cnt));
	lv_obj_set_style_bg_opa(b,LV_OPA_TRANSP,0);
	lv_obj_set_style_border_width(b,0,0);
	lv_obj_set_style_text_font(b,gui_font_small,0);
	lv_obj_set_style_bg_opa(b,LV_OPA_TRANSP,LV_PART_ITEMS);
	lv_obj_set_style_text_color(b,gui_ui_color(GUI_COLOR_TEXT2),LV_PART_ITEMS);
	lv_obj_set_style_bg_opa(b,LV_OPA_TRANSP,LV_PART_ITEMS|LV_STATE_CHECKED);
	lv_obj_set_style_text_color(b,gui_ui_color(GUI_COLOR_TEXT),LV_PART_ITEMS|LV_STATE_CHECKED);
	lv_obj_set_style_border_side(b,LV_BORDER_SIDE_BOTTOM,LV_PART_ITEMS|LV_STATE_CHECKED);
	lv_obj_set_style_border_width(b,gui_dp(2),LV_PART_ITEMS|LV_STATE_CHECKED);
	lv_obj_set_style_border_color(b,gui_ui_color(GUI_COLOR_TEXT),LV_PART_ITEMS|LV_STATE_CHECKED);
	lv_obj_add_event_cb(lv_tabview_get_content(v),pane_pressed_cb,LV_EVENT_PRESSED,v);
	return v;
}

static int filemgr_draw(struct gui_activity*act){
	bool wide=gui_ui.size!=GUI_SIZE_COMPACT;
	view_cnt=gui_ui.size==GUI_SIZE_EXPANDED?2:1;
	active_view=0;
	views[0]=views[1]=NULL;
	scr=act->page;
	lv_obj_set_flex_flow(scr,LV_FLEX_FLOW_COLUMN);
	lv_obj_set_style_pad_hor(scr,gui_dp(wide?32:16),0);
	lv_obj_set_style_pad_ver(scr,gui_dp(8),0);
	lv_obj_set_style_pad_row(scr,gui_dp(8),0);

	// tool bar: on top for wide screens, at the bottom on phones
	lv_obj_t*bar=lv_obj_create(scr);
	lv_obj_remove_style_all(bar);
	lv_obj_set_size(bar,lv_pct(100),gui_dp(48));
	lv_obj_set_flex_flow(bar,LV_FLEX_FLOW_ROW);
	lv_obj_set_flex_align(
		bar,
		wide?LV_FLEX_ALIGN_START:LV_FLEX_ALIGN_SPACE_BETWEEN,
		LV_FLEX_ALIGN_CENTER,LV_FLEX_ALIGN_CENTER
	);
	lv_obj_set_style_pad_column(bar,gui_dp(2),0);
	tool_btn(bar,&btn_prev,LV_SYMBOL_LEFT,true,"prev");
	tool_btn(bar,&btn_next,LV_SYMBOL_RIGHT,true,"next");
	tool_btn(bar,&btn_back,"",true,"back");
	tool_btn(bar,&btn_home,LV_SYMBOL_HOME,true,"home");
	if(wide){
		tool_btn(bar,&btn_refresh,LV_SYMBOL_REFRESH,true,"refresh");
		tool_gap(bar);
	}
	tool_btn(bar,&btn_new,LV_SYMBOL_PLUS,true,"new");
	lv_obj_t*rest=bar;
	if(!wide){
		// the rest still exists for the enable logic, reached through "more"
		tool_btn(bar,&btn_more,"",true,"more");
		rest=lv_obj_create(scr);
		lv_obj_add_flag(rest,LV_OBJ_FLAG_HIDDEN);
	}else btn_more=NULL;
	tool_btn(rest,&btn_edit,LV_SYMBOL_EDIT,false,"edit");
	tool_btn(rest,&btn_copy,LV_SYMBOL_COPY,false,"copy");
	tool_btn(rest,&btn_cut,LV_SYMBOL_CUT,false,"cut");
	tool_btn(rest,&btn_paste,LV_SYMBOL_PASTE,false,"paste");
	tool_btn(rest,&btn_delete,LV_SYMBOL_TRASH,false,"delete");
	if(wide)tool_gap(bar);
	tool_btn(rest,&btn_info,LV_SYMBOL_LIST,false,"info");
	if(!wide){
		tool_btn(rest,&btn_refresh,LV_SYMBOL_REFRESH,true,"refresh");
		lv_obj_t*h[]={btn_refresh,btn_edit,btn_copy,btn_cut,btn_paste,btn_delete,btn_info};
		for(size_t i=0;i<ARRLEN(h);i++)lv_obj_add_flag(h[i],LV_OBJ_FLAG_HIDDEN);
	}

	// current path
	path=lv_label_create(wide?bar:scr);
	lv_obj_set_style_text_font(path,gui_font_small,0);
	lv_obj_set_style_text_color(path,gui_ui_color(GUI_COLOR_TEXT2),0);
	lv_label_set_long_mode(
		path,confd_get_boolean("gui.text_scroll",true)?
		LV_LABEL_LONG_SCROLL_CIRCULAR:
		LV_LABEL_LONG_DOT
	);
	if(wide){
		lv_obj_set_flex_grow(path,1);
		lv_obj_set_style_text_align(path,LV_TEXT_ALIGN_RIGHT,0);
	}else{
		lv_obj_set_size(path,lv_pct(100),LV_SIZE_CONTENT);
		lv_obj_set_style_pad_hor(path,gui_dp(4),0);
	}

	// file panes
	lv_obj_t*panes=lv_obj_create(scr);
	lv_obj_remove_style_all(panes);
	lv_obj_set_width(panes,lv_pct(100));
	lv_obj_set_flex_grow(panes,1);
	lv_obj_set_flex_flow(panes,LV_FLEX_FLOW_ROW);
	lv_obj_set_style_pad_column(panes,gui_dp(32),0);
	for(int i=0;i<view_cnt;i++){
		views[i]=pane_create(panes);
		if(i>0){
			lv_obj_set_style_border_side(views[i],LV_BORDER_SIDE_LEFT,0);
			lv_obj_set_style_border_width(views[i],1,0);
			lv_obj_set_style_border_color(views[i],gui_ui_color(GUI_COLOR_HAIR),0);
			lv_obj_set_style_pad_left(views[i],gui_dp(32),0);
		}
	}
	tabview=views[0];

	// phones: the list first, then the path and the tool bar
	if(!wide){
		lv_obj_move_to_index(panes,0);
		lv_obj_move_to_index(path,1);
	}
	tabview_create();
	return 0;
}

struct gui_register guireg_filemgr={
	.name="file-manager",
	.title="File Manager",
	.show_app=true,
	.ask_exit=do_back,
	.quiet_exit=do_cleanup,
	.get_focus=filemgr_get_focus,
	.lost_focus=filemgr_lost_focus,
	.draw=filemgr_draw,
	.back=true
};
#endif
