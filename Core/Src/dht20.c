#include "dht20.h"
#include "app_config.h"
#include "platform.h"
#include "scheduler.h"
#include <string.h>
static Dht20Context sensor;
static uint32_t last_trigger;
static uint32_t state_tick;
/* Aosong DHT20 V1.3 (2024.09), status + RH20 + T20 + CRC8. */
Dht20Status dht20_decode_frame(const uint8_t frame[7], Dht20Sample *out)
{
    if (!frame || !out) return DHT20_ERR_NOT_READY;
    uint8_t crc = 0xFFU;
    for (unsigned n = 0; n < 6; ++n) {
        crc ^= frame[n];
        for (unsigned bit = 0; bit < 8; ++bit)
            crc = (uint8_t)((crc << 1) ^ ((crc & 0x80U) ? 0x31U : 0U));
    }
    if (crc != frame[6]) return DHT20_ERR_CHECKSUM;
    if (frame[0] & 0x80U) return DHT20_ERR_BUSY;
    if ((frame[0] & 0x18U) != 0x18U) return DHT20_ERR_NOT_READY;
    uint32_t rh = ((uint32_t)frame[1] << 12) | ((uint32_t)frame[2] << 4) | (frame[3] >> 4);
    uint32_t t = ((uint32_t)(frame[3] & 15U) << 16) | ((uint32_t)frame[4] << 8) | frame[5];
    out->humidity_centi_pct = (uint16_t)(((uint64_t)rh * 10000U + (1U << 19)) >> 20);
    out->temperature_centi_c = (int32_t)(((uint64_t)t * 20000U + (1U << 19)) >> 20) - 5000;
    out->sample_tick = SCH_Get_Ticks();
    out->valid = true;
    return DHT20_OK;
}
bool dht20_init(void)
{
    memset(&sensor, 0, sizeof sensor);
    sensor.last_error = DHT20_ERR_NOT_READY;
    state_tick = SCH_Get_Ticks();
    last_trigger = state_tick - SENSOR_SAMPLE_TICKS;
    return true; /* driver initialized; sensor presence is checked asynchronously */
}
static void fail(Dht20Status error, uint32_t now)
{
    sensor.last_error = error;
    sensor.state = DHT20_STATE_ERROR;
    state_tick = now;
}
void dht20_task(void)
{
    uint32_t now = SCH_Get_Ticks();
    switch (sensor.state) {
    case DHT20_STATE_UNINITIALIZED:
        if ((uint32_t)(now - state_tick) >= 10U) sensor.state = DHT20_STATE_IDLE;
        break;
    case DHT20_STATE_IDLE:
        if ((uint32_t)(now - last_trigger) >= SENSOR_SAMPLE_TICKS) sensor.state = DHT20_STATE_TRIGGER_MEASURE;
        break;
    case DHT20_STATE_TRIGGER_MEASURE: {
        static const uint8_t command[] = {0xACU, 0x33U, 0x00U};
        last_trigger = now;
        if (!platform_i2c_tx(DHT20_ADDRESS_7BIT, command, sizeof command)) { fail(DHT20_ERR_BUS, now); break; }
        sensor.state = DHT20_STATE_WAIT_CONVERSION;
        state_tick = now;
        break;
    }
    case DHT20_STATE_WAIT_CONVERSION:
        /* Nine ticks guarantees >=80ms even if trigger straddles a tick. */
        if ((uint32_t)(now - state_tick) >= 9U) sensor.state = DHT20_STATE_READ_RESULT;
        break;
    case DHT20_STATE_READ_RESULT: {
        if (!platform_i2c_rx(DHT20_ADDRESS_7BIT, sensor.rx_buffer, sizeof sensor.rx_buffer)) { fail(DHT20_ERR_BUS, now); break; }
        Dht20Sample sample;
        Dht20Status status = dht20_decode_frame(sensor.rx_buffer, &sample);
        if (status == DHT20_ERR_BUSY && (uint32_t)(now - state_tick) < 20U) break;
        if (status != DHT20_OK) { fail(status == DHT20_ERR_BUSY ? DHT20_ERR_TIMEOUT : status, now); break; }
        sensor.last_good = sample;
        sensor.last_error = DHT20_OK;
        sensor.state = DHT20_STATE_IDLE;
        break;
    }
    case DHT20_STATE_ERROR:
        if ((uint32_t)(now - state_tick) >= SENSOR_SAMPLE_TICKS) sensor.state = DHT20_STATE_IDLE;
        break;
    default: fail(DHT20_ERR_NOT_READY, now); break;
    }
}
bool dht20_get_latest(Dht20Sample *out)
{
    if (!out) return false;
    *out = sensor.last_good;
    return out->valid;
}
Dht20Status dht20_get_status(void) { return sensor.last_error; }
