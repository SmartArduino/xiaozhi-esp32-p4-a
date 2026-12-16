#include "wifi_board.h"
#include "codecs/es8311_audio_codec.h"
#include "display/lcd_display.h"
#include "application.h"
#include "button.h"
#include "backlight.h"
#include "esp_video.h"
#include "config.h"

#include <esp_log.h>
#include <driver/gpio.h>
#include <driver/i2c_master.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <esp_lvgl_port.h>

#include "esp_lcd_panel_ops.h"
#include "esp_lcd_mipi_dsi.h"
#include "esp_ldo_regulator.h"
#include "esp_lcd_st7102.h"
#include "esp_lcd_touch_st7123.h"
#include "esp_video_init.h"
#include "esp_cam_sensor_xclk.h"

#define TAG "DoitEsp32P4DevKit"

// ST7102 init sequence from the panel vendor (r050hx_st7102_480x854), same as the ESPP4-A BSP
static const st7102_lcd_init_cmd_t st7102_init_cmds[] = {
    {0x10, NULL, 0, 5},
    {0x28, NULL, 0, 5},
    {0x99, (uint8_t[]){0x71, 0x02, 0xa2}, 3, 0},
    {0x99, (uint8_t[]){0x71, 0x02, 0xa3}, 3, 0},
    {0x99, (uint8_t[]){0x71, 0x02, 0xa4}, 3, 0},
    {0xA4, (uint8_t[]){0x31}, 1, 0},
    {0xB0, (uint8_t[]){0x22, 0x6B, 0x1E, 0x75, 0x2F, 0x39, 0x43}, 7, 0},
    {0xB7, (uint8_t[]){0x7D, 0x7D}, 2, 0},
    {0xBF, (uint8_t[]){0x90, 0x90}, 2, 0},
    {0xBA, (uint8_t[]){0x72, 0x76, 0x52, 0xD6, 0xC0, 0x20, 0x00, 0x00}, 8, 0},
    {0xD7, (uint8_t[]){0x00, 0x0B, 0xC6, 0x19, 0xAB, 0xAB}, 6, 0},
    {0xA3, (uint8_t[]){0x51, 0x03, 0x88, 0x00, 0x44, 0x00, 0x00, 0x00, 0x00, 0x04, 0x5C, 0xCF, 0x00, 0x1A, 0x00, 0x45,
                       0x05, 0x00, 0x00, 0x00, 0x00, 0x46, 0x00, 0x00, 0x02, 0x20, 0x52, 0x00, 0x00, 0x00, 0x00, 0xFF}, 32, 0},
    {0xA7, (uint8_t[]){0x19, 0x19, 0x00, 0x64, 0x40, 0x05, 0x14, 0x40, 0x00, 0x04, 0x03, 0xCF, 0xCF, 0x00, 0x64, 0x40,
                       0x23, 0x67, 0x01, 0x00, 0x02, 0x00, 0xCF, 0xCF, 0x00, 0x64, 0x40, 0x4B, 0x5A, 0x00, 0x00, 0x02,
                       0x01, 0xCF, 0xCF, 0x00, 0x24, 0x40, 0x69, 0x78, 0x00, 0x00, 0x00, 0x00, 0xCF, 0xCF, 0x00, 0x44}, 48, 0},
    {0xA6, (uint8_t[]){0x30, 0x00, 0x24, 0x77, 0x36, 0x00, 0x37, 0x00, 0x5C, 0xCF, 0x02, 0xE4, 0x99, 0x00, 0x0B, 0x00,
                       0x0B, 0xCF, 0x5C, 0x02, 0xA4, 0x11, 0x00, 0x00, 0x00, 0x00, 0x5C, 0xCF, 0x00, 0xAC, 0x11, 0x00,
                       0x00, 0x00, 0x00, 0x5C, 0xCF, 0x00, 0x00, 0x06, 0x00, 0x00, 0x00, 0x00}, 44, 0},
    {0xA7, (uint8_t[]){0x19, 0x19, 0x00, 0x64, 0x40, 0x05, 0x14, 0x40, 0x00, 0x04, 0x03, 0x5C, 0xCF, 0x00, 0x64, 0x40,
                       0x23, 0x67, 0x01, 0x00, 0x02, 0x00, 0x5C, 0xCF, 0x00, 0x64, 0x40, 0x4B, 0x5A, 0x00, 0x00, 0x02,
                       0x01, 0x5C, 0xCF, 0x00, 0x24, 0x40, 0x69, 0x78, 0x00, 0x00, 0x00, 0x00, 0x5C, 0xCF, 0x00, 0x44}, 48, 0},
    {0xAC, (uint8_t[]){0x13, 0x10, 0x01, 0x00, 0x1C, 0x12, 0x02, 0x1B, 0x18, 0x09, 0x19, 0x1A, 0x1B, 0x1B, 0x18, 0x1B,
                       0x0B, 0x11, 0x00, 0x02, 0x1C, 0x0A, 0x02, 0x18, 0x18, 0x08, 0x19, 0x1A, 0x1B, 0x1B, 0x18, 0x1B,
                       0xFF, 0xFF, 0xFF, 0xFF, 0x00}, 37, 0},
    {0xAD, (uint8_t[]){0xCC, 0x40, 0x46, 0x11, 0x04, 0x5C, 0xCF}, 7, 0},
    {0xE8, (uint8_t[]){0x30, 0x07, 0x00, 0xEB, 0xEB, 0x9C, 0x00, 0xE2, 0x04, 0x00, 0x00, 0x00, 0x00, 0xEF}, 14, 0},
    {0xE9, (uint8_t[]){0x3C, 0x7F, 0x08, 0x0C, 0x1A, 0x7A, 0x22, 0x1A, 0x33}, 9, 0},
    {0x75, (uint8_t[]){0x03, 0x04}, 2, 0},
    {0xE7, (uint8_t[]){0x8B, 0x3C, 0x00, 0x0C, 0xF0, 0x5D, 0x00, 0x5D, 0x05, 0x5D, 0x00, 0x5D, 0x00, 0xFF, 0x00, 0x08,
                       0x7B, 0x00, 0x00, 0xC8, 0x6A, 0x5A, 0x08, 0x1A, 0x3C, 0x00, 0x91, 0x01, 0xCC, 0x01, 0x7F, 0xF0,
                       0x22}, 33, 0},
    {0xC8, (uint8_t[]){0x00, 0x00, 0x15, 0x26, 0x44, 0x00, 0x78, 0x03, 0xBE, 0x06, 0x11, 0x1C, 0x09, 0x8A, 0x03, 0x21,
                       0xD4, 0x01, 0x11, 0x0F, 0x22, 0x4A, 0x0F, 0x8F, 0x0A, 0x32, 0xF0, 0x0A, 0x41, 0x0D, 0xF3, 0x80,
                       0x0D, 0xAE, 0xC5, 0x03, 0xC4}, 37, 0},
    {0xC9, (uint8_t[]){0x00, 0x00, 0x15, 0x26, 0x44, 0x00, 0x78, 0x03, 0xBE, 0x06, 0x11, 0x1C, 0x09, 0x8A, 0x03, 0x21,
                       0xD4, 0x01, 0x11, 0x0F, 0x22, 0x4A, 0x0F, 0x8F, 0x0A, 0x32, 0xF0, 0x0A, 0x41, 0x0D, 0xF3, 0x80,
                       0x0D, 0xAE, 0xC5, 0x03, 0xC4}, 37, 0},
    {0x11, NULL, 0, 150},
    {0x29, NULL, 0, 50},
};

