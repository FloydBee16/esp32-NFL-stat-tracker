/*
 * ESP32 Live NFL Player Stats — Zero Flicker Version
 * ESP32-WROOM-32D + ILI9341 2.8" SPI TFT Display (240x320)
 */

#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>

// ========================
//   PIN CONFIGURATION
// ========================
#define TFT_CS    5
#define TFT_DC    2
#define TFT_RST   4
#define TFT_BL    21

// ========================
//   WIFI CONFIGURATION
// ========================
const char* WIFI_SSID = "YOUR_SSID";
const char* WIFI_PASS = "SSID_PASSWORD";

// ========================
//   ESPN API ENDPOINTS
// ========================
const char* SCOREBOARD_URL =
  "https://site.api.espn.com/apis/site/v2/sports/football/nfl/scoreboard";
const char* SUMMARY_TEMPLATE =
  "https://site.api.espn.com/apis/site/v2/sports/football/nfl/summary?event=";

// ========================
//   TIMING CONSTANTS
// ========================
const unsigned long FETCH_INTERVAL_MS = 120000;
const unsigned long PLAYER_DISPLAY_MS = 4000;

// ========================
//   COLOR DEFINITIONS (RGB565)
// ========================
#define COL_BG      ILI9341_BLACK
#define COL_HEADER  0x6D4A
#define COL_TEXT    ILI9341_WHITE
#define COL_VALUE   ILI9341_YELLOW
#define COL_TEAM    ILI9341_CYAN
#define COL_DIM     ILI9341_WHITE
#define COL_WARN    ILI9341_ORANGE

// ========================
//   DISPLAY OBJECT
// ========================
Adafruit_ILI9341 tft = Adafruit_ILI9341(TFT_CS, TFT_DC, TFT_RST);

// ========================
//   DATA STRUCTURES
// ========================
struct PlayerStat {
  char name[28];
  char team[4];
  char pos[4];
  char statLabel[10];
  char statValue[12];
};

#define MAX_PLAYERS 30
PlayerStat players[MAX_PLAYERS];
int playerCount = 0;
int currentPlayerIndex = 0;

bool playerInfoDrawn = false;

// ========================
//   SETUP
// ========================
void setup() {
  Serial.begin(115200);
  delay(200);

  tft.begin();
  tft.setRotation(3);
  
  pinMode(TFT_BL, OUTPUT);
  analogWrite(TFT_BL, 128);

  // Initial full clear ONCE at boot
  tft.fillScreen(COL_BG);
  showBootScreen("Booting...");

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  
  Serial.print("Connecting to WiFi");
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(500);
    Serial.print(".");
    attempts++;
  }
  Serial.println();

  if (WiFi.status() != WL_CONNECTED) {
    showBootScreen("WiFi FAILED");
    while (true) {
      tft.setTextColor(COL_WARN);
      tft.setCursor(20, 120);
      tft.print("WiFi Failed");
      delay(2000);
      tft.fillScreen(COL_BG);
      delay(2000);
    }
  }

  Serial.println("WiFi connected!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());
  
  showBootScreen("Connected!\nFetching...");
  delay(1000);
}

// ========================
//   GLOBAL VARIABLES FOR LOOP
// ========================
unsigned long lastFetchTime   = 0;
unsigned long playerStartTime = 0;

// ========================
//   MAIN LOOP
// ========================
void loop() {
  unsigned long now = millis();

  if (now - lastFetchTime >= FETCH_INTERVAL_MS || lastFetchTime == 0) {
    lastFetchTime = now;
    Serial.println("=== Fetching live games ===");
    fetchAllLivePlayerStats();
    
    if (playerCount > 0) {
      currentPlayerIndex = 0;
      playerStartTime = now;
      playerInfoDrawn = false;
      Serial.printf("Loaded %d players\n", playerCount);
    }
  }

  if (playerCount > 0 && now - playerStartTime >= PLAYER_DISPLAY_MS) {
    playerStartTime = now;
    currentPlayerIndex = (currentPlayerIndex + 1) % playerCount;
    playerInfoDrawn = false;
  }

  if (!playerInfoDrawn && playerCount > 0) {
    drawFullPlayerCard(&players[currentPlayerIndex]);
    playerInfoDrawn = true;
  }

  if (playerCount > 0) {
    updateProgressBar(now);
  } else {
    // Draw no-data screen only once
    static bool noDataShown = false;
    if (!noDataShown) {
      drawNoData();
      noDataShown = true;
    }
  }
  
  delay(10);
}

// ========================
//   BOOT SCREEN (uses fillScreen - OK for one-time boot)
// ========================
void showBootScreen(const char* msg) {
  tft.fillScreen(COL_BG);
  tft.fillRect(0, 0, 320, 36, COL_HEADER);
  tft.setTextColor(COL_TEXT);
  tft.setTextSize(2);
  tft.setCursor(8, 10);
  tft.print("NFL LIVE STATS");
  tft.setTextSize(2);
  tft.setCursor(10, 80);
  tft.setTextColor(COL_DIM);
  tft.print(msg);
}

