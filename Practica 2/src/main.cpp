#include <Arduino.h>
#include <LiquidCrystal.h>
#include <math.h>

// Conecto la LCD en modo de cuatro bits.
// El orden es RS, E, D4, D5, D6 y D7.
LiquidCrystal lcd(13, 14, 27, 26, 25, 33);

// Estos pines corresponden a la distribución final del circuito.
const byte BOTON_ON    = 16;  // RX2
const byte BOTON_MODO  = 17;  // TX2
const byte BOTON_SUBIR = 21;
const byte BOTON_BAJAR = 22;

const byte LED_ON     = 19;
const byte LED_MAXIMO = 23;
const byte LED_MINIMO = 18;

const byte RELE_LLENADO = 4;
const byte RELE_VACIADO = 5;

const byte TRIG = 32;
const byte ECHO = 34;  // Lo conecto mediante el divisor de voltaje.

// Estos valores son ejemplos y los sustituyo por mis mediciones.
// El sensor queda fijo arriba del recipiente, mirando al agua.
const float DISTANCIA_VACIO_CM = 30.0;
const float DISTANCIA_LLENO_CM = 5.0;
const float CAPACIDAD_UTIL_L   = 3.0;

// Aquí defino cómo se activa mi módulo de relés.
// Si mi módulo se activa con HIGH, cambio esta constante a false.
const bool RELES_ACTIVOS_EN_LOW = true;

// Ajusto los límites en pasos de un punto porcentual.
// Mantengo una diferencia mínima para evitar límites iguales.
const int PASO_PORCENTAJE = 1;
const int SEPARACION_MINIMA = 5;

int nivelMaximo = 80;
int nivelMinimo = 20;

// Dejo un intervalo con ambas bombas apagadas al cambiar de bomba.
const unsigned long PAUSA_CAMBIO_MS = 500;
const unsigned long INTERVALO_SENSOR_MS = 250;
const unsigned long INTERVALO_LCD_MS = 300;

bool sistemaEncendido = false;
bool editarMaximo = true;
bool lecturaValida = false;
bool faseDefinida = false;
bool llenando = true;

float porcentaje = 0.0;
float litros = 0.0;

// Los LED de límite muestran el último extremo alcanzado.
// Al llegar al otro extremo cambio el indicador.
bool llegoMaximo = false;
bool llegoMinimo = false;

unsigned long ultimaLectura = 0;
unsigned long ultimaPantalla = 0;

// Identifico cada posible estado de las bombas.
const byte NINGUNA = 0;
const byte LLENADO = 1;
const byte VACIADO = 2;

byte bombaActual = NINGUNA;
unsigned long instanteApagado = 0;

// Guardo el estado de cada botón para eliminar los rebotes.
// Así una pulsación se cuenta una sola vez.
struct Boton {
  byte pin;
  bool ultimaLectura;
  bool estadoEstable;
  unsigned long ultimoCambio;
};

Boton botonOn    = {BOTON_ON,    HIGH, HIGH, 0};
Boton botonModo  = {BOTON_MODO,  HIGH, HIGH, 0};
Boton botonSubir = {BOTON_SUBIR, HIGH, HIGH, 0};
Boton botonBajar = {BOTON_BAJAR, HIGH, HIGH, 0};

bool pulsado(Boton &boton);

// Compruebo que mis datos de calibración tengan sentido.
bool calibracionCorrecta() {
  return DISTANCIA_VACIO_CM > DISTANCIA_LLENO_CM
         && DISTANCIA_LLENO_CM >= 2.0
         && DISTANCIA_VACIO_CM <= 400.0
         && CAPACIDAD_UTIL_L > 0.0;
}

// Esta función adapta la orden al tipo de entrada del relé.
void escribirRele(byte pin, bool activar) {
  if (RELES_ACTIVOS_EN_LOW) {
    digitalWrite(pin, activar ? LOW : HIGH);
  } else {
    digitalWrite(pin, activar ? HIGH : LOW);
  }
}

// Siempre apago ambos relés antes de permitir un cambio de bomba.
void apagarBombas() {
  escribirRele(RELE_LLENADO, false);
  escribirRele(RELE_VACIADO, false);

  if (bombaActual != NINGUNA) {
    instanteApagado = millis();
  }

  bombaActual = NINGUNA;
}