// The touch chip now and then fails an I2C read; lvgl_port aborts on any read error, so drop that sample instead
static esp_err_t (*s_touch_read_data)(esp_lcd_touch_handle_t tp) = nullptr;

static esp_err_t TolerantTouchRead(esp_lcd_touch_handle_t tp)
{
    esp_err_t err = s_touch_read_data(tp);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "Touch read failed (%s), sample dropped", esp_err_to_name(err));
        portENTER_CRITICAL(&tp->data.lock);
        tp->data.points = 0;
        portEXIT_CRITICAL(&tp->data.lock);
    }
    return ESP_OK;
}

// LCD_SW only switches the backlight boost on and off
class SwitchBacklight : public Backlight {
public:
    explicit SwitchBacklight(gpio_num_t pin) : pin_(pin) {
        gpio_config_t io_conf = {};
        io_conf.pin_bit_mask = 1ULL << pin_;
        io_conf.mode = GPIO_MODE_OUTPUT;
        ESP_ERROR_CHECK(gpio_config(&io_conf));
        gpio_set_level(pin_, 0);
    }

protected:
    void SetBrightnessImpl(uint8_t brightness) override {
        gpio_set_level(pin_, brightness > 0 ? 1 : 0);
    }

private:
    gpio_num_t pin_;
};

