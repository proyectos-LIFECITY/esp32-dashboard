# Dashboard ESP32 · Temperatura y humedad por MQTT

Web app que muestra en tiempo real los datos que un ESP32 envía por WiFi a la
nube (broker MQTT público y gratuito de EMQX), con gauges, gráficas históricas
interactivas, vista de tabla y exportación a CSV.

```
ESP32 + DHT22 ──WiFi/MQTT──▶ broker.emqx.io ──WebSocket seguro──▶ dashboard (navegador)
```

## Estructura

| Carpeta | Contenido |
|---|---|
| `dashboard/index.html` | La web app completa (un solo archivo, sin instalación) |
| `esp32/esp32_dht_mqtt/` | Sketch de Arduino para el ESP32 con sensor DHT22/DHT11 |

## 1. Abrir el dashboard

Doble clic en `dashboard/index.html` (o sírvelo con cualquier servidor
estático). Se conecta automáticamente a `wss://broker.emqx.io:8084/mqtt` y se
suscribe al topic configurado. Con el botón **⚙ Configuración** puedes cambiar
broker y topic; se guardan en el navegador.

## 2. Programar el ESP32

1. Abre `esp32/esp32_dht_mqtt/esp32_dht_mqtt.ino` en Arduino IDE.
2. Instala las librerías **PubSubClient** (Nick O'Leary) y **DHT sensor
   library** (Adafruit, con Adafruit Unified Sensor).
3. Edita `WIFI_SSID` y `WIFI_PASS` con tu red.
4. Conecta el DHT22: VCC→3V3, GND→GND, DATA→GPIO 4.
5. Sube el sketch. En el monitor serie verás cada publicación.

El ESP32 publica cada 10 s un JSON `{"temp":25.4,"hum":61.2}` en el topic de
datos, y `online`/`offline` (retenido, con LWT) en el topic de estado — así el
dashboard sabe si la placa está viva aunque no lleguen datos.

## Topics por defecto

- Datos:  `esp32/jdb-7k42q1/datos`
- Estado: `esp32/jdb-7k42q1/estado`

⚠️ `broker.emqx.io` es un broker **público**: cualquiera que conozca el topic
puede leer o publicar. El sufijo aleatorio (`jdb-7k42q1`) lo hace difícil de
adivinar, pero si necesitas privacidad real crea una cuenta gratuita en
**HiveMQ Cloud** (100 conexiones, con usuario/contraseña y TLS) y cambia host,
puerto y credenciales en el sketch y en la configuración del dashboard.

## Formato de datos aceptado

El dashboard entiende JSON con cualquiera de estas claves:
`temp | temperatura | temperature | t` y `hum | humedad | humidity | h`.

## Funciones del dashboard

- Tarjetas con el último valor, mínimo/máximo del rango y hora de la lectura.
- Gráficas de línea interactivas (crosshair + tooltip) con rangos de 5 min,
  15 min, 1 h o todo el historial.
- Indicadores de conexión al broker y de estado del ESP32.
- Vista de tabla, exportación a CSV y modo oscuro automático.
- El historial (últimas 2000 lecturas) persiste en `localStorage`.