// ========================
//   NO DATA SCREEN
// ========================
void drawNoData() {
  tft.fillScreen(COL_BG);
  tft.fillRect(0, 0, 320, 36, COL_HEADER);
  tft.setTextColor(COL_TEXT);
  tft.setTextSize(2);
  tft.setCursor(8, 10);
  tft.print("NFL LIVE STATS");
  tft.setTextSize(2);
  tft.setCursor(15, 80);
  tft.setTextColor(COL_DIM);
  tft.println("No live games.");
  tft.setCursor(15, 110);
  tft.println("NFL season:");
  tft.println("Sept - Feb");
  tft.setCursor(15, 150);
  tft.setTextColor(COL_WARN);
  tft.println("Retrying in 2m...");
}

// ========================
//   DRAW FULL PLAYER CARD (NO fillScreen - uses fillRect only)
// ========================
void drawFullPlayerCard(PlayerStat* p) {
  // Clear header area
  tft.fillRect(0, 0, 320, 36, COL_BG);
  
  // Header bar (purple)
  tft.fillRect(0, 0, 320, 36, COL_HEADER);
  tft.setTextColor(COL_TEXT);
  tft.setTextSize(2);
  tft.setCursor(8, 10);
  tft.printf("LIVE  %d/%d", currentPlayerIndex + 1, playerCount);
  
  // Clear and draw player name area
  tft.fillRect(10, 55, 300, 30, COL_BG);
  tft.setTextSize(3);
  tft.setTextColor(COL_TEXT);
  tft.setCursor(10, 55);
  
  String displayName = String(p->name);
  if (displayName.length() > 17) {
    displayName = displayName.substring(0, 16) + "..";
  }
  tft.println(displayName);
  
  // Clear and draw team & position
  tft.fillRect(10, 100, 200, 30, COL_BG);
  tft.setTextSize(3);
  tft.setTextColor(COL_TEAM);
  tft.setCursor(10, 100);
  tft.print(p->team);
  
  tft.setTextColor(COL_DIM);
  tft.setCursor(100, 100);
  tft.print(p->pos);
  
  // Divider line
  tft.fillRect(10, 138, 300, 2, ILI9341_DARKGREY);
  
  // Clear and draw stat label
  tft.fillRect(10, 153, 200, 25, COL_BG);
  tft.setTextSize(2);
  tft.setTextColor(COL_DIM);
  tft.setCursor(10, 153);
  tft.print(p->statLabel);
  
  // Clear and draw stat value (largest area)
  tft.fillRect(10, 185, 200, 60, COL_BG);
  tft.setTextSize(6);
  tft.setTextColor(COL_VALUE);
  tft.setCursor(10, 185);
  tft.print(p->statValue);
  
  // Clear and draw uptime
  tft.fillRect(270, 225, 50, 15, COL_BG);
  tft.setTextSize(1);
  tft.setTextColor(COL_DIM);
  tft.setCursor(280, 225);
  int totalMins = (millis() / 60000) % 60;
  tft.printf("%dm", totalMins);
}

// ========================
//   UPDATE PROGRESS BAR ONLY
// ========================
void updateProgressBar(unsigned long now) {
  unsigned long elapsed = now - playerStartTime;
  float progress = constrain((float)elapsed / PLAYER_DISPLAY_MS, 0.0, 1.0);
  
  int barW = 80;
  int barX = 320 - barW - 10;
  int barY = 14;
  
  // Clear old progress bar area
  tft.fillRect(barX, barY, barW, 8, COL_BG);
  
  // Draw border
  tft.drawRect(barX, barY, barW, 8, COL_TEXT);
  
  // Draw progress fill
  tft.fillRect(barX + 1, barY + 1, (int)((barW - 2) * progress), 6, COL_TEXT);
}

// ========================
//   ESPN API: FETCH ALL LIVE GAMES
// ========================
void fetchAllLivePlayerStats() {
  playerCount = 0;
  
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi disconnected, reconnecting...");
    WiFi.reconnect();
    delay(3000);
    return;
  }
  
  HTTPClient http;
  http.setTimeout(15000);
  
  Serial.println("Fetching scoreboard...");
  http.begin(SCOREBOARD_URL);
  int code = http.GET();
  
  if (code != 200) {
    Serial.printf("Scoreboard HTTP %d\n", code);
    http.end();
    return;
  }
  
  String payload = http.getString();
  http.end();
  Serial.printf("Scoreboard: %d bytes\n", payload.length());
  
  StaticJsonDocument<16384> sbDoc;
  DeserializationError err = deserializeJson(sbDoc, payload);
  if (err) {
    Serial.println("Scoreboard JSON error: " + String(err.c_str()));
    return;
  }
  
  JsonArray events = sbDoc["events"].as<JsonArray>();
  if (events.isNull()) {
    Serial.println("No events in scoreboard");
    return;
  }
  
  String liveEventIds[10];
  int liveCount = 0;
  
  for (JsonObject ev : events) {
    const char* state = ev["status"]["type"]["state"];
    if (state && String(state) == "in") {
      const char* eventId = ev["id"];
      if (eventId && liveCount < 10) {
        liveEventIds[liveCount] = String(eventId);
        liveCount++;
        Serial.println("Live game: " + String(eventId));
      }
    }
  }
  
  Serial.printf("Found %d live games\n", liveCount);
  
  for (int i = 0; i < liveCount && playerCount < MAX_PLAYERS; i++) {
    fetchGameSummary(liveEventIds[i]);
    delay(200);
  }
}

