#include <Arduino.h>
#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <TFT_eSPI.h>
#include <WiFiManager.h>
#include <time.h>

// Display instance
TFT_eSPI tft = TFT_eSPI();
Preferences preferences;

// WiFi and API settings
const char *ntpServer = "pool.ntp.org";
const long gmtOffset_sec = 7 * 3600; // GMT+7
const int daylightOffset_sec = 0;

// You need to get your own API key from https://openweathermap.org/api
String openWeatherMapApiKey = "f379fb55827c90ee7d8b88a165fb24bc";
String city = "Ho Chi Minh";
String countryCode = "VN";

// Weather data structure
struct WeatherData {
  float temp;
  int humidity;
  float pressure;
  int cloudCover;
  String description;
  String icon;
  float rain;
  int sunrise;
  int sunset;
  float windSpeed;
} currentWeather;

// Forecast data structure (for 4 days)
struct ForecastData {
  String day;
  int date;
  float temp;
  int humidity;
  String icon;
} forecast[4];

// Moon phase data
int moonPhase = 0; // 0-7 (0=new, 4=full)

// Last update time
String lastUpdateTime = "";

// Function prototypes
void setupWiFi();
void fetchWeatherData();
void updateDisplay();
void drawWeatherIcon(int x, int y, String icon, int size);
void drawMoonPhase(int x, int y, int phase, int size);
String httpGETRequest(const char *serverName);

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n\n=== Weather Station Starting ===");

  // Initialize preferences
  Serial.println("Initializing preferences...");
  preferences.begin("weather", false);
  Serial.println("Preferences OK");

  // Initialize display
  Serial.println("Initializing display...");
  tft.init();
  Serial.println("Display init OK");

  tft.setRotation(0); // Portrait mode
  Serial.println("Rotation set to 0 (portrait)");

  // Turn on backlight FIRST
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, HIGH);
  Serial.println("Backlight ON");

  delay(100);

  // Fill screen with test color
  Serial.println("Filling screen RED for test...");
  tft.fillScreen(TFT_RED);
  delay(1000);

  Serial.println("Filling screen BLACK...");
  tft.fillScreen(TFT_BLACK);
  delay(500);

  // Draw brown/gold border frame
  Serial.println("Drawing border...");
  tft.fillRect(0, 0, 240, 320, 0x7A40);      // Brown background
  tft.fillRect(10, 10, 220, 300, TFT_BLACK); // Inner black area

  // Show welcome screen
  Serial.println("Drawing text...");
  tft.setTextColor(TFT_YELLOW, TFT_BLACK);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("Weather Station", 120, 140, 4);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawString("Connecting WiFi...", 120, 180, 2);
  Serial.println("Welcome screen drawn");

  // Setup WiFi
  Serial.println("Setting up WiFi...");
  setupWiFi();
  Serial.println("WiFi connected!");

  // Initialize time
  Serial.println("Configuring time...");
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);

  // Wait for time sync
  Serial.println("Waiting for time sync...");
  delay(2000);

  // Initial weather data fetch
  Serial.println("Fetching weather data...");
  fetchWeatherData();
  Serial.println("Setup complete!");
}

void loop() {
  static unsigned long lastWeatherUpdate = 0;
  static unsigned long lastDisplayUpdate = 0;

  // Update weather every 10 minutes
  if (millis() - lastWeatherUpdate > 600000 || lastWeatherUpdate == 0) {
    fetchWeatherData();
    lastWeatherUpdate = millis();
  }

  // Update display every 30 seconds
  if (millis() - lastDisplayUpdate > 30000 || lastDisplayUpdate == 0) {
    updateDisplay();
    lastDisplayUpdate = millis();
  }

  delay(100);
}

void setupWiFi() {
  WiFiManager wm;

  // Set custom parameters for city configuration
  WiFiManagerParameter custom_api_key("apikey", "OpenWeatherMap API Key",
                                      openWeatherMapApiKey.c_str(), 40);
  WiFiManagerParameter custom_city("city", "City Name", city.c_str(), 40);

  wm.addParameter(&custom_api_key);
  wm.addParameter(&custom_city);

  // Uncomment to reset settings
  // wm.resetSettings();

  bool res = wm.autoConnect("WeatherStation-AP");

  if (!res) {
    Serial.println("Failed to connect");
    ESP.restart();
  } else {
    Serial.println("Connected to WiFi");

    // Save custom parameters
    openWeatherMapApiKey = custom_api_key.getValue();
    city = custom_city.getValue();

    preferences.putString("apikey", openWeatherMapApiKey);
    preferences.putString("city", city);
  }
}

