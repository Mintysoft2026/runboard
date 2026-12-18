#define ARDUINOJSON_ENABLE_ARDUINO_STRING 1
#define ARDUINOJSON_ENABLE_STD_STRING 0
#define ARDUINOJSON_ENABLE_ARDUINO_STREAM 1
#define ARDUINOJSON_ENABLE_ARDUINO_PRINT 0
#include "Arduino.h"
unsigned long g_millis = 1000; SerialT Serial; WiFiT WiFi; MDNST MDNS; SPIT SPI; SDT SD;
#include "TurboDMD.ino"
#include <cassert>
#include <iostream>
int fails = 0;
const char* g_rawImgPath = nullptr; int g_rawReads = 0; int g_rawWrites = 0;
#define CHECK(c) do { if (!(c)) { fails++; std::cout << "FAIL line " << __LINE__ << ": " #c "  [" << api.lastCode << " " << api.lastBody << "]\n"; } } while (0)
void req(const char* m, const char* p, std::string body, std::string key = "k1") { api.request(m, p, body, key); }
std::string row(std::vector<int> v) { std::string s = "["; for (size_t i = 0; i < v.size(); i++) { if (i) s += ","; s += std::to_string(v[i]); } return s + "]"; }
std::string boardStr(int base) { std::string s = "["; for (int r = 0; r < 3; r++) { std::vector<int> v; for (int c = 0; c < 15; c++) v.push_back((base + r * 15 + c) % 72); if (r) s += ","; s += row(v); } return s + "]"; }
void dump(const char* fn) { FILE* f = fopen(fn, "w"); for (int y = 0; y < 32; y++) for (int x = 0; x < 128; x++) fprintf(f, "%d %d\n", dma->R[y][x], dma->G[y][x]); fclose(f); }
void tick(int ms) { for (int i = 0; i < ms; i += 10) { g_millis += 10; loop(); } }
// ---------------- v1.2 tests ----------------
int litPixels();
void familytests();
int litPixels() { int n = 0; for (int y = 0; y < 32; y++) for (int x = 0; x < 128; x++) if (dma->R[y][x] || dma->G[y][x]) n++; return n; }
void v12tests() {
  invertData = false; swapPanels = false; exitNote(); tick(100);
  // helpers
  CHECK(parseDuration("5") == 300); CHECK(parseDuration("4:30") == 270); CHECK(parseDuration("1:00:00") == 3600); CHECK(parseDuration("abc") == 0); CHECK(parseDuration("") == 0);
  CHECK(cmpVersion("1.2", "1.1") > 0); CHECK(cmpVersion("1.10", "1.9") > 0); CHECK(cmpVersion("1.2", "1.2") == 0); CHECK(cmpVersion("1.2", "1.2.3") < 0);
  // the scorekeeper was removed in 2.0.0: no page, no switch, nothing in Home Assistant
  CHECK(!server.routes.count("GET /score") && !server.routes.count("POST /score/do") && !server.routes.count("GET /score/state"));
  // Timers went in 2.2.0: no page, no box on Home, no command, and its controls are removed from Home Assistant
  CHECK(!server.routes.count("POST /timer") && !featTimer);
  // weather
  featWeather = true;
  g_web["https://api.open-meteo.com/v1/forecast?latitude=51.51&longitude=-0.13&current=temperature_2m,weather_code,wind_speed_10m&daily=temperature_2m_max,temperature_2m_min,precipitation_probability_max&timezone=Europe%2FLondon&forecast_days=1&wind_speed_unit=mph"] =
    {200, "{\"current\":{\"temperature_2m\":7.6,\"weather_code\":61,\"wind_speed_10m\":12.4},\"daily\":{\"temperature_2m_max\":[9.1],\"temperature_2m_min\":[3.2],\"precipitation_probability_max\":[80]}}"};
  fetchWeather(); CHECK(wx.ok && (int)lroundf(wx.temp) == 8 && wx.code == 61 && wx.rain == 80 && errWx.startsWith("ok"));
  // news (RSS with CDATA and entities)
  featNews = true;
  g_web[newsUrl.s] = {200, "<?xml version=\"1.0\"?><rss><channel><title>BBC News</title><item><title><![CDATA[Storm \xE2\x80\x98" "Darragh\xE2\x80\x99" " hits UK]]></title><link>x</link></item>"
                             "<item><title>Fish &amp; chips price up</title></item><item><title><![CDATA[Third <b>one</b>]]></title></item></channel></rss>"};
  fetchNews(); CHECK(headlines.size() == 3); if (headlines.size() == 3) { std::cout << "news0: " << headlines[0].s << "\n"; CHECK(headlines[0] == "STORM 'DARRAGH' HITS UK"); CHECK(headlines[1] == "FISH & CHIPS PRICE UP"); CHECK(headlines[2] == "THIRD <B>ONE</B>"); }
  // football
  featFootball = true; fbKey = "k"; fbTeam = "57";
  g_web["https://api.football-data.org/v4/teams/57/matches"] = {200, "{\"matches\":["
    "{\"utcDate\":\"2026-12-06T15:00:00Z\",\"status\":\"FINISHED\",\"homeTeam\":{\"tla\":\"ARS\"},\"awayTeam\":{\"tla\":\"CHE\"},\"score\":{\"fullTime\":{\"home\":2,\"away\":1}}},"
    "{\"utcDate\":\"2026-12-13T17:30:00Z\",\"status\":\"FINISHED\",\"homeTeam\":{\"tla\":\"LIV\"},\"awayTeam\":{\"tla\":\"ARS\"},\"score\":{\"fullTime\":{\"home\":0,\"away\":0}}},"
    "{\"utcDate\":\"2026-12-20T15:00:00Z\",\"status\":\"TIMED\",\"homeTeam\":{\"tla\":\"ARS\"},\"awayTeam\":{\"shortName\":\"Spurs\"},\"score\":{\"fullTime\":{\"home\":null,\"away\":null}}},"
    "{\"utcDate\":\"2026-12-27T15:00:00Z\",\"status\":\"SCHEDULED\",\"homeTeam\":{\"tla\":\"MUN\"},\"awayTeam\":{\"tla\":\"ARS\"},\"score\":{\"fullTime\":{\"home\":null,\"away\":null}}}]}"};
  fetchFootball(); CHECK(footy.ok && footy.last == "LIV 0-0 ARS" && footy.next == "ARS V SPURS" && footy.nextWhen == "SUN 20 DEC 15:00" && g_lastHeaders["X-Auth-Token"] == "k");
  std::cout << "football: " << footy.lastWhen.s << " / " << footy.nextWhen.s << "\n";
  // trains
  featTrains = true; trKey = "t"; trFrom = "kgx";
  g_web[(trBase + "/GetDepartureBoard/KGX?numRows=3").s] = {200, "{\"locationName\":\"London Kings Cross\",\"trainServices\":["
    "{\"std\":\"14:32\",\"etd\":\"On time\",\"platform\":\"5\",\"destination\":[{\"locationName\":\"Edinburgh\"}]},"
    "{\"std\":\"14:40\",\"etd\":\"14:52\",\"destination\":[{\"locationName\":\"Leeds\"}]},"
    "{\"std\":\"14:45\",\"etd\":\"Cancelled\",\"destination\":[{\"locationName\":\"Cambridge North\"}]}]}"};
  fetchTrains(); CHECK(trainsOk && trains.size() == 3 && trainStation == "LONDON KINGS CROSS" && trains[0].plat == "5" && trains[1].etd == "14:52" && trains[2].dest == "CAMBRIDGE NORTH" && g_lastHeaders["x-apikey"] == "t");
  // countdown
  featCountdown = true;
  { time_t n = time(nullptr) + 3 * 86400; struct tm t; localtime_r(&n, &t); char b[12]; strftime(b, sizeof(b), "%Y-%m-%d", &t); cdDate = b; }
  CHECK(countdownDays() == 3); cdDate = "2001-01-01"; CHECK(countdownDays() == -1); cdDate = "2099-12-25"; CHECK(countdownDays() > 0);
  // rotation: every page once via "show now", each on screen
  infoSecs = 5;
  showInfoNow(); CHECK(infoPage == IP_WEATHER); tick(200); CHECK(litPixels() > 20);
  tick(5100); CHECK(infoPage == IP_NEWS);
  for (int i = 0; i < 200 && infoPage == IP_NEWS; i++) tick(1000);
  CHECK(infoPage == IP_FOOT); tick(5100); CHECK(infoPage == IP_TRAINS); tick(200); CHECK(litPixels() > 20);
  tick(5100); CHECK(infoPage == IP_COUNTDOWN); tick(5100); CHECK(infoPage == -1 && showingText() == "clock");
  // automatic rotation on the clock
  infoEveryMin = 1; lastInfoEnd = millis(); tick(61000); CHECK(infoPage >= 0);
  infoEveryMin = 0; endInfo(); tick(1000);
  // Home Assistant
  featMqtt = true; mqttRetryAt = 0; tick(100);
  CHECK(mqtt.connected() && mqtt.pub.count("homeassistant/text/runboard_a3a4a5/message/config") && mqtt.pub["runboard/a3a4a5/status"] == "online");
  CHECK(mqtt.pub["runboard/a3a4a5/state"].find("\"f_weather\":\"ON\"") != std::string::npos);
  mqtt.inject("runboard/a3a4a5/message/set", "HELLO FROM HA"); CHECK(noteMode && boardText() == "HELLO FROM HA");
  mqtt.inject("runboard/a3a4a5/brightness/set", "77"); CHECK(brightness == 77);
  mqtt.inject("runboard/a3a4a5/colour/set", "Fire"); CHECK(colourMode == 1);
  mqtt.inject("runboard/a3a4a5/feature/news/set", "OFF"); CHECK(!featNews);
  mqtt.inject("runboard/a3a4a5/feature/animations/set", "OFF"); CHECK(animEveryMin == 0);
  mqtt.inject("runboard/a3a4a5/feature/animations/set", "ON"); CHECK(animEveryMin > 0);
  mqtt.inject("runboard/a3a4a5/display/set", "Clock"); CHECK(!noteMode);
  mqtt.inject("runboard/a3a4a5/timer/set", "2:00"); CHECK(!timer.running);       // Timers went in 2.2.0
  tick(100); CHECK(mqtt.pub["runboard/a3a4a5/state"].find("\"f_news\":\"OFF\"") != std::string::npos);
  // Improv: device info request
  { std::string pkt = "IMPROV"; pkt += (char)1; pkt += (char)0x03; pkt += (char)2; pkt += (char)0x03; pkt += (char)0;
    uint8_t sum = 0; for (char c : pkt) sum += (uint8_t)c; pkt += (char)sum;
    Serial.out.clear(); Serial.in = pkt; serviceImprov();
    CHECK(Serial.out.rfind("IMPROV", 0) == 0 && (uint8_t)Serial.out[7] == 0x04 && Serial.out.find("TurboDMD") != std::string::npos && Serial.out.find("2.2.0") != std::string::npos && Serial.out.find("Runboard") == std::string::npos); }
  // updates
  g_web[updateUrl.s] = {200, "{\"version\":\"2.3\",\"notes\":\"New stuff\",\"bin\":\"https://example.org/r.bin\",\"md5\":\"\"}"};
  CHECK(checkForUpdate() && updAvail && updLatest == "2.3");
  g_web["https://example.org/r.bin"] = {200, "BINARY"};
  CHECK(installUpdate() && Update.got == "BINARY");
  testActive = false;
  // automatic install: only once auto_install_after has passed, only 3-5 am, never when null
  { time_t n = time(nullptr); struct tm t; gmtime_r(&n, &t); char today[12]; strftime(today, sizeof(today), "%Y-%m-%d", &t);
    g_web[updateUrl.s] = {200, std::string("{\"version\":\"2.3\",\"bin\":\"https://example.org/r.bin\",\"auto_install_after\":\"") + today + "\"}"};
    checkForUpdate(); CHECK(autoInstallInDays() == 0);
    struct tm l; localtime_r(&n, &l); bool night = l.tm_hour >= 3 && l.tm_hour < 5; CHECK(autoUpdateDue() == night);
    g_web[updateUrl.s] = {200, "{\"version\":\"2.3\",\"bin\":\"https://example.org/r.bin\",\"auto_install_after\":null}"};
    checkForUpdate(); CHECK(updAvail && autoInstallInDays() == 9999 && !autoUpdateDue());
    g_web[updateUrl.s] = {200, "{\"version\":\"2.3\",\"bin\":\"https://example.org/r.bin\",\"auto_install_after\":\"2099-01-01\"}"};
    checkForUpdate(); CHECK(autoInstallInDays() > 1000 && !autoUpdateDue()); }
  g_web[updateUrl.s] = {200, "{\"version\":\"2.2.0\",\"bin\":\"x\"}"}; CHECK(checkForUpdate() && !updAvail);
  g_web[updateUrl.s] = {404, ""}; CHECK(!checkForUpdate() && updErr.length());
  // rollback
  CHECK(!otaPending && canSwitchBack());
  server.args = {}; server.routes["GET /updates"](); CHECK(server.lastBody.find("Switch back") != std::string::npos);
  restartPending = false; server.args = {{"a","rollback"}}; server.routes["POST /updates"](); CHECK(Update.rolled == 1 && restartPending && skipVer == "2.2.0");
  restartPending = false; setSkipVer("");
  g_web[updateUrl.s] = {200, "{\"version\":\"2.3\",\"bin\":\"https://example.org/r.bin\",\"previous\":[{\"version\":\"1.1\",\"bin\":\"https://example.org/old.bin\"},{\"version\":\"2.2.0\",\"bin\":\"x\"}]}"};
  CHECK(checkForUpdate() && previousReleases.size() == 1 && previousReleases[0].version == "1.1");
  g_web["https://example.org/old.bin"] = {200, "OLD"};
  server.args = {{"a","older"},{"ver","1.1"}}; server.routes["POST /updates"](); CHECK(installPending && skipVer == "2.3");
  tick(1000); CHECK(Update.got == "OLD"); testActive = false; setSkipVer("");
  // a version on trial is confirmed after a minute with Wi-Fi, or rolled back after 5 min without
  otaPending = true; serviceOtaConfirm(); CHECK(otaPending || millis() > 60000);
  g_millis += 61000; serviceOtaConfirm(); CHECK(!otaPending && g_otaMarked == 1);
  otaPending = true; WiFi.connected = false; g_millis += 300000; serviceOtaConfirm(); CHECK(g_otaRolledBack == 1); WiFi.connected = true; otaPending = false;
  // Wi-Fi setup hotspot
  WiFi.connected = false; staLostAt = 0; tick(1000); CHECK(!apMode); g_millis += 181000; loop(); CHECK(apMode && WiFi.apOn);
  server.args = {}; server.routes["GET /setup"](); CHECK(server.lastBody.find("HomeNet") != std::string::npos);
  wifiSsid = "Old";
  server.args = {{"ssid","HomeNet"},{"pass","secret"},{"cur","wrong"}}; server.routes["POST /setup"](); CHECK(wifiSsid == "Old");
  server.args = {{"ssid","HomeNet"},{"pass","secret"},{"cur","turbodmd"},{"apass","newpass"}}; server.routes["POST /setup"]();
  CHECK(wifiSsid == "HomeNet" && wifiPass == "secret" && adminPass == "newpass");
  WiFi.connected = true; restartPending = false; tick(61000); CHECK(!apMode);
  // BOOT held 5 s -> forget Wi-Fi + restart
  { int r0 = ESP.restarts; g_pin0 = LOW; tick(5200); g_pin0 = HIGH; CHECK(ESP.restarts > r0 && wifiSsid == ""); }
  // features page renders and saves
  server.args = {}; server.routes["GET /feeds"](); CHECK(server.lastBody.find("Home Assistant") != std::string::npos);
  server.args = {{"ievery","3"},{"isecs","8"}}; server.routes["POST /feeds/schedule"]();
  server.args = {{"f","4"},{"cdName","Birthday"},{"cdDate","2099-01-01"}}; server.routes["POST /feeds/set"]();
  featWeather = featNews = featFootball = featTrains = false;
  CHECK(!featTimer && infoEveryMin == 3 && infoSecs == 8 && cdName == "BIRTHDAY");
  server.args = {}; server.routes["GET /updates"](); CHECK(server.lastBody.find("version <b>2.2.0</b>") != std::string::npos);
  server.args = {}; server.routes["GET /wifi"](); CHECK(server.lastBody.find("BOOT") != std::string::npos);
  // colours follow the clock: green clock -> green info screens and message letters
  { alwaysClock = false; colourMode = 0; redGain = 0; greenGain = 100; infoColours = 0; noteFollow = true; featWeather = true; wx.ok = true;
    infoPage = IP_WEATHER; drawInfo();
    int red = 0, green = 0; for (int y = 0; y < 32; y++) for (int x = 0; x < 128; x++) { if (dma->R[y][x]) red++; if (dma->G[y][x]) green++; }
    CHECK(green > 50 && red == 0);
    infoColours = 1; drawInfo(); red = 0; for (int y = 0; y < 32; y++) for (int x = 0; x < 128; x++) if (dma->R[y][x]) red++; CHECK(red > 0);
    infoColours = 2; drawInfo(); green = 0; for (int y = 0; y < 32; y++) for (int x = 0; x < 128; x++) if (dma->G[y][x]) green++; CHECK(green == 0);
    infoColours = 0; endInfo(); alwaysClock = true;
    uint8_t r = 9, g = 9; clockColour(true, r, g); CHECK(r == 0 && g == 255);
    r = 0; g = 0; infoColour(P_RED, r = 255, g = 0); CHECK(r == 255 && g == 0);
    req("POST", "/local-api/text", "HI");
    red = 0; green = 0; for (int y = 0; y < 32; y++) for (int x = 0; x < 128; x++) { if (dma->R[y][x]) red++; if (dma->G[y][x]) green++; }
    CHECK(green > 10 && red == 0);
    noteFollow = false; drawNote(); red = 0; for (int y = 0; y < 32; y++) for (int x = 0; x < 128; x++) if (dma->R[y][x]) red++; CHECK(red > 10);
    noteFollow = true; exitNote(); redGain = 100; greenGain = 0; }
  // brightness schedule
  { int idx;
    schedFromString(SCHED_EXAMPLE);
    CHECK(schedulePercent(9 * 60, 2, idx) == 100 && schedulePercent(15 * 60, 2, idx) == 50 && schedulePercent(23 * 60, 2, idx) == 30 && schedulePercent(3 * 60, 2, idx) == 0);
    CHECK(schedulePercent(17 * 60, 2, idx) == 100 && schedulePercent(8 * 60, 2, idx) == 100 && schedulePercent(0, 2, idx) == 0);
    CHECK(parseHHMM("8") == 480 && parseHHMM("08:30") == 510 && parseHHMM("24:00") == 1440 && parseHHMM("25:00") == -1 && parseHHMM("x") == -1 && parseHHMM("") == -1);
    schedFromString("1320-420=10@1;");                       // 22:00-07:00 weeknights
    CHECK(schedulePercent(3 * 60, 2, idx) == 10);            // Tue 03:00 (from Monday night)
    CHECK(schedulePercent(3 * 60, 6, idx) == 10);            // Sat 03:00 (from Friday night)
    CHECK(schedulePercent(3 * 60, 0, idx) == 100);           // Sun 03:00 (from Saturday night: weekend)
    CHECK(schedulePercent(23 * 60, 6, idx) == 100 && schedulePercent(23 * 60, 1, idx) == 10);
    // form on the Display page
    auto post = [&](std::map<std::string, std::string> a) { server.args = a; server.routes["POST /display"](); };
    std::map<std::string, std::string> bs = {{"holdmin","10"},{"bright","50"},{"rgain","100"},{"ggain","0"},{"animevery","5"},{"animspeed","100"},{"flipms","60"},{"flipsteps","12"},{"clock24","1"},{"clkmhz",std::to_string(clkMHz)},{"latblank",std::to_string(latBlank)}};
    if (clkPhase) bs["clkphase"] = "1";
    bs["schedOn"] = "1"; bs["sf0"] = "00:00"; bs["st0"] = "00:00"; bs["sp0"] = "0";   // from 00:00 to 00:00 is empty -> removed
    bs["sf1"] = "22:00"; bs["st1"] = "07:00"; bs["sp1"] = "10"; bs["sd1"] = "0"; bs["sf2"] = "14:00"; bs["st2"] = "00:00"; bs["sp2"] = "0";
    post(bs); CHECK(schedOn && sched[0].from == 0 && sched[1].from == 1320 && sched[1].to == 420 && sched[1].pct == 10 && sched[2].to == 1440);
    server.request("GET", "/display", "", ""); CHECK(server.lastBody.find("Use a schedule") != std::string::npos && server.lastBody.find("value=\"22:00\"") != std::string::npos);
    // a dark period blanks the screen; a message wakes it to 40 %
    brightness = 200; schedFromString("0-1440=0@0;"); schedOn = true; wakeSet = false; tick(1100);
    CHECK(dma->bright == 0 && screenDark());
    req("POST", "/local-api/text", "WAKE"); CHECK(dma->bright == 80);
    tick(61000); CHECK(dma->bright == 0);
    mqtt.inject("runboard/a3a4a5/feature/schedule/set", "OFF"); CHECK(!schedOn && dma->bright == 200);
    tick(100); CHECK(mqtt.pub["runboard/a3a4a5/state"].find("\"f_schedule\":\"OFF\"") != std::string::npos);
    exitNote(); brightness = 128; applyBrightness(true); }
  // diagnostics
  server.args = {}; server.routes["GET /diag"]();
  CHECK(server.lastBody.find("TD-A3A4A5") != std::string::npos && server.lastBody.find("mailto:support@mintysoft.com") != std::string::npos && server.lastBody.find("Row line A") != std::string::npos);
  { std::string rep = diagReport().s; std::cout << rep.substr(0, 400) << "...\n";
    CHECK(rep.find("Board ID: TD-A3A4A5") != std::string::npos && rep.find("Version: v2.2.0") != std::string::npos && rep.find("Recent events") != std::string::npos);
    CHECK(rep.find(wifiPass.s.size() ? wifiPass.s : "@@none@@") == std::string::npos && rep.find("newpass") == std::string::npos); }
  server.args = {{"t","rowB"}}; server.routes["POST /diag"](); CHECK(testActive && diagTestKey == "rowB");
  CHECK(dma->R[0][5] == 255 && dma->R[2][5] == 0 && dma->R[4][5] == 255);
  server.args = {{"t","halves"}}; server.routes["POST /diag"](); CHECK(dma->R[3][3] == 255 && dma->G[3][3] == 0 && dma->G[20][3] == 255 && dma->R[20][3] == 0);
  server.args = {{"t","walk"}}; server.routes["POST /diag"](); tick(200); CHECK(diagWalkPos > 0);
  testActive = false;
  g_resetReason = ESP_RST_BROWNOUT; { bool found = false; for (auto& p : diagProblems()) if (p.indexOf("power dip") >= 0) found = true; CHECK(found); } g_resetReason = ESP_RST_POWERON;
  server.args = {}; server.routes["GET /diag.txt"](); CHECK(server.lastBody.find("TurboDMD diagnostics") == 0 && server.sent["Content-Disposition"].find("turbodmd-report.txt") != std::string::npos);
}


