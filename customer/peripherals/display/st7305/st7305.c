/*
 * Derived from Kevincoooool/esp_lcd_st7305 (Apache-2.0).
 * Modified for SiFli SF32LB52 LCDC using the SiFli LCD driver format.
 */

#include <rtthread.h>
#include "string.h"
#include "board.h"
#include "drv_io.h"
#include "drv_lcd.h"
#include "log.h"
#include "mem_section.h"
#include "st7305_format.h"

#define THE_LCD_ID                  0x7305
#define THE_LCD_PIXEL_WIDTH         200
#define THE_LCD_PIXEL_HEIGHT        200
#define ST7305_SPI_FREQ             20000000
#define ST7305_RAW_WIDTH            255
#define ST7305_RAW_HEIGHT           20

#define REG_SLEEP_OUT               0x11
#define REG_DISPLAY_INVERSION_OFF   0x20
#define REG_DISPLAY_INVERSION_ON    0x21
#define REG_DISPLAY_OFF             0x28
#define REG_DISPLAY_ON              0x29
#define REG_CASET                   0x2A
#define REG_RASET                   0x2B
#define REG_WRITE_RAM               0x2C
#define REG_IDLE_MODE_OFF           0x38
#define REG_IDLE_MODE_ON            0x39

static const LCDC_InitTypeDef lcdc_int_cfg_spi =
{
    .lcd_itf = LCDC_INTF_SPI_DCX_1DATA,
    .freq = ST7305_SPI_FREQ,
    .color_mode = LCDC_PIXEL_FORMAT_RGB565,

    .cfg = {
        .spi = {
            .dummy_clock = 0,
            .syn_mode = HAL_LCDC_SYNC_DISABLE,
            .cs_polarity = 0,
            .clk_polarity = 0,
            .clk_phase = 0,
            .vsyn_polarity = 0,
            .vsyn_delay_us = 0,
            .hsyn_num = 0,
        },
    },
};

#define MAX_CMD_LEN 16
#define GP_COMMAD_PA(...)   {__VA_ARGS__}

static const uint8_t lcd_init_cmds1[][MAX_CMD_LEN] =
{
    GP_COMMAD_PA(3, 0xD6, 0x17, 0x02),
    GP_COMMAD_PA(2, 0xD1, 0x01),
    GP_COMMAD_PA(3, 0xC0, 0x12, 0x0A),
    GP_COMMAD_PA(5, 0xC1, 0x73, 0x3E, 0x3C, 0x3C),
    GP_COMMAD_PA(5, 0xC2, 0x00, 0x21, 0x23, 0x23),
    GP_COMMAD_PA(5, 0xC4, 0x32, 0x5C, 0x5A, 0x5A),
    GP_COMMAD_PA(5, 0xC5, 0x32, 0x35, 0x37, 0x37),
    GP_COMMAD_PA(3, 0xD8, 0x80, 0xE9),
    GP_COMMAD_PA(2, 0xB2, 0x12),
    GP_COMMAD_PA(11, 0xB3, 0xE5, 0xF6, 0x17, 0x77, 0x77, 0x77, 0x77, 0x77, 0x77, 0x71),
    GP_COMMAD_PA(9, 0xB4, 0x05, 0x46, 0x77, 0x77, 0x77, 0x77, 0x76, 0x45),
    GP_COMMAD_PA(4, 0x62, 0x32, 0x03, 0x1F),
    GP_COMMAD_PA(2, 0xB7, 0x13),
    GP_COMMAD_PA(2, 0xB0, 0x32),
    GP_COMMAD_PA(1, REG_SLEEP_OUT),
};

