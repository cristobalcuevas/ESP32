#ifndef _MAIN_H_
#define _MAIN_H_

static void flush_callback(lv_display_t *disp, const lv_area_t *area, uint8_t *color_map);
static bool on_color_trans_done(esp_lcd_panel_io_handle_t panel_io, esp_lcd_panel_io_event_data_t *edata, void *user_ctx);
void configure_gpio(void);
void lvgl_setup(void);
static void lvgl_tick_callback(void* arg);
void create_display_timers(void);

#endif /* _MAIN_H_ */