// ---------------- v1.2.4: original Run-DMD card read directly ----------------
void insertCard(const char* path) {   // like a restart with this card in the slot
  stopAnimation(); if (rawDrv != 0xFF) { sdcard_uninit(rawDrv); rawDrv = 0xFF; }
  cardKind = KIND_NONE; cardVersion = ""; g_rawImgPath = path;
  if (openRunDmdCard()) cardKind = KIND_RUNDMD;
  sdOk = cardKind != KIND_NONE; animTotal = 0; enabledAnims.clear();
  if (sdOk) loadAnimIndex();
}
void rawtests() {
  const char* img = getenv("RD_IMG"); const char* exp = getenv("RD_EXP");
  if (!img || !exp) { std::cout << "raw card tests SKIPPED (set RD_IMG and RD_EXP)\n"; return; }
  // a card that isn't a Run-DMD card (blank) is not used, and the disk is released
  insertCard((std::string(exp) + "/blank.img").c_str());
  CHECK(!sdOk && cardKind == KIND_NONE && rawDrv == 0xFF && cardText() == "not found");
  insertCard(img);
  CHECK(sdOk && cardKind == KIND_RUNDMD);
  CHECK(animTotal == atoi(getenv("RD_TOTAL"))); CHECK((int)enabledAnims.size() == atoi(getenv("RD_ENABLED")));
  CHECK(cardText() == std::string("Run-DMD card ") + getenv("RD_VER"));
  std::cout << "card: " << cardText().c_str() << ", " << animTotal << " animations, " << enabledAnims.size() << " enabled, " << g_rawReads << " block reads\n";
  // every listed animation plays frame-for-frame the same as the PC decoder (rundmd_card.py)
  FILE* L = fopen((std::string(exp) + "/list.txt").c_str(), "r"); int idx, n, en; char name[64];
  while (fscanf(L, "%d %d %d %63s", &idx, &n, &en, name) == 4) {
    CHECK(findAnimByName(name) == idx);
    CHECK((std::find(enabledAnims.begin(), enabledAnims.end(), idx) != enabledAnims.end()) == (en == 1));
    std::vector<uint8_t> want(4096 * n);
    FILE* E = fopen((std::string(exp) + "/" + std::to_string(idx) + ".bin").c_str(), "rb"); CHECK(fread(want.data(), 1, want.size(), E) == want.size()); fclose(E);
    CHECK(startAnimation(idx)); CHECK(player.active && player.raw && player.name == name);
    int shown = 0, bad = 0;
    while (player.active) {
      int before = player.step; player.nextAt = millis(); serviceAnimation();
      if (!player.active) break;
      if (player.step == before + 1) { if (memcmp(canvas.getBuffer(), want.data() + 4096 * shown, 4096)) bad++; shown++; }
    }
    CHECK(shown == n); CHECK(bad == 0);
    if (bad || shown != n) std::cout << "  anim " << idx << " " << name << ": shown " << shown << "/" << n << ", wrong frames " << bad << "\n";
  }
  fclose(L);
  CHECK(findAnimByName("x-men_06") > 0);              // case-insensitive prefix match
  CHECK(findAnimByName("NO_SUCH_ANIMATION") == -1);
  CHECK(!startAnimation(0)); CHECK(!startAnimation(60000));
  // Local API and settings page work with the Run-DMD card
  req("POST", "/local-api/animation", "{\"name\":\"HURRICANE_017\"}"); CHECK(api.lastCode == 201 && api.lastBody.find("{\"ok\":true,\"index\":") == 0);
  CHECK(showingText() == "animation HURRICANE_017");
  tick(60000); CHECK(!player.active);
  server.request("GET", "/", "", ""); CHECK(server.lastBody.find("Run-DMD card") != std::string::npos);
  CHECK(g_rawWrites == 0);                            // the card is never written
}

