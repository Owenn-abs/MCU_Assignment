/* lcd.h */
#ifndef LCD_H
#define LCD_H

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    LCD_STATUS_OK = 0,
    LCD_STATUS_BUSY,
    LCD_STATUS_INVALID_ARG,
    LCD_STATUS_I2C_ERROR,
    LCD_STATUS_NOT_READY
} LcdStatus;

typedef struct {
    uint8_t address_7bit;      /* từ scan */
    uint8_t rows;              /* từ hardware */
    uint8_t cols;              /* từ hardware */
    bool initialized;
    bool busy;
    LcdStatus last_status;
} LcdContext;

LcdStatus lcd_init(uint8_t addr7, uint8_t rows, uint8_t cols);
LcdStatus lcd_clear(void);
LcdStatus lcd_set_cursor(uint8_t row, uint8_t col);
LcdStatus lcd_write(const char *text);
LcdStatus lcd_write_at(uint8_t row, uint8_t col, const char *text);
LcdStatus lcd_get_status(void);
void lcd_task(void); /* Every 10 ms; at most one I2C transaction per call. */
const char *lcd_preview_line(unsigned row); /* Desired text for debugger/tests. */

#endif
