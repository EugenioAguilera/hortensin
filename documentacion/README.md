# Documentación de componentes

## Diagramas

| Archivo | Qué muestra |
|---|---|
| `Diagrama_conexiones.png` / `.svg` | Conexiones eléctricas de referencia: dos fuentes de 5 V, positivos separados y tierra común. Es un diagrama funcional, no un levantamiento exacto del montaje final. |
| `Diagrama_funcionamiento.png` / `.svg` | Arquitectura funcional: sensor → ESP32 → LEDs y relevador → bomba, y comunicación WiFi con el celular. |

![Diagrama de conexiones](Diagrama_conexiones.png)

![Diagrama de funcionamiento](Diagrama_funcionamiento.png)

## Manuales y hojas de datos

| Componente | Documento |
|---|---|
| ESP32-WROOM-DA (módulo de la placa de desarrollo) | [Hoja de datos de Espressif](https://www.espressif.com/sites/default/files/documentation/esp32-wroom-da_datasheet_en.pdf) |
| Chip ESP32 (pines, ADC, WiFi) | [ESP32 Series Datasheet](https://www.espressif.com/sites/default/files/documentation/esp32_datasheet_en.pdf) |
| Programación en Arduino IDE | [Documentación de Arduino-ESP32](https://docs.espressif.com/projects/arduino-esp32/) (librerías `WiFi` y `WebServer`) |
| Sensor capacitivo HW-390 V2.0 | No tiene hoja de datos oficial. Como referencia del mismo tipo de sensor: [wiki de DFRobot SEN0193](https://wiki.dfrobot.com/Capacitive_Soil_Moisture_Sensor_SKU_SEN0193) |
| Módulo relevador de 5 V | [Hoja de datos del relevador Songle SRD-05VDC-SL-C](https://datasheet.lcsc.com/lcsc/1811021933_Ningbo-Songle-Relay-SRD-05VDC-SL-C_C35449.pdf), el que suelen traer estos módulos (verifiquen la marca impresa en el suyo) |
| Bomba DC de 5 V y LEDs | Componentes genéricos, sin hoja de datos de fabricante identificada |
