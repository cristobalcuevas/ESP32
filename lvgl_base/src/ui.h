#ifndef _UI_H_
#define _UI_H_

typedef struct
{
    imu_data_t imu_values;
    temp_data_t temperature;
} sensor_data_t;

void create_label(void);
void initialize_screen(void);

/**
 * @brief Actualizar UI de pantalla
 * @param[in] sensor_data_t datos de los distintos sensores
 * @retval None
 * **/
void ui_update(sensor_data_t *data);

#endif /* _UI_H_ */