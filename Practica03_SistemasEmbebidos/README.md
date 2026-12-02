### Práctica 3: Control y monitoreo de temperatura mediante ESP32

En esta práctica se desarrolló un sistema para medir y controlar la temperatura dentro de un microondas elaborado con cartón, utilizando un ESP32 y un sensor de temperatura DS18B20. El objetivo fue implementar un sistema de control térmico similar al de la práctica anterior, pero sustituyendo el control del nivel de agua por la regulación de temperatura.

El funcionamiento consiste en que el sensor DS18B20 mide constantemente la temperatura del interior y envía los datos al ESP32. Se establecieron dos límites configurables: un límite inferior (LL), que activa una lámpara para generar calor cuando la temperatura está por debajo del valor establecido, y un límite superior (HL), que activa una celda Peltier para enfriar cuando la temperatura supera el valor configurado.

También se incorporaron tres botones para seleccionar y modificar los límites de temperatura, aumentando o disminuyendo sus valores en intervalos de 0.5 °C. Una pantalla LCD permite visualizar la temperatura actual, los límites establecidos y el estado del sistema, indicando si está calentando, enfriando o en espera.

De esta manera, se logró implementar un sistema de monitoreo y control automático de temperatura, permitiendo mantenerla dentro de un rango establecido mediante la activación de los actuadores correspondientes.