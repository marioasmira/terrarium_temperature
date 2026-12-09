#include <stdio.h>
#include <math.h>
#include "pico/stdlib.h"
#include "hardware/spi.h"
#include "hardware/gpio.h"
#include "pico/binary_info.h"

#define DEBUG 1

// Pin definitions for DHT
const uint DHT_PIN = 0;
const uint MAX_TIMINGS = 85;

// Pin definitions for LEDs and relay
const uint TEMP_LED = 2;
const uint HUM_LED = 3;
const uint RELAY_LED = 4;
const uint RELAY_PIN = 5;

// Structure to hold DHT readings
typedef struct {
    float humidity;
    float temp_celsius;
} dht_reading;

// Temperature and humidity constants
// SIGNAL constants are used to trigger the LEDs, while RANGE constants are used to control the relay.
const float TEMP_SIGNAL_LOW = 18.0;
const float TEMP_SIGNAL_HIGH = 28.0;
const float TEMP_RANGE_LOW = 18.0;
const float TEMP_RANGE_HIGH = 24.0;
const float HUM_SIGNAL_LOW = 80.0;

// Sleep durations for relay states
const uint32_t SLEEP_DURATION_RELAY_ACTIVE = 5000; // 5 seconds
const uint32_t SLEEP_DURATION_RELAY_INACTIVE = 30000; // 30 seconds

// Function to read from the DHT sensor
void read_from_dht(dht_reading *result);

// Function to write to the Max7219 display
static void write_register(uint8_t reg, uint8_t data);

// Function to display a number on the Max7219 display
// Modified to display a dot after the 2nd and 6th digits for better readability of humidity and temperature values.
void display_num(int32_t num);

// Function to clear the Max7219 display
void clear();

// This defines how many Max7219 modules we have cascaded together, in this case, just the one.
#define NUM_MODULES 1

// Max7219 command definitions
const uint8_t CMD_NOOP = 0;
const uint8_t CMD_DIGIT0 = 1; // Goes up to 8, for each line
const uint8_t CMD_DECODEMODE = 9;
const uint8_t CMD_BRIGHTNESS = 10;
const uint8_t CMD_SCANLIMIT = 11;
const uint8_t CMD_SHUTDOWN = 12;
const uint8_t CMD_DISPLAYTEST = 15;


int main()
{
    stdio_init_all();

    // Initialize GPIO pins for DHT sensor, relay, and LEDs
    gpio_init(DHT_PIN);
    gpio_init(RELAY_PIN);
    gpio_set_dir(RELAY_PIN, GPIO_OUT);
    gpio_init(TEMP_LED);
    gpio_set_dir(TEMP_LED, GPIO_OUT);
    gpio_init(HUM_LED);
    gpio_set_dir(HUM_LED, GPIO_OUT);
    gpio_init(RELAY_LED);
    gpio_set_dir(RELAY_LED, GPIO_OUT);
    
    // From the Max7219 example
    // This example will use SPI0 at 10MHz.
    spi_init(spi_default, 10 * 1000 * 1000);
    gpio_set_function(PICO_DEFAULT_SPI_SCK_PIN, GPIO_FUNC_SPI);
    gpio_set_function(PICO_DEFAULT_SPI_TX_PIN, GPIO_FUNC_SPI);
    // Make the SPI pins available to picotool
    bi_decl(bi_2pins_with_func(PICO_DEFAULT_SPI_TX_PIN, PICO_DEFAULT_SPI_SCK_PIN, GPIO_FUNC_SPI));
    // Chip select is active-low, so we'll initialise it to a driven-high state
    gpio_init(PICO_DEFAULT_SPI_CSN_PIN);
    gpio_set_dir(PICO_DEFAULT_SPI_CSN_PIN, GPIO_OUT);
    gpio_put(PICO_DEFAULT_SPI_CSN_PIN, 1);
    // Make the CS pin available to picotool
    bi_decl(bi_1pin_with_name(PICO_DEFAULT_SPI_CSN_PIN, "SPI CS"));

    // Send init sequence to device
    write_register(CMD_SHUTDOWN, 0);
    write_register(CMD_DISPLAYTEST, 0);
    write_register(CMD_SCANLIMIT, 7);
    write_register(CMD_DECODEMODE, 255);
    write_register(CMD_SHUTDOWN, 1);
    write_register(CMD_BRIGHTNESS, 1);

    clear();
    // To keep track of the relay state, we use a boolean variable. This is
    // important because we want to adjust the sleep duration based on whether
    // the relay is active or not.
    bool state_relay = false;
    // For the relay to start OFF, we set the relay pin to HIGH
    gpio_put(RELAY_PIN, 1);

    // Main loop to continuously read from the DHT sensor and control the relay and LEDs
    while (true) {
        // Read from the DHT sensor and store the readings in a dht_reading structure
        dht_reading reading;
        read_from_dht(&reading);

        if (DEBUG) {
            printf("Humidity = %.1f%%, Temperature = %.1fC\n",
                reading.humidity, reading.temp_celsius);
                printf("Relay is %s\n", state_relay ? "ON" : "OFF");
        }

        // Display the readings on the Max7219 display. The humidity is multiplied by 100000 and the temperature by 10 to convert them into integers for display purposes.
        display_num((int32_t)round(reading.humidity * 100000 + reading.temp_celsius * 10));

        // Control the relay based on the temperature readings. If the temperature is below TEMP_RANGE_LOW, the relay is activated. If it's above TEMP_RANGE_HIGH, the relay is deactivated.
        if (reading.temp_celsius < TEMP_RANGE_LOW) {
            gpio_put(RELAY_PIN, 0);
            gpio_put(RELAY_LED, 1);
            state_relay = true;
        } else if (reading.temp_celsius >= TEMP_RANGE_HIGH) {
            gpio_put(RELAY_PIN, 1);
            gpio_put(RELAY_LED, 0);
            state_relay = false;
        }

        // Control the LEDs based on the temperature and humidity readings. If the temperature is outside the range defined by TEMP_SIGNAL_LOW and TEMP_SIGNAL_HIGH, the TEMP_LED is turned on. If the humidity is below HUM_SIGNAL_LOW, the HUM_LED is turned on.
        if (reading.temp_celsius < TEMP_SIGNAL_LOW || reading.temp_celsius >= TEMP_SIGNAL_HIGH) {
            gpio_put(TEMP_LED, 1);
        } else {
            gpio_put(TEMP_LED, 0);
        }
        if (reading.humidity < HUM_SIGNAL_LOW) {
            gpio_put(HUM_LED, 1);
        } else {
            gpio_put(HUM_LED, 0);
        }

        // Adjust the sleep duration based on the relay state. If the relay is active, the program sleeps for 5 seconds; otherwise, it sleeps for 10 seconds. This allows for more frequent readings when the relay is active.
        if (state_relay) {
            sleep_ms(SLEEP_DURATION_RELAY_ACTIVE);
        } else {
            sleep_ms(SLEEP_DURATION_RELAY_INACTIVE);
        }
    }
}

