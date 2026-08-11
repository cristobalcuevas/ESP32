#ifndef _LVGL_CONF_H_
#define _LVGL_CONF_H_

#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_panel_ops.h"

void flush_callback(lv_display_t *disp, const lv_area_t *area, uint8_t *color_map);
bool on_color_trans_done(esp_lcd_panel_io_handle_t panel_io, esp_lcd_panel_io_event_data_t *edata, void *user_ctx);
void configure_gpio(void);
void lvgl_setup(void);
void lvgl_tick_callback(void *arg);
void create_display_timers(void);


#endif /* _LVGL_CONF_H_ */