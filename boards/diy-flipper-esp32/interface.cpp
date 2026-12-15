// DIY Flipper-style USB handheld on a classic ESP32 30-pin board. Pin map: diy-flipper-esp32.ini.
#include "core/powerSave.h"
#include "hal/bright/bright.h"
#include "hal/device.h"
#include "hal/inputs/buttons.h"
#include <driver/gpio.h>
#include <interface.h>

#define BTN_UP 34 // input-only pin: needs an external 10 kOhm pull-up to 3V3
#define BTN_DOWN 4
#define BTN_LEFT 33
#define BTN_RIGHT 25
#define BTN_OK 26
#define BTN_BACK 27

static DeviceButtons buttonsCfg() {
    DeviceButtons cfg;
    cfg.btn1 = BTN_LEFT;  // Prev
    cfg.btn2 = BTN_RIGHT; // Next
    cfg.btn3 = BTN_UP;
    cfg.btn4 = BTN_DOWN;
    cfg.btn5 = BTN_OK;
    cfg.btn6 = BTN_BACK; // Esc
    cfg.pullup = true;
    cfg.activeHigh = false;
    return cfg;
}

// Deselect every SPI device before the display driver starts talking on the shared bus.
static void __attribute__((constructor)) _early_spi_deselect() {
    for (const gpio_num_t cs : {GPIO_NUM_5, GPIO_NUM_17}) {
        gpio_reset_pin(cs);
        gpio_set_direction(cs, GPIO_MODE_OUTPUT);
        gpio_set_level(cs, 1);
    }
}

void _setup_gpio() {
    bruceConfigPins.rotation = 1;

    // Defaults only. /brucePins.conf overrides them, and Config > Set Device pins edits them.
    bruceConfigPins.i2c_bus = {(gpio_num_t)21, (gpio_num_t)22}; // sda, scl
    // No sys_i2c: this board has no onboard I2C chips. Declaring 21/22 as sys_i2c routed the PN532
    // onto a bus nothing ever started, so every PN532 request failed. As the user bus, Bruce's bus
    // HAL starts it on demand, as on the CYD.

    bruceConfigPins.irTx = 12;
    bruceConfigPins.irRx = 35;
    bruceConfigPins.rfTx = 13;
    bruceConfigPins.rfRx = 13;
    bruceConfigPins.rfModule = CC1101_SPI_MODULE;

    bruceConfigPins.outer_bus = {(gpio_num_t)18, (gpio_num_t)19, (gpio_num_t)23, GPIO_NUM_NC};
    // No microSD is fitted. The mount fails and Bruce uses LittleFS. These pins are free for a card later.
    bruceConfigPins.SDCARD_bus = {(gpio_num_t)18, (gpio_num_t)19, (gpio_num_t)23, (gpio_num_t)5};
    bruceConfigPins.CC1101_bus = {
        (gpio_num_t)18, (gpio_num_t)19, (gpio_num_t)23, (gpio_num_t)17, (gpio_num_t)13
    }; // sck, miso, mosi, cs, gdo0
    bruceConfigPins.NRF24_bus = {
        (gpio_num_t)18, (gpio_num_t)19, (gpio_num_t)23, GPIO_NUM_NC, GPIO_NUM_NC
    }; // NRF24 archived for the ESP32-S3 build
    bruceConfigPins.PN532_bus = {(gpio_num_t)18, (gpio_num_t)19, (gpio_num_t)23, GPIO_NUM_NC};

    hal_buttons_init(buttonsCfg(), 6);
}

// Menus for hardware this build lacks are compiled out by -DHANDHELD_DAQ (see the .ini).
void _post_setup_gpio() {
    hal_bright_attach(TFT_BL);
    hal_bright_set(TFT_BL, 100);
}

void _setBrightness(uint8_t brightval) { hal_bright_set(TFT_BL, brightval); }

void InputHandler(void) {
    checkPowerSaveTime();
    hal_buttons_poll_6(buttonsCfg());
}