// Function to read from the DHT sensor
void read_from_dht(dht_reading *result) {
    int data[5] = {0, 0, 0, 0, 0};
    uint last = 1;
    uint j = 0;

    gpio_set_dir(DHT_PIN, GPIO_OUT);
    gpio_put(DHT_PIN, 0);
    sleep_ms(18);
    gpio_set_dir(DHT_PIN, GPIO_IN);
    sleep_us(40);

    for (uint i = 0; i < MAX_TIMINGS; i++) {
        uint count = 0;
        while (gpio_get(DHT_PIN) == last) {
            count++;
            sleep_us(1);
            if (count == 255) break;
        }
        last = gpio_get(DHT_PIN);
        if (count == 255) break;

        if ((i >= 4) && (i % 2 == 0)) {
            data[j / 8] <<= 1;
            if (count > 46) data[j / 8] |= 1;
            j++;
        }
    }

    if ((j >= 40) && (data[4] == ((data[0] + data[1] + data[2] + data[3]) & 0xFF))) {
        result->humidity = (float) ((data[0] << 8) + data[1]) / 10;
        if (result->humidity > 100) {
            result->humidity = data[0];
        }
        result->temp_celsius = (float) (((data[2] & 0x7F) << 8) + data[3]) / 10;
        if (result->temp_celsius > 125) {
            result->temp_celsius = data[2];
        }
        if (data[2] & 0x80) {
            result->temp_celsius = -result->temp_celsius;
        }
    } else {
        printf("Bad data\n");
    }
}

// Functions to select the chip select (CS) pin for SPI communication
#ifdef PICO_DEFAULT_SPI_CSN_PIN
static inline void cs_select() {
    asm volatile("nop \n nop \n nop");
    gpio_put(PICO_DEFAULT_SPI_CSN_PIN, 0);  // Active low
    asm volatile("nop \n nop \n nop");
}
// Deselect the chip select (CS) pin for SPI communication
static inline void cs_deselect() {
    asm volatile("nop \n nop \n nop");
    gpio_put(PICO_DEFAULT_SPI_CSN_PIN, 1);
    asm volatile("nop \n nop \n nop");
}
#endif

// Function to write a value to a specific register of the Max7219 display
#if defined(spi_default) && defined(PICO_DEFAULT_SPI_CSN_PIN)
static void write_register(uint8_t reg, uint8_t data) {
    uint8_t buf[2];
    buf[0] = reg;
    buf[1] = data;
    cs_select();
    spi_write_blocking(spi_default, buf, 2);
    cs_deselect();
    sleep_ms(1);
}
#endif

// Function to display a number on the Max7219 display
void display_num(int32_t num)
{
    int digit = 7;
    while (digit >= 0) {
        if (digit == 6 || digit == 2) {
            write_register(CMD_DIGIT0 + digit, 128 + (num % 10)); // Display a dot
        } 
        else if ((digit == 0 && num == 0) || digit == 4) {
            write_register(CMD_DIGIT0 + digit, 15); // Display nothing if zero on left
        }
        else {
            write_register(CMD_DIGIT0 + digit, num % 10);
        }
        num /= 10;
        digit--;
    }        
}

// Function to clear the Max7219 display
void clear()
{
    for (int i=0;i<8;i++) {
        write_register(CMD_DIGIT0 + i, 0);
    }
}
