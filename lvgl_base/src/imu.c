#include <imu.h>
#include "esp_random.h"

void imu_read(imu_data_t *data)
{
    data->x = 5 + (esp_random() % (int)((50 - 5) * 100)) / 100.0;
    data->y = 5 + (esp_random() % (int)((50 - 5) * 100)) / 100.0;
    data->z = 5 + (esp_random() % (int)((50 - 5) * 100)) / 100.0;
}