#include "lcd.h"
#include "app_config.h"
#include "platform.h"
#include "scheduler.h"
#include <string.h>

static char preview[UI_PREVIEW_ROWS][UI_PREVIEW_COLS + 1U];
static char displayed[UI_PREVIEW_ROWS][UI_PREVIEW_COLS];
static uint8_t address, row_cursor, col_cursor, init_step, scan_position;
static bool configured, initialized;
static LcdStatus status = LCD_STATUS_NOT_READY;
static uint32_t last_action_tick, wait_ticks, last_probe_tick;

/* E low -> high -> low with stable data. At 100 kHz, expander byte
 * intervals provide HD44780 setup/hold time. RW always stays low. */
static void encode_nibble(uint8_t nibble, uint8_t rs, uint8_t *bytes)
{
    uint8_t value = (uint8_t)((nibble << 4) | rs | LCD_BACKLIGHT_MASK);
    bytes[0] = value;
    bytes[1] = value | LCD_ENABLE_MASK;
    bytes[2] = value;
}
static void encode_byte(uint8_t value, uint8_t rs, uint8_t *bytes)
{
    encode_nibble(value >> 4, rs, bytes);
    encode_nibble(value & 0x0fU, rs, bytes + 3);
}
static void retry_after_error(uint32_t now)
{
    initialized = false;
    init_step = 0;
    memset(displayed, 0, sizeof displayed);
    last_action_tick = now;
    wait_ticks = LCD_RETRY_TICKS;
    status = LCD_STATUS_I2C_ERROR;
}
LcdStatus lcd_init(uint8_t addr7, uint8_t rows, uint8_t cols)
{
    if (!addr7 || addr7 >= 128U || rows != UI_PREVIEW_ROWS || cols != UI_PREVIEW_COLS)
        return LCD_STATUS_INVALID_ARG;
    address = addr7;
    configured = true;
    initialized = false;
    init_step = scan_position = 0;
    memset(displayed, 0, sizeof displayed);
    last_action_tick = last_probe_tick = SCH_Get_Ticks();
    wait_ticks = LCD_POWER_ON_TICKS;
    status = LCD_STATUS_BUSY;
    return lcd_clear();
}
LcdStatus lcd_clear(void)
{
    for (unsigned r = 0; r < UI_PREVIEW_ROWS; ++r) {
        memset(preview[r], ' ', UI_PREVIEW_COLS);
        preview[r][UI_PREVIEW_COLS] = '\0';
    }
    row_cursor = col_cursor = 0;
    if (status == LCD_STATUS_OK) status = LCD_STATUS_BUSY;
    return status;
}
LcdStatus lcd_set_cursor(uint8_t row, uint8_t col)
{
    if (row >= UI_PREVIEW_ROWS || col >= UI_PREVIEW_COLS) return LCD_STATUS_INVALID_ARG;
    row_cursor = row;
    col_cursor = col;
    return status;
}
LcdStatus lcd_write(const char *text)
{
    if (!text) return LCD_STATUS_INVALID_ARG;
    while (*text && col_cursor < UI_PREVIEW_COLS) {
        char value = *text++;
        if (preview[row_cursor][col_cursor] != value && status == LCD_STATUS_OK)
            status = LCD_STATUS_BUSY;
        preview[row_cursor][col_cursor++] = value;
    }
    return status;
}
LcdStatus lcd_write_at(uint8_t row, uint8_t col, const char *text)
{
    if (!text || lcd_set_cursor(row, col) == LCD_STATUS_INVALID_ARG) return LCD_STATUS_INVALID_ARG;
    return lcd_write(text);
}
void lcd_task(void)
{
    uint32_t now = SCH_Get_Ticks();
    if (!configured || (uint32_t)(now - last_action_tick) < wait_ticks) return;
    if (!initialized) {
        /* Force E/RW low, synchronize any previous nibble phase, then 4-bit
         * mode. A full tick separates steps, including clear execution. */
        static const uint8_t sequence[] = {0, 3, 3, 3, 2, 0x28, 0x08, 0x01, 0x06, 0x0c};
        uint8_t bytes[6];
        uint16_t length;
        if (init_step == 0U) {
            bytes[0] = LCD_BACKLIGHT_MASK;
            length = 1U;
        } else if (init_step < 5U) {
            encode_nibble(sequence[init_step], 0U, bytes);
            length = 3U;
        } else {
            encode_byte(sequence[init_step], 0U, bytes);
            length = 6U;
        }
        if (!platform_i2c_tx(address, bytes, length)) {
            retry_after_error(now);
            return;
        }
        last_action_tick = now;
        wait_ticks = 1U;
        status = LCD_STATUS_BUSY;
        if (++init_step == sizeof sequence) {
            initialized = true;
            last_probe_tick = now;
        }
        return;
    }
    /* Round-robin avoids starving row 2 when row 1 changes frequently.
     * Commit only after the complete address/data transaction succeeds. */
    for (unsigned checked = 0; checked < UI_PREVIEW_ROWS * UI_PREVIEW_COLS; ++checked) {
        unsigned row = scan_position / UI_PREVIEW_COLS;
        unsigned col = scan_position % UI_PREVIEW_COLS;
        scan_position = (uint8_t)((scan_position + 1U) % (UI_PREVIEW_ROWS * UI_PREVIEW_COLS));
        if (preview[row][col] == displayed[row][col]) continue;
        uint8_t bytes[12];
        char value = preview[row][col];
        encode_byte((uint8_t)(0x80U | (row ? 0x40U : 0U) | col), 0U, bytes);
        encode_byte((uint8_t)value, LCD_RS_MASK, bytes + 6);
        if (!platform_i2c_tx(address, bytes, sizeof bytes)) {
            retry_after_error(now);
            return;
        }
        displayed[row][col] = value;
        status = LCD_STATUS_BUSY;
        last_action_tick = now;
        return;
    }
    status = LCD_STATUS_OK;
    if ((uint32_t)(now - last_probe_tick) >= LCD_PROBE_TICKS) {
        last_probe_tick = now;
        if (!platform_i2c_probe(address)) retry_after_error(now);
    }
}
LcdStatus lcd_get_status(void) { return status; }
const char *lcd_preview_line(unsigned row) { return row < UI_PREVIEW_ROWS ? preview[row] : ""; }
