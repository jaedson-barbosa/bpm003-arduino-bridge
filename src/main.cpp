#include <Arduino.h>

// put function declarations here:
void set_forma(bool estado);
void set_fc(uint8_t index);
bool get_pistao_expand();
bool get_pistao_retrai();
bool get_pistola();

static const uint8_t pino_forma = A3;
static const uint8_t pinos_fc[4] = {A5, A4, A7, A6};

static const uint8_t pino_pistao_expand = A0;
static const uint8_t pino_pistao_retrai = A1;
static const uint8_t pino_pistola = A2;

enum Comando {
  SemForma,
  ComForma,
  PosBase,
  Pos1,
  Pos2,
  Pos3,
  PosUnknown, // between base and 1
  Unknown
};

Comando resolve_comando(String str) {
  if (str == "sem forma") return Comando::SemForma;
  if (str == "com forma") return Comando::ComForma;
  if (str == "pos base") return Comando::PosBase;
  if (str == "pos 1") return Comando::Pos1;
  if (str == "pos 2") return Comando::Pos2;
  if (str == "pos 3") return Comando::Pos3;
  if (str == "pos unknown") return Comando::PosUnknown;
  return Comando::Unknown;
}

void setup_outputs() {
  pinMode(pino_forma, OUTPUT);
  for (uint8_t i = 0; i < 4; i++) pinMode(pinos_fc[i], OUTPUT);
  set_forma(false);
  set_fc(4);
}

void setup_inputs() {
  pinMode(pino_pistao_expand, INPUT);
  pinMode(pino_pistao_retrai, INPUT);
  pinMode(pino_pistola, INPUT);
}

void setup() {
  setup_outputs();
  setup_inputs();
}

void processa_comando() {
  String comando_str = Serial.readString();
  Comando comando = resolve_comando(comando_str);
  switch (comando)
  {
  case Comando::SemForma:
    set_forma(false);
    break;
  case Comando::ComForma:
    set_forma(true);
    break;
  case Comando::PosBase:
    set_fc(0);
    break;
  case Comando::Pos1:
    set_fc(1);
    break;
  case Comando::Pos2:
    set_fc(2);
    break;
  case Comando::Pos3:
    set_fc(3);
    break;
  case Comando::PosUnknown:
    set_fc(4);
    break;
  default:
    Serial.println("comando desconhecido");
    break;
  }
}

#define N_INPUTS 3

static const char* inputs[N_INPUTS] = { "pistao expande", "pistao retrai", "pistola" };

void notify_input_change(uint8_t input_index, bool state) {
  Serial.print(inputs[input_index]);
  Serial.println(state ? "on" : "off");
}

void monitora_inputs() {
  static bool last_inputs[N_INPUTS] = {false};
  bool inputs[N_INPUTS] = {get_pistao_expand(), get_pistao_retrai(), get_pistola()};
  for (uint8_t i = 0; i < N_INPUTS; i++) {
    if (inputs[i] != last_inputs[i]) {
      notify_input_change(i, inputs[i]);
      last_inputs[i] = inputs[i];
    }
  }
}

void loop() {
  processa_comando();
  monitora_inputs();
}

void set_forma(bool estado) {
  digitalWrite(A3, !estado);
}

void set_fc(uint8_t index) {
  for (uint8_t i = 0; i < 4; i++)
    digitalWrite(pinos_fc[i], i == index);
}

bool get_pistao_expand() {
  return digitalRead(pino_pistao_expand);
}

bool get_pistao_retrai() {
  return digitalRead(pino_pistao_retrai);
}

bool get_pistola() {
  return digitalRead(pino_pistola);
}