static const uint8_t lcd_init_cmds2[][MAX_CMD_LEN] =
{
    GP_COMMAD_PA(2, 0xC9, 0x00),
    GP_COMMAD_PA(2, 0x36, 0x48),
    GP_COMMAD_PA(2, 0x3A, 0x11),
    GP_COMMAD_PA(2, 0xB9, 0x20),
    GP_COMMAD_PA(2, 0xB8, 0x29),
    GP_COMMAD_PA(3, REG_CASET, 0x16, 0x26),
    GP_COMMAD_PA(3, REG_RASET, 0x00, 0x63),
    GP_COMMAD_PA(2, 0x35, 0x00),
    GP_COMMAD_PA(2, 0xD0, 0xFF),
    GP_COMMAD_PA(1, REG_IDLE_MODE_OFF),
    GP_COMMAD_PA(1, REG_DISPLAY_ON),
    GP_COMMAD_PA(1, REG_DISPLAY_INVERSION_ON),
    GP_COMMAD_PA(2, 0xBB, 0x4F),
};

static LCDC_InitTypeDef lcdc_int_cfg;

static uint8_t framebuffer[ST7305_FB_SIZE];
ALIGN(64) static uint8_t tx_buffer[ST7305_TX_SIZE];

static void LCD_WriteReg(LCDC_HandleTypeDef *hlcdc, uint16_t LCD_Reg,
                         uint8_t *Parameters, uint32_t NbParameters)
{
    HAL_LCDC_WriteU8Reg(hlcdc, LCD_Reg, Parameters, NbParameters);
}

static void LCD_WriteCmdTable(LCDC_HandleTypeDef *hlcdc,
                              const uint8_t (*table)[MAX_CMD_LEN], uint32_t rows)
{
    uint32_t i;

    for (i = 0; i < rows; i++)
    {
        LCD_WriteReg(hlcdc, table[i][1], (uint8_t *)&table[i][2], table[i][0] - 1);
    }
}

static void LCD_Init(LCDC_HandleTypeDef *hlcdc)
{
    memcpy(&lcdc_int_cfg, &lcdc_int_cfg_spi, sizeof(lcdc_int_cfg));
    memcpy(&hlcdc->Init, &lcdc_int_cfg, sizeof(LCDC_InitTypeDef));
    HAL_LCDC_Init(hlcdc);

    BSP_LCD_Reset(0);
    LCD_DRIVER_DELAY_MS(10);
    BSP_LCD_Reset(1);
    LCD_DRIVER_DELAY_MS(120);

    memset(framebuffer, 0, sizeof(framebuffer));
    memset(tx_buffer, 0, sizeof(tx_buffer));

    LCD_WriteCmdTable(hlcdc, lcd_init_cmds1,
                      sizeof(lcd_init_cmds1) / sizeof(lcd_init_cmds1[0]));
    LCD_DRIVER_DELAY_MS(120);
    LCD_WriteCmdTable(hlcdc, lcd_init_cmds2,
                      sizeof(lcd_init_cmds2) / sizeof(lcd_init_cmds2[0]));

    HAL_LCDC_SetROIArea(hlcdc, 0, 0,
                        THE_LCD_PIXEL_WIDTH - 1, THE_LCD_PIXEL_HEIGHT - 1);
}

static uint32_t LCD_ReadID(LCDC_HandleTypeDef *hlcdc)
{
    (void)hlcdc;
    return THE_LCD_ID;
}

static void LCD_DisplayOn(LCDC_HandleTypeDef *hlcdc)
{
    LCD_WriteReg(hlcdc, REG_DISPLAY_ON, (uint8_t *)NULL, 0);
}

static void LCD_DisplayOff(LCDC_HandleTypeDef *hlcdc)
{
    LCD_WriteReg(hlcdc, REG_DISPLAY_OFF, (uint8_t *)NULL, 0);
}

static void LCD_SetRegion(LCDC_HandleTypeDef *hlcdc, uint16_t Xpos0, uint16_t Ypos0,
                          uint16_t Xpos1, uint16_t Ypos1)
{
    static uint8_t columns[] = {0x16, 0x26};
    static uint8_t rows[] = {0x00, 0x63};

    (void)Xpos0;
    (void)Ypos0;
    (void)Xpos1;
    (void)Ypos1;

    LCD_WriteReg(hlcdc, REG_CASET, columns, sizeof(columns));
    LCD_WriteReg(hlcdc, REG_RASET, rows, sizeof(rows));
}

