Control de un LED con ESP32

Se programó el ESP32 para controlar el encendido y apagado de un LED mediante dos botones pulsadores. El GPIO 2 se configuró como salida para el LED, mientras que los GPIO 4 y 5 se utilizaron como entradas para los botones de encendido y apagado, respectivamente.

Se utilizó la configuración INPUT_PULLUP, por lo que los botones registran un estado LOW al presionarse. Mediante la función digitalRead(), el ESP32 identifica qué botón se ha pulsado y, con digitalWrite(), enciende o apaga el LED según corresponda. Finalmente, se agregó una pausa de 50 milisegundos para reducir la frecuencia de lectura.

Resultado: El programa permite encender el LED con un botón y apagarlo con el otro. El LED conserva su estado hasta que se presiona el botón contrario.