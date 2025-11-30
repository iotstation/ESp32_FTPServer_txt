#include <WiFi.h>
#include <ESP32_FTPClient.h>
#include "DHT.h"
#include "time.h"

// -------------------------
// WiFi
// -------------------------
const char* ssid = "user name";
const char* password = "password";

// -------------------------
// FTP Credentials
// -------------------------
char ftp_server[] = "IP address";  // Your PC IP running FileZilla
char ftp_user[]   = "esp32";
char ftp_pass[]   = "1234";

// Create FTP client (port 21)
ESP32_FTPClient ftp(ftp_server, ftp_user, ftp_pass, 5000, 2);  

// -------------------------
// DHT11 Sensor
// -------------------------
#define DHTPIN 4
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// -------------------------
// Time (for timestamp)
// -------------------------
const char* ntpServer = "pool.ntp.org";
const long gmtOffset_sec = 3600; // adjust for your timezone
const int daylightOffset_sec = 0;

void setup() {
  Serial.begin(115200);
  delay(500);

  dht.begin();

  // WiFi connect
  Serial.print("Connecting to WiFi");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(500);
  }
  Serial.println("\nWiFi connected!");

  // Time init
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);

  // FTP connect
  ftp.OpenConnection();
}

void loop() {

  // Read DHT11
  float humidity = dht.readHumidity();
  float temp = dht.readTemperature();

  if (isnan(humidity) || isnan(temp)) {
    Serial.println("DHT11 read failed!");
    delay(2000);
    return;
  }

  // Timestamp
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) {
    Serial.println("Time not available");
  }

  char timestamp[25];
  strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", &timeinfo);

  // Prepare data line
  String line = String(timestamp) + 
                " | Temp: " + String(temp) + " °C" +
                " | Humidity: " + String(humidity) + " %\n";

  Serial.println(line);

  // Reconnect FTP if needed
  if (!ftp.isConnected()) {
    ftp.OpenConnection();
  }

  // Upload to FTP
  ftp.ChangeWorkDir("/");
  ftp.InitFile("Type A");      // text mode
  ftp.AppendFile("data.txt");  // append instead of override
  ftp.Write(line.c_str());
  ftp.CloseFile();

  Serial.println("Data appended to FTP successfully.");

  delay(300000);  // 5 minutes
}






