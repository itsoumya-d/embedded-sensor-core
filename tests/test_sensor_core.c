#include "sensor_core.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_ring_init_empty(void) {
    sensor_ring_t ring;
    sensor_ring_init(&ring);
    assert(sensor_ring_count(&ring) == 0);
}

static void test_ring_push_pop(void) {
    sensor_ring_t ring;
    sensor_ring_init(&ring);
    sensor_sample_t a = { 10, 1 };
    sensor_sample_t out;
    assert(sensor_ring_push(&ring, a) == 0);
    assert(sensor_ring_count(&ring) == 1);
    assert(sensor_ring_pop(&ring, &out) == 0);
    assert(out.raw == 10 && out.timestamp_ms == 1);
    assert(sensor_ring_count(&ring) == 0);
}

static void test_ring_fifo_order(void) {
    sensor_ring_t ring;
    sensor_ring_init(&ring);
    for (int i = 0; i < 5; i++) {
        sensor_sample_t s = { i, (uint32_t)i };
        sensor_ring_push(&ring, s);
    }
    sensor_sample_t out;
    for (int i = 0; i < 5; i++) {
        assert(sensor_ring_pop(&ring, &out) == 0);
        assert(out.raw == i);
    }
}

static void test_ring_wraps_and_overwrites(void) {
    sensor_ring_t ring;
    sensor_ring_init(&ring);
    for (int i = 0; i < SENSOR_RING_CAPACITY + 4; i++) {
        sensor_sample_t s = { i, (uint32_t)i };
        sensor_ring_push(&ring, s);
    }
    assert(sensor_ring_count(&ring) == SENSOR_RING_CAPACITY);
    sensor_sample_t out;
    assert(sensor_ring_pop(&ring, &out) == 0);
    assert(out.raw == 4);
}

static void test_ring_pop_empty(void) {
    sensor_ring_t ring;
    sensor_ring_init(&ring);
    sensor_sample_t out;
    assert(sensor_ring_pop(&ring, &out) == -1);
}

static void test_calibration(void) {
    sensor_calibration_t cal = { 10, 65536 };
    assert(sensor_calibrate(90, cal) == 100);
    cal.scale_q16 = 32768;
    assert(sensor_calibrate(90, cal) == 50);
}

static void test_average(void) {
    sensor_sample_t samples[3] = { { 10, 0 }, { 20, 1 }, { 30, 2 } };
    assert(sensor_average(samples, 3) == 20);
}

static void test_average_empty(void) {
    assert(sensor_average(NULL, 0) == 0);
}

static void test_min_max(void) {
    sensor_sample_t samples[4] = { { 5, 0 }, { -2, 1 }, { 9, 2 }, { 1, 3 } };
    int32_t min = 0, max = 0;
    assert(sensor_min_max(samples, 4, &min, &max) == 0);
    assert(min == -2 && max == 9);
}

static void test_crc_known_vector(void) {
    const uint8_t data[] = { '1', '2', '3', '4', '5', '6', '7', '8', '9' };
    assert(sensor_crc16(data, sizeof(data)) == 0x29B1u);
}

static void test_packet_roundtrip(void) {
    sensor_packet_t packet = { 7, 3, { 0x01, 0x02, 0x03 } };
    uint8_t buffer[64];
    size_t size = sensor_packet_encode(&packet, buffer, sizeof(buffer));
    assert(size == SENSOR_HEADER_SIZE + 3 + SENSOR_CRC_SIZE);
    sensor_packet_t decoded;
    assert(sensor_packet_decode(buffer, size, &decoded) == 0);
    assert(decoded.type == 7 && decoded.length == 3);
    assert(memcmp(decoded.payload, packet.payload, 3) == 0);
}

static void test_packet_bad_crc(void) {
    sensor_packet_t packet = { 1, 2, { 1, 2 } };
    uint8_t buffer[64];
    size_t size = sensor_packet_encode(&packet, buffer, sizeof(buffer));
    buffer[size - 1] ^= 0xFFu;
    sensor_packet_t decoded;
    assert(sensor_packet_decode(buffer, size, &decoded) == -1);
}

static void test_packet_bad_magic(void) {
    sensor_packet_t packet = { 1, 1, { 1 } };
    uint8_t buffer[64];
    size_t size = sensor_packet_encode(&packet, buffer, sizeof(buffer));
    buffer[0] = 0x00;
    sensor_packet_t decoded;
    assert(sensor_packet_decode(buffer, size, &decoded) == -1);
}

static void test_packet_capacity(void) {
    sensor_packet_t packet = { 1, 3, { 1, 2, 3 } };
    uint8_t buffer[4];
    assert(sensor_packet_encode(&packet, buffer, sizeof(buffer)) == 0);
}

static void test_power_transitions(void) {
    sensor_power_t power;
    sensor_power_init(&power);
    assert(sensor_power_transition(&power, SENSOR_STATE_ACTIVE) == -1);
    assert(sensor_power_transition(&power, SENSOR_STATE_IDLE) == 0);
    assert(sensor_power_transition(&power, SENSOR_STATE_ACTIVE) == 0);
    assert(sensor_power_transition(&power, SENSOR_STATE_SLEEP) == 0);
    assert(sensor_power_transition(&power, SENSOR_STATE_IDLE) == 0);
}

static void test_power_same_state(void) {
    sensor_power_t power;
    sensor_power_init(&power);
    assert(sensor_power_transition(&power, SENSOR_STATE_INIT) == 0);
}

int main(void) {
    test_ring_init_empty();
    test_ring_push_pop();
    test_ring_fifo_order();
    test_ring_wraps_and_overwrites();
    test_ring_pop_empty();
    test_calibration();
    test_average();
    test_average_empty();
    test_min_max();
    test_crc_known_vector();
    test_packet_roundtrip();
    test_packet_bad_crc();
    test_packet_bad_magic();
    test_packet_capacity();
    test_power_transitions();
    test_power_same_state();
    puts("16 tests passed");
    return 0;
}
