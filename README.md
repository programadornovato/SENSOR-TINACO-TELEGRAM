# SENSOR-TINACO 💧📲 — El tinaco que te avisa antes de quedarte sin agua

## 🎥 Video del proyecto

👉 **Muy pronto en el canal de YouTube Programador Novato.**

> 🧪 **En pruebas:** el firmware compila, pero todavía falta probarlo por completo en hardware real. Puede tener errores.

Un **ESP32** y un **sensor ultrasónico** miden cuánta agua queda en tu tinaco, y tu **bot de Telegram** te avisa al celular. Cuesta unos **$6 USD**, **no tiene mensualidad** y **no hay que programar**.

- ⚠️ **Aviso de agua baja** (25 %) y 🚨 **aviso urgente** cuando casi no queda (10 %).
- ✅ **Aviso de tinaco lleno**, para que apagues la bomba.
- 💧 **Consulta cuando quieras**: escribe `/nivel` desde donde estés.
- 📏 **Se calibra desde el celular** con `/lleno` y `/vacio`.
- 🏠 **Nivel en vivo en tu red**: abre `http://tinaco.local` desde tu Wi-Fi.
- 🔧 **Te avisa si el sensor deja de medir.**
- 🔒 **Privado**: solo te obedece a ti.
- 🇲🇽 Todo en español.

---

## 🧰 Materiales

| Componente | Notas |
|---|---|
| **ESP32 DevKit** (38 pines, WROOM-32) | El cerebro. También sirve el de 30 pines |
| Sensor ultrasónico **HC-SR04** | Para probar y para el video. **No es a prueba de agua** |
| 1 × resistencia de **1 kΩ** y 1 × de **2 kΩ** | Protegen al ESP32. Sin la de 2 kΩ, pon dos de 1 kΩ en serie |
| Protoboard y cables dupont | |
| Cargador USB de **5 V, 1 A o más** | El de cualquier celular |

> 💡 **Para dejarlo fijo en el tinaco** usa el **JSN-SR04T** (a prueba de agua, unos $3–5 USD más). Lleva las mismas conexiones y el mismo firmware. No mide a menos de unos 25 cm, así que debe quedar al menos a esa distancia del agua con el tinaco lleno.

## 🔌 Conexiones

![Diagrama de conexiones](diagrama.png)

