/*
 * Derived from Kevincoooool/esp_lcd_st7305 (Apache-2.0).
 * Modified for the SF32LB52 port: fixed-size input/output and no over-read.
 */

#include "st7305_format.h"

static uint8_t st7305_interleave_nibble(uint8_t even, uint8_t odd, uint8_t shift)
{
    even >>= shift;
    odd >>= shift;

    return ((even & 0x01u) << 7) |
           ((odd  & 0x01u) << 6) |
           ((even & 0x02u) << 4) |
           ((odd  & 0x02u) << 3) |
           ((even & 0x04u) << 1) |
           (odd  & 0x04u) |
           ((even & 0x08u) >> 2) |
           ((odd  & 0x08u) >> 3);
}

void st7305_pack_frame(const uint8_t *framebuffer, uint8_t *tx_buffer)
{
    uint32_t column_pair;
    uint32_t page;

    if ((framebuffer == 0) || (tx_buffer == 0))
    {
        return;
    }

    for (column_pair = 0; column_pair < ST7305_TX_ROWS; column_pair++)
    {
        const uint8_t *even = framebuffer + (column_pair * 2u) * ST7305_PAGES;
        const uint8_t *odd = even + ST7305_PAGES;
        uint8_t *row = tx_buffer + column_pair * ST7305_TX_ROW_SIZE;

        for (page = 0; page < ST7305_PAGES; page++)
        {
            row[page * 2u] = st7305_interleave_nibble(even[page], odd[page], 0u);
            row[page * 2u + 1u] = st7305_interleave_nibble(even[page], odd[page], 4u);
        }

        row[50] = 0u;
    }
}
