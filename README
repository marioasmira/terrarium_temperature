# Terrarium temperature controller

A dedicated automated temperature and humidity monitoring system for a terrarium, powered by a Raspberry Pi Pico.
This project provides real-time environmental data visualization and automated temperature control via a heating pad.
Base on the examples provided in the [pico-examples](https://github.com/raspberrypi/pico-examples) repository; more specifically, the [max7219_8x7seg_spi](https://github.com/raspberrypi/pico-examples/tree/master/spi/max7219_8x7seg_spi) and [dht_sensor](https://github.com/raspberrypi/pico-examples/tree/master/gpio/dht_sensor) examples.
The DHT example required some modifications following an issue on GitHub [here](https://github.com/raspberrypi/pico-examples/issues/11).

## Features

- **Real-time Monitoring:** Continuously measures temperature and humidity using a DHT22 sensor.
- **Display:** Live data on two 4-digit 7-segment displays.
- **Automated heating:** Automatically toggles a heating pad via a relay based on pre-defined temperature thresholds.
- **Visual alerts with LEDs:**

    - **Red:** Signals when temperature needs attention; both if the temperature is too cold (below minimum) or too hot (above maximum).
    - **Blue:** Signals when humidity levels need attention; if humidity falls below the target threshold.
    - **Yellow:** Indicates whether the heating pad is currently active.

## Hardware used

- **Microcontroller:** Raspberry Pi Pico
- **Sensors:** DHT22 Temperature & humidity Sensor
- **Display:** 2x 4-digit 7-segment displays (driven by a MAX7219 IC)
- **Actuators:** Relay board for heating pad control
- **Indicators:**

    - Red LED (Temperature alerts)
    - Blue LED (Low humidity alert)
    - Yellow LED (Heating status)

- **Passive Components:**

    - Resistors (47k $\Omega$ for Max7219, various 10 $\Omega$ - 100 $\Omega$ for LEDs)
    - Capacitors (0.1 $\mu$ F, 10 $\mu$ F)

## Logic & Configuration

The system operates on the following logic:

- **Humidity:** Blue LED turns ON if humidity is below 80%.
- **Temperature:** Red LED turns ON if temperature is $< 18^\circ\text{C}$ or $\ge 28^\circ\text{C}$.
- **Heating control:**

    - **ON:** Heating pad activates when temperature drops below $18^\circ\text{C}$ (Yellow LED turns ON).
    - **OFF:** Heating pad deactivates when temperature reaches $\ge 24^\circ\text{C}$ (Yellow LED turns OFF).

- **Faster response when active:** the program will update every 30 seconds when the heating pad is OFF, and every 5 seconds when the heating pad is ON.

## Parameters

SPI for the Max7219 IC uses the default pins in the Raspberry Pi Pico.
Parameters to change at the top of the file:

- **DHT:**
    - **DHT_PIN**, default 0
    - **MAX_TIMINGS**, default 85 (from the example)

- **LEDs and relay:**
    - **TEMP_LED**, default 2
    - **HUM_LED**, default 3
    - **RELAY_LED**, default 4
    - **RELAY_PIN**, default 5

- **Thresholds:**
    - **TEMP_SIGNAL_LOW**, default 18.0
    - **TEMP_SIGNAL_HIGH**, default 28.0
    - **TEMP_RANGE_LOW**, default 18.0
    - **TEMP_RANGE_HIGH**, default 24.0
    - **HUM_SIGNAL_LOW**, default 80.0

- **Update intervals:**
    - **SLEEP_DURATION_RELAY_ACTIVE**, default 5000 (milliseconds)
    - **SLEEP_DURATION_RELAY_INACTIVE**, default 30000 (milliseconds)
