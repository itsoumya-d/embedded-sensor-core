#ifndef SENSOR_CORE_H
#define SENSOR_CORE_H

#include <stddef.h>
#include <stdint.h>

#define SENSOR_RING_CAPACITY 16
#define SENSOR_PACKET_MAX_PAYLOAD 32
#define SENSOR_HEADER_SIZE 4u
#define SENSOR_CRC_SIZE 2u

typedef struct {
    int32_t raw;
    uint32_t timestamp_ms;
} sensor_sample_t;

typedef struct {
    sensor_sample_t samples[SENSOR_RING_CAPACITY];
    size_t head;
    size_t count;
} sensor_ring_t;

typedef struct {
    int32_t offset;
    int32_t scale_q16;
} sensor_calibration_t;

typedef enum {
    SENSOR_STATE_INIT = 0,
    SENSOR_STATE_IDLE,
    SENSOR_STATE_ACTIVE,
    SENSOR_STATE_SLEEP
} sensor_state_t;

typedef struct {
    sensor_state_t state;
} sensor_power_t;

typedef struct {
    uint8_t type;
    uint8_t length;
    uint8_t payload[SENSOR_PACKET_MAX_PAYLOAD];
} sensor_packet_t;

void sensor_ring_init(sensor_ring_t *ring);
int sensor_ring_push(sensor_ring_t *ring, sensor_sample_t sample);
int sensor_ring_pop(sensor_ring_t *ring, sensor_sample_t *out);
size_t sensor_ring_count(const sensor_ring_t *ring);

int32_t sensor_calibrate(int32_t raw, sensor_calibration_t calibration);
int32_t sensor_average(const sensor_sample_t *samples, size_t count);
int sensor_min_max(const sensor_sample_t *samples, size_t count, int32_t *min_out, int32_t *max_out);

uint16_t sensor_crc16(const uint8_t *data, size_t length);
size_t sensor_packet_encode(const sensor_packet_t *packet, uint8_t *out, size_t capacity);
int sensor_packet_decode(const uint8_t *data, size_t length, sensor_packet_t *out);

void sensor_power_init(sensor_power_t *power);
int sensor_power_transition(sensor_power_t *power, sensor_state_t next);

#endif
