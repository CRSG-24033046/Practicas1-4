
#include <Arduino.h>

// Definición de pines
const int PIN_LED = 2;
const int PIN_BOTON_ON = 4;
const int PIN_BOTON_OFF = 5;

void setup() {
  // Configurar LED como salida
  pinMode(PIN_LED, OUTPUT);

  // Configurar botones con resistencia Pull-Up interna
  pinMode(PIN_BOTON_ON, INPUT_PULLUP);
  pinMode(PIN_BOTON_OFF, INPUT_PULLUP);

  // Iniciar con el LED apagado
  digitalWrite(PIN_LED, LOW);
}

void loop() {
  // Leer el estado de los botones
  int estadoBotonON = digitalRead(PIN_BOTON_ON);
  int estadoBotonOFF = digitalRead(PIN_BOTON_OFF);

  // Encender el LED al presionar el botón ON
  if (estadoBotonON == LOW) {
    digitalWrite(PIN_LED, HIGH);
  }

  // Apagar el LED al presionar el botón OFF
  if (estadoBotonOFF == LOW) {
    digitalWrite(PIN_LED, LOW);
  }

  delay(50);
}
