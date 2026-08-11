#ifndef _TEMPERATURE_H_
#define _TEMPERATURE_H_



typedef struct {
       int temp;
} temp_data_t;

void temp_init(void);
void temp_read(temp_data_t *data);

#endif /* _TEMPERATURE_H_ */