/* File Name: sample_code.ino
 * Developer: Athun Sunilkumar
 * Last work: 10DEC2026

 * Description: Arduino sketch to test the Delta ASDA A2.

 * Default settings for the Delta ASDA A2 are a 115200(DELTA_BAURDRATE) serial baud rate
 * Use the 'asda.begin(&DELTA_SERIAL)' command to start the library with required serial port.
 * Use the 'asda.begin(&DELTA_SERIAL,"MOTOR001")' command to start it.
 * Use the 'asda.servo_off(0x01)' command to turn off and 'asda.servo_on(0x01)' to turn on the servo with specific id(0x01).
 * Use the 'asda.write_pos(0x01,5000,1500)' command to write the position(5000) and speed(1500) to specific motor id(0x01).
 * Use the 'asda.start_servo(0x01)' command to start the motor to the written position.
 * Use the 'asda.read_current_position(0x01)' command to read the position from specific id(0x01).
 * Use the 'asda.set_homing_mode_for_sensor(0x01)' command to home drive id(0x01) to the home sensor (ORGP).
 */


#include <delta_asda.h>
#define DELTA_SERIAL Serial2

delta_asda asda;

void setup() {
  Serial.begin(115200);  
  DELTA_SERIAL.begin(DELTA_BAURDRATE);
  DELTA_SERIAL.setTimeout(5);
  asda.begin(&DELTA_SERIAL,"MOTOR001");  
  delay(1000);
  asda.servo_off(0x01);
  delay(1000);
  asda.servo_on(0x01);
  delay(500);
  asda.set_homing_mode_for_orgin(0x01);
  asda.set_home_pos(0x01,0);
  asda.set_position_as(0x01);
}

void loop() {
  asda.write_pos(0x01,5000,1500);
  asda.start_servo(0x01);
  while(asda.read_current_position(0x01) < 5000){delay(1); yield();}
  asda.write_pos(0x01,0,1500);
  asda.start_servo(0x01);
  while(asda.read_current_position(0x01) > 0){delay(1); yield();}
}