// ========================
//   ESPN API: FETCH GAME SUMMARY
// ========================
void fetchGameSummary(const String& eventId) {
  String url = String(SUMMARY_TEMPLATE) + eventId;
  
  HTTPClient http;
  http.setTimeout(15000);
  http.begin(url.c_str());
  
  int code = http.GET();
  if (code != 200) {
    Serial.printf("Summary HTTP %d for %s\n", code, eventId.c_str());
    http.end();
    return;
  }
  
  String payload = http.getString();
  http.end();
  Serial.printf("Summary %s: %d bytes\n", eventId.c_str(), payload.length());
  
  parseGameStats(payload);
}

// ========================
//   PARSE GAME STATS FROM JSON
// ========================
void parseGameStats(const String& json) {
  DynamicJsonDocument doc(32768);
  
  DeserializationError err = deserializeJson(doc, json);
  if (err) {
    Serial.println("Summary JSON error: " + String(err.c_str()));
    return;
  }
  
  JsonObject boxscore = doc["boxscore"].as<JsonObject>();
  if (boxscore.isNull()) return;
  
  JsonArray teams = boxscore["teams"].as<JsonArray>();
  if (teams.isNull()) return;
  
  for (JsonObject teamObj : teams) {
    const char* teamAbbr = teamObj["team"]["abbreviation"];
    if (!teamAbbr) continue;
    
    JsonArray statCategories = teamObj["statistics"].as<JsonArray>();
    if (statCategories.isNull()) continue;
    
    for (JsonObject statCat : statCategories) {
      const char* catName = statCat["label"];
      if (!catName) continue;
      
      if (!(String(catName) == "Passing" || 
            String(catName) == "Rushing" || 
            String(catName) == "Receiving")) {
        continue;
      }
      
      const char* statLabel = "";
      if (String(catName) == "Passing") {
        statLabel = "PASS YDS";
      } else if (String(catName) == "Rushing") {
        statLabel = "RUSH YDS";
      } else if (String(catName) == "Receiving") {
        statLabel = "REC YDS";
      }
      
      JsonArray athleteArray = statCat["athletes"].as<JsonArray>();
      if (athleteArray.isNull()) continue;
      
      int added = 0;
      for (JsonObject ath : athleteArray) {
        if (added >= 2) break;
        if (playerCount >= MAX_PLAYERS) return;
        
        const char* name = ath["athlete"]["displayName"];
        if (!name) continue;
        
        const char* pos = ath["athlete"]["position"]["abbreviation"];
        if (!pos) pos = "";
        
        String statVal = "0";
        
        JsonArray statList = ath["stats"].as<JsonArray>();
        if (!statList.isNull()) {
          for (JsonObject s : statList) {
            const char* sLabel = s["label"];
            const char* sValue = s["displayValue"];
            if (sLabel && sValue) {
              String labelStr = String(sLabel);
              if (labelStr.indexOf("Yds") >= 0 || labelStr.indexOf("YDS") >= 0) {
                statVal = String(sValue);
                break;
              }
            }
          }
        }
        
        if (statVal == "0" && ath.containsKey("displayValue")) {
          statVal = ath["displayValue"].as<String>();
        }
        
        if (statVal == "0" || statVal == "" || statVal == "--") continue;
        
        strncpy(players[playerCount].name, name, sizeof(players[playerCount].name) - 1);
        players[playerCount].name[sizeof(players[playerCount].name) - 1] = '\0';
        
        strncpy(players[playerCount].team, teamAbbr, sizeof(players[playerCount].team) - 1);
        players[playerCount].team[sizeof(players[playerCount].team) - 1] = '\0';
        
        strncpy(players[playerCount].pos, pos, sizeof(players[playerCount].pos) - 1);
        players[playerCount].pos[sizeof(players[playerCount].pos) - 1] = '\0';
        
        strncpy(players[playerCount].statLabel, statLabel, sizeof(players[playerCount].statLabel) - 1);
        players[playerCount].statLabel[sizeof(players[playerCount].statLabel) - 1] = '\0';
        
        strncpy(players[playerCount].statValue, statVal.c_str(), sizeof(players[playerCount].statValue) - 1);
        players[playerCount].statValue[sizeof(players[playerCount].statValue) - 1] = '\0';
        
        Serial.printf("  [%s] %s %s %s\n", teamAbbr, name, statLabel, statVal.c_str());
        playerCount++;
        added++;
      }
    }
  }
}
