#include <ESP8266WiFi.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>
#include <DHT.h>

// ================= WIFI =================
const char* WIFI_SSID     = "YOUR_WIFI_NAME";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// ================= TELEGRAM =================
#define BOT_TOKEN "YOUR_TELEGRAM_BOT_TOKEN"
#define CHAT_ID   "YOUR_CHAT_ID"

WiFiClientSecure client;
UniversalTelegramBot bot(BOT_TOKEN, client);

// ================= DHT11 =================
#define DHT_PIN  D1
#define DHT_TYPE DHT11

DHT dht(DHT_PIN, DHT_TYPE);

// ================= INPUTS =================
#define FLAME_PIN D2
#define SOS_PIN   D5
#define THEFT_PIN D6

// ================= L298N =================
#define MOTOR_IN1 D7
#define MOTOR_IN2 D8

// ================= VARIABLES =================
bool engineStatus = false;
bool flameAlertSent = false;

unsigned long lastTelegramCheck = 0;
const unsigned long telegramInterval = 1000;

// =====================================================
// ENGINE CONTROL
// =====================================================

void engineON()
{
  digitalWrite(MOTOR_IN1, HIGH);
  digitalWrite(MOTOR_IN2, LOW);

  engineStatus = true;
}

void engineOFF()
{
  digitalWrite(MOTOR_IN1, LOW);
  digitalWrite(MOTOR_IN2, LOW);

  engineStatus = false;
}

// =====================================================
// SEND SENSOR DATA
// =====================================================

void sendSensorData()
{
  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();

  bool flameDetected = (digitalRead(FLAME_PIN) == LOW);

  String message = "SYSTEM STATUS\n\n";

  if (isnan(temperature) || isnan(humidity))
  {
    message += "Temperature : ERROR\n";
    message += "Humidity    : ERROR\n";
  }
  else
  {
    message += "Temperature : ";
    message += String(temperature, 1);
    message += " C\n";

    message += "Humidity    : ";
    message += String(humidity, 1);
    message += " %\n";
  }

  message += "Flame       : ";

  if (flameDetected)
    message += "DETECTED\n";
  else
    message += "NOT DETECTED\n";

  message += "Engine      : ";

  if (engineStatus)
    message += "ON\n";
  else
    message += "OFF\n";

  bot.sendMessage(CHAT_ID, message, "");
}

// =====================================================
// TELEGRAM COMMAND HANDLER
// =====================================================

void handleTelegramMessages(int numberOfMessages)
{
  for (int i = 0; i < numberOfMessages; i++)
  {
    String chat_id = bot.messages[i].chat_id;
    String text = bot.messages[i].text;

    if (chat_id != CHAT_ID)
    {
      bot.sendMessage(chat_id, "Unauthorized User", "");
      continue;
    }

    // ================= ENGINE ON =================
    if (text == "/on" || text == "ON" || text == "on")
    {
      engineON();

      bot.sendMessage(
        CHAT_ID,
        "ENGINE STATUS\n\nEngine turned ON successfully.",
        ""
      );
    }

    // ================= ENGINE OFF =================
    else if (text == "/off" || text == "OFF" || text == "off")
    {
      engineOFF();

      bot.sendMessage(
        CHAT_ID,
        "ENGINE STATUS\n\nEngine turned OFF successfully.",
        ""
      );
    }

    // ================= DATA =================
    else if (text == "/data" || text == "DATA" || text == "data")
    {
      sendSensorData();
    }

    // ================= START =================
    else if (text == "/start")
    {
      String message =
        "SMART TELEGRAM ENGINE CONTROL\n\n"
        "Commands:\n"
        "/on - Engine ON\n"
        "/off - Engine OFF\n"
        "/data - Sensor Data";

      bot.sendMessage(CHAT_ID, message, "");
    }
  }
}

// =====================================================
// SETUP
// =====================================================

void setup()
{
  Serial.begin(115200);

  // Inputs
  pinMode(FLAME_PIN, INPUT);
  pinMode(SOS_PIN, INPUT_PULLUP);
  pinMode(THEFT_PIN, INPUT_PULLUP);

  // Motor driver
  pinMode(MOTOR_IN1, OUTPUT);
  pinMode(MOTOR_IN2, OUTPUT);

  engineOFF();

  // DHT
  dht.begin();

  // Wi-Fi
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("Connecting to Wi-Fi");

  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("Wi-Fi Connected");
  Serial.println(WiFi.localIP());

  // Telegram SSL
  client.setInsecure();

  bot.sendMessage(
    CHAT_ID,
    "SMART TELEGRAM ENGINE CONTROL SYSTEM\n\nSystem Started Successfully.",
    ""
  );
}

// =====================================================
// LOOP
// =====================================================

void loop()
{
  // ================= TELEGRAM =================

  if (millis() - lastTelegramCheck > telegramInterval)
  {
    int numberOfMessages = bot.getUpdates(bot.last_message_received + 1);

    while (numberOfMessages)
    {
      handleTelegramMessages(numberOfMessages);

      numberOfMessages =
        bot.getUpdates(bot.last_message_received + 1);
    }

    lastTelegramCheck = millis();
  }

  // ================= FLAME DETECTION =================

  bool flameDetected = (digitalRead(FLAME_PIN) == LOW);

  if (flameDetected)
  {
    engineOFF();

    if (!flameAlertSent)
    {
      bot.sendMessage(
        CHAT_ID,
        "FIRE ALERT\n\n"
        "Flame detected!\n"
        "Engine has been turned OFF for safety.",
        ""
      );

      flameAlertSent = true;
    }
  }
  else
  {
    flameAlertSent = false;
  }

  // ================= EMERGENCY SOS =================

  if (digitalRead(SOS_PIN) == LOW)
  {
    engineOFF();

    bot.sendMessage(
      CHAT_ID,
      "EMERGENCY SOS ALERT\n\n"
      "Emergency button has been pressed.\n"
      "Engine has been turned OFF.",
      ""
    );

    delay(1500);
  }

  // ================= THEFT ALERT =================

  if (digitalRead(THEFT_PIN) == LOW)
  {
    bot.sendMessage(
      CHAT_ID,
      "THEFT ALERT\n\n"
      "Unauthorized activity detected.",
      ""
    );

    delay(1500);
  }
}
