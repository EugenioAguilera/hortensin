# 🪻 Hortensín — la maceta que te escribe cuando tiene sed

Prototipo IoT con **ESP32** que mide la humedad del suelo de una hortensia azul, muestra su estado con **cuatro LEDs**, enciende una **bomba de 5 V** cuando la tierra llega a nivel crítico y se controla desde el celular con una **página web local**, donde la planta escribe **cartas** sobre su estado. Todo funciona dentro del ESP32, sin internet.

**TC1004B · Reto IoT** · Tecnológico de Monterrey  
**Profesor:** Pedro Nájera García

**Equipo**
- Gabriela Estrada Guerrero
- Erick Muñoz García
- Armando Villicaña Gallardo
- Eugenio Aguilera Nieto

📘 **Documentación completa:** [booklet/Hortensin_Booklet.pdf](booklet/Hortensin_Booklet.pdf)

---

## 📁 Contenido del repositorio

| Carpeta | Qué tiene |
|---|---|
| `esp32/` | Código final del ESP32: `Hortensin_Movil/Hortensin_Movil.ino` |
| `booklet/` | Booklet con la documentación técnica del proyecto |
| `documentacion/` | Diagramas de conexiones y de funcionamiento, y enlaces a los manuales de los componentes |
| `presentacion/` | Diapositivas de la presentación final |
| `plataforma-web/` | Plataforma web original con base de datos MySQL *(antecedente, no conectada al prototipo final)* |

## ⚙️ Cómo funciona

1. **Mide:** el sensor capacitivo lee la humedad de la tierra (GPIO 34, ADC de 12 bits) y el ESP32 promedia 20 muestras.
2. **Clasifica:** compara la lectura con tres umbrales y enciende un LED. *Un valor ADC mayor significa tierra más seca.*

| Nivel | LED | Lectura ADC | Estado |
|---|---|---|---|
| 1 | 🔵 Azul | 1 – 1792 | Óptimo |
| 2 | 🟢 Verde | 1793 – 1957 | Adecuado |
| 3 | 🟡 Amarillo | 1958 – 2040 | Bajo |
| 4 | 🔴 Rojo | 2041 – 4094 | Crítico |

Las lecturas 0 y 4095 se toman como error del sensor y bloquean el riego.

3. **Riega:** en nivel rojo enciende la bomba **10 s**. No vuelve a regar hasta que la tierra regresa a verde o azul.
4. **Avisa:** cada evento genera una **carta** en la página: feliz, con sed, riego iniciado, riego terminado, error del sensor, etc.

### Modos

| Modo | Comando | Qué hace |
|---|---|---|
| ESPERA | `0` / STOP | Bomba y LEDs apagados (modo inicial) |
| DEMO | `1` / DEMO | Simula los 4 niveles (2 s cada LED) y enciende la bomba 5 s; se repite en ciclos de ~11 s |
| REAL | `2` / REAL | Usa el sensor físico, con una lectura cada segundo |

> ⚠️ La DEMO sigue corriendo aunque se cierre la página y enciende la bomba en cada ciclo: hay que supervisarla.

## 🔌 Hardware y conexiones

| Componente | Conexión |
|---|---|
| ESP32-WROOM-DA (placa de desarrollo) | Alimentado por USB con un cargador de 5 V (VIN sin conectar) |
| Sensor capacitivo HW-390 V2.0 | AOUT → GPIO 34 (máximo 3.3 V) |
| Módulo relevador 5 V | IN → GPIO 2 (activo en LOW) · VCC y COM → +5 V de la segunda fuente · NO → bomba (+) |
| Bomba DC 5 V | (+) a NO del relevador · (−) a tierra común |
| LED azul / verde / amarillo / rojo | GPIO 13 / 12 / 14 / 27 (activos en HIGH, cada uno con su resistencia) |
| Tierras | Negativo de la segunda fuente, GND del ESP32, sensor, relevador, cátodos de los LEDs y negativo de la bomba, todos unidos |

Se usan **dos fuentes de 5 V**: una para el ESP32 y otra para el relevador y la bomba, con **positivos separados y tierra común**.

![Diagrama de conexiones](documentacion/Diagrama_conexiones.png)

> GPIO 2 y GPIO 12 son pines de arranque del ESP32: no se debe alterar su estado con circuitos externos durante el encendido.

## 📶 Cómo usarlo

1. En **Arduino IDE**, instala el paquete de placas **ESP32 (Espressif)** y elige la placa **ESP32-WROOM-DA Module**. No se necesitan librerías extra: `WiFi.h` y `WebServer.h` vienen incluidas.
2. Carga `esp32/Hortensin_Movil/Hortensin_Movil.ino`.
3. Abre el **Monitor serie a 115200**: debe aparecer `[WIFI] Hortensin / http://192.168.4.1`.
4. En el celular, conéctate a la red **Hortensin** (contraseña `Hortensin123`) y abre **http://192.168.4.1**.
5. Elige **Modo real**, **Demo continua** o **STOP**. También puedes escribir `0`, `1` o `2` en el Monitor serie.

## 🔗 Rutas del servidor (ESP32)

| Ruta | Método | Para qué |
|---|---|---|
| `/` | GET | Página móvil |
| `/estado` | GET | Estado en JSON: modo, ADC, nivel, bomba, tiempo restante y cartas |
| `/modo` | POST | Cambia el modo (`REAL`, `DEMO` o `STOP`) |
| `/leer` | POST | Marca una carta como leída |

Las cartas se guardan en la RAM del ESP32 (máximo 12 reales y 12 de demo) y se borran al reiniciarlo.

## 🗄️ Plataforma web original

Antes del prototipo final desarrollamos una plataforma más completa en `plataforma-web/`: **Node.js + Express + MySQL**, con 5 pantallas (Inicio, Monitoreo, Riego, Historial y Cartas) y un simulador del ESP32. **El firmware final no se conecta a ella**; queda como antecedente y posible ampliación.

Para correrla: instala Node.js y MySQL, escribe tu contraseña de MySQL en `plataforma-web/config.js` y, dentro de la carpeta `plataforma-web`, ejecuta:

```bash
npm install
npm start          # abre http://localhost:3000
npm run simulador  # en otra terminal, simula al ESP32
```

## 📎 Enlaces

- 📘 Booklet: [booklet/Hortensin_Booklet.pdf](booklet/Hortensin_Booklet.pdf)
- 🎥 Video de la presentación: *[agregar enlace]*