// Impido que la bomba de llenado y la de vaciado trabajen juntas.
void controlarBombas(byte bombaSolicitada) {
  if (bombaSolicitada == NINGUNA) {
    apagarBombas();
    return;
  }

  if (bombaSolicitada == bombaActual) {
    return;
  }

  if (bombaActual != NINGUNA) {
    apagarBombas();
    return;
  }

  // Durante esta pausa las dos bombas permanecen apagadas.
  if (millis() - instanteApagado < PAUSA_CAMBIO_MS) {
    return;
  }

  escribirRele(RELE_LLENADO, false);
  escribirRele(RELE_VACIADO, false);

  if (bombaSolicitada == LLENADO) {
    escribirRele(RELE_LLENADO, true);
  } else {
    escribirRele(RELE_VACIADO, true);
  }

  bombaActual = bombaSolicitada;
}

bool pulsado(Boton &boton) {
  bool lectura = digitalRead(boton.pin);

  if (lectura != boton.ultimaLectura) {
    boton.ultimoCambio = millis();
    boton.ultimaLectura = lectura;
  }

  if (millis() - boton.ultimoCambio >= 40) {
    if (lectura != boton.estadoEstable) {
      boton.estadoEstable = lectura;

      // Con INPUT_PULLUP, LOW significa botón presionado.
      return boton.estadoEstable == LOW;
    }
  }

  return false;
}

// Envío un pulso de diez microsegundos al ultrasónico.
float medirDistancia() {
  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);

  // Si no recibo un eco en 30 ms, considero la lectura inválida.
  unsigned long duracion = pulseIn(ECHO, HIGH, 30000UL);

  if (duracion == 0) {
    return NAN;
  }

  return duracion * 0.0343f / 2.0f;
}

// Tomo tres mediciones y uso la mediana para reducir saltos.
bool actualizarNivel() {
  float datos[3];

  for (byte i = 0; i < 3; i++) {
    datos[i] = medirDistancia();

    if (!isfinite(datos[i])
        || datos[i] < 2.0
        || datos[i] > 400.0) {
      return false;
    }

    // Separo los disparos para evitar ecos de la lectura anterior.
    if (i < 2) {
      delay(60);
    }
  }

  for (byte i = 0; i < 2; i++) {
    for (byte j = i + 1; j < 3; j++) {
      if (datos[j] < datos[i]) {
        float temporal = datos[i];
        datos[i] = datos[j];
        datos[j] = temporal;
      }
    }
  }

  float distancia = datos[1];

  // Rechazo distancias claramente fuera del recipiente.
  if (distancia > DISTANCIA_VACIO_CM + 3.0
      || distancia < DISTANCIA_LLENO_CM - 3.0) {
    return false;
  }

  // Al subir el agua, disminuye la distancia medida.
  porcentaje =
    (DISTANCIA_VACIO_CM - distancia)
    * 100.0f
    / (DISTANCIA_VACIO_CM - DISTANCIA_LLENO_CM);

  porcentaje = constrain(porcentaje, 0.0f, 100.0f);
  litros = CAPACIDAD_UTIL_L * porcentaje / 100.0f;

  Serial.print("Distancia: ");
  Serial.print(distancia, 1);
  Serial.print(" cm | Nivel: ");
  Serial.print(porcentaje, 1);
  Serial.print(" % | Agua: ");
  Serial.print(litros, 2);
  Serial.println(" L");

  return true;
}

// Alterno entre llenado y vaciado al alcanzar los límites.
void actualizarControl() {
  if (!sistemaEncendido || !lecturaValida) {
    apagarBombas();
    return;
  }

  // Al iniciar decido qué bomba necesita trabajar primero.
  if (!faseDefinida) {
    llenando = porcentaje < nivelMaximo;
    faseDefinida = true;
  }

  if (llenando && porcentaje >= nivelMaximo) {
    llenando = false;
    llegoMaximo = true;
    llegoMinimo = false;
  } else if (!llenando && porcentaje <= nivelMinimo) {
    llenando = true;
    llegoMaximo = false;
    llegoMinimo = true;
  }

  controlarBombas(llenando ? LLENADO : VACIADO);
}

void actualizarLeds() {
  digitalWrite(LED_ON, sistemaEncendido ? HIGH : LOW);

  digitalWrite(
    LED_MAXIMO,
    sistemaEncendido && lecturaValida && llegoMaximo ? HIGH : LOW
  );

  digitalWrite(
    LED_MINIMO,
    sistemaEncendido && lecturaValida && llegoMinimo ? HIGH : LOW
  );
}

// Escribo exactamente una fila y limpio lo que haya sobrado.
void escribirFila(byte fila, const char *texto) {
  lcd.setCursor(0, fila);

  bool termino = false;

  for (byte i = 0; i < 16; i++) {
    if (!termino && texto[i] == '\0') {
      termino = true;
    }

    lcd.write(termino ? ' ' : texto[i]);
  }
}

