#include <Arduino.h>
#include <Wire.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <LiquidCrystal_I2C.h>

// -------------------------
// Configuración DS18B20
// -------------------------
#define DS18B20_PIN 4
OneWire oneWire(DS18B20_PIN);
DallasTemperature sensors(&oneWire);

// -------------------------
// Configuración LCD I2C
// -------------------------
#define SDA_PIN 21
#define SCL_PIN 22
LiquidCrystal_I2C lcd(0x27, 16, 2);

// -------------------------
// Configuración de Botones
// -------------------------
const int PIN_BTN_SELECT = 12; // Cambia entre modo normal, editar LL y editar HL
const int PIN_BTN_UP     = 14; // Incrementa el umbral seleccionado
const int PIN_BTN_DOWN   = 27; // Decrementa el umbral seleccionado

// -------------------------
// Configuración de Actuadores (Relés NA)
// -------------------------
const int PIN_PELTIER = 18; // Pin para el relé NA de la Celda Peltier (Enfriamiento)
const int PIN_LAMPARA = 23; // Pin para el relé NA de la Lámpara (Calor)

// Variables de Umbrales (LL = Límite Inferior / Calor, HL = Límite Superior / Frío)
float tempLL = 22.0; // Debajo de esta temperatura se enciende la lámpara
float tempHL = 28.0; // Encima de esta temperatura se enciende la Peltier

// Estados del menú / configuración
int modoConfig = 0; // 0: Normal, 1: Editando LL, 2: Editando HL

// Variables para antirrebote de botones
unsigned long ultimoDebounce = 0;
const unsigned long delayDebounce = 200;

void setup()
{
    Serial.begin(115200);

    // Inicializar I2C
    Wire.begin(SDA_PIN, SCL_PIN);

    // Inicializar sensor
    sensors.begin();

    // Configuración de pines de actuadores
    pinMode(PIN_PELTIER, OUTPUT);
    pinMode(PIN_LAMPARA, OUTPUT);

    // Estados iniciales (Apagados - Para relé NA con lógica estándar Active LOW: HIGH = Abierto/Apagado)
    digitalWrite(PIN_PELTIER, HIGH);
    digitalWrite(PIN_LAMPARA, HIGH);

    // Configuración de botones con resistencia pull-up interna
    pinMode(PIN_BTN_SELECT, INPUT_PULLUP);
    pinMode(PIN_BTN_UP, INPUT_PULLUP);
    pinMode(PIN_BTN_DOWN, INPUT_PULLUP);

    // Inicializar LCD
    lcd.init();
    lcd.backlight();

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Control Termico");
    lcd.setCursor(0, 1);
    lcd.print("Iniciando...");

    delay(2000);
}

void loop()
{
    // Lectura de los botones con control de rebote
    if (millis() - ultimoDebounce > delayDebounce) {
        if (digitalRead(PIN_BTN_SELECT) == LOW) {
            modoConfig = (modoConfig + 1) % 3; // Rueda entre 0, 1 y 2
            ultimoDebounce = millis();
        }
        else if (digitalRead(PIN_BTN_UP) == LOW) {
            if (modoConfig == 1) tempLL += 0.5;      
            else if (modoConfig == 2) tempHL += 0.5; 
            ultimoDebounce = millis();
        }
        else if (digitalRead(PIN_BTN_DOWN) == LOW) {
            if (modoConfig == 1) tempLL -= 0.5;      
            else if (modoConfig == 2) tempHL -= 0.5; 
            ultimoDebounce = millis();
        }
    }

    // Solicitar medición de temperatura al DS18B20
    sensors.requestTemperatures();
    float temperatura = sensors.getTempCByIndex(0);

    // Control Lógico Directo para Relés NA (Sin rango ideal)
    if (temperatura != DEVICE_DISCONNECTED_C) {
        if (temperatura < tempLL) {
            // Temperatura menor a LL: Encender Lámpara (Calor), APAGAR Peltier
            digitalWrite(PIN_LAMPARA, LOW);   // LOW cierra el contacto NA del relé (Enciende)
            digitalWrite(PIN_PELTIER, HIGH);  // HIGH abre el contacto NA del relé (Apaga)
        } 
        else if (temperatura > tempHL) {
            // Temperatura mayor a HL: Encender Celda Peltier (Frío), APAGAR Lámpara
            digitalWrite(PIN_PELTIER, LOW);   // LOW cierra el contacto NA del relé (Enciende)
            digitalWrite(PIN_LAMPARA, HIGH);  // HIGH abre el contacto NA del relé (Apaga)
        }
        else {
            // Si está entre LL y HL, mantenemos ambos apagados (por seguridad de los relés NA)
            digitalWrite(PIN_PELTIER, HIGH);
            digitalWrite(PIN_LAMPARA, HIGH);
        }
    }

    // Actualizar Pantalla LCD
    lcd.clear();
    
    if (temperatura == DEVICE_DISCONNECTED_C) {
        lcd.setCursor(0, 0);
        lcd.print("Error Sensor");
        lcd.setCursor(0, 1);
        lcd.print("DS18B20 Descon.");
    } 
    else {
        // Línea 1: Temperatura y estado del sistema
        lcd.setCursor(0, 0);
        lcd.print("T:");
        lcd.print(temperatura, 1);
        lcd.print((char)223);
        lcd.print("C ");

        if (modoConfig == 0) {
            if (temperatura < tempLL) lcd.print("CALOR");
            else if (temperatura > tempHL) lcd.print("FRIO");
            else lcd.print("ESPERA");
        } 
        else if (modoConfig == 1) {
            lcd.print("Edit:LL");
        } 
        else if (modoConfig == 2) {
            lcd.print("Edit:HL");
        }

        // Línea 2: Visualización de los umbrales configurables
        lcd.setCursor(0, 1);
        lcd.print("LL:");
        lcd.print(tempLL, 1);
        lcd.print(" ");
        lcd.print("HL:");
        lcd.print(tempHL, 1);
    }

    delay(300);
}