class DoitEsp32P4DevKit : public WifiBoard {
private:
    i2c_master_bus_handle_t codec_i2c_bus_ = nullptr;
    i2c_master_bus_handle_t touch_i2c_bus_ = nullptr;
    i2c_master_bus_handle_t camera_i2c_bus_ = nullptr;
    Button boot_button_;
    LcdDisplay* display_ = nullptr;
    Backlight* backlight_ = nullptr;
    EspVideo* camera_ = nullptr;

    static i2c_master_bus_handle_t NewI2cBus(i2c_port_num_t port, gpio_num_t sda, gpio_num_t scl) {
        i2c_master_bus_config_t cfg = {};
        cfg.i2c_port = port;
        cfg.sda_io_num = sda;
        cfg.scl_io_num = scl;
        cfg.clk_source = I2C_CLK_SRC_DEFAULT;
        cfg.glitch_ignore_cnt = 7;
        cfg.flags.enable_internal_pullup = 1;
        i2c_master_bus_handle_t bus = nullptr;
        ESP_ERROR_CHECK(i2c_new_master_bus(&cfg, &bus));
        return bus;
    }

    void InitializeI2c() {
        codec_i2c_bus_ = NewI2cBus(AUDIO_CODEC_I2C_PORT, AUDIO_CODEC_I2C_SDA_PIN, AUDIO_CODEC_I2C_SCL_PIN);
        touch_i2c_bus_ = NewI2cBus(TOUCH_I2C_PORT, TOUCH_I2C_SDA_PIN, TOUCH_I2C_SCL_PIN);

        // ESP32-P4 has only two HP I2C ports, so the camera SCCB goes on LP I2C
        i2c_master_bus_config_t cfg = {};
        cfg.i2c_port = LP_I2C_NUM_0;
        cfg.sda_io_num = CAMERA_SCCB_SDA_PIN;
        cfg.scl_io_num = CAMERA_SCCB_SCL_PIN;
        cfg.lp_source_clk = LP_I2C_SCLK_DEFAULT;
        cfg.glitch_ignore_cnt = 7;
        cfg.flags.enable_internal_pullup = 1;
        ESP_ERROR_CHECK(i2c_new_master_bus(&cfg, &camera_i2c_bus_));
    }

    void ResetLcdAndTouch() {
        gpio_config_t io_conf = {};
        io_conf.pin_bit_mask = (1ULL << DISPLAY_RST_GPIO) | (1ULL << TOUCH_RST_GPIO);
        io_conf.mode = GPIO_MODE_OUTPUT;
        ESP_ERROR_CHECK(gpio_config(&io_conf));

        // Display and touch share one TDDI chip, keep touch reset high once released
        gpio_set_level(TOUCH_RST_GPIO, 1);
        gpio_set_level(DISPLAY_RST_GPIO, 1);
        vTaskDelay(pdMS_TO_TICKS(100));
        gpio_set_level(DISPLAY_RST_GPIO, 0);
        vTaskDelay(pdMS_TO_TICKS(100));
        gpio_set_level(DISPLAY_RST_GPIO, 1);
        vTaskDelay(pdMS_TO_TICKS(120));
    }