String httpGETRequest(const char *serverName) {
  WiFiClient client;
  HTTPClient http;

  http.begin(client, serverName);
  int httpResponseCode = http.GET();

  String payload = "{}";

  if (httpResponseCode > 0) {
    payload = http.getString();
  } else {
    Serial.print("Error code: ");
    Serial.println(httpResponseCode);
  }

  http.end();
  return payload;
}

void fetchWeatherData() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi not connected");
    return;
  }

  // Get current time for last update
  struct tm timeinfo;
  if (getLocalTime(&timeinfo)) {
    char buffer[20];
    strftime(buffer, sizeof(buffer), "%b %d %H:%M", &timeinfo);
    lastUpdateTime = String(buffer);
  }

  // Fetch current weather
  String currentWeatherURL =
      "http://api.openweathermap.org/data/2.5/weather?q=" + city + "," +
      countryCode + "&units=metric&appid=" + openWeatherMapApiKey;

  String currentPayload = httpGETRequest(currentWeatherURL.c_str());

  DynamicJsonDocument currentDoc(2048);
  deserializeJson(currentDoc, currentPayload);

  if (currentDoc.containsKey("main")) {
    currentWeather.temp = currentDoc["main"]["temp"];
    currentWeather.humidity = currentDoc["main"]["humidity"];
    currentWeather.pressure = currentDoc["main"]["pressure"];
    currentWeather.cloudCover = currentDoc["clouds"]["all"];
    currentWeather.description =
        currentDoc["weather"][0]["description"].as<String>();
    currentWeather.icon = currentDoc["weather"][0]["icon"].as<String>();
    currentWeather.sunrise = currentDoc["sys"]["sunrise"];
    currentWeather.sunset = currentDoc["sys"]["sunset"];
    currentWeather.windSpeed = currentDoc["wind"]["speed"];

    if (currentDoc.containsKey("rain")) {
      currentWeather.rain = currentDoc["rain"]["1h"] | 0;
    } else {
      currentWeather.rain = 0;
    }
  }

  // Fetch forecast
  String forecastURL =
      "http://api.openweathermap.org/data/2.5/forecast?q=" + city + "," +
      countryCode + "&units=metric&cnt=32&appid=" + openWeatherMapApiKey;

  String forecastPayload = httpGETRequest(forecastURL.c_str());

  DynamicJsonDocument forecastDoc(8192);
  deserializeJson(forecastDoc, forecastPayload);

  if (forecastDoc.containsKey("list")) {
    const char *daysOfWeek[] = {"SUN", "MON", "TUE", "WED",
                                "THU", "FRI", "SAT"};

    for (int i = 0; i < 4; i++) {
      int index = i * 8; // Every 8th item (24 hours apart)
      if (index < forecastDoc["list"].size()) {
        forecast[i].temp = forecastDoc["list"][index]["main"]["temp"];
        forecast[i].humidity = forecastDoc["list"][index]["main"]["humidity"];
        forecast[i].icon =
            forecastDoc["list"][index]["weather"][0]["icon"].as<String>();

        // Get day of week
        long dt = forecastDoc["list"][index]["dt"];
        time_t rawtime = (time_t)dt;
        struct tm *timeinfo = localtime(&rawtime);
        forecast[i].day = daysOfWeek[timeinfo->tm_wday];
        forecast[i].date = timeinfo->tm_mday;
      }
    }
  }

  // Calculate moon phase (simplified)
  time_t now = time(nullptr);
  struct tm *moonTimeInfo = localtime(&now);
  int day = moonTimeInfo->tm_mday;
  int month = moonTimeInfo->tm_mon + 1;
  int year = moonTimeInfo->tm_year + 1900;

  // Simplified moon phase calculation
  int r = year % 100;
  r %= 19;
  if (r > 9)
    r -= 19;
  r = ((r * 11) % 30) + month + day;
  if (month < 3)
    r += 2;
  r = (r % 30);
  moonPhase = r / 4; // 0-7
}

