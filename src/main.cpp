#define ENABLE_MODBUS 1

#include <Arduino.h>

int serial_putc(char c, FILE *) 
{
  Serial.write(c);
  return c;
} 

void printf_begin(void)
{
  fdevopen(&serial_putc, 0);
}

#if ENABLE_MODBUS
// references:
// https://github.com/andresarmento/modbus-arduino
// https://github.com/vermut/arduino-ModbusSerial
#include <Modbus.h>
#include <ModbusSerial.h>
#endif

static const uint8_t COIL_MOLD_AVAILABLE = 100;
static const uint8_t COIL_POS_SWITCH[4] = {101, 102, 103, 104};

static const uint8_t ISTS_PISTON_EXPAND = 100;
static const uint8_t ISTS_PISTON_RETRACT = 101;

static const uint8_t HREG_PISTON_POSITION = 100;
static const uint8_t HREG_MOLD_STOCK = 101;
static const uint8_t HREG_LOOP_INTERVAL = 102;

static const uint8_t out_pin_mold_available = A3;
static const uint8_t out_pin_pos_switch[4] = {A5, A4, A7, A6};

static const uint8_t in_piston_expand = A0;
static const uint8_t in_piston_retract = A1;

static const uint8_t INITIAL_MOLD_AVAILABLE_STOCK = 8;
static int8_t piston_position = 0; // vary from 0 to 100
static const int8_t pos_switch_positions[4] = {0, 33, 66, 100};


void setup_inputs()
{
  pinMode(in_piston_expand, INPUT);
  pinMode(in_piston_retract, INPUT);
}

void setup_outputs()
{
  pinMode(out_pin_mold_available, OUTPUT);
  for (uint8_t i = 0; i < 4; i++)
    pinMode(out_pin_pos_switch[i], OUTPUT);
}

#if ENABLE_MODBUS

ModbusSerial mb;

void setup_modbus()
{
  mb.config(&Serial, 115200, SERIAL_8N1);
  mb.setSlaveId(10);
  mb.addCoil(COIL_MOLD_AVAILABLE);
  for (uint8_t i = 0; i < 4; i++)
    mb.addCoil(COIL_POS_SWITCH[i]);
  mb.addIsts(ISTS_PISTON_EXPAND);
  mb.addIsts(ISTS_PISTON_RETRACT);
  mb.addHreg(HREG_PISTON_POSITION);
  mb.addHreg(HREG_MOLD_STOCK, INITIAL_MOLD_AVAILABLE_STOCK);
  mb.addHreg(HREG_LOOP_INTERVAL);
}

#endif

void setup()
{
  Serial.begin(115200);
  printf_begin();
  setup_inputs();
  setup_outputs();
#if ENABLE_MODBUS
  setup_modbus();
#endif
}

void update_piston_position(bool expand, bool retract);
void update_mold_available_stock();
void update_mold_available_outputs();
void update_pos_switch_outputs();
#if ENABLE_MODBUS
void update_modbus_ios();
#else
void print_state();
#endif

bool piston_expand_state = false;
bool piston_retract_state = false;

void loop()
{
  piston_expand_state = digitalRead(in_piston_expand);
  piston_retract_state = digitalRead(in_piston_retract);
  update_piston_position(piston_expand_state, piston_retract_state);
  update_mold_available_stock();
  update_mold_available_outputs();
  update_pos_switch_outputs();
#if ENABLE_MODBUS
  update_modbus_ios();
#else
  print_state();
#endif
}

// pace defined in ms/cm - millisecond per centimer
const uint8_t piston_expand_pace = 100;
const uint8_t piston_retract_pace = 50;

void update_piston_position(bool expand, bool retract)
{
  static unsigned long last_time = 0;
  unsigned long time = millis();
  uint8_t delta_t = time - last_time;
  if (expand && piston_position >= 100 || retract && piston_position <= 0 || (expand == retract))
  {
  }
  else if (expand && delta_t >= piston_expand_pace)
  {
    piston_position++;
    last_time = time;
  }
  else if (retract && delta_t >= piston_retract_pace)
  {
    piston_position--;
    last_time = time;
  }
}

// remove one mold from stock after each piston cycle
void update_mold_available_stock()
{
  static bool has_piston_expanded = false;
  uint8_t mold_available_stock = mb.Hreg(HREG_MOLD_STOCK);
  if (!mold_available_stock)
    return;

  if (has_piston_expanded && piston_position == 0)
  {
    has_piston_expanded = false;
    mb.Hreg(HREG_MOLD_STOCK, mold_available_stock - 1);
  }
  else if (piston_position >= 20)
  {
    has_piston_expanded = true;
  }
}

static bool mold_available_state = false;
static bool pos_switch_state[4] = {0};

void update_mold_available_outputs()
{
  mold_available_state = mb.Hreg(HREG_MOLD_STOCK) > 0;
  digitalWrite(out_pin_mold_available, mold_available_state);
}

void update_pos_switch_outputs()
{
  for (uint8_t i = 0; i < 4; i++)
  {
    pos_switch_state[i] = abs(piston_position - pos_switch_positions[i]) < 15;
    digitalWrite(out_pin_pos_switch[i], pos_switch_state[i]);
  }
}

#if ENABLE_MODBUS

void update_modbus_ios()
{
  static unsigned long last_time = millis();
  unsigned long now = millis();
  mb.task();
  mb.Coil(COIL_MOLD_AVAILABLE, mold_available_state);
  for (uint8_t i = 0; i < 4; i++)
    mb.Coil(COIL_POS_SWITCH[i], pos_switch_state[i]);
  mb.Ists(ISTS_PISTON_EXPAND, piston_expand_state);
  mb.Ists(ISTS_PISTON_RETRACT, piston_retract_state);
  mb.Hreg(HREG_PISTON_POSITION, piston_position);
  mb.Hreg(HREG_LOOP_INTERVAL, now - last_time);
  last_time = now;
}

#else

void print_state()
{
  printf("%u %u %u %u %u %u %u\n",
         piston_expand_state, piston_retract_state,
         mold_available_state, pos_switch_state[0],
         pos_switch_state[1], pos_switch_state[2],
         pos_switch_state[3], pos_switch_state[4]);
}

#endif
