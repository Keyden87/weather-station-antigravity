#define USER_SETUP_INFO "CYD 2.4"
#define USER_SETUP_LOADED

#define ST7789_DRIVER

#define TFT_WIDTH  240
#define TFT_HEIGHT 320

// For ESP32 - use TFT_eSPI's built-in ESP32 hardware SPI
#define TFT_MISO 19  // Not connected
#define TFT_MOSI 23
#define TFT_SCLK 18

// CYD 2.4" pins
#define TFT_CS   15  // Chip select control pin
#define TFT_DC   2   // Data Command control pin
#define TFT_RST  4   // Reset pin

// Backlight control pin
#define TFT_BL   27  // Backlight control pin
#define TFT_BACKLIGHT_ON HIGH  // HIGH to turn backlight on

// Color definitions
#define TFT_BLACK       0x0000
#define TFT_NAVY        0x000F
#define TFT_DARKGREEN   0x03E0
#define TFT_DARKCYAN    0x03EF
#define TFT_MAROON      0x7800
#define TFT_PURPLE      0x780F
#define TFT_OLIVE       0x7BE0
#define TFT_LIGHTGREY   0xD69A
#define TFT_DARKGREY    0x7BEF
#define TFT_BLUE        0x001F
#define TFT_GREEN       0x07E0
#define TFT_CYAN        0x07FF
#define TFT_RED         0xF800
#define TFT_MAGENTA     0xF81F
#define TFT_YELLOW      0xFFE0
#define TFT_WHITE       0xFFFF
#define TFT_ORANGE      0xFD20
#define TFT_GREENYELLOW 0xAFE5
#define TFT_PINK        0xFC18

// For better performance, enable only the fonts you need
#define LOAD_GLCD   // Font 1. Original Adafruit 8 pixel font
#define LOAD_FONT2  // Font 2. Small 16 pixel high font
#define LOAD_FONT4  // Font 4. Medium 26 pixel high font

// SPI frequency for TFT_eSPI
#define SPI_FREQUENCY  40000000

// Use hardware SPI
#define USE_HSPI_PORT

// ST7789 specific settings
#define TFT_RGB_ORDER TFT_RGB  // Color order (RGB or BGR)
#define TFT_INVERSION_ON

// Optional reduced SPI frequency for reading TFT
#define SPI_READ_FREQUENCY  20000000

// The ESP32 has 2 free SPI ports (VSPI and HSPI)
// By default, TFT_eSPI uses VSPI (the default for ESP32)
#define USE_HSPI_PORT

// For the ESP32 backlight control
#define TFT_BACKLIGHT_ON HIGH  // HIGH or LOW are options

// ST7789 specific commands
#define ST7789_NOP     0x00
#define ST7789_SWRESET 0x01
#define ST7789_RDDID   0x04
#define ST7789_RDDST   0x09

#define ST7789_SLPIN   0x10
#define ST7789_SLPOUT  0x11
#define ST7789_PTLON   0x12
#define ST7789_NORON   0x13

#define ST7789_INVOFF  0x20
#define ST7789_INVON   0x21
#define ST7789_DISPOFF 0x28
#define ST7789_DISPON  0x29

#define ST7789_CASET   0x2A
#define ST7789_RASET   0x2B
#define ST7789_RAMWR   0x2C
#define ST7789_RAMRD   0x2E

#define ST7789_PTLAR   0x30
#define ST7789_VSCRDEF 0x33
#define ST7789_COLMOD  0x3A
#define ST7789_MADCTL  0x36

// Color definitions for backwards compatibility
#define TFT_CASET ST7789_CASET
#define TFT_PASET ST7789_RASET
#define TFT_RAMWR ST7789_RAMWR
#define TFT_RAMRD ST7789_RAMRD
#define TFT_INVON ST7789_INVON
#define TFT_INVOFF ST7789_INVOFF
#define TFT_SWRST ST7789_SWRESET

// Optional reduced SPI frequency for reading TFT
#define SPI_READ_FREQUENCY  20000000

// The ESP32 has 2 free SPI ports (VSPI and HSPI)
// By default, TFT_eSPI uses VSPI (the default for ESP32)
#define USE_HSPI_PORT

// For the ESP32 backlight control
#define TFT_BACKLIGHT_ON HIGH  // HIGH or LOW are options