🎬 **Presentación animada**: [ábrela aquí](https://programadornovato.github.io/SENSOR-TINACO-TELEGRAM/PRESENTACION_SENSOR_TINACO.html). Presiona **ENTER** o da clic para avanzar, **←** para regresar, **rueda** para zoom, **F** pantalla completa.

| Sensor | ESP32 |
|---|---|
| **VCC** | **5V** (en otras placas dice **VIN**) |
| **GND** | **GND** junto a la antena (al lado de G23) |
| **TRIG** | **G25** (o D25) |
| **ECHO** | resistencia de **1 kΩ** → **G26** (o D26) |
| — | resistencia de **2 kΩ** entre **G26** y **GND** |

> ⚠️ **Guíate por el nombre impreso en tu placa, no por la posición.** No conectes nada en **CMD, CLK, SD0, SD1, SD2 ni SD3**: son de la memoria interna y la placa falla. CMD está junto a 5V y es fácil confundirlo con GND.
>
> En la placa de **30 pines** el orden cambia: usa cualquier pin que diga **GND**.

> ⚠️ **No conectes ECHO directo al ESP32**: entrega 5 V y puede dañar el pin. Las dos resistencias lo bajan a 3.3 V.

## ⚡ Grabar el firmware (sin instalar nada)

1. Conecta el ESP32 a la PC con un cable USB **de datos**.
2. Abre **https://esptool.spacehuhn.com** (Chrome o Edge) y pulsa **Connect**.
3. Pulsa **Erase** y espera a que termine.
4. Dirección **`0x0`**, elige el `.bin` y pulsa **Program**.
5. Al terminar, pulsa **Disconnect** y presiona **EN** en la placa.

Archivo a grabar: **[`firmware/firmware.bin`](firmware/firmware.bin)**.

> Si no conecta, mantén presionado **BOOT** mientras pulsas **Connect**.

## 🤖 Crear tu bot de Telegram

1. En Telegram busca **@BotFather** (con la palomita azul) y mándale **`/newbot`**.
2. Escribe un **nombre** (*Mi tinaco*) y un **usuario** que termine en `bot` (*tinaco_juan_bot*).
3. Copia el **token** que te responde, algo como `7712345678:AAH3x...`.

> ⚠️ El token es la llave de tu bot: **no lo compartas** ni lo enseñes en capturas.

## 📱 Configurar desde el celular

1. Conéctate a la red **`Tinaco-XXXX`**. Si la página no se abre sola, entra a **http://192.168.4.1**.
2. Elige tu Wi-Fi (**2.4 GHz**), escribe la contraseña y pega el **token**.
3. Escribe la **capacidad** del tinaco. Las distancias las puedes calibrar después.
4. Pulsa **Guardar y reiniciar**, abre tu bot y mándale **`/start`** enseguida: el primero que lo haga queda como dueño.

> ¿Cambiaste de Wi-Fi o de bot? Presiona **EN 3 veces seguidas** (una por segundo) y vuelve a aparecer la red `Tinaco-XXXX`.

## 📏 Montar y calibrar

1. Fija el sensor en la **tapa**, viendo derecho hacia abajo y lejos de las paredes, la tubería y el flotador.
2. Mide con una cinta del sensor al **fondo** y mándalo en centímetros: **`/vacio 120`**.
3. Con el tinaco **lleno**, manda **`/lleno`**: guarda la distancia actual.
4. Comprueba con **`/nivel`**.

> ⚠️ Deja el ESP32 y el cargador **fuera del tinaco**, en una caja cerrada y protegidos de la lluvia y del sol. Nunca metas nada conectado a la corriente de la casa cerca del agua.

El porcentaje es exacto en tinacos de paredes rectas. En los que tienen fondo curvo o en cono, los litros son aproximados.

## 💬 Comandos del bot

| Comando | Qué hace |
|---|---|
| `/nivel` | Mide y te dice cuánta agua queda |
| `/lleno` · `/vacio` | Calibra con la lectura actual (o con una medida: `/lleno 20`, `/vacio 120`) |
| `/litros 1100` | Capacidad del tinaco |
| `/avisobajo 25` | Porcentaje para avisar que queda poca agua (15 a 60) |
| `/avisolleno 95` | Porcentaje para avisar que se llenó (70 a 100) |
| `/activar` · `/desactivar` | Enciende o apaga los avisos |
| `/estado` | Nivel, distancia, Wi-Fi, IP y ajustes |
| `/reiniciar` | Reinicia el sensor |
| `/borrar_config SI` | Borra el Wi-Fi, el bot y la calibración |
| `/ayuda` | Muestra la lista de comandos |

Los ajustes se guardan aunque se vaya la luz.

## 🩺 Problemas comunes

| Síntoma | Solución |
|---|---|
| *"El sensor no responde"* | Revisa VCC en **5V** (o VIN), GND y que TRIG y ECHO no estén cambiados |
| El nivel brinca mucho | Aleja el sensor de las paredes y de la caída del agua, y ponlo derecho |
| Marca lleno y no lo está | Algo tapa el sensor, o hay que repetir `/lleno` y `/vacio` |
| No aparece la red `Tinaco-XXXX` | Presiona **EN** 3 veces seguidas |
| Con el circuito conectado, el portal no abre o la placa falla | Revisa que el GND del sensor esté en el **GND junto a la antena** y no en **CMD** |
| No se conecta al Wi-Fi | La red debe ser de **2.4 GHz**. En la azotea quizá necesites un repetidor |
| El bot no contesta | Revisa el token |
| Dejó de medir después de unas semanas | La humedad daña el HC-SR04: cámbialo por el **JSN-SR04T** |

Para ver cada paso en español, abre el **Monitor Serie** a **115200** (o `monitor.bat`).

## 🛠️ Código fuente

La carpeta **[`fuente/SENSOR_TINACO/`](fuente/SENSOR_TINACO/)** es un sketch de Arduino **sin librerías externas**:

| Archivo | Qué hace |
|---|---|
| `SENSOR_TINACO.ino` | Arranque, avisos y comandos del bot |
| `config.h` | Pines, medidas y tiempos por defecto |
| `nivel.h` | Cálculo del porcentaje y de cuándo avisar |
| `sensor.h` | Lectura del sensor ultrasónico |
| `ajustes.h` | Configuración guardada en la memoria de la placa |
| `telegram.h` | Envío de mensajes y lectura de comandos |
| `portal.h` | Portal de configuración `Tinaco-XXXX` y página local |

### Compilar

Requiere el **Arduino IDE 2** y el core **esp32 de Espressif 3.3.x**.

- **Desde el IDE:** placa **ESP32 Dev Module**, Partition Scheme **Huge APP (3MB No OTA/1MB SPIFFS)**.
- **Con un clic (Windows):** `compilar.bat` instala el core en `C:\xz\esp32cam`, sin tocar tu IDE, y genera `firmware/firmware.bin` para grabar en 0x0.

---

Hecho por **Programador Novato** 🧡