void updateDisplay() {
  // Get current time
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) {
    Serial.println("Failed to obtain time");
    return;
  }

  // Draw brown/gold border frame
  tft.fillRect(0, 0, 240, 320, 0x7A40);
  tft.fillRect(10, 10, 220, 300, TFT_BLACK);

  // Draw decorative corners (gold circles)
  tft.fillCircle(20, 20, 8, 0xFEA0);
  tft.fillCircle(220, 20, 8, 0xFEA0);
  tft.fillCircle(20, 300, 8, 0xFEA0);
  tft.fillCircle(220, 300, 8, 0xFEA0);

  // Header - Update time
  tft.setTextColor(TFT_YELLOW, TFT_BLACK);
  tft.setTextDatum(TC_DATUM);
  tft.drawString("Updated: " + lastUpdateTime, 120, 18, 2);

  // Current time (large)
  char timeStr[10];
  strftime(timeStr, sizeof(timeStr), "%H:%M", &timeinfo);
  tft.setTextColor(TFT_YELLOW, TFT_BLACK);
  tft.setTextDatum(TC_DATUM);
  tft.drawString(timeStr, 120, 35, 7);

  // Weather icon and temperature
  int iconY = 75;
  drawWeatherIcon(35, iconY, currentWeather.icon, 50);

  // Clock icon (simplified)
  tft.drawCircle(175, iconY + 25, 20, TFT_CYAN);
  tft.drawLine(175, iconY + 25, 175, iconY + 15, TFT_CYAN);
  tft.drawLine(175, iconY + 25, 185, iconY + 25, TFT_CYAN);

  // Temperature
  tft.setTextColor(TFT_YELLOW, TFT_BLACK);
  tft.setTextDatum(TR_DATUM);
  tft.drawString(String((int)currentWeather.temp), 215, iconY + 10, 7);
  tft.setTextDatum(TL_DATUM);
  tft.drawString("o", 215, iconY + 10, 2);
  tft.drawString("C", 222, iconY + 18, 4);

  // Rain indicator
  tft.setTextColor(TFT_YELLOW, TFT_BLACK);
  tft.setTextDatum(TR_DATUM);
  tft.drawString("Rain", 230, iconY + 45, 2);

  // Pressure
  tft.setTextColor(TFT_CYAN, TFT_BLACK);
  tft.setTextDatum(TC_DATUM);
  tft.drawString(String((int)currentWeather.pressure) + " hPa", 120, 145, 2);

  // 4-day forecast
  int forecastY = 170;
  int boxWidth = 50;
  int spacing = 5;

  for (int i = 0; i < 4; i++) {
    int x = 15 + (i * (boxWidth + spacing));

    // Day label
    tft.setTextColor(TFT_YELLOW, TFT_BLACK);
    tft.setTextDatum(TC_DATUM);
    tft.drawString(forecast[i].day, x + boxWidth / 2, forecastY, 2);

    // Date
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawString(String(forecast[i].date), x + boxWidth / 2, forecastY + 15,
                   2);

    // Weather icon (small)
    drawWeatherIcon(x + 10, forecastY + 30, forecast[i].icon, 30);

    // Temperature
    tft.setTextColor(TFT_CYAN, TFT_BLACK);
    tft.drawString(String((int)forecast[i].temp) + "o", x + boxWidth / 2,
                   forecastY + 65, 2);
  }

  // Sunrise/Sunset section
  int sunY = 250;

  // Sunrise
  tft.setTextColor(TFT_YELLOW, TFT_BLACK);
  tft.setTextDatum(TL_DATUM);
  tft.drawString("SUN", 20, sunY, 2);

  char sunriseStr[10];
  time_t sunriseTime = (time_t)currentWeather.sunrise;
  struct tm *sunriseInfo = localtime(&sunriseTime);
  strftime(sunriseStr, sizeof(sunriseStr), "%H:%M", sunriseInfo);

  tft.setTextColor(TFT_CYAN, TFT_BLACK);
  tft.drawString(sunriseStr, 20, sunY + 15, 2);

  // Moon phase
  tft.setTextColor(TFT_CYAN, TFT_BLACK);
  tft.setTextDatum(TC_DATUM);
  drawMoonPhase(120, sunY + 10, moonPhase, 25);
  tft.drawString("1st qtr", 120, sunY + 40, 2);

  // Sunset
  tft.setTextColor(TFT_YELLOW, TFT_BLACK);
  tft.setTextDatum(TR_DATUM);
  tft.drawString("SUN", 220, sunY, 2);

  char sunsetStr[10];
  time_t sunsetTime = (time_t)currentWeather.sunset;
  struct tm *sunsetInfo = localtime(&sunsetTime);
  strftime(sunsetStr, sizeof(sunsetStr), "%H:%M", sunsetInfo);

  tft.setTextColor(TFT_CYAN, TFT_BLACK);
  tft.drawString(sunsetStr, 220, sunY + 15, 2);

  // Cloud and Humidity
  tft.setTextColor(TFT_YELLOW, TFT_BLACK);
  tft.setTextDatum(TL_DATUM);
  tft.drawString("Cloud", 20, 290, 2);
  tft.setTextColor(TFT_CYAN, TFT_BLACK);
  tft.drawString(String(currentWeather.cloudCover) + "%", 70, 290, 2);

  tft.setTextColor(TFT_YELLOW, TFT_BLACK);
  tft.setTextDatum(TR_DATUM);
  tft.drawString("Humidity", 190, 290, 2);
  tft.setTextColor(TFT_CYAN, TFT_BLACK);
  tft.drawString(String(currentWeather.humidity) + "%", 220, 290, 2);
}

