#ifndef _MAIN_H_
#define _MAIN_H_

void lvgl_task(void *pvParameters);
void ui_task(void *pvParameters);
void temp_task(void *pvParameters);
void imu_task(void *pvParameters);

#endif /* _MAIN_H_ */