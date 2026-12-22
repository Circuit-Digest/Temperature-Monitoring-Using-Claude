# ESP32 Temperature Monitor with Claude AI (CircuitDigest Cloud + MCP)

## Introduction

Monitoring temperature usually means building a dashboard, choosing widgets, writing queries and setting up alert rules by hand. Then you have to open the dashboard every time to see what has changed, and go back through the logs whenever you want to check the history.

This project takes a different approach. An **ESP32** reads a **DHT11** temperature and humidity sensor and sends the readings to **CircuitDigest Cloud**. Then you simply talk to **Claude** to understand the data. You can ask it to show the last 24 hours as a chart, tell you whether the temperature crossed 35 °C this week, or email you when a room gets too warm, all in plain English.

The system is a simple chain of four parts:

```
DHT11 sensor  →  ESP32  →  CircuitDigest Cloud  →  Claude
                (MQTT + TLS)                (MCP)
```

1. The DHT11 measures temperature and humidity.
2. The ESP32 reads both values every 10 seconds and publishes them in one message over Wi-Fi.
3. CircuitDigest Cloud stores every reading with a timestamp.
4. Claude fetches that stored data whenever you ask a question.

## What is the MCP Server?

**MCP** stands for **Model Context Protocol**. It is a standard way for an AI assistant to use tools provided by an outside service. CircuitDigest Cloud exposes a ready-made MCP server, so Claude can work with your devices, telemetry history, charts, automations and notifications.

When you ask a question such as "What was the average temperature today?", Claude chooses the right tool on its own, fetches the data and explains the result.

- **Read-only tools** (history, charts, metrics) run directly.
- **Tools that change something** (sending an email alert, pausing an automation rule) always ask for your approval first, so Claude can never act silently.

## Components Required

| Component | Quantity | Role in the project |
|---|---|---|
| ESP32 development board | 1 | Reads the sensor and sends the data to the cloud |
| DHT11 sensor (DHT22 also works) | 1 | Measures temperature and humidity |
| Jumper wires | 3 | Connect the sensor to the ESP32 |
| Breadboard | 1 | Makes the connections without soldering |
| USB cable | 1 | Powers the ESP32 and programs it |

You also need the [Arduino IDE](https://www.arduino.cc/en/software), a free account on [CircuitDigest Cloud](https://www.circuitdigest.cloud/iot-dashboard), and a Claude account.

## Circuit Diagram

The wiring takes only three connections.

| DHT11 | ESP32 |
|---|---|
| VCC | 3V3 |
| GND | GND |
| DATA | GPIO 4 |

```
   DHT11                 ESP32
 ┌───────┐            ┌─────────┐
 │  VCC  ├────────────┤  3V3    │
 │  DATA ├────────────┤  GPIO 4 │
 │  GND  ├────────────┤  GND    │
 └───────┘            └─────────┘
```

> **Important:** power the sensor from **3V3 only**. Do not use the 5 V pin, because the DATA line would then rise to 5 V, which ESP32 GPIO pins cannot tolerate.
>
> A bare 4-pin DHT11 needs a **10 kΩ pull-up resistor** between DATA and 3V3. Most 3-pin modules already include one.

## Setup

### 1. Register the device on CircuitDigest Cloud

1. Sign in to the [CircuitDigest Cloud IoT dashboard](https://www.circuitdigest.cloud/iot-dashboard).
2. Go to **Devices → Register** and copy the **Device ID** and **Connection Key**.
3. Copy your **API Key** from the dashboard (it starts with `cd_live`).
4. Go to **Variables** and create two **float** variables named exactly `temperature-1` and `humidity-1`. The names must match the sketch character for character.

Dashboard widgets are optional, because Claude reads the stored data directly.

### 2. Upload the code

1. In the Arduino Library Manager, install:
   - **CircuitDigestCloud**, version **2.1.1**
   - **DHT sensor library** (Adafruit)
   - **Adafruit Unified Sensor**
2. Open [`firmware/temp_monitor/temp_monitor.ino`](firmware/temp_monitor/temp_monitor.ino) and fill in your credentials:

   ```cpp
   #define WIFI_SSID      "YOUR_WIFI_SSID"
   #define WIFI_PASS      "YOUR_WIFI_PASSWORD"
   #define DEVICE_ID      "YOUR_DEVICE_ID"
   #define CONNECTION_KEY "YOUR_CONNECTION_KEY"
   #define API_KEY        "YOUR_API_KEY"
   ```

3. Using a DHT22 instead? Change `#define DHT_TYPE DHT11` to `DHT22`.
4. Select your ESP32 board and COM port, then click **Upload**.
5. Open the Serial Monitor at **115200 baud**. A line like this should appear every 10 seconds:

   ```
   published temp=27.4 C  hum=61.0 %
   ```

> The sketch is written for **CircuitDigestCloud v2.1.1**. Newer versions may change the API and cause compile errors.

### 3. Connect Claude to the MCP server

**Claude on the web (claude.ai), the easiest option**

1. Open claude.ai and go to **Settings → Plugins**.
2. Choose the option to add more plugins, click **Add** at the top and select **Add custom connector**.
3. Paste the MCP endpoint shown on the MCP Server page of CircuitDigest Cloud and click **Continue**.
4. Click **Add** again and sign in to your CircuitDigest account if asked.
5. Start a **new chat**, click the **+** (add files) icon, open **Plugins** and make sure the CircuitDigest MCP server is switched **on**.
6. Copy the **starter prompt** from the MCP Server page, paste it into the chat and send it. Claude goes through your devices and reports their status.

**Claude Desktop**

1. Open **Settings → Developer → Edit Config**.
2. Paste the contents of [`config/claude_desktop_config.oauth.json`](config/claude_desktop_config.oauth.json) inside the `mcpServers` section.
3. Fully quit and restart Claude Desktop, then approve the sign-in in your browser. Node.js is required (`node --version`).

Prefer no browser sign-in? Use [`config/claude_desktop_config.apikey.json`](config/claude_desktop_config.apikey.json) with your API key. Treat that file like a password and never commit it.

**Claude Code**

```bash
claude mcp add --transport http circuitdigest-iot https://www.circuitdigest.cloud/mcp
```

Then type `/mcp` inside Claude Code and authenticate.

### 4. Ask Claude

Start with **"List my devices."** If your temperature monitor appears as online, the whole chain from sensor to Claude is working. Then try:

- "What's the current temperature and humidity on my temp monitor?"
- "Show the temperature for the last 24 hours as a chart."
- "What were the min, max and average temperature today?"
- "Did the temperature ever exceed 35 °C this week? When?"
- "Send me an email alert saying the room is above 35 °C." (Claude asks for your approval first)

More prompts are in [`prompts.md`](prompts.md). For troubleshooting, FAQs and a full code walkthrough, see [`DOCUMENTATION.md`](DOCUMENTATION.md).

## Future Enhancements

- **More sensors and multiple rooms:** add pressure, light, soil moisture or air quality sensors as new variables, and ask Claude to compare rooms.
- **Smarter alerts and notifications:** set cloud automation rules for high-temperature alerts and extend them to SMS and WhatsApp.
- **Battery-powered operation:** use ESP32 deep sleep and publish every few minutes to run for weeks on a battery.
- **Automatic device control:** add a relay to switch a fan or air conditioner, plus an SD card backup that uploads readings after a Wi-Fi outage.

## Conclusion

With about seventy lines of firmware, an ESP32 and a low-cost DHT sensor become a cloud-connected monitor that you operate by conversation instead of by dashboard design. The same pattern works for any sensor: publish a new variable and Claude can immediately query, chart and alert on it.
