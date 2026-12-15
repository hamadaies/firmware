// DIY Flipper-style handheld on an ESP32-S3-DevKitC-1 N16R8. Pin map: diy-flipper-s3.ini.
#include "core/powerSave.h"
#include "hal/bright/bright.h"
#include "hal/device.h"
#include "hal/inputs/buttons.h"
#include <interface.h>

#define BTN_UP 4
#define BTN_DOWN 5
#define BTN_LEFT 6
#define BTN_RIGHT 17
#define BTN_OK 0
#define BTN_BACK 18

static DeviceButtons buttonsCfg() {
    DeviceButtons cfg;
    cfg.btn1 = BTN_LEFT;  // Prev
    cfg.btn2 = BTN_RIGHT; // Next
    cfg.btn3 = BTN_UP;
    cfg.btn4 = BTN_DOWN;
    cfg.btn5 = BTN_OK;
    cfg.btn6 = BTN_BACK; // Esc
    cfg.pullup = true;   // buttons switch to GND, no external resistors
    cfg.activeHigh = false;
    return cfg;
}

void _setup_gpio() {
    bruceConfigPins.rotation = 1;

    // Defaults only. /brucePins.conf overrides them, and Config > Set Device pins edits them.
    bruceConfigPins.i2c_bus = {(gpio_num_t)8, (gpio_num_t)9}; // sda, scl: PN532
    bruceConfigPins.sys_i2c = {(gpio_num_t)8, (gpio_num_t)9};

    bruceConfigPins.irTx = 42;
    bruceConfigPins.irRx = 41;
    bruceConfigPins.rfTx = 40;
    bruceConfigPins.rfRx = 48;
    // Single-pin 433 MHz modules until a CC1101 is fitted; switch in RF > Config > RF Module.
    bruceConfigPins.rfModule = M5_RF_MODULE;

    // RDM6300 125 kHz reader. It only transmits, so the ESP32 TX side is left unconnected.
    bruceConfigPins.uart_bus = {(gpio_num_t)47, GPIO_NUM_NC}; // rx, tx
    bruceConfigPins.gps_bus = {(gpio_num_t)47, GPIO_NUM_NC};

    // One shared SPI bus: display, SD, CC1101, NRF24.
    bruceConfigPins.outer_bus = {(gpio_num_t)12, (gpio_num_t)13, (gpio_num_t)11, GPIO_NUM_NC};
    bruceConfigPins.SDCARD_bus = {(gpio_num_t)12, (gpio_num_t)13, (gpio_num_t)11, (gpio_num_t)14};
    bruceConfigPins.CC1101_bus = {
        (gpio_num_t)12, (gpio_num_t)13, (gpio_num_t)11, (gpio_num_t)21, (gpio_num_t)2, (gpio_num_t)1
    }; // sck, miso, mosi, cs, gdo0, gdo2
    bruceConfigPins.NRF24_bus = {
        (gpio_num_t)12, (gpio_num_t)13, (gpio_num_t)11, (gpio_num_t)38, (gpio_num_t)39
    }; // sck, miso, mosi, cs, ce
    bruceConfigPins.PN532_bus = {(gpio_num_t)12, (gpio_num_t)13, (gpio_num_t)11, GPIO_NUM_NC};

    hal_buttons_init(buttonsCfg(), 6);

    // Hold every SPI chip select high so an idle module cannot answer for another one.
    for (const int cs : {14, 21, 38}) {
        pinMode(cs, OUTPUT);
        digitalWrite(cs, HIGH);
    }
}

void _post_setup_gpio() {
    hal_bright_attach(TFT_BL);
    hal_bright_set(TFT_BL, 100);
}

void _setBrightness(uint8_t brightval) { hal_bright_set(TFT_BL, brightval); }

void InputHandler(void) {
    checkPowerSaveTime();
    hal_buttons_poll_6(buttonsCfg());
}
