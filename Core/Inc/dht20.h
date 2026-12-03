/* dht20.h */
#ifndef DHT20_H
#define DHT20_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    DHT20_STATE_UNINITIALIZED = 0,
    DHT20_STATE_IDLE,
    DHT20_STATE_TRIGGER_MEASURE,
    DHT20_STATE_WAIT_CONVERSION,
    DHT20_STATE_READ_RESULT,
    DHT20_STATE_ERROR
} Dht20State;

typedef enum {
    DHT20_OK = 0,
    DHT20_ERR_BUS,
    DHT20_ERR_TIMEOUT,
    DHT20_ERR_BUSY,
    DHT20_ERR_CHECKSUM,
    DHT20_ERR_NOT_READY
} Dht20Status;

typedef struct {
    int32_t temperature_centi_c;  /* 2345 -> 23.45 C; cho phép âm */
    uint16_t humidity_centi_pct; /* 5678 -> 56.78 %RH */
    uint32_t sample_tick;         /* SCH_Get_Ticks() tại lần đọc thành công */
    bool valid;
} Dht20Sample;

typedef struct {
    Dht20State state;
    Dht20Status last_error;
    Dht20Sample last_good;
    uint32_t deadline_tick;
    uint8_t rx_buffer[7];        /* kích thước minh họa, verify datasheet */
    uint8_t retries;
} Dht20Context;

bool dht20_init(void);                   /* init driver theo datasheet */
void dht20_task(void);                   /* scheduler-driven, nonblocking FSM */
bool dht20_get_latest(Dht20Sample *out);/* snapshot last successful sample */
Dht20Status dht20_get_status(void);
Dht20Status dht20_decode_frame(const uint8_t frame[7], Dht20Sample *out);

#endif
