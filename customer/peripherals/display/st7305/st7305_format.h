#ifndef ST7305_FORMAT_H
#define ST7305_FORMAT_H

#include <stdint.h>

#define ST7305_WIDTH            200u
#define ST7305_HEIGHT           200u
#define ST7305_PAGES            (ST7305_HEIGHT / 8u)
#define ST7305_FB_SIZE          (ST7305_WIDTH * ST7305_PAGES)
#define ST7305_TX_ROWS          (ST7305_WIDTH / 2u)
#define ST7305_TX_ROW_SIZE      51u
#define ST7305_TX_SIZE          (ST7305_TX_ROWS * ST7305_TX_ROW_SIZE)

void st7305_pack_frame(const uint8_t *framebuffer, uint8_t *tx_buffer);

#endif