    void InitializeDisplay() {
        ResetLcdAndTouch();

        static esp_ldo_channel_handle_t phy_pwr_chan = nullptr;
        esp_ldo_channel_config_t ldo_cfg = {
            .chan_id = MIPI_DSI_PHY_PWR_LDO_CHAN,
            .voltage_mv = MIPI_DSI_PHY_PWR_LDO_VOLTAGE_MV,
        };
        ESP_ERROR_CHECK(esp_ldo_acquire_channel(&ldo_cfg, &phy_pwr_chan));

        esp_lcd_dsi_bus_handle_t mipi_dsi_bus = nullptr;
        esp_lcd_dsi_bus_config_t bus_config = {
            .bus_id = 0,
            .num_data_lanes = DISPLAY_MIPI_LANE_NUM,
            // phy_clk_src left at 0: IDF picks the right default for the chip revision.
            // MIPI_DSI_PHY_CLK_SRC_DEFAULT is the pre-3.0 clock and aborts on rev 3.x.
            .lane_bit_rate_mbps = DISPLAY_MIPI_LANE_BITRATE_MBPS,
        };
        ESP_ERROR_CHECK(esp_lcd_new_dsi_bus(&bus_config, &mipi_dsi_bus));

        esp_lcd_panel_io_handle_t io = nullptr;
        esp_lcd_dbi_io_config_t dbi_config = {
            .virtual_channel = 0,
            .lcd_cmd_bits = 8,
            .lcd_param_bits = 8,
        };
        ESP_ERROR_CHECK(esp_lcd_new_panel_io_dbi(mipi_dsi_bus, &dbi_config, &io));

        esp_lcd_dpi_panel_config_t dpi_config = {
            .virtual_channel = 0,
            .dpi_clk_src = MIPI_DSI_DPI_CLK_SRC_DEFAULT,
            .dpi_clock_freq_mhz = DISPLAY_PIXEL_CLOCK_MHZ,
            .in_color_format = LCD_COLOR_FMT_RGB565,
            .out_color_format = LCD_COLOR_FMT_RGB565,
            .num_fbs = 2,
            .video_timing = {
                .h_size = DISPLAY_WIDTH,
                .v_size = DISPLAY_HEIGHT,
                .hsync_pulse_width = DISPLAY_HSYNC_PW,
                .hsync_back_porch = DISPLAY_HSYNC_BP,
                .hsync_front_porch = DISPLAY_HSYNC_FP,
                .vsync_pulse_width = DISPLAY_VSYNC_PW,
                .vsync_back_porch = DISPLAY_VSYNC_BP,
                .vsync_front_porch = DISPLAY_VSYNC_FP,
            },
        };

        st7102_vendor_config_t vendor_config = {
            .init_cmds = st7102_init_cmds,
            .init_cmds_size = sizeof(st7102_init_cmds) / sizeof(st7102_init_cmds[0]),
            .mipi_config = {
                .dsi_bus = mipi_dsi_bus,
                .dpi_config = &dpi_config,
            },
            .flags = {
                .use_mipi_interface = 1,
            },
        };

        esp_lcd_panel_dev_config_t panel_config = {};
        panel_config.rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB;
        panel_config.bits_per_pixel = 16;
        panel_config.reset_gpio_num = GPIO_NUM_NC;  // reset by GPIO in ResetLcdAndTouch()
        panel_config.vendor_config = &vendor_config;

        esp_lcd_panel_handle_t panel = nullptr;
        ESP_ERROR_CHECK(esp_lcd_new_panel_st7102(io, &panel_config, &panel));
        ESP_ERROR_CHECK(esp_lcd_panel_init(panel));
        ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(panel, true));

