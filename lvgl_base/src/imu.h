#ifndef _IMU_H_
#define _IMU_H_

typedef struct {
       int x;
       int y;
       int z;
} imu_data_t;

void imu_read(imu_data_t *data);

#endif /* _IMU_H_ */