# 🪻 Hortensín — la maceta que te escribe cuando tiene sed

Maceta inteligente con **ESP32** que mide la humedad de la tierra, la temperatura y la humedad del aire; te escribe **cartas con datos curiosos** cuando tiene sed y se **riega por pulsos** desde una página web (o sola, si llega a nivel crítico).

**TC1004B · Reto IoT** · Tecnológico de Monterrey
**Profesor:** Pedro Nájera García

**Equipo**
- Gabriela Estrada Guerrero
- Erick Muñoz García
- Armando Villicaña Gallardo
- Eugenio Aguilera Nieto

---

## 📁 Contenido del repositorio

| Carpeta | Qué tiene |
|---|---|
| `plataforma-web/` | Interfaz web (5 pantallas), API REST y script de la base de datos |
| `esp32/` | Código del ESP32 *(próximamente)* |
| `pcb/` | Diseño de la PCB en KiCad *(próximamente)* |
| `documentacion/` | Manuales de componentes *(próximamente)* |
| `presentacion/` | Diapositivas de la presentación final *(próximamente)* |
| `booklet/` | Booklet del proyecto *(próximamente)* |

## ⚙️ Cómo funciona

1. **Mide:** el ESP32 lee la tierra, la temperatura y la humedad del aire cada minuto y lo manda a la API.
2. **Avisa:** con 3 lecturas seguidas abajo de **35**, Hortensín escribe una carta con un dato curioso.
3. **Riega:** al tocar *“Darle un trago”*, la bomba riega por pulsos cortos (máximo 3).
4. **Comprueba:** vuelve a medir y responde *“¡Ya me llegó!”* o *“revisa el depósito”*.

Si la tierra baja de **20** (nivel crítico), se riega sola y deja una nota.

```
Sensores → ESP32 ⇄ (Wi-Fi · HTTP + JSON) ⇄ API Node.js ⇄ MySQL
                                              ⇅
                                         Página web
```

## 🔌 Hardware y conexiones

| Componente | Conexión |
|---|---|
| ESP32 DevKit V1 (30 pines) | Alimentado por su propio USB |
| Sensor de humedad capacitivo v1.2 | GPIO34 (ADC1) · 3V3 |
| DHT11 (temperatura y humedad) | GPIO4 · 3V3 |
| LED rojo / amarillo / verde / azul | GPIO23 / 21 / 18 / 15 (con 220 Ω) |
| 74LS08 (compuerta AND) | Pata 1 ← GPIO17 (REQ) · Pata 2 ← GPIO16 (PERM) · Pata 14 = 5 V · Pata 7 = GND |
| MOSFET IRLZ44N | Gate ← pata 3 de la 74LS08 (220 Ω, 10 kΩ a GND) · Source a GND · Drain a bomba (−) |
| Minibomba 5 V | (+) a
