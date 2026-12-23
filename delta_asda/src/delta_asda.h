#ifndef DELTA_ASDA_H
#define DELTA_ASDA_H

#if (ARDUINO >= 100)
 #include "Arduino.h"
#else
 #include "WProgram.h"
#endif

// Precompiled build: the implementation ships as a compiled .a, so the Arduino
// builder never sees the .cpp. These includes make it link the core libraries
// the compiled code depends on. Do not remove them.
#if defined(ESP32)
 #include <Preferences.h>
#endif
#include <EEPROM.h>


class DeltaAsdaLicense;


#define ASDA_HOMING_OK          0   
#define ASDA_HOMING_TIMEOUT     1  
#define ASDA_HOMING_ALARM       2   
#define ASDA_HOMING_COMM_ERROR  3   
#define ASDA_HOMING_NO_LICENSE  4   
#define ASDA_HOMING_DEFAULT_TIMEOUT_MS 60000UL

class delta_asda {
  public: 
    delta_asda(void);
    ~delta_asda();
    boolean begin(Stream* _streamPtr, const char* deviceId, Stream* licenseIO = &Serial);
    void deactivate(void);  
    void servo_on(uint8_t id);
    void servo_off(uint8_t id);
    void start_servo(uint8_t id);
    void write_pos(uint8_t id,uint32_t position,uint16_t speed);
    void set_home_pos(uint8_t id,int32_t position);
    void set_position_as(uint8_t id);
    void set_homing_mode_for_orgin(uint8_t id);
    uint8_t set_homing_mode_for_sensor(uint8_t id, uint32_t timeout_ms = ASDA_HOMING_DEFAULT_TIMEOUT_MS);
    uint8_t wait_homing_complete(uint8_t id, uint32_t timeout_ms = ASDA_HOMING_DEFAULT_TIMEOUT_MS);
    bool is_homing_completed(uint8_t id);
    bool read_register_16(uint8_t id, uint16_t address, uint16_t &value);
    void stop_motor(uint8_t id);
    void set_homing_speed(uint8_t id, uint16_t home_speed);
    uint32_t read_current_position(uint8_t id);
    #define DELTA_BAURDRATE 115200

  private:

    DeltaAsdaLicense* lic = nullptr;  
    bool licenseOk();                 

    void write_ascii(uint8_t value);
    void hexToDec(String hexString);
    void decToHexa_32_bit (int32_t decimalnum); 
    void decToHexa_16_bit (int16_t decimalnum);
    void read_serial_2_data();
    void write_register_16(uint8_t id, uint16_t address, uint16_t data);
  
    Stream* streamPtr;
    
    uint8_t homing_mode_address_H = 0x05;
    uint8_t homing_mode_address_L = 0x08;
    uint8_t homing_mode_orgin_set_data_H = 0x00;
    uint8_t homing_mode_orgin_set_data_L = 0x08;
    uint8_t homing_mode_for_sensor_data_H = 0x00;
    uint8_t homing_mode_for_sensor_data_L = 0x03;

    uint8_t write_function = 0x06;
    uint8_t read_function = 0x03;
    uint8_t continous_write_function =0x10;
    uint8_t continous_read_function = 0x03;

    uint8_t servo_on_register_H = 0x02;
    uint8_t servo_on_register_L = 0x3C;
    uint8_t servo_on_data_H = 0x00;
    uint8_t servo_on_data_L = 0x01;
    uint8_t servo_off_data_H = 0x00;
    uint8_t servo_off_data_L = 0x00;
    uint8_t trigger_position_address_H =0X05;
    uint8_t trigger_position_address_L =0X0E;
    uint8_t homing_trigger_data_H = 0x00;
    uint8_t homing_trigger_data_L = 0x00;

    uint8_t number_of_data_words_H =0x00;
    uint8_t number_of_data_words_L =0x02;
    uint8_t number_of_data_bytes =0x04;

    uint8_t current_position_address_H =0x05;
    uint8_t current_position_address_L =0x20;

    uint8_t path_0_start_address_H = 0x06;
    uint8_t path_0_start_address_L = 0x02;

    uint8_t path_1_start_address_H = 0x06;
    uint8_t path_1_start_address_L = 0x06;

    uint8_t path_1_trigger_data_H = 0x00;
    uint8_t path_1_trigger_data_L = 0x01;

    uint8_t homing_speed_address_H = 0x05;
    uint8_t homing_speed_address_L = 0x0A;
    uint16_t servo_status_address = 0x005C;   
    uint16_t trigger_position_address = 0x050E;
    uint16_t stop_positioning_data = 1000;  
    uint16_t status_home_bit = (1 << 8);     
    uint16_t status_alarm_bit = (1 << 6);     

    uint8_t speed_1_address_H = 0x05;
    uint8_t speed_1_address_L = 0x7A;


    uint8_t electronic_gear_ratio_address_H = 0x01;
    uint8_t electronic_gear_ratio_address_L = 0x58;

    uint8_t first_data_H ;
    uint8_t first_data_L ;
    uint8_t second_data_H ;
    uint8_t second_data_L ; 
    uint8_t decToHexa_16_bit_L;
    uint8_t decToHexa_16_bit_H;
    uint32_t current_position = 0;

    String start_bit = ":";
    String stop_bit = "\r\n";
    String read_current_position_data ="";
    String current_pos_data_1 = "";
    String current_pos_data_2 = "";
    
};
#endif