void drawWeatherIcon(int x, int y, String icon, int size) {
  // Simplified weather icons
  tft.setTextColor(TFT_CYAN, TFT_BLACK);

  if (icon.startsWith("01")) {
    // Clear sky - sun
    tft.fillCircle(x + size / 2, y + size / 2, size / 3, TFT_YELLOW);
  } else if (icon.startsWith("02")) {
    // Few clouds
    tft.fillCircle(x + size / 2, y + size / 2, size / 3, TFT_YELLOW);
    tft.fillRoundRect(x + size / 3, y + size / 2, size / 2, size / 3, 5,
                      TFT_WHITE);
  } else if (icon.startsWith("03") || icon.startsWith("04")) {
    // Clouds
    tft.fillRoundRect(x, y + size / 3, size, size / 2, 8, TFT_WHITE);
    tft.fillCircle(x + size / 4, y + size / 2, size / 4, TFT_WHITE);
    tft.fillCircle(x + 3 * size / 4, y + size / 2, size / 4, TFT_WHITE);
  } else if (icon.startsWith("09") || icon.startsWith("10")) {
    // Rain
    tft.fillRoundRect(x, y, size, size / 2, 8, TFT_LIGHTGREY);
    for (int i = 0; i < 3; i++) {
      tft.drawLine(x + size / 4 + i * size / 4, y + size / 2 + 5,
                   x + size / 4 + i * size / 4, y + size - 5, TFT_CYAN);
    }
  } else if (icon.startsWith("11")) {
    // Thunderstorm
    tft.fillRoundRect(x, y, size, size / 2, 8, TFT_DARKGREY);
    tft.drawLine(x + size / 2, y + size / 2, x + size / 3, y + size - 5,
                 TFT_YELLOW);
  } else if (icon.startsWith("13")) {
    // Snow
    tft.fillRoundRect(x, y, size, size / 2, 8, TFT_LIGHTGREY);
    for (int i = 0; i < 4; i++) {
      tft.drawString("*", x + size / 5 + i * size / 5, y + size / 2 + 5, 4);
    }
  } else {
    // Default - cloud
    tft.fillRoundRect(x + 5, y + size / 3, size - 10, size / 2, 8,
                      TFT_LIGHTGREY);
  }
}

void drawMoonPhase(int x, int y, int phase, int size) {
  // Draw moon circle
  tft.fillCircle(x, y, size / 2, TFT_WHITE);

  // Draw shadow based on phase
  if (phase == 0) {
    // New moon - all dark
    tft.fillCircle(x, y, size / 2, TFT_DARKGREY);
  } else if (phase == 1 || phase == 2) {
    // Waxing crescent/first quarter
    tft.fillCircle(x - size / 4, y, size / 2, TFT_DARKGREY);
  } else if (phase == 4) {
    // Full moon - no shadow
  } else if (phase == 5 || phase == 6) {
    // Waning gibbous/last quarter
    tft.fillCircle(x + size / 4, y, size / 2, TFT_DARKGREY);
  } else if (phase == 7) {
    // Waning crescent
    tft.fillCircle(x + size / 4, y, size / 2, TFT_DARKGREY);
  }
}
