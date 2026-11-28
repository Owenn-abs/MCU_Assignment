#ifndef PLATFORM_H
#define PLATFORM_H
#include <stdbool.h>
#include <stdint.h>
/* Hardware boundary. Foreground only except critical-section functions. */
uint32_t platform_irq_save(void);
void platform_irq_restore(uint32_t state);
bool platform_button_raw(unsigned id);
void platform_traffic_enable(uint8_t code1, uint8_t code2);
void platform_traffic_write(uint8_t code1, uint8_t code2);
void platform_traffic_disable(void);
/* (A << 1) | B read back from the pins of road 0/1. Built only with
 * APP_LCD_PIN_DEBUG=1. */
uint8_t platform_traffic_read(unsigned road);
void platform_light_test(unsigned road, uint8_t code);
void platform_led_toggle(unsigned led);
void platform_led_write(unsigned led, bool on);
bool platform_i2c_tx(uint8_t addr7, const uint8_t *data, uint16_t length);
bool platform_i2c_rx(uint8_t addr7, uint8_t *data, uint16_t length);
bool platform_i2c_probe(uint8_t addr7);
#endif
