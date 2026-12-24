/* File Name: delta_can_example.ino
 * Developer: Athun Sunilkumar
 * Last work: 09DEC2026

 * Description: Arduino sketch to test the Delta ASDA A2 using CAN Protocol.

 * Works on Teensy, ESP32 and other Arduino boards. The CAN library is selected automatically:
 *   Teensy 3.x / 4.x -> <FlexCAN_T4.h> library (CAN2 - pin 0 CRX2, pin 1 CTX2).
 *   ESP32            -> <CAN.h> library by Sandeep Mistry (GPIO 26 TX, GPIO 27 RX with TJA1050 / SN65HVD230 transceiver).
 *   Other boards     -> <CAN.h> library by Sandeep Mistry with MCP2515 module (CS pin 10, INT pin 2).
 * Default settings for the Delta ASDA A2 - Setup CAN port with required baud rate (500kbps - default) using 'DELTA_BAUDRATE'.
 * Use the 'start_can()' function to initialize the CAN library for the selected board.
 * Use the 'asda.begin(can1)' command to start the library with required CAN port.
 * Use the 'asda.set_pulse_per_rotation(0x01, 1000)' command to set number of pulse for one rotation of motor with specific id(0x01) and it should be befor the motor is enabled.
 * Use the 'asda.homing_motor(0x01,5,1)' command to start homing with sensor with required speed(5) and homing acceleration(1) to specific motor id(0x01).
 * Use the 'asda.set_ready(0x01)' command to make the motor ready after homing is comleted with sensor detection.
 * Use the 'asda.set_speed(0x01,1000000), asda.set_acc(0x01,100) and asda.set_decc(0x01,100); ' commands to set moving speed, acceleration and deceleration to specific motor id(0x01).
 * Use the 'asda.send_position(0x01,1000)' command to give the absolute position value to the specific motor id(0x01).
 * Use the 'asda.start_motor(0x01)' command to start the motor movement to the position written to specific motor id(0x01).
 * Use the 'asda.read(frame)' command in loop to read the received CAN messages from the motor (homing started / completed).
 * After completing the homing and initilization you can give the absolute position through serial monitor as " *1000# ".
 */

/* ================= Board / CAN library selection ================= */


#if defined(TEENSYDUINO)

  #include <FlexCAN_T4.h>
  #define TEENSY_CAN_BUS  CAN2               
  FlexCAN_T4<TEENSY_CAN_BUS, RX_SIZE_256, TX_SIZE_16> can1;

#else

  #include <CAN.h>                                
  #if defined(ARDUINO_ARCH_ESP32)
    #define CAN_TX_PIN      26
    #define CAN_RX_PIN      27
  #else
    #define MCP2515_CS_PIN  10
    #define MCP2515_INT_PIN 2
    #define MCP2515_CLOCK   8E6                
  #endif
  auto &can1 = CAN;                              

#endif

#include <delta_asda_can.h>

#define MOTOR_ID  0x01

delta_asda_can asda;
uint8_t working_stage = 0;



bool start_can()
{
#if defined(TEENSYDUINO)
  can1.begin();
  can1.setBaudRate(DELTA_BAUDRATE);
  return true;

#elif defined(ARDUINO_ARCH_ESP32)
  can1.setPins(CAN_RX_PIN, CAN_TX_PIN);
  return can1.begin(DELTA_BAUDRATE);

#else
  can1.setPins(MCP2515_CS_PIN, MCP2515_INT_PIN);
  can1.setClockFrequency(MCP2515_CLOCK);
  return can1.begin(DELTA_BAUDRATE);
#endif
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



void can_sniff(const delta_can_frame_t &msg)
{
  uint8_t node_id = msg.id & 0x7F;
  uint8_t function_code = msg.id >> 4;

  if (function_code == 0x18)
  {
    if (working_stage == 0)
    {
      if ((msg.buf[0] == 0x7) && (msg.buf[1] == 0x2))  { Serial.println("node " + String(node_id) + " homing started"); }
      else if ((msg.buf[0] == 0x7) && (msg.buf[1] == 0x16)) { Serial.println("node " + String(node_id) + " homing completed"); initializing_motor(); working_stage = 1; }
    }
  }
}


void setup() {
  Serial.begin(115200);
  Serial.setTimeout(5);
  delay(1000);

  if (!start_can()) { Serial.println("Starting CAN failed!"); while (1) { delay(1000); } }
  Serial.println("CAN Initialized");

  asda.begin(can1, "DELTA_CAN_001");

  delay(500);
  asda.set_pulse_per_rotation(MOTOR_ID, 1000);
  delay(1000);
  asda.homing_motor(MOTOR_ID, 20, 1);
}

void loop() {
  delta_can_frame_t frame;
  while (asda.read(frame)) { can_sniff(frame); }   
  read_serial();
}
