**práctica 2: Control automático del nivel de agua mediante ESP32**

En esta práctica se desarrolló un sistema automatizado para controlar el nivel de agua de un recipiente mediante un sensor ultrasónico, dos bombas de agua y un ESP32. El sensor mide la distancia entre su posición y la superficie del agua, permitiendo calcular el porcentaje de llenado y la cantidad aproximada de litros que contiene el recipiente.

Se establecieron dos umbrales ajustables: uno máximo y otro mínimo. Cuando el nivel alcanza el límite máximo, el sistema desactiva la bomba de llenado y activa la de vaciado. Cuando llega al límite mínimo, realiza el proceso contrario para volver a llenar el recipiente. De esta manera, se mantiene el nivel del agua dentro del intervalo establecido.

La pantalla LCD permite visualizar los umbrales configurados, el porcentaje de agua y la cantidad estimada en litros. Además, mediante cuatro botones se puede encender o apagar el sistema, seleccionar qué umbral modificar y aumentar o disminuir su valor. También se incorporaron indicadores LED para mostrar el estado de funcionamiento y los límites alcanzados.

Se implementó un sistema de monitoreo y control automático que permite regular el nivel de agua mediante mediciones ultrasónicas, activar las bombas según las condiciones establecidas y modificar los parámetros de funcionamiento desde los botones.