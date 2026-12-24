#ifndef DELTA_ASDA_CAN_H
#define DELTA_ASDA_CAN_H

#include <Arduino.h>

/*
 * Delta ASDA (A2 / A3 / B3) CANopen helper library
 *
 * Ways to connect the library to a CAN bus:
 *   1. asda.begin(can1)  - pass your CAN object (the sketch starts it first):
 *        - Teensy 3.x / 4.x : FlexCAN_T4 object               <FlexCAN_T4.h>
 *        - Any board        : arduino-CAN object (CAN)          <CAN.h> by Sandeep Mistry
 *                             (ESP32 built-in CAN, or MCP2515 module on AVR / SAMD / ...)
 *   2. ESP32 only: asda.begin(tx_pin, rx_pin [, baud]) - library starts the built-in TWAI driver
 *                  asda.begin()                        - TWAI driver already started by sketch
 *   3. Any board : asda.begin(send_function)           - your own send function, any CAN library
 */

#if defined(__IMXRT1062__) || defined(__MK20DX256__) || defined(__MK64FX512__) || defined(__MK66FX1M0__) || defined(TEENSYDUINO)
  #define DELTA_ASDA_TEENSY
  #include <FlexCAN_T4.h>
#elif (defined(ARDUINO_ARCH_ESP32) || defined(ESP32)) && defined(__has_include)
  #if __has_include("driver/twai.h")
    #define DELTA_ASDA_ESP32
    #include "driver/twai.h"
    // Precompiled build: the .cpp is shipped as a compiled archive, so these
    // includes make the Arduino builder link the libraries it depends on.
    #include <EEPROM.h>
    #include <Preferences.h>
  #else
    #define DELTA_ASDA_GENERIC
  #endif
#else
  #define DELTA_ASDA_GENERIC
#endif

#ifndef DELTA_BAUDRATE
  #define DELTA_BAUDRATE 500000
#endif

// User supplied send function: send one standard (11-bit) data frame, return true on success
typedef bool (*delta_can_send_fn)(uint32_t id, const uint8_t *data, uint8_t len);

// Board-independent CAN frame used by read()
struct delta_can_frame_t {
  uint32_t id;
  uint8_t  len;
  uint8_t  buf[8];
};

class DeltaAsdaLicense;   // licensing engine (defined in the .cpp)

class delta_asda_can {
  public:
    delta_asda_can(void);
    ~delta_asda_can(void);

    // Every begin() takes the device's licence ID and starts the CAN transport.
    // Returns false only if the CAN transport or the device ID failed to start.

#if defined(DELTA_ASDA_TEENSY)
    // Teensy: pass an already started FlexCAN_T4 object (any bus CAN1 / CAN2 / CAN3)
    bool begin(FlexCAN_T4_Base &port, const char* deviceId, Stream &licenseIO = Serial);
#endif

    // Any board: pass an already started arduino-CAN object, e.g. asda.begin(CAN, "MOTOR001");
    // (works with any object that has beginPacket / write / endPacket / parsePacket / packetId / read)
    template <typename T, typename = decltype(((T*)nullptr)->beginPacket(0))>
    bool begin(T &port, const char* deviceId, Stream &licenseIO = Serial)
    {
      _ctx = &port;
      _tx  = &arduino_can_tx<T>;
      _rx  = &arduino_can_rx<T>;
      _ready = true;
      return start_license(deviceId, licenseIO);
    }

#if defined(DELTA_ASDA_ESP32)
    // ESP32: library installs and starts the TWAI driver on the given pins.
    // baudrate: 125000, 250000, 500000 (default) or 1000000
    bool begin(int tx_pin, int rx_pin, const char* deviceId, uint32_t baudrate = DELTA_BAUDRATE, Stream &licenseIO = Serial);
    // ESP32: use this if you installed/started the TWAI driver yourself
    bool begin(const char* deviceId, Stream &licenseIO = Serial);
    void end(void);
#endif

    // Any board: send frames through your own function, e.g. asda.begin(can_send, "MOTOR001");
    // read() is not available in this mode - receive with your CAN library's own functions.
    bool begin(delta_can_send_fn send_fn, const char* deviceId, Stream &licenseIO = Serial);

