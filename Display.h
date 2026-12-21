#pragma once

#include <LovyanGFX.hpp>

class Display : public lgfx::LGFX_Device {
private:
    lgfx::Panel_ILI9341 panel;
    lgfx::Bus_SPI bus;
    lgfx::Light_PWM backlight;
    lgfx::Touch_XPT2046 touch;

public:
    Display() {
        {
            auto cfg = bus.config();

            cfg.spi_host = SPI2_HOST;
            cfg.spi_mode = 0;
            cfg.freq_write = 40000000;
            cfg.freq_read = 16000000;

            cfg.pin_sclk = 14;
            cfg.pin_mosi = 13;
            cfg.pin_miso = 12;
            cfg.pin_dc = 2;

            bus.config(cfg);
            panel.setBus(&bus);
        }

        {
            auto cfg = panel.config();

            cfg.pin_cs = 15;
            cfg.pin_rst = -1;
            cfg.pin_busy = -1;

            cfg.memory_width = 320;
            cfg.memory_height = 240;

            cfg.panel_width = 320;
            cfg.panel_height = 240;

            cfg.offset_x = 0;
            cfg.offset_y = 0;
            cfg.offset_rotation = 0;

            cfg.invert = false;
            cfg.rgb_order = true;

            panel.config(cfg);
        }

        {
            auto cfg = backlight.config();

            cfg.pin_bl = 21;
            cfg.invert = false;
            cfg.freq = 12000;
            cfg.pwm_channel = 7;

            backlight.config(cfg);
            panel.setLight(&backlight);
        }

        {
            auto cfg = touch.config();

            cfg.x_min = 200;
            cfg.x_max = 3900;
            cfg.y_min = 200;
            cfg.y_max = 3900;

            cfg.pin_int = 36;
            cfg.bus_shared = false;
            cfg.offset_rotation = 0;

            cfg.spi_host = SPI3_HOST;
            cfg.freq = 1000000;

            cfg.pin_sclk = 25;
            cfg.pin_mosi = 32;
            cfg.pin_miso = 39;
            cfg.pin_cs = 33;

            touch.config(cfg);
            panel.setTouch(&touch);
        }

        setPanel(&panel);
    }
};