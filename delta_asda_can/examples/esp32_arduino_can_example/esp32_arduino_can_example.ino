/* File Name: esp32_arduino_can_example.ino
 * Developer: Athun Sunilkumar
 * Last work: 09DEC2026

 * Description: Arduino sketch to test the Delta ASDA A2 using CAN Protocol.

 * ESP32 is used for this project with <CAN.h> library. 
 * Default settings for the Delta ASDA A2 - Setup CAN port with required baud rate (500kbps - default).
 * Use the 'asda.begin(can_send)' command to start the library with required CAN port.
 * Use the 'asda.set_pulse_per_rotation(0x01, 1000)' command to set number of pulse for one rotation of motor with specific id(0x01) and it should be befor the motor is enabled.
 * Use the 'asda.homing_motor(0x01,5,1)' command to start homing with sensor with required speed(5) and homing acceleration(1) to specific motor id(0x01).
 * Use the 'asda.set_ready(0x01)' command to make the motor ready after homing is comleted with sensor detection.
 * Use the 'asda.set_speed(0x01,1000000), asda.set_acc(0x01,100) and asda.set_decc(0x01,100); ' commands to set moving speed, acceleration and deceleration to specific motor id(0x01).
 * Use the 'asda.send_position(0x01,1000)' command to give the absolute position value to the specific motor id(0x01).
 * Use the 'asda.start_motor(0x01)' command to start the motor movement to the position written to specific motor id(0x01).
 * After completing the homing and initilization you can give the absolute position through serial monitor as " *1000# ".
 */

#include <CAN.h>
#include <delta_asda_can.h>

#define TX_GPIO_NUM   26
#define RX_GPIO_NUM   27
#define MOTOR_ID      0x01

delta_asda_can asda;

uint8_t working_stage = 0;
volatile bool    homing_started_flag   = false;
volatile bool    homing_completed_flag = false;
volatile uint8_t event_node_id         = 0;


bool can_send(uint32_t id, const uint8_t *data, uint8_t len)
{
  if (!CAN.beginPacket(id)) { return false; }
  CAN.write(data, len);
  return CAN.endPacket() == 1;
}


void can_sniff(int packetSize)
{
  (void)packetSize;
  if (CAN.packetRtr()) { return; }

  uint32_t id = CAN.packetId();
  uint8_t buf[8] = {0};
  uint8_t len = 0;
  while (CAN.available() && len < 8) { buf[len++] = (uint8_t)CAN.read(); }

  uint8_t node_id = id & 0x7F;
  uint8_t function_code = id >> 4;

  if ((function_code == 0x18) && (len >= 2) && (buf[0] == 0x07))
  {
    if (buf[1] == 0x02)      { event_node_id = node_id; homing_started_flag = true; Serial.println("node " + String(node_id) + " homing started"); }
    else if (buf[1] == 0x16) { event_node_id = node_id; homing_completed_flag = true; Serial.println("node " + String(node_id) + " homing completed");}
  }
}


void process_serial_data(String recieved_data)
{
  int starting_index_value = recieved_data.lastIndexOf("*");
  int end_index_value = recieved_data.lastIndexOf("#");
  if ((starting_index_value < 0) || (end_index_value < 0)) { return; }
  uint32_t value_recieved = recieved_data.substring(starting_index_value + 1, end_index_value).toInt();
  Serial.println("moving motor " + String(MOTOR_ID) + " to " + String(value_recieved));
  asda.send_position(MOTOR_ID, value_recieved);
  asda.start_motor(MOTOR_ID);
}

void read_serial()
{
  if (Serial.available() > 0) { String recieved_data = Serial.readString(); process_serial_data(recieved_data); }
}



void initializing_motor()
{
  asda.set_ready(MOTOR_ID);
  asda.set_speed(MOTOR_ID, 1000000);
  asda.set_acc(MOTOR_ID, 100);
  asda.set_decc(MOTOR_ID, 100);
  delay(500);
  Serial.println("Initializing completed");
}


void handle_can_events()
{
  if (homing_started_flag) {
    homing_started_flag = false;
    Serial.println("node " + String(event_node_id) + " homing started");
  }
  if (homing_completed_flag) {
    homing_completed_flag = false;
    if (working_stage == 0) {
      Serial.println("node " + String(event_node_id) + " homing completed");
      initializing_motor();
      working_stage = 1;
    }
  }
}


void setup() {
  Serial.begin(115200);
  Serial.setTimeout(5);
  delay(1000);

  CAN.setPins(RX_GPIO_NUM, TX_GPIO_NUM);
  if (!CAN.begin(DELTA_BAUDRATE)) { Serial.println("Starting CAN failed!"); while (1); }
  else { Serial.println("CAN Initialized"); }

  CAN.onReceive(can_sniff);

  asda.begin(can_send, "DELTA_CAN_001");

  delay(500);
  asda.set_pulse_per_rotation(MOTOR_ID, 1000);
  delay(1000);
  asda.homing_motor(MOTOR_ID, 20, 1);
}

void loop() {
  handle_can_events();
  read_serial();
}