void actualizarPantalla() {
  if (!sistemaEncendido) {
    return;
  }

  if (!calibracionCorrecta()) {
    escribirFila(0, "REVISAR DATOS");
    escribirFila(1, "DE CALIBRACION");
    return;
  }

  char fila[32];

  // La flecha indica cuál límite estoy ajustando.
  snprintf(
    fila, sizeof(fila),
    "%cMAX:%2d %cMIN:%2d",
    editarMaximo ? '>' : ' ',
    nivelMaximo,
    editarMaximo ? ' ' : '>',
    nivelMinimo
  );

  escribirFila(0, fila);

  if (!lecturaValida) {
    escribirFila(1, "SIN ECO: BOMB OFF");
    return;
  }

  snprintf(
    fila, sizeof(fila),
    "A:%3d%% %5.2fL",
    (int)roundf(porcentaje),
    litros
  );

  escribirFila(1, fila);
}

// Mantengo los límites separados al modificarlos.
void ajustarLimite(int cambio) {
  if (editarMaximo) {
    nivelMaximo = constrain(
      nivelMaximo + cambio,
      nivelMinimo + SEPARACION_MINIMA,
      100
    );
  } else {
    nivelMinimo = constrain(
      nivelMinimo + cambio,
      0,
      nivelMaximo - SEPARACION_MINIMA
    );
  }

  actualizarPantalla();
}

void cambiarEncendido() {
  sistemaEncendido = !sistemaEncendido;

  apagarBombas();
  instanteApagado = millis();

  lecturaValida = false;
  faseDefinida = false;
  llegoMaximo = false;
  llegoMinimo = false;

  if (sistemaEncendido) {
    lcd.display();
    lcd.clear();
    escribirFila(0, "SISTEMA ACTIVO");
    escribirFila(1, "Midiendo...");
  } else {
    lcd.clear();
    lcd.noDisplay();
  }

  actualizarLeds();
}

void setup() {
  Serial.begin(115200);

  // Establezco primero el nivel de reposo de los relés.
  byte nivelApagado = RELES_ACTIVOS_EN_LOW ? HIGH : LOW;

  digitalWrite(RELE_LLENADO, nivelApagado);
  digitalWrite(RELE_VACIADO, nivelApagado);

  pinMode(RELE_LLENADO, OUTPUT);
  pinMode(RELE_VACIADO, OUTPUT);
  apagarBombas();

  // Cada botón conecta su GPIO a GND al presionarlo.
  pinMode(BOTON_ON, INPUT_PULLUP);
  pinMode(BOTON_MODO, INPUT_PULLUP);
  pinMode(BOTON_SUBIR, INPUT_PULLUP);
  pinMode(BOTON_BAJAR, INPUT_PULLUP);

  pinMode(LED_ON, OUTPUT);
  pinMode(LED_MAXIMO, OUTPUT);
  pinMode(LED_MINIMO, OUTPUT);

  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
  digitalWrite(TRIG, LOW);

  lcd.begin(16, 2);
  lcd.clear();
  lcd.noDisplay();

  instanteApagado = millis();
  actualizarLeds();

  Serial.println("Sistema listo. Presionar ON para iniciar.");

  if (!calibracionCorrecta()) {
    Serial.println("Corregir los datos de calibracion.");
  }
}

void loop() {
  // Leo todos los botones para mantener actualizado su antirrebote.
  bool eventoOn = pulsado(botonOn);
  bool eventoModo = pulsado(botonModo);
  bool eventoSubir = pulsado(botonSubir);
  bool eventoBajar = pulsado(botonBajar);

  if (eventoOn) {
    cambiarEncendido();
  }

  if (!sistemaEncendido) {
    return;
  }

  if (eventoModo) {
    editarMaximo = !editarMaximo;
    actualizarPantalla();
  }

  if (eventoSubir) {
    ajustarLimite(PASO_PORCENTAJE);
  }

  if (eventoBajar) {
    ajustarLimite(-PASO_PORCENTAJE);
  }

  if (millis() - ultimaLectura >= INTERVALO_SENSOR_MS) {
    ultimaLectura = millis();

    lecturaValida =
      calibracionCorrecta() && actualizarNivel();

    // Si pierdo la lectura, detengo las bombas.
    // Al recuperar el sensor vuelvo a decidir la fase inicial.
    if (!lecturaValida) {
      apagarBombas();
      faseDefinida = false;
      llegoMaximo = false;
      llegoMinimo = false;
    }
  }

  actualizarControl();
  actualizarLeds();

  if (millis() - ultimaPantalla >= INTERVALO_LCD_MS) {
    ultimaPantalla = millis();
    actualizarPantalla();
  }
}