// ---------------- 2.0.0 "Family 2.0" ----------------
bool has(const std::string& hay, const char* needle) { return hay.find(needle) != std::string::npos; }
// A tiny made-up Run-DMD card (the format in the comment above openRunDmdCard): 4 animations, one switched off
void makeSynthCard(const char* path) {
  std::vector<uint8_t> img(512 * 400, 0);
  memcpy(img.data(), "DGD", 3); memcpy(img.data() + 0x1EF, "T001|TEST|", 10);
  const char* names[4] = {"ATTACK_FROM_MARS_001", "ATTACK_FROM_MARS_002", "MEDIEVAL_MADNESS_012", "TWILIGHT_ZONE_003"};
  for (int i = 0; i < 4; i++) {
    uint8_t* e = img.data() + 512 * (100 + i); uint32_t start = 200 + i * 10;
    e[0] = 0; e[1] = i + 1; e[2] = i != 1; e[3] = 1; e[4] = start >> 24; e[5] = start >> 16; e[6] = start >> 8; e[7] = start; e[8] = 1;
    strcpy((char*)e + 20, names[i]);
    uint8_t* pl = img.data() + 512 * start; pl[0] = 1; pl[1] = 5;
  }
  FILE* f = fopen(path, "wb"); fwrite(img.data(), 1, img.size(), f); fclose(f);
}
void familytests() {
  const char* PAGES[8] = {"/", "/display", "/feeds", "/files", "/wifi", "/updates", "/diag", "/info"};
  exitNote(); endInfo(); testActive = false; stopTimer(); tick(100);
  // --- names ---
  CHECK(String(FW_VERSION) == "2.2.0" && String(PRODUCT) == "turbodmd" && hostName == "turbodmd" && String(AP_NAME) == "TurboDMD-Setup" && boardId() == "TD-A3A4A5");
  CHECK(devId == "runboard_a3a4a5" && mqBase == "runboard/a3a4a5");      // Home Assistant ids are kept
  // --- every page: same menu in the same order, shared style, footer, and the old name nowhere ---
  for (auto p : PAGES) {
    server.page("GET", p); const std::string& b = server.lastBody;
    CHECK(server.lastCode == 200);
    size_t a = b.find("<nav>"), z = b.find("</nav>"); CHECK(a != std::string::npos && z != std::string::npos);
    std::string names; if (a != std::string::npos) { std::string nav = b.substr(a, z - a); size_t q = 0; while ((q = nav.find('>', nav.find("<a ", q))) != std::string::npos && q < nav.size()) { size_t e = nav.find("</a>", q); if (e == std::string::npos) break; names += nav.substr(q + 1, e - q - 1) + "|"; q = e; } }
    CHECK(names == "Home|Display|Feeds|Files|Wi-Fi|Updates|Diagnostics|Info|");
    if (names != "Home|Display|Feeds|Files|Wi-Fi|Updates|Diagnostics|Info|") std::cout << "  menu on " << p << ": " << names << "\n";
    CHECK(has(b, "href=/family.css") && has(b, "src=/logo.png") && has(b, "<footer>TurboDMD v2.2.0 &middot; TD-A3A4A5") && has(b, "Sign out"));
    CHECK(has(b, std::string("<a href=" + std::string(p) + " class=on>").c_str()));
    CHECK(!has(b, "Runboard") && !has(b, "runboard") && !has(b, "RUNBOARD") && !has(b, "coreboard") && !has(b, "corekeeper"));
    if (has(b, "unboard")) std::cout << "  old name on " << p << "\n";
  }
  CHECK(!has(diagReport().s, "unboard") && !has(diagReport().s, "Score"));
  server.page("GET", "/family.css"); CHECK(server.lastCode == 200 && has(server.lastBody, "--accent") && has(server.lastBody, ".banner"));
  server.page("GET", "/logo.png"); CHECK(server.lastCode == 200 && server.lastBody.size() == LOGO_PNG_LEN && server.lastBody.compare(1, 3, "PNG") == 0);
  server.page("GET", "/settings"); CHECK(server.lastCode == 303 && server.sent["Location"] == "/display");   // the page's old address
  // --- keys and passwords are never sent back to the browser ---
  apiKey = "API-KEY-SECRET"; fbKey = "FOOTBALL-SECRET"; trKey = "TRAINS-SECRET"; mqPass = "MQTT-SECRET"; adminPass = "ADMIN-SECRET"; wifiPass = "WIFI-SECRET";
  for (auto p : PAGES) { server.page("GET", p); for (auto sec : {"API-KEY-SECRET", "FOOTBALL-SECRET", "TRAINS-SECRET", "MQTT-SECRET", "ADMIN-SECRET", "WIFI-SECRET"}) CHECK(!has(server.lastBody, sec)); }
  server.page("GET", "/diag.txt"); for (auto sec : {"API-KEY-SECRET", "FOOTBALL-SECRET", "TRAINS-SECRET", "MQTT-SECRET", "ADMIN-SECRET", "WIFI-SECRET"}) CHECK(!has(server.lastBody, sec));
  std::map<std::string, std::string> d = {{"holdmin","10"},{"bright","50"},{"rgain","100"},{"ggain","0"},{"animevery","5"},{"animspeed","100"},{"flipms","60"},{"flipsteps","12"},{"clock24","1"},{"clkmhz",std::to_string(clkMHz)},{"latblank",std::to_string(latBlank)},{"key",""}};
  if (clkPhase) d["clkphase"] = "1";
  restartPending = false;
  server.page("POST", "/display", d); CHECK(apiKey == "API-KEY-SECRET" && !restartPending);            // blank box keeps the key
  { auto d2 = d; d2["key"] = " NEW-KEY "; server.page("POST", "/display", d2); CHECK(apiKey == "NEW-KEY"); }
  { auto d2 = d; d2["key__clear"] = "1"; server.page("POST", "/display", d2); CHECK(apiKey == ""); }
  server.page("POST", "/feeds/set", {{"f","2"},{"fbKey",""}}); server.page("POST", "/feeds/set", {{"f","3"},{"trKey","T2"}});
  server.page("POST", "/feeds/connection", {{"mqPass__clear","1"}}); server.page("POST", "/feeds/schedule", {{"ievery","0"},{"isecs","10"}});
  CHECK(fbKey == "FOOTBALL-SECRET" && trKey == "T2" && mqPass == "" && !featTimer);
  apiKey = "k1";
  // --- brightness is a percentage for people, 0-255 for the panel driver; there and back is exact ---
  { bool same = true; for (int p = 0; p <= 100; p++) { brightness = pctToBrightness(p); if (brightnessPct() != p) same = false; } CHECK(same); CHECK(pctToBrightness(100) == 255 && pctToBrightness(0) == 0 && pctToBrightness(250) == 255); }
  { auto d2 = d; d2["bright"] = "30"; server.page("POST", "/display", d2); CHECK(brightness == 77 && brightnessPct() == 30);
    server.page("GET", "/display"); CHECK(has(server.lastBody, "name=bright min=0 max=100 value=30")); }
  // --- 1.2.4 bug: a schedule change saved together with a panel timing change was lost ---
  { auto d2 = d; d2["clkmhz"] = clkMHz == 16 ? "20" : "16"; d2["schedOn"] = "1"; d2["sf0"] = "21:00"; d2["st0"] = "06:30"; d2["sp0"] = "15"; d2["sd0"] = "2";
    schedOn = false; schedFromString(""); restartPending = false;
    server.page("POST", "/display", d2);
    CHECK(restartPending && server.lastCode == 200 && has(server.lastBody, "Restarting"));
    CHECK(schedOn && sched[0].from == 21 * 60 && sched[0].to == 6 * 60 + 30 && sched[0].pct == 15 && sched[0].days == 2);
    restartPending = false; schedOn = false; schedFromString(""); saveSchedule(); applyBrightness(true); }
  // --- 1.2.4 bug: an animation name that isn't on the card did nothing and said nothing ---
  server.page("POST", "/play", {{"a","NO_SUCH_THING"}}); CHECK(server.lastCode == 303);
  server.page("GET", "/"); CHECK(has(server.lastBody, "No animation played") || has(server.lastBody, "No animation called"));
  server.page("GET", "/"); CHECK(!has(server.lastBody, "No animation"));                               // said once
  // --- Home: warning until the starting password is changed, update banner, pause and restart ---
  adminPass = ADMIN_PASS; updAvail = false; otaPending = false;
  server.page("GET", "/"); CHECK(has(server.lastBody, "Change the password") && !has(server.lastBody, "is available"));
  { bool found = false; for (auto& p : diagProblems()) if (p.indexOf("starting password") >= 0) found = true; CHECK(found); }
  adminPass = "something-else"; updAvail = true; updLatest = "2.3";
  server.page("GET", "/"); CHECK(!has(server.lastBody, "Change the password") && has(server.lastBody, "Version 2.3 is available"));
  otaPending = true; server.page("GET", "/"); CHECK(has(server.lastBody, "is on trial")); otaPending = false; updAvail = false; updLatest = "";
  brightness = 128; applyBrightness(true); CHECK(dma->bright == 128);
  server.page("POST", "/system", {{"a","pause"}}); CHECK(displayPaused && dma->bright == 0 && showingText() == "paused (panel dark)");
  req("POST", "/local-api/text", "STILL DARK"); tick(1500); CHECK(dma->bright == 0);                    // a message doesn't light a paused panel
  server.page("GET", "/"); CHECK(has(server.lastBody, "Resume display"));
  server.page("POST", "/system", {{"a","resume"}}); CHECK(!displayPaused && dma->bright > 0); exitNote(); tick(61000);
  { int r0 = ESP.restarts; restartPending = false; server.page("POST", "/system", {{"a","restart"}}); CHECK(restartPending && has(server.lastBody, "Restarting")); tick(900); CHECK(ESP.restarts == r0); tick(300); CHECK(ESP.restarts > r0); restartPending = false; }
  // --- Show logo ---
  server.page("POST", "/logotest"); CHECK(testActive && litPixels() > 500 && !startupInfoPending);
  { int blueish = 0, same = 0; for (int i = 0; i < 4096; i++) { uint8_t v = LOGO_PANEL[i]; if (dma->R[i / 128][i % 128] == LEVEL[v >> 4] && dma->G[i / 128][i % 128] == LEVEL[v & 15]) same++; } CHECK(same == 4096 && blueish == 0); }
  tick(29000); CHECK(testActive); tick(2000); CHECK(!testActive);
  server.page("POST", "/diag", {{"t","red"}}); CHECK(testActive); server.page("POST", "/diag", {{"t","stop"}}); CHECK(!testActive);
  // --- SHA-256: the published test vectors, and a longer one checked against Python's hashlib ---
  { Sha256 a; CHECK(a.hex() == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    Sha256 b; b.update((const uint8_t*)"abc", 3); CHECK(b.hex() == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    Sha256 c; std::string k(1000, 'a'); for (size_t i = 0; i < k.size(); i += 7) c.update((const uint8_t*)k.data() + i, std::min<size_t>(7, k.size() - i));
    CHECK(c.hex() == "41edece42d63e8d9bf515a9ba6932e1c20cbc9f5a5d134645adb5db1b9737ea3"); }
  // --- updates: checked by SHA-256, refused for another product, nothing kept from a bad download ---
  { std::string fw; for (int i = 0; i < 200; i++) fw += "FIRMWARE-IMAGE-";
    const char* good = "88912b64c6dd312921b3b0e041a356c63b74aad431f3bf63ca7ed3b42bf57a93";
    g_web["https://example.org/fw.bin"] = {200, fw};
    g_web[updateUrl.s] = {200, std::string("{\"product\":\"turbodmd\",\"version\":\"2.3\",\"bin\":\"https://example.org/fw.bin\",\"sha256\":\"") + good + "\"}"};
    CHECK(checkForUpdate() && updAvail && updSha == good);
    int e0 = Update.ended, a0 = Update.aborted;
    CHECK(installUpdate() && Update.got == fw && Update.ended == e0 + 1 && Update.aborted == a0); testActive = false;
    g_httpNoSize = true; CHECK(installUpdate() && Update.got == fw && Update.ended == e0 + 2); g_httpNoSize = false; testActive = false;   // a server that doesn't say the size
    { std::string up = good; for (auto& ch : up) ch = toupper(ch); CHECK(installFrom("https://example.org/fw.bin", "", up.c_str())); testActive = false; }   // capitals in the feed are fine
    g_web["https://example.org/fw.bin"] = {200, fw + "X"};                                            // one byte different
    CHECK(!installUpdate() && has(updErr.s, "checksum") && Update.aborted == a0 + 1 && Update.ended == e0 + 3 && Update.got.empty() && !testActive);
    g_web[updateUrl.s] = {200, "{\"product\":\"turbodmd-colour\",\"version\":\"9.9.9\",\"bin\":\"https://example.org/fw.bin\"}"};
    CHECK(!checkForUpdate() && !updAvail && has(updErr.s, "different product") && updBin == "" && !autoUpdateDue());
    server.page("POST", "/updates", {{"a","install"}}); CHECK(!installPending);
    g_web[updateUrl.s] = {200, "{\"version\":\"2.3\",\"bin\":\"https://example.org/fw.bin\",\"previous\":[{\"product\":\"turbodmd-colour\",\"version\":\"1.1.0\",\"bin\":\"x\"},{\"version\":\"1.2.4\",\"bin\":\"y\",\"sha256\":\"abc\"}]}"};
    CHECK(checkForUpdate() && updAvail && previousReleases.size() == 1 && previousReleases[0].version == "1.2.4" && previousReleases[0].sha == "abc");   // no product name = a feed from before 2.0.0
    g_web[updateUrl.s] = {404, ""}; updAvail = false; updLatest = ""; updErr = ""; previousReleases.clear(); }
  // --- 2.2.0: home-screen icons, and a progress bar on the web page while a version installs ---
  { server.authOk = false; forgetSessions();                                       // a phone fetches icons without signing in
    server.page("GET", "/apple-touch-icon.png"); CHECK(server.lastCode == 200 && server.lastBody.size() == ICON180_PNG_LEN && server.lastBody.compare(1, 3, "PNG") == 0);
    server.page("GET", "/icon-192.png"); CHECK(server.lastCode == 200 && server.lastBody.size() == ICON192_PNG_LEN && server.lastBody.compare(1, 3, "PNG") == 0);
    server.page("GET", "/manifest.webmanifest");
    { JsonDocument m; CHECK(server.lastCode == 200 && !deserializeJson(m, server.lastBody) && String(m["name"].as<const char*>()) == "TurboDMD" && String(m["icons"][0]["src"].as<const char*>()) == "/icon-192.png" && String(m["display"].as<const char*>()) == "standalone"); }
    server.page("GET", "/login"); CHECK(has(server.lastBody, "rel=manifest href=/manifest.webmanifest") && has(server.lastBody, "rel=apple-touch-icon"));
    server.page("GET", "/api/update"); CHECK(server.lastCode == 401);               // the progress needs a sign-in, and says so plainly (no redirect)
    server.authOk = true;
    updErr = ""; server.page("GET", "/api/update"); CHECK(server.lastCode == 200 && server.lastBody == "{\"version\":\"2.2.0\",\"busy\":false,\"pct\":null,\"step\":\"\",\"error\":\"\"}");
    std::string fw; for (int i = 0; i < 400; i++) fw += "FIRMWARE-IMAGE-";
    g_web["https://example.org/fw2.bin"] = {200, fw};
    g_web[updateUrl.s] = {200, "{\"product\":\"turbodmd\",\"version\":\"2.3'<x>\",\"bin\":\"https://example.org/fw2.bin\"}"};
    CHECK(checkForUpdate() && updAvail);
    server.page("POST", "/updates", {{"a","install"}});
    CHECK(installPending && server.lastCode == 200 && has(server.lastBody, "<progress id=ubar") && has(server.lastBody, "/api/update") && has(server.lastBody, "from='2.2.0',v='2.3x'") && !has(server.lastBody, "http-equiv=refresh"));
    server.page("GET", "/api/update"); CHECK(has(server.lastBody, "\"busy\":true") && has(server.lastBody, "\"pct\":null"));
    // while it downloads, the page's questions are answered between percent steps, and nothing else is
    std::vector<int> pcts; int others = 0; bool sawRestart = false;
    server.onHandle = [&]() {
      server.page("GET", "/api/update"); JsonDocument d; deserializeJson(d, server.lastBody);
      if (server.lastCode == 200 && d["busy"].as<bool>()) { pcts.push_back(d["pct"].as<int>()); if (String(d["step"].as<const char*>()) == "RESTARTING") sawRestart = true; }
      server.page("GET", "/"); if (server.lastCode != 503) others++;
      server.page("POST", "/system", {{"a","restart"}}); if (server.lastCode != 503 || restartPending) others++;
    };
    int e0 = Update.ended;
    installPending = false; CHECK(installFrom(updBin, updMd5, updSha) && Update.ended == e0 + 1 && Update.got == fw);
    server.onHandle = nullptr; testActive = false;
    CHECK(pcts.size() >= 5 && pcts.front() == 0 && pcts.back() == 100 && std::is_sorted(pcts.begin(), pcts.end()) && sawRestart && others == 0 && !installing);
    server.page("GET", "/"); CHECK(server.lastCode == 200);                         // pages are back afterwards
    // a download that fails: the page is told why, and the board is not left "installing"
    g_web["https://example.org/fw2.bin"] = {404, ""};
    CHECK(!installFrom(updBin, updMd5, updSha) && !installing);
    server.page("GET", "/api/update"); CHECK(has(server.lastBody, "\"busy\":false") && has(server.lastBody, "\"error\":\"download failed"));
    g_web[updateUrl.s] = {404, ""}; updAvail = false; updLatest = ""; updErr = ""; updBin = ""; previousReleases.clear(); }
  // --- 2.2.0: the data feed (shared-contract.md v0.3): pieces over MQTT, shown with the other feeds ---
  { const std::string P = "mintyserver/feed/turbodmd/";
    auto piece = [](const std::string& extra) { return std::string("{\"label\":\"LEXUS BATTERY\",\"short\":\"LEX\",\"text\":\"67%\",\"value\":67,\"unit\":\"%\",\"level\":\"ok\",\"order\":10") + extra + "}"; };
    long now = (long)time(nullptr);
    server.authOk = true; exitNote(); endInfo(); testActive = false; infoEveryMin = 0; infoSecs = 5;
    featWeather = featNews = featFootball = featTrains = featCountdown = false;
    CHECK(feedPrefix == "mintyserver/feed/turbodmd" && !featFeed);                    // off until the owner turns it on
    featMqtt = true; mqtt.disconnect(); mqtt.subs.clear(); mqttRetryAt = 0; tick(100);
    CHECK(mqtt.connected() && std::count(mqtt.subs.begin(), mqtt.subs.end(), "mintyserver/feed/turbodmd/+") == 0);
    { JsonDocument c; deserializeJson(c, mqtt.pub["runboard/a3a4a5/capabilities"]);
      CHECK(String(c["product"].as<const char*>()) == "turbodmd" && c["feed"] == 1 && c["feed_on"] == false && String(c["colours"].as<const char*>()) == "rg" && c["scroll"] == false && c["bars"] == true && c["max_pieces"] == 24 && c["cols"] == 15); }
    mqtt.inject(P + "x", piece("")); CHECK(feedPieces.empty());                       // feed off: nothing is taken
    // turning it on (the private Mintyserver page) subscribes and says so
    server.page("GET", "/feeds"); CHECK(!has(server.lastBody, "Mintyserver") && !has(server.lastBody, "/mintyserver"));     // nothing leads to it
    server.page("GET", "/mintyserver"); CHECK(has(server.lastBody, "Caution - Do not activate MintyServer! Doing so could cause irreparable damage to your screen. Don't say you weren't warned!!") && has(server.lastBody, "name=feedPfx"));
    server.page("POST", "/mintyserver", {{"feedPfx"," mintyserver/feed/turbodmd/ "}});
    server.page("POST", "/feeds/toggle", {{"k","mintyserver"},{"back","/mintyserver"}}); CHECK(server.sent["Location"] == "/mintyserver");
    server.page("POST", "/feeds/connection", {{"mqHost","broker"},{"mqPort","1883"}}); mqtt.subs.clear(); tick(100);
    CHECK(featFeed && feedPrefix == "mintyserver/feed/turbodmd" && mqtt.connected() && std::count(mqtt.subs.begin(), mqtt.subs.end(), "mintyserver/feed/turbodmd/+") == 1 && std::count(mqtt.subs.begin(), mqtt.subs.end(), "mintyserver/status") == 1);
    CHECK(has(mqtt.pub["runboard/a3a4a5/capabilities"], "\"feed_on\":true") && mqtt.pub.count("homeassistant/switch/runboard_a3a4a5/f_feed/config") && has(mqtt.pub["runboard/a3a4a5/state"], "\"f_feed\":\"ON\""));
    server.page("GET", "/feeds"); CHECK(has(server.lastBody, "Mintyserver feeds") && has(server.lastBody, "Mintyserver connection") && has(server.lastBody, "st-ok'>Connected to broker") && !has(server.lastBody, "Home Assistant feeds"));
    server.page("GET", "/feeds/connection"); CHECK(has(server.lastBody, "pill ok") && has(server.lastBody, "Do you want to use your TurboDMD with Home Assistant?") && has(server.lastBody, "details class=inf"));
    // the contract's own example
    mqtt.inject(P + "lexus.battery", "{\"id\":\"lexus.battery\",\"label\":\"LEXUS BATTERY\",\"short\":\"LEX\",\"text\":\"67%\",\"value\":67,\"unit\":\"%\",\"level\":\"ok\",\"order\":10,\"min\":0,\"max\":100,\"ts\":1797540000,\"stale_after_s\":28800}");
    CHECK(feedPieces.size() == 1 && feedPieces[0].label == "LEXUS BATTERY" && feedPieces[0].shortName == "LEX" && feedPieces[0].text == "67%" && feedPieces[0].level == 1 && feedPieces[0].order == 10 && feedPieces[0].bar == 67 && feedPieces[0].staleAfter == 28800);
    CHECK(!noteMode && boardText() != "67%");                                         // never a message, no hold time
    // order, update in place, removal by an empty message, other topics left alone
    mqtt.inject(P + "z", "{\"text\":\"Z\",\"order\":1}"); mqtt.inject(P + "m", "{\"text\":\"x\"}");
    mqtt.inject(P + "lexus.battery", "{\"label\":\"LEXUS BATTERY\",\"text\":\"70%\",\"order\":10}");
    CHECK(feedPieces.size() == 3 && feedPieces[0].id == "z" && feedPieces[1].id == "lexus.battery" && feedPieces[1].text == "70%" && feedPieces[1].bar == -1 && feedPieces[2].id == "m" && feedPieces[2].text == "X");
    mqtt.inject(P + "z", ""); CHECK(feedPieces.size() == 2);
    mqtt.inject(P + "a/b", piece("")); mqtt.inject("mintyserver/feed/turbodmd_colour/q", piece("")); mqtt.inject(P + "bad", "not json"); mqtt.inject(P + "big", piece(",\"pad\":\"" + std::string(300, 'x') + "\""));
    CHECK(feedPieces.size() == 2 && feedIgnored == 2);
    // text is limited, other characters are blanks, a percentage needs no range, a range gives a bar
    feedClear(); feedActive = "mintyserver/feed/turbodmd";
    mqtt.inject(P + "t", "{\"text\":\"12\xC2\xB0" "c outside and far too long\",\"label\":\"living room temperature\",\"short\":\"LIVING\",\"value\":2.5,\"unit\":\"KW\",\"min\":0,\"max\":5}");
    CHECK(feedPieces[0].text == "12 C OUTSIDE AN" && feedPieces[0].label == "LIVING ROOM TEM" && feedPieces[0].shortName == "LIVI" && feedPieces[0].bar == 50);
    mqtt.inject(P + "u", "{\"text\":null,\"value\":null}"); CHECK(feedPieces.size() == 2 && feedPieces[1].text == "--" && feedPieces[1].bar == -1 && feedPieces[1].label == "U");
    mqtt.inject(P + "v", "{\"text\":\"4C\",\"value\":4,\"unit\":\"C\"}"); CHECK(feedPieces[2].bar == -1);
    // at most 24, but pieces already held still update
    feedClear(); for (int i = 0; i < 30; i++) { char id[8]; snprintf(id, sizeof(id), "p%02d", i); mqtt.inject(P + id, piece(",\"order\":" + std::to_string(i))); }
    CHECK(feedPieces.size() == 24); mqtt.inject(P + "p03", "{\"text\":\"NEW\",\"order\":3}"); CHECK(feedPieces.size() == 24 && feedPieces[3].text == "NEW");
    // stale: only from the piece's own limit, or while Mintyserver says it is offline
    feedClear();
    mqtt.inject(P + "old", piece(",\"ts\":" + std::to_string(now - 7 * 3600) + ",\"stale_after_s\":28800"));
    mqtt.inject(P + "older", piece(",\"order\":11,\"ts\":" + std::to_string(now - 9 * 3600) + ",\"stale_after_s\":28800"));
    mqtt.inject(P + "nolimit", piece(",\"order\":12,\"ts\":1000"));
    CHECK(!feedStale(feedPieces[0]) && feedStale(feedPieces[1]) && !feedStale(feedPieces[2]) && feedServer == -1);
    mqtt.inject("mintyserver/status", "offline"); CHECK(feedStale(feedPieces[0]) && has(feedStatus().s, "Mintyserver offline"));
    mqtt.inject("mintyserver/status", "online"); CHECK(!feedStale(feedPieces[0]) && has(feedStatus().s, "3 pieces (1 stale) on mintyserver/feed/turbodmd, Mintyserver online"));
    server.page("GET", "/diag.txt"); CHECK(has(server.lastBody, "Data feed: 3 pieces (1 stale)"));
    // the page: three to a page, name left, reading right in the level's colour, stale dimmer, a bar under a range
    feedClear(); colourMode = 0; redGain = 100; greenGain = 0; infoColours = 0;
    mqtt.inject(P + "a", "{\"label\":\"LEXUS BATTERY\",\"short\":\"LEX\",\"text\":\"50%\",\"value\":50,\"unit\":\"%\",\"level\":\"ok\",\"order\":1}");
    mqtt.inject(P + "b", "{\"label\":\"POWERWALL\",\"text\":\"12%\",\"level\":\"alert\",\"order\":2}");
    mqtt.inject(P + "c", "{\"label\":\"FIAT BATTERY\",\"text\":\"40%\",\"value\":40,\"unit\":\"%\",\"level\":\"warn\",\"order\":3,\"ts\":" + std::to_string(now - 9 * 3600) + ",\"stale_after_s\":28800}");
    mqtt.inject(P + "d", "{\"label\":\"OUTSIDE\",\"text\":\"4C\",\"order\":4}");
    CHECK(infoAvailable(IP_FEED) && feedPages() == 2);
    alwaysClock = false;
    showInfoNow(); CHECK(infoPage == IP_FEED && showingText() == "data feed" && !noteMode);
    auto px = [&](int x, int y) { return std::make_pair((int)dma->R[y][x], (int)dma->G[y][x]); };
    CHECK(px(127, 0) == std::make_pair(0, 255) && px(0, 0).first > 0 && px(0, 0).second == 0);      // row 1: green reading, name in the clock colour
    CHECK(px(0, 8) == std::make_pair(0, 255) && px(63, 9) == std::make_pair(0, 255) && px(64, 8) == std::make_pair(0, 56) && px(127, 9) == std::make_pair(0, 56));   // its bar: half full
    CHECK(px(127, 11) == std::make_pair(255, 0) && px(0, 19) == std::make_pair(0, 0));               // row 2: red, no bar
    CHECK(px(127, 22) == std::make_pair(89, 52) && px(0, 30) == std::make_pair(89, 52) && px(127, 31) == std::make_pair(19, 11));   // row 3: stale amber is dimmer, and so is its bar
    tick(5200); CHECK(infoPage == IP_FEED && px(127, 12).first > 0 && px(127, 0) == std::make_pair(0, 0));   // page 2: one piece, centred
    tick(5200); CHECK(infoPage < 0);                                                  // both pages shown, back to the clock
    infoColours = 2; infoPage = IP_FEED; infoStart = millis(); drawFeed(); CHECK(px(127, 0) == std::make_pair(255, 0)); infoColours = 0; endInfo();   // "Red only" stays red
    // 2.2.0: the small clock at the top right. Red, never the reading's colour, and the reading moves left of it
    { alwaysClock = true; clockLarge = false; bool was24 = clock24;
      clock24 = true; CHECK(cornerText().length() == 5 && cornerText()[2] == ':');
      clock24 = false; { String t = cornerText(); CHECK(t.endsWith("AM") || t.endsWith("PM")); }
      clock24 = true; infoColours = 0; infoPage = IP_FEED; infoStart = millis(); drawInfo();
      int red = 0, green = 0; for (int y = 0; y < 6; y++) for (int x = 128 - 19; x < 128; x++) { if (dma->R[y][x]) red++; if (dma->G[y][x]) green++; }
      CHECK(red > 20 && green == 0);                                   // only the red clock in its corner
      int left = 0; for (int y = 0; y < 7; y++) for (int x = 90; x < 128 - 19; x++) if (dma->G[y][x]) left++;
      CHECK(left > 0);                                                  // the green reading sits beside it, not under it
      CHECK(px(127, 11) == std::make_pair(255, 0));                     // rows below the clock still reach the edge
      clockLarge = true; drawInfo(); red = 0; for (int y = 0; y < 8; y++) for (int x = 128 - 31; x < 128 - 19; x++) if (dma->R[y][x] && !dma->G[y][x]) red++;
      CHECK(red > 5 && cornerW == 0);                                   // Large is wider, and the corner is released after the frame
      clockLarge = false; endInfo();
      alwaysClock = false; cornerPrepare(); CHECK(cornerW == 0); alwaysClock = true; cornerPrepare(); CHECK(cornerW == 19 && cornerH == 6); cornerOff();
      // the Feeds setup page: the switch, the size and the colours
      server.authOk = true;
      server.page("GET", "/feeds"); CHECK(has(server.lastBody, "Feeds setup") && has(server.lastBody, "Regular clock always shown"));
      server.page("GET", "/feeds/setup"); CHECK(has(server.lastBody, "<body class=one>") && has(server.lastBody, "Always show clock") && has(server.lastBody, "Clock size") && has(server.lastBody, "class='oo on'"));
      server.page("POST", "/feeds/toggle", {{"k","clock"},{"back","/feeds/setup"}}); CHECK(!alwaysClock);
      server.page("POST", "/feeds/toggle", {{"k","clock"},{"back","/feeds/setup"}}); CHECK(alwaysClock);
      server.page("POST", "/feeds/setup", {{"csize","1"},{"icol","2"}}); CHECK(clockLarge && infoColours == 2 && server.lastCode == 303);
      server.page("POST", "/feeds/setup", {{"csize","0"},{"icol","0"}}); CHECK(!clockLarge && infoColours == 0);
      clock24 = was24; alwaysClock = false; }
    // Home Assistant's switch turns it off, and the pieces go
    mqtt.inject("runboard/a3a4a5/feature/feed/set", "OFF"); mqtt.subs.clear(); tick(100);
    CHECK(!featFeed && feedPieces.empty() && !infoAvailable(IP_FEED) && mqtt.subs.size() == 2 && has(feedStatus().s, "off"));
    featFeed = true; featMqtt = false; server.page("POST", "/mintyserver", {{"feedPfx","bad/#"}}); CHECK(feedPrefix == "mintyserver/feed/turbodmd" && has(feedStatus().s, "MQTT connection is switched off"));
    featFeed = false; featMqtt = false; saveFeatures(); tick(100); feedIgnored = 0; redGain = 100; greenGain = 0; }
  // --- 2.2.0: the Feeds pages ---
  { server.authOk = true; exitNote(); endInfo(); testActive = false;
    featWeather = featNews = featFootball = featTrains = featCountdown = featFeed = featMqtt = false; useHa = false;
    feedGroupsOff = "\n"; feedItemsOff = "\n"; fbKey = ""; cdDate = ""; wxLat = "51.5"; wxLon = "-0.1"; saveFeatures();
    // the menu: built-in feeds, the schedule and Home Assistant; nothing about Mintyserver; the words "live info" nowhere
    server.page("GET", "/feeds"); { const std::string& b = server.lastBody;
      CHECK(has(b, "<body class=one>") && has(b, "TurboDMD built-in feeds") && has(b, "0 of 5 switched on") && has(b, "Feed display schedule") && has(b, "Not used") && !has(b, "Home Assistant feeds") && !has(b, "ive info")); }
    server.page("GET", "/features"); CHECK(server.lastCode == 303 && server.sent["Location"] == "/feeds");
    server.page("GET", "/"); CHECK(!has(server.lastBody, "ive info") && !has(server.lastBody, "Timer") && has(server.lastBody, "Show the feeds now"));
    // built-in feeds: red OFF when ready, grey OFF that cannot be pressed until set up, green ON when on. One size for all three.
    server.page("GET", "/feeds/builtin"); { const std::string& b = server.lastBody;
      CHECK(has(b, "class='oo off'>OFF") && has(b, "class='oo na' disabled>OFF") && has(b, "Needs a date") && has(b, "/feeds/set?f=0") && has(b, "/feeds/group?g=sport") && has(b, "/feeds/group?g=travel") && !has(b, "class='oo on'")); }
    server.page("POST", "/feeds/toggle", {{"k","b:0"},{"back","/feeds/builtin"}}); CHECK(featWeather && server.sent["Location"] == "/feeds/builtin");
    server.page("GET", "/feeds/builtin"); CHECK(has(server.lastBody, "class='oo on'>ON"));
    server.page("POST", "/feeds/toggle", {{"k","b:0"},{"back","/feeds/builtin"}}); CHECK(!featWeather);
    server.page("GET", "/feeds/group", {{"g","sport"}}); CHECK(has(server.lastBody, "Enter key to enable") && has(server.lastBody, "class='oo na' disabled"));
    server.page("POST", "/feeds/toggle", {{"k","b:2"},{"back","/feeds/group?g=sport"}}); CHECK(!featFootball);                    // whatever is posted
    server.page("GET", "/feeds/set", {{"f","2"}}); CHECK(has(server.lastBody, "savebar") && has(server.lastBody, "&lsaquo; Sport") && has(server.lastBody, "name=fbKey"));
    server.page("POST", "/feeds/set", {{"f","2"},{"fbKey","KEY-ABC"},{"fbTeam","57"}}); CHECK(fbKey == "KEY-ABC" && server.sent["Location"] == "/feeds/group?g=sport");
    server.page("GET", "/feeds/group", {{"g","sport"}}); CHECK(has(server.lastBody, "class='oo off'>OFF") && !has(server.lastBody, "KEY-ABC"));
    server.page("GET", "/feeds/set", {{"f","2"}}); CHECK(!has(server.lastBody, "KEY-ABC") && has(server.lastBody, "fbKey__clear"));
    server.page("POST", "/feeds/toggle", {{"k","b:2"},{"back","/feeds/group?g=sport"}}); CHECK(featFootball);
    server.page("POST", "/feeds/set", {{"f","2"},{"fbKey__clear","1"}}); CHECK(!featFootball && fbKey == "");                     // key removed: grey OFF again
    server.page("POST", "/feeds/toggle", {{"k","x"},{"back","//evil.example/"}}); CHECK(server.sent["Location"] == "/feeds");      // never sends the browser elsewhere
    server.page("POST", "/feeds/toggle", {{"k","x"},{"back","https://evil.example/"}}); CHECK(server.sent["Location"] == "/feeds");
    // schedule
    server.page("GET", "/feeds/schedule"); CHECK(has(server.lastBody, "Feed display schedule") && has(server.lastBody, "min=3 max=600") && has(server.lastBody, "Show the feeds now"));
    server.page("POST", "/feeds/schedule", {{"ievery","4"},{"isecs","20"}}); CHECK(infoEveryMin == 4 && infoSecs == 20 && server.sent["Location"] == "/feeds");
    server.page("POST", "/feeds/schedule", {{"ievery","4"},{"isecs","9999"}}); CHECK(infoSecs == 600);
    // readings: by group and one by one. Mintyserver's on its topic, Home Assistant's on the board's own.
    const std::string P = "mintyserver/feed/turbodmd/";
    auto piece = [](const char* label, const char* text, int order) { return std::string("{\"label\":\"") + label + "\",\"text\":\"" + text + "\",\"order\":" + std::to_string(order) + "}"; };
    featFeed = true; featMqtt = true; mqHost = "broker"; mqtt.disconnect(); mqtt.subs.clear(); mqttRetryAt = 0; tick(100);
    CHECK(mqtt.connected() && std::count(mqtt.subs.begin(), mqtt.subs.end(), "runboard/a3a4a5/feed/+") == 0);
    mqtt.inject(P + "lexus.range", piece("RANGE", "212 MI", 1)); mqtt.inject(P + "lexus.odometer", piece("ODOMETER", "18204 MI", 2)); mqtt.inject(P + "powerwall.battery", piece("POWERWALL", "60%", 3));
    mqtt.inject("runboard/a3a4a5/feed/kitchen.temp", piece("KITCHEN", "21", 4)); CHECK(feedPieces.size() == 3);       // Home Assistant not in use: not taken
    CHECK(feedShownCount() == 3 && infoAvailable(IP_FEED));
    server.page("GET", "/feeds/source", {{"src","m"}}); CHECK(has(server.lastBody, "<b>Lexus</b>") && has(server.lastBody, "<b>Powerwall</b>") && has(server.lastBody, "2 of 2 readings shown") && has(server.lastBody, "/feeds/readings?src=m&g=lexus"));
    server.page("GET", "/feeds/readings", {{"src","m"},{"g","lexus"}}); CHECK(has(server.lastBody, "<b>ODOMETER</b>") && has(server.lastBody, "18204 MI") && has(server.lastBody, "&lsaquo; Mintyserver feeds"));
    server.page("POST", "/feeds/toggle", {{"k","i:m:lexus.odometer"},{"back","/feeds/readings?src=m&g=lexus"}});
    CHECK(feedShownCount() == 2 && feedShownAt(0)->id == "lexus.range" && feedShownAt(1)->id == "powerwall.battery" && feedPages() == 1);
    server.page("GET", "/feeds/source", {{"src","m"}}); CHECK(has(server.lastBody, "1 of 2 readings shown"));
    server.page("POST", "/feeds/toggle", {{"k","g:m:lexus"},{"back","/feeds/source?src=m"}}); CHECK(feedShownCount() == 1 && feedShownAt(0)->id == "powerwall.battery");
    { int f0 = prefPut().count("fdGOff"); CHECK(f0 == 1); }                                                                         // remembered through a restart
    server.page("POST", "/feeds/toggle", {{"k","g:m:lexus"},{"back","/feeds/source?src=m"}}); server.page("POST", "/feeds/toggle", {{"k","i:m:lexus.odometer"},{"back","/feeds"}});
    CHECK(feedShownCount() == 3 && feedGroupsOff == "\n" && feedItemsOff == "\n");
    // Home Assistant switched on: its readings arrive on <base>/feed/<name> and have their own list
    server.page("POST", "/feeds/toggle", {{"k","ha"},{"back","/feeds/connection"}}); mqtt.subs.clear(); tick(100);
    CHECK(useHa && mqtt.connected() && std::count(mqtt.subs.begin(), mqtt.subs.end(), "runboard/a3a4a5/feed/+") == 1);
    mqtt.inject(P + "lexus.range", piece("RANGE", "212 MI", 1));
    mqtt.inject("runboard/a3a4a5/feed/kitchen.temp", piece("KITCHEN", "21", 4)); CHECK(feedPieces.size() == 2 && feedShownCount() == 2);
    server.page("GET", "/feeds"); CHECK(has(server.lastBody, "Home Assistant feeds") && has(server.lastBody, "Home Assistant setup") && has(server.lastBody, "Mintyserver feeds"));
    server.page("GET", "/feeds/source", {{"src","h"}}); CHECK(has(server.lastBody, "<b>Kitchen</b>") && !has(server.lastBody, "Lexus"));
    server.page("POST", "/feeds/toggle", {{"k","ha"},{"back","/feeds/connection"}}); CHECK(!useHa && feedPieces.size() == 1); tick(100);     // (the board reconnects, and a real broker sends the retained readings again)
    // long lists are split over pages, never scrolled
    for (int i = 0; i < 20; i++) { char id[24]; snprintf(id, sizeof(id), "house.r%02d", i); char lb[8]; snprintf(lb, sizeof(lb), "R%02d", i); mqtt.inject(P + id, piece(lb, "X", 10 + i)); }
    server.page("GET", "/feeds/readings", {{"src","m"},{"g","house"}}); CHECK(has(server.lastBody, "Page 1 of 4") && has(server.lastBody, "<b>R05</b>") && !has(server.lastBody, "<b>R06</b>"));
    server.page("GET", "/feeds/readings", {{"src","m"},{"g","house"},{"p","1"}}); CHECK(has(server.lastBody, "<b>R06</b>") && has(server.lastBody, "Page 2 of 4"));
    // when the feeds are due, every switched-on feed is shown, one after another
    feedClear(); mqtt.inject(P + "lexus.range", piece("RANGE", "212 MI", 1));
    featCountdown = true; cdDate = "2099-01-01"; infoEveryMin = 1; infoSecs = 3; exitNote(); stopAnimation(); endInfo();
    tick(61000); if (infoPage != IP_COUNTDOWN || infoQueue != 1) std::cout << "  page " << infoPage << " queue " << infoQueue << " cd " << countdownDays() << " shown " << feedShownCount() << " note " << noteMode << " showing " << showingText().s << "\n";
    CHECK(infoPage == IP_COUNTDOWN && infoQueue == 1);
    tick(3500); CHECK(infoPage == IP_FEED);
    tick(3500); CHECK(infoPage < 0);
    // request limits: a shortest gap and a daily allowance for each source, whatever the settings say
    { for (int i = 0; i < 4; i++) { askedYet[i] = false; askCount[i] = 0; askDay[i] = -1; }
      CHECK(mayAsk(0)); countAsk(0); CHECK(!mayAsk(0));
      for (int n = 0; n < 50; n++) { refetchAllSoon(); tick(1000); CHECK(!mayAsk(0) || n * 1000UL + 1000 >= ASK_GAP_S[0] * 1000UL); }
      tick((ASK_GAP_S[0] + 1) * 1000UL); CHECK(mayAsk(0));
      askCount[3] = ASK_DAY_MAX[3]; askDay[3] = askToday(); askedYet[3] = false; CHECK(!mayAsk(3));          // today's allowance is used
      askDay[3] = askToday() - 1; CHECK(mayAsk(3) && askCount[3] == 0);                                        // a new day
      for (int i = 0; i < 4; i++) { askedYet[i] = false; askCount[i] = 0; } }
    // a board that used the broker before 2.2.0, without the Mintyserver feed, is a Home Assistant board
    { loadFeatures(); CHECK(!useHa && !featTimer && feedGroupsOff == "\n"); }       // a new board: no Home Assistant, no Timers
    feedClear(); featFeed = featMqtt = featCountdown = false; useHa = false; infoEveryMin = 0; infoSecs = 5; cdDate = "2026-12-25"; mqHost = "homeassistant.local"; saveFeatures(); endInfo(); tick(100); }
  // --- signing in: own page, wrong password said plainly, "keep me signed in", sign out ---
  { server.authOk = false; adminPass = "open sesame"; forgetSessions(); loginFails = 0; loginLockUntil = 0;
    for (auto p : PAGES) { server.headers.clear(); server.page("GET", p); CHECK(server.lastCode == 303 && server.sent["Location"] == "/login"); }
    for (auto p : {"/text", "/mode", "/play", "/system", "/display", "/feeds/toggle", "/feeds/set", "/feeds/schedule", "/feeds/connection", "/mintyserver", "/wifi", "/updates", "/diag", "/test", "/colourtest", "/logotest", "/infonow"}) { server.page("POST", p, {{"a","restart"}}); CHECK(server.lastCode == 401 && !restartPending); }
    server.page("GET", "/diag.txt"); CHECK(server.lastCode == 303);
    server.page("GET", "/family.css"); CHECK(server.lastCode == 200); server.page("GET", "/logo.png"); CHECK(server.lastCode == 200);
    server.page("GET", "/login"); CHECK(server.lastCode == 200 && has(server.lastBody, "Keep me signed in") && has(server.lastBody, ">Show</button>") && has(server.lastBody, "autocomplete=current-password") && !has(server.lastBody, "<nav>"));
    server.page("POST", "/login", {{"password","Open Sesame"},{"keep","1"}}); CHECK(server.lastCode == 200 && has(server.lastBody, "Wrong password") && !server.sent.count("Set-Cookie"));
    server.page("POST", "/login", {{"password","open sesame"},{"keep","1"}});
    std::string ck = server.sent["Set-Cookie"]; CHECK(server.lastCode == 303 && server.sent["Location"] == "/" && ck.rfind("td=", 0) == 0 && has(ck, "Max-Age=31536000") && has(ck, "HttpOnly"));
    std::string tok = ck.substr(3, 32); CHECK(tok.find(';') == std::string::npos);
    server.headers["Cookie"] = "other=1; td=" + tok; server.page("GET", "/"); CHECK(server.lastCode == 200 && has(server.lastBody, "<h1>Home</h1>"));
    server.page("GET", "/login"); CHECK(server.lastCode == 303);                                        // already in: straight to Home
    server.headers["Cookie"] = "xtd=" + tok; server.page("GET", "/"); CHECK(server.lastCode == 303);   // not our cookie
    server.headers["Cookie"] = "td=00000000000000000000000000000000"; server.page("GET", "/"); CHECK(server.lastCode == 303);
    server.headers["Cookie"] = "td="; server.page("GET", "/"); CHECK(server.lastCode == 303);
    server.page("POST", "/system", {{"a","pause"}}); CHECK(server.lastCode == 401 && !displayPaused && has(server.lastBody, "not signed in"));
    // remembered across a restart (stored), up to 5 devices
    CHECK(has(prefPut()["sess"], tok.c_str())); prefStrOverride()["sess"] = prefPut()["sess"]; for (auto& x : sessions) x = ""; loadSessions(); prefStrOverride().erase("sess");
    server.headers["Cookie"] = "td=" + tok; server.page("GET", "/wifi"); CHECK(server.lastCode == 200);
    // without the tick box the pass lasts only until the browser closes
    server.headers.clear(); server.page("POST", "/login", {{"password","open sesame"}}); CHECK(server.lastCode == 303 && !has(server.sent["Set-Cookie"], "Max-Age"));
    // sign out forgets this device only
    std::string tok2 = server.sent["Set-Cookie"].substr(3, 32);
    server.headers["Cookie"] = "td=" + tok2; server.page("POST", "/logout"); CHECK(server.lastCode == 303 && has(server.sent["Set-Cookie"], "Max-Age=0"));
    server.page("GET", "/"); CHECK(server.lastCode == 303);
    server.headers["Cookie"] = "td=" + tok; server.page("GET", "/"); CHECK(server.lastCode == 200);
    // five wrong tries: a minute's wait, even with the right password
    server.headers.clear(); for (int i = 0; i < 5; i++) server.page("POST", "/login", {{"password","guess"}});
    server.page("POST", "/login", {{"password","open sesame"}}); CHECK(server.lastCode == 200 && has(server.lastBody, "Too many wrong tries"));
    g_millis += 61000; server.page("POST", "/login", {{"password","open sesame"}}); CHECK(server.lastCode == 303);
    // a sixth device pushes the oldest one off; the newest five stay
    { std::string first = tok, last; server.headers.clear();
      for (int i = 0; i < 5; i++) { server.page("POST", "/login", {{"password","open sesame"},{"keep","1"}}); last = server.sent["Set-Cookie"].substr(3, 32); }
      server.headers["Cookie"] = "td=" + first; server.page("GET", "/"); CHECK(server.lastCode == 303);
      server.headers["Cookie"] = "td=" + last; server.page("GET", "/"); CHECK(server.lastCode == 200);
      tok = last; }
    // changing the password signs every device out
    server.headers["Cookie"] = "td=" + tok;
    server.page("POST", "/wifi", {{"a","pass"},{"p1","secret1 "},{"p2","secret1 "}}); CHECK(has(server.lastBody, "NOT changed: the password has a space") && adminPass == "open sesame");
    server.page("POST", "/wifi", {{"a","pass"},{"p1","secret1"},{"p2","secret2"}}); CHECK(has(server.lastBody, "NOT changed: the two passwords") && adminPass == "open sesame");
    server.page("POST", "/wifi", {{"a","pass"},{"p1","abc"},{"p2","abc"}}); CHECK(has(server.lastBody, "NOT changed: the password needs at least 6") && adminPass == "open sesame" && !restartPending);
    server.page("POST", "/wifi", {{"a","pass"},{"p1","secret1"},{"p2","secret1"}}); CHECK(has(server.lastBody, "Password changed") && adminPass == "secret1" && restartPending);
    restartPending = false; server.page("GET", "/"); CHECK(server.lastCode == 303);
    server.headers.clear(); server.authOk = true; }
  // --- Wi-Fi page: name on the network and time zone ---
  CHECK(cleanHost("Games Room!") == "gamesroom" && cleanHost("-my--board-") == "my--board" && cleanHost("") == "turbodmd" && cleanHost("TURBODMD-2") == "turbodmd-2" && cleanHost(String(std::string(50, 'a'))).length() == 30);
  restartPending = false; prefPut().clear();
  server.page("POST", "/wifi", {{"a","host"},{"host","turbodmd"}}); CHECK(!restartPending && server.lastCode == 303);            // no change, no restart
  server.page("POST", "/wifi", {{"a","host"},{"host","Games Room"}}); CHECK(hostName == "gamesroom" && restartPending && prefPut()["host"] == "gamesroom" && has(server.lastBody, "gamesroom.local"));
  restartPending = false; drawStartupInfo(); testActive = false; server.page("GET", "/wifi"); CHECK(has(server.lastBody, "value=\"gamesroom\""));
  hostName = "turbodmd"; saveFeatures();
  CHECK(tzName == "Europe/London" && String(tzPosix()) == "GMT0BST,M3.5.0/1,M10.5.0");
  server.page("POST", "/wifi", {{"a","tz"},{"tz","America/New_York"}}); CHECK(tzName == "America/New_York" && String(tzPosix()) == "EST5EDT,M3.2.0,M11.1.0" && prefPut()["tz"] == "America/New_York");
  server.page("POST", "/wifi", {{"a","tz"},{"tz","Mars/Olympus"}}); CHECK(tzName == "America/New_York");
  server.page("GET", "/wifi"); CHECK(has(server.lastBody, "value=\"America/New_York\" selected"));
  tzName = "Europe/London"; saveFeatures();
  // --- setup hotspot page: no menu, clear messages ---
  apMode = true; wifiSsid = "";
  server.page("GET", "/setup"); CHECK(server.lastCode == 200 && !has(server.lastBody, "<nav>") && !has(server.lastBody, "Sign out") && has(server.lastBody, "HomeNet") && !has(server.lastBody, "Current admin password"));
  server.page("POST", "/setup", {{"ssid",""}}); CHECK(has(server.lastBody, "Pick a network first"));
  server.page("POST", "/setup", {{"ssid","HomeNet"},{"pass","pw"},{"apass","abc"}}); CHECK(has(server.lastBody, "NOT changed") && wifiSsid == "" && !restartPending);
  server.page("POST", "/setup", {{"ssid","HomeNet"},{"pass","pw"},{"apass","better-pass"}}); CHECK(wifiSsid == "HomeNet" && adminPass == "better-pass" && restartPending && has(server.lastBody, "turbodmd.local"));
  restartPending = false; apMode = false; testActive = false;
  // --- Home Assistant: the scorekeeper switch is removed, the rest keep their ids ---
  CHECK(mqtt.pub.count("homeassistant/switch/runboard_a3a4a5/f_scorekeeper/config") && mqtt.pub["homeassistant/switch/runboard_a3a4a5/f_scorekeeper/config"] == "");
  CHECK(mqtt.pub.count("homeassistant/switch/runboard_a3a4a5/f_timers/config") && mqtt.pub["homeassistant/switch/runboard_a3a4a5/f_timers/config"] == "" && mqtt.pub["homeassistant/text/runboard_a3a4a5/timer/config"] == "");
  CHECK(has(mqtt.pub["homeassistant/switch/runboard_a3a4a5/f_news/config"], "\"name\":\"TurboDMD\"") && has(mqtt.pub["homeassistant/switch/runboard_a3a4a5/f_news/config"], "\"obj_id\":\"runboard_f_news\""));
  mqttDirty = true; tick(200); CHECK(!has(mqtt.pub["runboard/a3a4a5/state"], "scorekeeper") && has(mqtt.pub["runboard/a3a4a5/state"], "\"f_schedule\""));
  // --- Files page: reads the card, never writes it ---
  server.page("GET", "/files"); CHECK(server.lastCode == 200 && has(server.lastBody, "not found") && !has(server.lastBody, "Your animations"));
  makeSynthCard("/tmp/rb/synth.img"); g_rawWrites = 0;
  insertCard("/tmp/rb/synth.img"); CHECK(sdOk && cardKind == KIND_RUNDMD && animTotal == 4 && enabledAnims.size() == 3 && cardText() == "Run-DMD card T001|TEST");
  server.page("GET", "/files"); { const std::string& b = server.lastBody;
    CHECK(has(b, "Run-DMD card T001|TEST") && has(b, "ATTACK_FROM_MARS_001") && has(b, "TWILIGHT_ZONE_003") && has(b, "4 animations. Page 1 of 1"));
    CHECK(has(b, "<td>2</td><td>ATTACK_FROM_MARS_002</td><td>no</td>") && has(b, "<td>3</td><td>MEDIEVAL_MADNESS_012</td><td>yes</td>")); }
  server.page("GET", "/files", {{"q","<script>alert(1)</script>"}}); CHECK(!has(server.lastBody, "<script>alert"));
  server.page("GET", "/files", {{"q","mars"}}); CHECK(has(server.lastBody, "2 found") && has(server.lastBody, "ATTACK_FROM_MARS_002") && !has(server.lastBody, "TWILIGHT") && !has(server.lastBody, "<script>alert"));
  server.page("GET", "/files", {{"q","zzz"}}); CHECK(has(server.lastBody, "No animation has"));
  server.page("POST", "/play", {{"a","3"},{"back","/files?p=0&q=MED"}}); CHECK(server.lastCode == 303 && server.sent["Location"] == "/files?p=0&q=MED" && player.active && player.name == "MEDIEVAL_MADNESS_012");
  stopAnimation();
  server.page("POST", "/play", {{"a","twilight"}}); CHECK(player.active && player.name == "TWILIGHT_ZONE_003"); stopAnimation();
  server.page("POST", "/play", {{"a","NOPE"},{"back","http://evil.example/"}}); CHECK(server.sent["Location"] == "/" && !player.active);
  server.page("GET", "/"); CHECK(has(server.lastBody, "No animation called &quot;NOPE&quot; was found") && has(server.lastBody, "4 animations"));
  server.page("POST", "/play", {{"random","1"}}); CHECK(player.active); stopAnimation();
  CHECK(g_rawWrites == 0);
  insertCard(nullptr); CHECK(!sdOk);
  server.page("GET", "/nope"); CHECK(server.lastCode == 404);
  exitNote(); showCurrent();
}

int main() {
  setup();
  // start-up: the logo for 5 s, then version, IP address and name for 10 s
  CHECK(testActive && startupInfoPending && litPixels() > 500);
  { int same = 0; for (int i = 0; i < 4096; i++) { uint8_t v = LOGO_PANEL[i]; if (dma->R[i / 128][i % 128] == LEVEL[v >> 4] && dma->G[i / 128][i % 128] == LEVEL[v & 15]) same++; } CHECK(same == 4096); }
  tick(4000); CHECK(testActive && startupInfoPending);
  tick(2000); CHECK(testActive && !startupInfoPending);
  tick(8000); CHECK(testActive); tick(3000); CHECK(!testActive);
  CHECK(!noteMode);
  req("GET", "/local-api/message", "");   // empty key setting: any key accepted
  CHECK(api.lastCode == 200 && api.lastBody == "[[0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],[0,0,0,0,0,0,0,0,0,0,0,0,0,0,0],[0,0,0,0,0,0,0,0,0,0,0,0,0,0,0]]");
  apiKey = "k1";
  req("GET", "/local-api/message", "", "wrong"); CHECK(api.lastCode == 401);
  req("POST", "/local-api/message", boardStr(0), "wrong"); CHECK(api.lastCode == 401);
  req("POST", "/local-api/message", "[[1,2", "wrong"); CHECK(api.lastCode == 400);   // bad json before key, like vesta_emu.py
  req("POST", "/local-api/message", ""); CHECK(api.lastCode == 400);
  req("POST", "/local-api/message", "[[1,2,3]]"); CHECK(api.lastCode == 400);
  std::string r15 = row(std::vector<int>(15, 1)), r16 = row(std::vector<int>(16, 1));
  req("POST", "/local-api/message", "[" + r15 + "," + r15 + "]"); CHECK(api.lastCode == 400);
  req("POST", "/local-api/message", "[" + r15 + "," + r15 + "," + r15 + "," + r15 + "]"); CHECK(api.lastCode == 400);
  req("POST", "/local-api/message", "[" + r15 + "," + r15 + "," + r16 + "]"); CHECK(api.lastCode == 400);
  std::string bad72 = r15; bad72.replace(1, 1, "72"); req("POST", "/local-api/message", "[" + r15 + "," + r15 + "," + bad72 + "]"); CHECK(api.lastCode == 400);
  std::string badneg = r15; badneg.replace(1, 1, "-1"); req("POST", "/local-api/message", "[" + r15 + "," + r15 + "," + badneg + "]"); CHECK(api.lastCode == 400);
  std::string badf = r15; badf.replace(1, 1, "1.5"); req("POST", "/local-api/message", "[" + r15 + "," + r15 + "," + badf + "]"); CHECK(api.lastCode == 400);
  std::string bads = r15; bads.replace(1, 1, "\"A\""); req("POST", "/local-api/message", "[" + r15 + "," + r15 + "," + bads + "]"); CHECK(api.lastCode == 400);
  std::string badb = r15; badb.replace(1, 1, "true"); req("POST", "/local-api/message", "[" + r15 + "," + r15 + "," + badb + "]"); CHECK(api.lastCode == 400);
  req("POST", "/local-api/message", "{\"text\":\"HELLO\"}"); CHECK(api.lastCode == 400);
  CHECK(!noteMode);
  // valid bare message
  req("POST", "/local-api/message", boardStr(0)); CHECK(api.lastCode == 201 && api.lastBody == "{\"message\":\"ok\"}");
  CHECK(noteMode);
  tick(100);
  dump("/tmp/rb/out0.txt");
  req("GET", "/local-api/message", ""); CHECK(api.lastBody == boardStr(0));
  req("POST", "/local-api/message", boardStr(45)); CHECK(api.lastCode == 201);
  tick(100); dump("/tmp/rb/out45.txt");
  // hold: 10 min default
  tick(9 * 60000); CHECK(noteMode);
  req("POST", "/local-api/message", boardStr(3)); CHECK(api.lastCode == 201);   // restarts timer
  tick(9 * 60000 + 30000); CHECK(noteMode);
  tick(31000); CHECK(!noteMode);
  req("GET", "/local-api/message", ""); CHECK(api.lastBody == boardStr(3));   // last message kept
  // transition: column from the clock -> starts blank, builds left to right
  std::string full = "[" + r15 + "," + r15 + "," + r15 + "]";
  req("POST", "/local-api/message", "{\"characters\":" + full + ",\"strategy\":\"column\",\"step_interval_ms\":100,\"step_size\":1}");
  CHECK(api.lastCode == 201); CHECK(revealing);
  CHECK(shown[0][0] == 0);
  g_millis += 1; loop();  CHECK(shown[0][0] == 1 && shown[0][1] == 0);
  g_millis += 100; loop(); CHECK(shown[0][1] == 1 && shown[0][2] == 0);
  tick(2000); CHECK(!revealing && shown[2][14] == 1);
  // reverse-column / edges / row / diagonal / random all finish with the full message
  const char* strats[] = {"reverse-column", "edges-to-center", "row", "diagonal", "random", "nonsense"};
  for (auto s : strats) {
    req("POST", "/local-api/message", "{\"characters\":" + boardStr(7) + ",\"strategy\":\"" + s + "\",\"step_interval_ms\":60}");
    CHECK(api.lastCode == 201);
    tick(4000); CHECK(!revealing && memcmp(shown, board, sizeof(board)) == 0);
  }
  // edges-to-center order: column 0 then 14 then 1
  req("POST", "/local-api/message", "[" + r15 + "," + r15 + "," + r15 + "]"); tick(50);
  { std::string z = "[" + row(std::vector<int>(15, 2)) + "," + row(std::vector<int>(15, 2)) + "," + row(std::vector<int>(15, 2)) + "]";
    req("POST", "/local-api/message", "{\"characters\":" + z + ",\"strategy\":\"edges-to-center\"}");
    g_millis += 1; loop(); CHECK(shown[0][0] == 2 && shown[0][14] == 1);
    g_millis += 40; loop(); CHECK(shown[0][14] == 2 && shown[0][1] == 1);
    g_millis += 40; loop(); CHECK(shown[0][1] == 2 && shown[0][13] == 1); }
  // step_size 3 with row: done after one step
  req("POST", "/local-api/message", "{\"characters\":" + boardStr(9) + ",\"strategy\":\"row\",\"step_size\":3}");
  g_millis += 1; loop(); CHECK(!revealing && memcmp(shown, board, sizeof(board)) == 0);
  // hold 0 = permanent
  holdMin = 0; req("POST", "/local-api/message", boardStr(1)); tick(100); g_millis += 3600000UL; loop(); CHECK(noteMode);
  // emu/mode
  holdMin = 10;
  req("POST", "/emu/mode", "{\"mode\":\"dmd\"}", ""); CHECK(api.lastCode == 200 && api.lastBody == "{\"note_mode\":false}" && !noteMode);
  req("POST", "/emu/mode", "{\"mode\":\"note\"}", ""); CHECK(api.lastBody == "{\"note_mode\":true}" && noteMode && !holdArmed);
  req("POST", "/emu/mode", "{\"mode\":\"toggle\"}", ""); CHECK(api.lastBody == "{\"note_mode\":false}");
  req("POST", "/emu/mode", "{\"mode\":\"toggle\"}", ""); CHECK(api.lastBody == "{\"note_mode\":true}" && holdArmed);
  req("POST", "/emu/mode", "{\"mode\":\"bogus\"}", ""); CHECK(api.lastCode == 200);
  // enablement, 404
  req("POST", "/local-api/enablement", "", ""); CHECK(api.lastCode == 200 && api.lastBody == "{\"message\":\"Local API enabled\"}"   /* 2.0.0: the key is never given out */);
  req("GET", "/nope", ""); CHECK(api.lastCode == 404);
  // flip option for plain messages
  flipEffect = true; req("POST", "/local-api/message", boardStr(20)); CHECK(flipping); tick(5000); CHECK(!flipping && memcmp(shown, board, sizeof(board)) == 0);
  // text extra
  req("POST", "/local-api/text", "HELLO WORLD|HI"); CHECK(api.lastCode == 201); std::cout << api.lastBody << "\n";
  // panel timing settings: defaults, page shows them, change -> restart, no change -> no restart
  CHECK(clkMHz == 8 && clkPhase && latBlank == 4);
  server.request("GET", "/display", "", ""); CHECK(server.lastBody.find("value=8 selected") != std::string::npos);
  auto post = [&](std::map<std::string, std::string> a) { server.args = a; server.routes["POST /display"](); };
  std::map<std::string, std::string> base = {{"holdmin","10"},{"bright","50"},{"rgain","100"},{"ggain","0"},{"animevery","5"},{"animspeed","100"},{"flipms","60"},{"flipsteps","12"},{"clock24","1"},{"clkmhz","8"},{"clkphase","1"},{"latblank","4"}};
  post(base); tick(2000); CHECK(ESP.restarts == 0 && brightness == 128 && brightnessPct() == 50);
  auto b2 = base; b2["clkmhz"] = "10"; b2.erase("clkphase"); b2["latblank"] = "8";
  post(b2); CHECK(server.lastCode == 200 && clkMHz == 10 && !clkPhase && latBlank == 8);
  tick(500); CHECK(ESP.restarts == 0); tick(700); CHECK(ESP.restarts >= 1);
  auto b3 = base; b3["clkmhz"] = "3"; b3["latblank"] = "99"; post(b3); CHECK(clkMHz == 10 && latBlank == 8);
  // colour test pattern: red band, green band, amber band, red->green crossfade
  invertData = false; swapPanels = false;
  server.args = {}; server.routes["POST /colourtest"](); CHECK(testActive);
  CHECK(dma->R[0][120] == 255 && dma->G[0][120] == 0);      // band 1: bright red
  CHECK(dma->R[8][120] == 0 && dma->G[8][120] == 255);      // band 2: bright green
  CHECK(dma->R[16][120] == 255 && dma->G[16][120] == 255);  // band 3: bright amber
  CHECK(dma->R[0][2] == 8 && dma->G[0][2] == 0);            // dim red at the left
  CHECK(dma->R[24][2] == 255 && dma->G[24][2] == 0);        // crossfade: red ...
  CHECK(dma->R[24][34] == 255 && dma->G[24][34] == 128);    // ... orange ...
  CHECK(dma->R[24][66] == 255 && dma->G[24][66] == 255);    // ... amber ...
  CHECK(dma->R[24][120] == 63 && dma->G[24][120] == 255);   // ... nearly pure green
  CHECK(dma->R[7][2] == 0 && dma->G[7][2] == 0);            // grid gap
  tick(29000); CHECK(testActive); tick(2000); CHECK(!testActive);
  // colour modes for clock/animations
  { uint8_t r, g;
    colourMode = 0; redGain = 100; greenGain = 50; shadeColour(15, r, g); CHECK(r == 255 && g == 127);
    colourMode = 1; shadeColour(15, r, g); CHECK(r == 255 && g == 255); shadeColour(4, r, g); CHECK(r == 11 && g == 0);
    colourMode = 2; shadeColour(15, r, g); CHECK(r == 0 && g == 255); shadeColour(1, r, g); CHECK(r == 2 && g == 0);
    shadeColour(8, r, g); CHECK(r == 40 && g == 43); }
  { auto bc = base; bc["cmode"] = "1"; post(bc); CHECK(colourMode == 1); bc["cmode"] = "7"; post(bc); CHECK(colourMode == 2); }
  server.request("GET", "/", "", ""); CHECK(server.lastBody.find("Colour test") != std::string::npos);
  server.request("GET", "/display", "", ""); CHECK(server.lastBody.find("value=2 selected>Red to amber") != std::string::npos);
  v12tests();
  rawtests();
  familytests();
  CHECK(String(DEFAULT_UPDATE_URL) == "https://mintysoft2026.github.io/turbodmd/latest.json");
  prefStrOverride()["updUrl"] = OLD_UPDATE_URL; prefPut().clear(); loadFeatures(); CHECK(updateUrl == DEFAULT_UPDATE_URL);   // old address migrated
  CHECK(prefPut()["updUrl"] == DEFAULT_UPDATE_URL);   // ... and stored, not just changed in memory (1.2.4 bug)
  prefStrOverride()["updUrl"] = "https://example.org/x.json"; loadFeatures(); CHECK(updateUrl == "https://example.org/x.json");   // own address kept
  prefStrOverride().clear();
  // TD_PAGES=<folder>: write each web page there as HTML, for looking at in a browser (not a test)
  if (const char* dir = getenv("TD_PAGES")) {
    server.headers.clear(); server.authOk = true; apMode = false; adminPass = ADMIN_PASS; updAvail = true; updLatest = "2.2.1"; updNotes = "Example notes";
    const char* pg[][2] = {{"/","home"},{"/display","display"},{"/feeds","feeds"},{"/feeds/builtin","feeds-builtin"},{"/feeds/schedule","feeds-schedule"},{"/feeds/setup","feeds-setup"},{"/feeds/connection","feeds-connection"},{"/mintyserver","mintyserver"},{"/files","files"},{"/wifi","wifi"},{"/updates","updates"},{"/diag","diag"},{"/info","info"}};
    auto put = [&](const std::string& name, const std::string& body) { FILE* f = fopen((std::string(dir) + "/" + name).c_str(), "wb"); if (f) { fwrite(body.data(), 1, body.size(), f); fclose(f); } };
    for (auto& x : pg) { server.page("GET", x[0]); put(std::string(x[1]) + ".html", server.lastBody); }
    server.authOk = false; server.page("GET", "/login"); put("login.html", server.lastBody);
    server.page("POST", "/login", {{"password","nope"}}); put("login-wrong.html", server.lastBody);
    apMode = true; server.page("GET", "/setup"); put("setup.html", server.lastBody); apMode = false; server.authOk = true;    sendInstalling("2.2.1"); put("installing.html", server.lastBody);
    server.page("GET", "/family.css"); put("family.css", server.lastBody); server.page("GET", "/logo.png"); put("logo.png", server.lastBody);
    server.page("GET", "/icon-192.png"); put("icon-192.png", server.lastBody);
  }
  std::cout << (fails ? "FAILURES: " : "ALL PASSED ") << fails << "\n";
  return fails != 0;
}