    // ---- Licensing helpers (optional) ---------------------------------------
    // Activation and run-time tracking are handled inside the library, so the
    // sketch does not need to call anything in loop().
    // Lock the device until a new key is entered.
    void deactivate(void);
    // true while the device is licensed and allowed to run.
    bool license_valid(void);
    // Direct access to the licensing object (null before begin()).
    DeltaAsdaLicense* license(void) { return lic; }

    // Read one received frame (non-blocking). Returns true if a frame was read.
    bool read(delta_can_frame_t &frame);

    void set_ready(uint32_t id);
    void stop_motor(uint32_t id);
    void start_motor(uint32_t id);
    void enable_speed_mode(uint32_t id);
    void enable_position_mode(uint32_t id);
    void set_acc(uint32_t id, uint32_t acc_value);
    void set_decc(uint32_t id, uint32_t decc_value);
    void set_speed(uint32_t id, uint32_t speed_value);
    void set_homing_acc(uint32_t id, uint32_t acc_value);
    void set_homing_speed(uint32_t id, uint32_t speed_value);
    void send_position(uint32_t id, uint32_t position_value);
    void set_pulse_per_rotation(uint32_t id, uint32_t pulse_per_rotation);
    void homing_motor(uint32_t id, uint32_t homing_speed, uint32_t homing_acc);

  private:
    typedef bool (*tx_fn_t)(void *ctx, uint32_t id, const uint8_t *data, uint8_t len);
    typedef bool (*rx_fn_t)(void *ctx, delta_can_frame_t &frame);

    DeltaAsdaLicense *lic = nullptr;   // the licensing engine (created by begin())
    bool              licenseOk();     // true if allowed to transmit now
    bool              start_license(const char* deviceId, Stream &io);  // create + wait for a valid key

    bool              _ready;
    void             *_ctx;      // CAN object (or this) used by _tx / _rx
    tx_fn_t           _tx;
    rx_fn_t           _rx;
    delta_can_send_fn _userSend;
#if defined(DELTA_ASDA_ESP32)
    bool              _ownsDriver;
#endif

    // ---- transport back-ends ----
    static bool user_tx(void *ctx, uint32_t id, const uint8_t *data, uint8_t len);
#if defined(DELTA_ASDA_TEENSY)
    static bool flexcan_tx(void *ctx, uint32_t id, const uint8_t *data, uint8_t len);
    static bool flexcan_rx(void *ctx, delta_can_frame_t &frame);
#endif
#if defined(DELTA_ASDA_ESP32)
    static bool twai_tx(void *ctx, uint32_t id, const uint8_t *data, uint8_t len);
    static bool twai_rx(void *ctx, delta_can_frame_t &frame);
#endif

    template <typename T>
    static bool arduino_can_tx(void *ctx, uint32_t id, const uint8_t *data, uint8_t len)
    {
      T &port = *static_cast<T *>(ctx);
      if (!port.beginPacket((int)id)) { return false; }
      port.write(data, len);
      return port.endPacket() == 1;
    }

    template <typename T>
    static bool arduino_can_rx(void *ctx, delta_can_frame_t &frame)
    {
      T &port = *static_cast<T *>(ctx);
      int size = port.parsePacket();
      if (size <= 0)          { return false; }
      if (port.packetRtr())   { return false; }
      frame.id  = (uint32_t)port.packetId();
      frame.len = 0;
      memset(frame.buf, 0, 8);
      while (port.available() && frame.len < 8) { frame.buf[frame.len++] = (uint8_t)port.read(); }
      return true;
    }

    // low level helpers
    bool write_frame(uint32_t can_id, const uint8_t data[8]);
    void write_sdo_u32(uint32_t node_id, uint8_t cmd, uint16_t index, uint8_t sub_index, uint32_t value);

    static const uint8_t stop_parameter[8];
    static const uint8_t start_motor_parameter[8];
    static const uint8_t enable_speed_mode_parameter[8];
    static const uint8_t enable_position_mode_parameter[8];
    static const uint8_t ready_parameters[4][8];
    static const uint8_t homing_parameters_for_motor[11][8];
};

#endif
