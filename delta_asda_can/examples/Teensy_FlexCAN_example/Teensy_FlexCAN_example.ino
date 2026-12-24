/* File Name: Teensy_FlexCAN_example.ino
 * Developer: Athun Sunilkumar
 * Last work: 09DEC2026

 * Description: Arduino sketch to test the Delta ASDA A2 using CAN Protocol.

 * Teensy 4.0 is used for this project with <FlexCAN_T4.h> library. 
 * Default settings for the Delta ASDA A2 - Setup CAN port with required baud rate (500kbps - default).
 * Use the 'asda.begin(can1)' command to start the library with required CAN port.
 * Use the 'asda.set_pulse_per_rotation(0x01, 1000)' command to set number of pulse for one rotation of motor with specific id(0x01) and it should be befor the motor is enabled.
 * Use the 'asda.homing_motor(0x01,5,1)' command to start homing with sensor with required speed(5) and homing acceleration(1) to specific motor id(0x01).
 * Use the 'asda.set_ready(0x01)' command to make the motor ready after homing is comleted with sensor detection.
 * Use the 'asda.set_speed(0x01,1000000), asda.set_acc(0x01,100) and asda.set_decc(0x01,100); ' commands to set moving speed, acceleration and deceleration to specific motor id(0x01).
 * Use the 'asda.send_position(0x01,1000)' command to give the absolute position value to the specific motor id(0x01).
 * Use the 'asda.start_motor(0x01)' command to start the motor movement to the position written to specific motor id(0x01).
 * After completing the homing and initilization you can give the absolute position through serial monitor as " *1000# ".
 */

#include <FlexCAN_T4.h>
#include <delta_asda_can.h>


uint8_t working_stage =0;

delta_asda_can asda;
FlexCAN_T4<CAN2, RX_SIZE_256, TX_SIZE_16> can2;


void process_serial_data(String recieved_data)
{
  uint8_t starting_index_value = recieved_data.lastIndexOf("*");
  uint8_t end_index_value = recieved_data.lastIndexOf("#");
  if( (starting_index_value == 255)|| (end_index_value == 255) ){return;}
  uint32_t value_recieved = recieved_data.substring(starting_index_value + 1, end_index_value).toInt();
  Serial.println("moving motor 0x01 to " + String(value_recieved));
  asda.send_position(0x01,value_recieved);
  asda.start_motor(0x01);

}

void read_serial()
{
  if(Serial.available() > 0){ String recieved_data = Serial.readString(); process_serial_data(recieved_data); }
}


void initializing_motor()
{
  asda.set_ready(0x01);
  asda.set_speed(0x01,1000000);
  asda.set_acc(0x01,100);
  asda.set_decc(0x01,100);
  delay(500);
  Serial.println("Initializing completed");
}


void can_sniff(const CAN_message_t &msg) 
{
  uint8_t node_id = msg.id & 0x7F;
  uint8_t function_code = msg.id >> 4;

  if(function_code == 0x18)
  {
    if(working_stage == 0)
    {
      if( (msg.buf[0] == 0x7) && (msg.buf[1] == 0x2) ) { Serial.println("node " + String(node_id) + " homing started"); }
      else if( (msg.buf[0] == 0x7) && (msg.buf[1] == 0x16) ) { Serial.println("node " + String(node_id) + " homing completed"); initializing_motor(); working_stage =0;}
    }
  }

  //  Serial.println("Received CAN ID: 0x" + String(msg.id,HEX) + "  Data: " + String(msg.buf[0],HEX) + "  " + String(msg.buf[1],HEX) + "  " + String(msg.buf[2],HEX) + "  "  + String(msg.buf[3],HEX) + "  "  + String(msg.buf[4],HEX) + "  "  + String(msg.buf[5],HEX) + "  "  + String(msg.buf[6],HEX) + "  "  + String(msg.buf[7],HEX));
 
}




void setup() {
  Serial.begin(115200);
  Serial.setTimeout(5); 
  can2.begin();
  can2.setBaudRate(DELTA_BAUDRATE);
  can2.enableMBInterrupts();
  can2.onReceive(can_sniff);
  asda.begin(can2, "DELTA_CAN_001");
  delay(500);
  asda.set_pulse_per_rotation(0x01,1000);
  delay(1000);
  asda.homing_motor(0x01,20,1);
}

void loop() {
  read_serial();
}
