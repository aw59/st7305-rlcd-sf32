#include <rtthread.h>
#include <rtdevice.h>
#include <board.h>
#include <string.h>

#define LCD_WIDTH       200
#define LCD_HEIGHT      200
#define BLACK           0x0000u
#define WHITE           0xFFFFu
#define BLOCK_SIZE      16

static uint16_t screen_buffer[LCD_WIDTH * LCD_HEIGHT];
static uint16_t block_buffer[BLOCK_SIZE * BLOCK_SIZE];
static rt_device_t lcd_device;

static void fill_block(uint16_t color)
{
    uint32_t i;

    for (i = 0; i < BLOCK_SIZE * BLOCK_SIZE; i++)
    {
        block_buffer[i] = color;
    }
}

static void flush_area(const void *pixels, int x0, int y0, int x1, int y1)
{
    rt_graphix_ops(lcd_device)->set_window(x0, y0, x1, y1);
    rt_graphix_ops(lcd_device)->draw_rect((const char *)pixels, x0, y0, x1, y1);
}

static void make_test_pattern(void)
{
    uint32_t x;
    uint32_t y;

    for (y = 0; y < LCD_HEIGHT; y++)
    {
        for (x = 0; x < LCD_WIDTH; x++)
        {
            uint16_t color = WHITE;

            if ((x < 3u) || (x >= LCD_WIDTH - 3u) ||
                    (y < 3u) || (y >= LCD_HEIGHT - 3u))
            {
                color = BLACK;
            }
            else if ((x == y) || (x + y == LCD_WIDTH - 1u))
            {
                color = BLACK;
            }
            else if ((x >= 80u) && (x < 120u) && (y >= 80u) && (y < 120u))
            {
                color = BLACK;
            }
            else if ((x >= 90u) && (x < 110u) && (y >= 90u) && (y < 110u))
            {
                color = WHITE;
            }
            else if ((y >= 160u) && (y < 180u) && (((x / 10u) & 1u) == 0u))
            {
                color = BLACK;
            }

            screen_buffer[y * LCD_WIDTH + x] = color;
        }
    }
}

int main(void)
{
    struct rt_device_graphic_info info;
    uint16_t format = RTGRAPHIC_PIXEL_FORMAT_RGB565;
    int x = 8;
    int previous_x = -1;
    int step = 8;

    lcd_device = rt_device_find("lcd");
    if (lcd_device == RT_NULL)
    {
        rt_kprintf("ST7305: lcd device not found\n");
        return -RT_ERROR;
    }

    if (rt_device_open(lcd_device, RT_DEVICE_OFLAG_RDWR) != RT_EOK)
    {
        rt_kprintf("ST7305: lcd open failed\n");
        return -RT_ERROR;
    }

    rt_device_control(lcd_device, RTGRAPHIC_CTRL_GET_INFO, &info);
    rt_kprintf("ST7305: %dx%d, %u bpp, alignment %u\n",
               info.width, info.height, info.bits_per_pixel, info.draw_align);

    if ((info.width != LCD_WIDTH) || (info.height != LCD_HEIGHT) ||
            (info.bits_per_pixel != 16))
    {
        rt_kprintf("ST7305: unexpected LCD configuration\n");
        return -RT_ERROR;
    }

    rt_device_control(lcd_device, RTGRAPHIC_CTRL_SET_BUF_FORMAT, &format);
    make_test_pattern();
    flush_area(screen_buffer, 0, 0, LCD_WIDTH - 1, LCD_HEIGHT - 1);
    rt_kprintf("ST7305: full-screen pattern sent\n");

    while (1)
    {
        if (previous_x >= 0)
        {
            fill_block(WHITE);
            flush_area(block_buffer, previous_x, 32,
                       previous_x + BLOCK_SIZE - 1, 32 + BLOCK_SIZE - 1);
        }

        fill_block(BLACK);
        flush_area(block_buffer, x, 32,
                   x + BLOCK_SIZE - 1, 32 + BLOCK_SIZE - 1);
        previous_x = x;

        if ((x + step + BLOCK_SIZE > LCD_WIDTH - 8) || (x + step < 8))
        {
            step = -step;
        }
        x += step;
        rt_thread_mdelay(120);
    }

    return RT_EOK;
}
