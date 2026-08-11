#include <string.h>
#include "temperature.h"
#include "imu.h"
#include "ui.h"
#include "lvgl.h"

static lv_obj_t *label;
static lv_obj_t *chart;
lv_chart_series_t *ser1;
lv_chart_series_t *ser2;

void create_label(void)
{
    if (label == NULL)
    {
        label = lv_label_create(lv_scr_act());
        lv_obj_align(label, LV_ALIGN_CENTER, 0, 0);
    }
    lv_label_set_text(label, "Esperando datos...");
    lv_obj_set_style_text_color(label, lv_color_hex(0x000000), LV_PART_MAIN);
}

void create_chart(void)
{
    chart = lv_chart_create(lv_screen_active());
    lv_obj_set_size(chart, 200, 150);
    lv_obj_center(chart);
    lv_chart_set_type(chart, LV_CHART_TYPE_LINE); /*Show lines and points too*/

    /*Add two data series*/
    ser1 = lv_chart_add_series(chart, lv_palette_main(LV_PALETTE_GREEN), LV_CHART_AXIS_PRIMARY_Y);
    ser2 = lv_chart_add_series(chart, lv_palette_main(LV_PALETTE_RED), LV_CHART_AXIS_SECONDARY_Y);
    int32_t *ser2_y_points = lv_chart_get_y_array(chart, ser2);

    uint32_t i;
    for (i = 0; i < 10; i++)
    {
        /*Set the next points on 'ser1'*/
        lv_chart_set_next_value(chart, ser1, lv_rand(10, 50));

        /*Directly set points on 'ser2'*/
        ser2_y_points[i] = lv_rand(50, 90);
    }

    lv_chart_refresh(chart); /*Required after direct set*/
}

void initialize_screen(void)
{
    // Configurar el fondo blanco de la pantalla activa
    lv_obj_set_style_bg_color(lv_scr_act(), lv_color_white(), LV_PART_MAIN);
    //create_label();
    create_chart();
}

void ui_update(sensor_data_t *data)
{
    // char buf[256]; // Asegúrate de que el tamaño del buffer sea suficiente
    // snprintf(buf, sizeof(buf), "Temp: %d °C\n", data->temperature.temp);
    // snprintf(buf + strlen(buf), sizeof(buf) - strlen(buf), "X: %d\n", data->imu_values.x);
    // snprintf(buf + strlen(buf), sizeof(buf) - strlen(buf), "Y: %d\n", data->imu_values.y);
    // snprintf(buf + strlen(buf), sizeof(buf) - strlen(buf), "Z: %d\n", data->imu_values.z);

    lv_chart_set_next_value(chart, ser1, data->imu_values.x);
    lv_chart_set_next_value(chart, ser2, data->imu_values.y);
    lv_chart_refresh(chart);

    //lv_label_set_text(label, buf);
}