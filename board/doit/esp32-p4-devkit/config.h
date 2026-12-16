#ifndef _BOARD_CONFIG_H_
#define _BOARD_CONFIG_H_

#include <driver/gpio.h>

#define AUDIO_INPUT_SAMPLE_RATE  24000
#define AUDIO_OUTPUT_SAMPLE_RATE 24000

// ES8311 drives the NS4150 speaker amplifier and the onboard analog microphone
#define AUDIO_I2S_GPIO_MCLK GPIO_NUM_26
#define AUDIO_I2S_GPIO_BCLK GPIO_NUM_27
#define AUDIO_I2S_GPIO_WS   GPIO_NUM_30
#define AUDIO_I2S_GPIO_DOUT GPIO_NUM_31
#define AUDIO_I2S_GPIO_DIN  GPIO_NUM_29

#define AUDIO_CODEC_I2C_PORT     I2C_NUM_0
#define AUDIO_CODEC_I2C_SDA_PIN  GPIO_NUM_28
#define AUDIO_CODEC_I2C_SCL_PIN  GPIO_NUM_25
#define AUDIO_CODEC_ES8311_ADDR  ES8311_CODEC_DEFAULT_ADDR
#define AUDIO_CODEC_PA_PIN       GPIO_NUM_NC  // NS4150 has no enable pin on this board

#define BOOT_BUTTON_GPIO        GPIO_NUM_35

// 5" MIPI DSI touch LCD (ST7102 TDDI, 480x854)
#define DISPLAY_WIDTH           480
#define DISPLAY_HEIGHT          854
#define DISPLAY_OFFSET_X        0
#define DISPLAY_OFFSET_Y        0
#define DISPLAY_MIRROR_X        false
#define DISPLAY_MIRROR_Y        false
#define DISPLAY_SWAP_XY         false

#define DISPLAY_MIPI_LANE_NUM          2
#define DISPLAY_MIPI_LANE_BITRATE_MBPS 440
#define DISPLAY_PIXEL_CLOCK_MHZ        36
#define DISPLAY_HSYNC_PW               5
#define DISPLAY_HSYNC_BP               20
#define DISPLAY_HSYNC_FP               60
#define DISPLAY_VSYNC_PW               5
#define DISPLAY_VSYNC_BP               6
#define DISPLAY_VSYNC_FP               195

#define DISPLAY_RST_GPIO               GPIO_NUM_46
#define DISPLAY_BACKLIGHT_PIN          GPIO_NUM_24  // LCD_SW, enables the LP3321 backlight boost

// MIPI DSI and CSI PHYs share LDO channel 3
#define MIPI_DSI_PHY_PWR_LDO_CHAN       3
#define MIPI_DSI_PHY_PWR_LDO_VOLTAGE_MV 2500

// Touch shares the TDDI chip with the display; it speaks the ST7123 protocol
#define TOUCH_I2C_PORT          I2C_NUM_1
#define TOUCH_I2C_SDA_PIN       GPIO_NUM_49
#define TOUCH_I2C_SCL_PIN       GPIO_NUM_48
#define TOUCH_I2C_ADDR          0x55
#define TOUCH_RST_GPIO          GPIO_NUM_47

// GC4023 MIPI CSI camera, SCCB on the LP I2C port
#define CAMERA_SCCB_SDA_PIN     GPIO_NUM_9
#define CAMERA_SCCB_SCL_PIN     GPIO_NUM_10
#define CAMERA_RESET_PIN        GPIO_NUM_11
#define CAMERA_XCLK_PIN         GPIO_NUM_21
#define CAMERA_XCLK_FREQ_HZ     24000000

#endif // _BOARD_CONFIG_H_
