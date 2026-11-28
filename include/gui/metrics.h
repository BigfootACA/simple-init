/*
 *
 * Copyright (C) 2021 BigfootACA <bigfoot@classfun.cn>
 *
 * SPDX-License-Identifier: LGPL-3.0-or-later
 *
 */

#ifndef _GUI_METRICS_H
#define _GUI_METRICS_H
#include"gui.h"

// window size class, decided by usable width in dp
enum gui_size_class{
	GUI_SIZE_COMPACT=0,  // width < 600dp
	GUI_SIZE_MEDIUM,     // 600dp to 839dp
	GUI_SIZE_EXPANDED,   // 840dp and wider
};

// minimal palette, follows gui_dark
enum gui_ui_color{
	GUI_COLOR_BG,        // page background
	GUI_COLOR_TEXT,      // primary text
	GUI_COLOR_TEXT2,     // secondary text and inactive glyphs
	GUI_COLOR_HAIR,      // hairline separators
	GUI_COLOR_FILL,      // icon tiles and selected rows
	GUI_COLOR_DANGER,    // destructive actions
	GUI_COLOR_ACCENT,    // primary button background
	GUI_COLOR_ON_ACCENT, // primary button text
	GUI_COLOR_SURFACE,   // sheets and dialogs
};

// src/gui/metrics.c: palette color by name ("text", "text2", "hair", ...)
extern bool gui_ui_color_by_name(const char*name,lv_color_t*color);

struct gui_metrics{
	int dp100;                              // pixels per 100dp
	lv_coord_t wdp,hdp;                     // screen size in dp
	enum gui_size_class size;               // size class of the screen width
	bool landscape;                         // width > height
	bool short_height;                      // landscape and height < 480dp
	bool tiny;                              // width < 360dp
	bool rail;                              // navigation keys on a side rail
	lv_coord_t cut_x,cut_y,cut_r;           // display cutout circle in pixels (cut_r=0: none)
	lv_coord_t safe_l,safe_t,safe_r,safe_b; // safe area insets in pixels
};

extern struct gui_metrics gui_ui;

// src/gui/metrics.c: compute metrics from gui_w, gui_h, gui_dpi and config
extern void gui_metrics_init(void);

// src/gui/metrics.c: estimate dpi of a phone shaped panel, or return dpi unchanged
extern int gui_metrics_guess_dpi(int dpi);

// src/gui/metrics.c: convert dp to pixels
extern lv_coord_t gui_dp(lv_coord_t dp);

// src/gui/metrics.c: get a color of the minimal palette
extern lv_color_t gui_ui_color(enum gui_ui_color c);

// src/gui/metrics.c: get the symbol font in a pixel size (cached)
extern const lv_font_t*gui_symbol_font(int px);

// src/gui/metrics.c: status bar height including the cutout
extern lv_coord_t gui_ui_status_height(void);

// src/gui/metrics.c: left padding of status bar text, clear of the cutout
extern lv_coord_t gui_ui_status_left(void);
#endif
