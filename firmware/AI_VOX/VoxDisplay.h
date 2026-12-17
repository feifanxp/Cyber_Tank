#pragma once
#include <driver/spi_master.h>
#include <esp_lcd_panel_io.h>
#include <esp_lcd_panel_ops.h>
#include <esp_lcd_panel_vendor.h>

static esp_lcd_panel_handle_t g_panel;
static SemaphoreHandle_t transferDone;

static bool onPixelsSent(esp_lcd_panel_io_handle_t, esp_lcd_panel_io_event_data_t*, void*) {
  BaseType_t wake = pdFALSE;
  xSemaphoreGiveFromISR(transferDone, &wake);
  return wake == pdTRUE;
}

// TFT_eSprite stores 16-bit pixels in wire order. Keep them stable until DMA finishes.
static void sendRows(void* pixels, int y, int rows) {
  ESP_ERROR_CHECK(esp_lcd_panel_draw_bitmap(g_panel, 0, y, TFT_WIDTH, y + rows, pixels));
  if (!xSemaphoreTake(transferDone, pdMS_TO_TICKS(500))) ESP_ERROR_CHECK(ESP_ERR_TIMEOUT);
}

static void initDisplay() {
  transferDone = xSemaphoreCreateBinary();
  ESP_ERROR_CHECK(transferDone ? ESP_OK : ESP_ERR_NO_MEM);
  spi_bus_config_t busCfg = {};
  busCfg.mosi_io_num = TFT_MOSI;
  busCfg.miso_io_num = GPIO_NUM_NC;
  busCfg.sclk_io_num = TFT_SCLK;
  busCfg.quadwp_io_num = GPIO_NUM_NC;
  busCfg.quadhd_io_num = GPIO_NUM_NC;
  busCfg.max_transfer_sz = TFT_WIDTH * TFT_HEIGHT * sizeof(uint16_t);
  ESP_ERROR_CHECK(spi_bus_initialize(SPI3_HOST, &busCfg, SPI_DMA_CH_AUTO));

  esp_lcd_panel_io_handle_t panelIo = nullptr;
  esp_lcd_panel_io_spi_config_t ioCfg = {};
  ioCfg.on_color_trans_done = onPixelsSent;
  ioCfg.cs_gpio_num = TFT_CS;
  ioCfg.dc_gpio_num = TFT_DC;
  ioCfg.spi_mode = 0;
  ioCfg.pclk_hz = 40 * 1000 * 1000;
  ioCfg.trans_queue_depth = 10;
  ioCfg.lcd_cmd_bits = 8;
  ioCfg.lcd_param_bits = 8;
  ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi(SPI3_HOST, &ioCfg, &panelIo));

  esp_lcd_panel_dev_config_t panelCfg = {};
  panelCfg.reset_gpio_num = TFT_RST;
  panelCfg.rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB;
  panelCfg.bits_per_pixel = 16;
  ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(panelIo, &panelCfg, &g_panel));

  ESP_ERROR_CHECK(esp_lcd_panel_reset(g_panel));
  ESP_ERROR_CHECK(esp_lcd_panel_init(g_panel));
  ESP_ERROR_CHECK(esp_lcd_panel_invert_color(g_panel, true));
  ESP_ERROR_CHECK(esp_lcd_panel_swap_xy(g_panel, false));
  ESP_ERROR_CHECK(esp_lcd_panel_mirror(g_panel, false, false));
  ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(g_panel, true));
}