static void update_framebuffer(const uint8_t *pixels, uint16_t x0, uint16_t y0,
                               uint16_t x1, uint16_t y1)
{
    uint32_t width = (uint32_t)x1 - x0 + 1;
    uint32_t x;
    uint32_t y;

    for (y = y0; y <= y1; y++)
    {
        const uint16_t *line = (const uint16_t *)(pixels + ((y - y0) * width * 2));

        for (x = x0; x <= x1; x++)
        {
            uint32_t index = x * ST7305_PAGES + (y >> 3);
            uint8_t mask = (uint8_t)(1 << (y & 7));

            if (line[x - x0] != 0)
            {
                framebuffer[index] |= mask;
            }
            else
            {
                framebuffer[index] &= (uint8_t)~mask;
            }
        }
    }
}

static void LCD_WriteMultiplePixels(LCDC_HandleTypeDef *hlcdc, const uint8_t *RGBCode,
                                    uint16_t Xpos0, uint16_t Ypos0,
                                    uint16_t Xpos1, uint16_t Ypos1)
{
    update_framebuffer(RGBCode, Xpos0, Ypos0, Xpos1, Ypos1);
    st7305_pack_frame(framebuffer, tx_buffer);
    mpu_dcache_clean(tx_buffer, sizeof(tx_buffer));

    HAL_LCDC_SetOutFormat(hlcdc, LCDC_PIXEL_FORMAT_RGB332);
    HAL_LCDC_SetROIArea(hlcdc, 0, 0, ST7305_RAW_WIDTH - 1, ST7305_RAW_HEIGHT - 1);
    HAL_LCDC_LayerSetFormat(hlcdc, HAL_LCDC_LAYER_DEFAULT, LCDC_PIXEL_FORMAT_RGB332);
    HAL_LCDC_LayerSetData(hlcdc, HAL_LCDC_LAYER_DEFAULT, tx_buffer,
                          0, 0, ST7305_RAW_WIDTH - 1, ST7305_RAW_HEIGHT - 1);
    HAL_LCDC_SendLayerData2Reg_IT(hlcdc, REG_WRITE_RAM, 1);
}

static void LCD_WritePixel(LCDC_HandleTypeDef *hlcdc, uint16_t Xpos, uint16_t Ypos,
                           const uint8_t *RGBCode)
{
    LCD_WriteMultiplePixels(hlcdc, RGBCode, Xpos, Ypos, Xpos, Ypos);
}

static void LCD_SetColorMode(LCDC_HandleTypeDef *hlcdc, uint16_t color_mode)
{
    switch (color_mode)
    {
    case RTGRAPHIC_PIXEL_FORMAT_RGB565:
        lcdc_int_cfg.color_mode = LCDC_PIXEL_FORMAT_RGB565;
        break;

    default:
        LOG_E("ST7305 framebuffer must be RGB565");
        return;
    }

    HAL_LCDC_SetOutFormat(hlcdc, lcdc_int_cfg.color_mode);
}

static void LCD_IdleModeOn(LCDC_HandleTypeDef *hlcdc)
{
    LCD_WriteReg(hlcdc, REG_IDLE_MODE_ON, (uint8_t *)NULL, 0);
}

static void LCD_IdleModeOff(LCDC_HandleTypeDef *hlcdc)
{
    LCD_WriteReg(hlcdc, REG_IDLE_MODE_OFF, (uint8_t *)NULL, 0);
}

static const LCD_DrvOpsDef ST7305_drv =
{
    LCD_Init,
    LCD_ReadID,
    LCD_DisplayOn,
    LCD_DisplayOff,

    LCD_SetRegion,
    LCD_WritePixel,
    LCD_WriteMultiplePixels,

    NULL,

    LCD_SetColorMode,
    NULL,
    LCD_IdleModeOn,
    LCD_IdleModeOff,
    NULL,
    NULL,
    NULL,
    NULL
};

LCD_DRIVER_EXPORT2(st7305, THE_LCD_ID, &lcdc_int_cfg,
                   &ST7305_drv, 1);
