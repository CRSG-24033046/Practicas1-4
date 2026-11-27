// Definición de pines para el ESP32
const int PIN_LED = 2;       // Pin del LED (GPIO 2)
const int PIN_BOTON_ON = 4;  // Pin del botón para encender (GPIO 4)
const int PIN_BOTON_OFF = 5; // Pin del botón para apagar (GPIO 5)

void setup() {
  // Configuración del LED como salida
  pinMode(PIN_LED, OUTPUT);
  
  // Configuración de los botones con resistencia PULLUP interna.
  // En estado reposo el pin lee HIGH (3.3V). Al presionar lee LOW (GND).
  pinMode(PIN_BOTON_ON, INPUT_PULLUP);
  pinMode(PIN_BOTON_OFF, INPUT_PULLUP);

  // Inicializar el LED apagado al arrancar
  digitalWrite(PIN_LED, LOW);
}

void loop() {
  // Lectura del estado de los botones
  int estadoBotonON = digitalRead(PIN_BOTON_ON);
  int estadoBotonOFF = digitalRead(PIN_BOTON_OFF);

  // Si se presiona el botón ON (detecta LOW), encendemos el LED
  if (estadoBotonON == LOW) {
    digitalWrite(PIN_LED, HIGH);
  }

  // Si se presiona el botón OFF (detecta LOW), apagamos el LED
  if (estadoBotonOFF == LOW) {
    digitalWrite(PIN_LED, LOW);
  }

  // Pequeña pausa para evitar rebotes de lectura (debounce)
  delay(50);
}