        display_ = new MipiLcdDisplay(io, panel, DISPLAY_WIDTH, DISPLAY_HEIGHT,
                                      DISPLAY_OFFSET_X, DISPLAY_OFFSET_Y,
                                      DISPLAY_MIRROR_X, DISPLAY_MIRROR_Y, DISPLAY_SWAP_XY);
        backlight_ = new SwitchBacklight(DISPLAY_BACKLIGHT_PIN);
        backlight_->RestoreBrightness();
    }

    void InitializeTouch() {
        esp_lcd_panel_io_i2c_config_t tp_io_config = {};
        tp_io_config.dev_addr = TOUCH_I2C_ADDR;
        tp_io_config.scl_speed_hz = 100000;
        tp_io_config.control_phase_bytes = 1;
        tp_io_config.lcd_cmd_bits = 16;
        tp_io_config.flags.disable_control_phase = 1;
        esp_lcd_panel_io_handle_t tp_io = nullptr;
        ESP_ERROR_CHECK(esp_lcd_new_panel_io_i2c(touch_i2c_bus_, &tp_io_config, &tp_io));

        esp_lcd_touch_config_t tp_cfg = {};
        tp_cfg.x_max = DISPLAY_WIDTH;
        tp_cfg.y_max = DISPLAY_HEIGHT;
        tp_cfg.rst_gpio_num = GPIO_NUM_NC;  // shared with the display, released in ResetLcdAndTouch()
        tp_cfg.int_gpio_num = GPIO_NUM_NC;
        esp_lcd_touch_handle_t tp = nullptr;
        if (esp_lcd_touch_new_i2c_st7123(tp_io, &tp_cfg, &tp) != ESP_OK) {
            ESP_LOGW(TAG, "Touch controller not found");
            return;
        }
        s_touch_read_data = tp->read_data;
        tp->read_data = TolerantTouchRead;

        const lvgl_port_touch_cfg_t touch_cfg = {
            .disp = lv_display_get_default(),
            .handle = tp,
        };
        lvgl_port_add_touch(&touch_cfg);
    }

    void InitializeCamera() {
#if CONFIG_CAMERA_XCLK_USE_ESP_CLOCK_ROUTER
        esp_cam_sensor_xclk_handle_t xclk_handle = nullptr;
        esp_err_t xclk_err = esp_cam_sensor_xclk_allocate(ESP_CAM_SENSOR_XCLK_ESP_CLOCK_ROUTER, &xclk_handle);
        if (xclk_err == ESP_OK) {
            esp_cam_sensor_xclk_config_t xclk_config = {};
            xclk_config.esp_clock_router_cfg.xclk_pin = CAMERA_XCLK_PIN;
            xclk_config.esp_clock_router_cfg.xclk_freq_hz = CAMERA_XCLK_FREQ_HZ;
            xclk_err = esp_cam_sensor_xclk_start(xclk_handle, &xclk_config);
        }
        ESP_LOGI(TAG, "Camera XCLK %d Hz on GPIO%d: %s", CAMERA_XCLK_FREQ_HZ, CAMERA_XCLK_PIN, esp_err_to_name(xclk_err));
#endif

        esp_video_init_csi_config_t csi_config = {
            .sccb_config = {
                .init_sccb = false,
                .i2c_handle = camera_i2c_bus_,
                .freq = 100000,
            },
            .reset_pin = CAMERA_RESET_PIN,
            .pwdn_pin = GPIO_NUM_NC,
            .dont_init_ldo = true,  // the DSI LDO above also powers the CSI PHY
        };
        esp_video_init_config_t video_config = {
            .csi = &csi_config,
        };
        camera_ = new EspVideo(video_config);
    }

    void InitializeButtons() {
        boot_button_.OnClick([this]() {
            auto& app = Application::GetInstance();
            if (app.GetDeviceState() == kDeviceStateStarting) {
                EnterWifiConfigMode();
                return;
            }
            app.ToggleChatState();
        });
    }

public:
    DoitEsp32P4DevKit() : boot_button_(BOOT_BUTTON_GPIO) {
        InitializeI2c();
        InitializeDisplay();
        InitializeTouch();
        InitializeCamera();
        InitializeButtons();
    }

    AudioCodec* GetAudioCodec() override {
        static Es8311AudioCodec audio_codec(codec_i2c_bus_, AUDIO_CODEC_I2C_PORT,
            AUDIO_INPUT_SAMPLE_RATE, AUDIO_OUTPUT_SAMPLE_RATE,
            AUDIO_I2S_GPIO_MCLK, AUDIO_I2S_GPIO_BCLK, AUDIO_I2S_GPIO_WS, AUDIO_I2S_GPIO_DOUT, AUDIO_I2S_GPIO_DIN,
            AUDIO_CODEC_PA_PIN, AUDIO_CODEC_ES8311_ADDR);
        return &audio_codec;
    }

    Display* GetDisplay() override {
        return display_;
    }

    Backlight* GetBacklight() override {
        return backlight_;
    }

    Camera* GetCamera() override {
        return camera_;
    }

    // With p4_wireless, server replies stop arriving once the radio has been in modem power save,
    // so keep it awake
    void SetPowerSaveLevel(PowerSaveLevel level) override {
        WifiBoard::SetPowerSaveLevel(PowerSaveLevel::PERFORMANCE);
    }
};

DECLARE_BOARD(DoitEsp32P4DevKit);
