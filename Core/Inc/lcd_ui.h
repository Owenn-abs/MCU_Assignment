/* lcd_ui.h */
#ifndef LCD_UI_H
#define LCD_UI_H

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    LCD_PAGE_AUTO = 0,
    LCD_PAGE_MANUAL,
    LCD_PAGE_TUNING,
    LCD_PAGE_ENVIRONMENT,
    LCD_PAGE_ERROR
} LcdPage;

typedef struct {
    LcdPage page;
    bool dirty;
    uint32_t last_refresh_tick;
    uint8_t selected_field;
} LcdUiState;

void lcd_ui_init(void);
void lcd_ui_set_page(LcdPage page);
void lcd_ui_mark_dirty(void);
void lcd_ui_set_selected_field(uint8_t field);
void lcd_ui_task(void);          /* 100–200 ms ví dụ, hoặc dirty-driven */

#endif
