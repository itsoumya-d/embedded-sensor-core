#include "sensor_core.h"

#include <string.h>

#define SENSOR_MAGIC 0xA5u
#define SENSOR_VERSION 1u

void sensor_ring_init(sensor_ring_t *ring) {
    if (ring == NULL) return;
    memset(ring, 0, sizeof(*ring));
}

int sensor_ring_push(sensor_ring_t *ring, sensor_sample_t sample) {
    if (ring == NULL) return -1;
    ring->samples[ring->head] = sample;
    ring->head = (ring->head + 1u) % SENSOR_RING_CAPACITY;
    if (ring->count < SENSOR_RING_CAPACITY) ring->count++;
    return 0;
}

int sensor_ring_pop(sensor_ring_t *ring, sensor_sample_t *out) {
    if (ring == NULL || out == NULL || ring->count == 0) return -1;
    size_t oldest = (ring->head + SENSOR_RING_CAPACITY - ring->count) % SENSOR_RING_CAPACITY;
    *out = ring->samples[oldest];
    ring->count--;
    return 0;
}

size_t sensor_ring_count(const sensor_ring_t *ring) {
    return ring == NULL ? 0 : ring->count;
}

int32_t sensor_calibrate(int32_t raw, sensor_calibration_t calibration) {
    int64_t scaled = ((int64_t)(raw + calibration.offset) * calibration.scale_q16) / 65536;
    if (scaled > INT32_MAX) return INT32_MAX;
    if (scaled < INT32_MIN) return INT32_MIN;
    return (int32_t)scaled;
}

int32_t sensor_average(const sensor_sample_t *samples, size_t count) {
    if (samples == NULL || count == 0) return 0;
    int64_t sum = 0;
    for (size_t i = 0; i < count; i++) sum += samples[i].raw;
    return (int32_t)(sum / (int64_t)count);
}

int sensor_min_max(const sensor_sample_t *samples, size_t count, int32_t *min_out, int32_t *max_out) {
    if (samples == NULL || count == 0 || min_out == NULL || max_out == NULL) return -1;
    int32_t min = samples[0].raw;
    int32_t max = samples[0].raw;
    for (size_t i = 1; i < count; i++) {
        if (samples[i].raw < min) min = samples[i].raw;
        if (samples[i].raw > max) max = samples[i].raw;
    }
    *min_out = min;
    *max_out = max;
    return 0;
}

uint16_t sensor_crc16(const uint8_t *data, size_t length) {
    uint16_t crc = 0xFFFFu;
    if (data == NULL) return crc;
    for (size_t i = 0; i < length; i++) {
        crc ^= (uint16_t)data[i] << 8;
        for (int bit = 0; bit < 8; bit++) {
            crc = (crc & 0x8000u) ? (uint16_t)((crc << 1) ^ 0x1021u) : (uint16_t)(crc << 1);
        }
    }
    return crc;
}

size_t sensor_packet_encode(const sensor_packet_t *packet, uint8_t *out, size_t capacity) {
    if (packet == NULL || out == NULL) return 0;
    if (packet->length > SENSOR_PACKET_MAX_PAYLOAD) return 0;
    size_t total = SENSOR_HEADER_SIZE + packet->length + SENSOR_CRC_SIZE;
    if (capacity < total) return 0;
    out[0] = SENSOR_MAGIC;
    out[1] = SENSOR_VERSION;
    out[2] = packet->type;
    out[3] = packet->length;
    memcpy(out + SENSOR_HEADER_SIZE, packet->payload, packet->length);
    uint16_t crc = sensor_crc16(out, SENSOR_HEADER_SIZE + packet->length);
    out[SENSOR_HEADER_SIZE + packet->length] = (uint8_t)(crc >> 8);
    out[SENSOR_HEADER_SIZE + packet->length + 1] = (uint8_t)(crc & 0xFFu);
    return total;
}

int sensor_packet_decode(const uint8_t *data, size_t length, sensor_packet_t *out) {
    if (data == NULL || out == NULL) return -1;
    if (length < SENSOR_HEADER_SIZE + SENSOR_CRC_SIZE) return -1;
    if (data[0] != SENSOR_MAGIC || data[1] != SENSOR_VERSION) return -1;
    uint8_t payload_length = data[3];
    if (payload_length > SENSOR_PACKET_MAX_PAYLOAD) return -1;
    if (length != SENSOR_HEADER_SIZE + payload_length + SENSOR_CRC_SIZE) return -1;
    uint16_t expected = (uint16_t)((data[SENSOR_HEADER_SIZE + payload_length] << 8) | data[SENSOR_HEADER_SIZE + payload_length + 1]);
    if (sensor_crc16(data, SENSOR_HEADER_SIZE + payload_length) != expected) return -1;
    out->type = data[2];
    out->length = payload_length;
    memcpy(out->payload, data + SENSOR_HEADER_SIZE, payload_length);
    return 0;
}

void sensor_power_init(sensor_power_t *power) {
    if (power != NULL) power->state = SENSOR_STATE_INIT;
}

int sensor_power_transition(sensor_power_t *power, sensor_state_t next) {
    if (power == NULL) return -1;
    sensor_state_t current = power->state;
    if (current == next) return 0;
    int allowed = 0;
    switch (current) {
        case SENSOR_STATE_INIT: allowed = (next == SENSOR_STATE_IDLE); break;
        case SENSOR_STATE_IDLE: allowed = (next == SENSOR_STATE_ACTIVE || next == SENSOR_STATE_SLEEP); break;
        case SENSOR_STATE_ACTIVE: allowed = (next == SENSOR_STATE_IDLE || next == SENSOR_STATE_SLEEP); break;
        case SENSOR_STATE_SLEEP: allowed = (next == SENSOR_STATE_IDLE); break;
        default: allowed = 0; break;
    }
    if (!allowed) return -1;
    power->state = next;
    return 0;
}
