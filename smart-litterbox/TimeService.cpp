#include "TimeService.h"
#include <time.h>
#include <esp_sntp.h>

TimeService::TimeService(long gmtOffsetSec, int daylightOffsetSec, const char* primaryServer, const char* secondaryServer) {
  gmtOffsetSeconds = gmtOffsetSec;
  daylightOffsetSeconds = daylightOffsetSec;
  primaryNtpServer = primaryServer;
  secondaryNtpServer = secondaryServer;
}

void TimeService::begin() {
  configTime(gmtOffsetSeconds, daylightOffsetSeconds, primaryNtpServer, secondaryNtpServer);
  Serial.println("Waiting for NTP time sync...");

  int ntpRetries = 0;
  while (time(nullptr) < 24 * 3600 && ntpRetries < 20) {
    delay(500);
    Serial.print(".");
    ntpRetries++;
  }
  Serial.println();

  if (time(nullptr) < 24 * 3600) {
    Serial.println("Failed to sync time with NTP server");
  } else {
    struct tm timeinfo;
    getLocalTime(&timeinfo);
    Serial.print("NTP time synchronized: ");
    Serial.println(&timeinfo, "%Y-%m-%d %H:%M:%S");
  }
}

bool TimeService::getLocalTime(struct tm* timeinfo) {
  return ::getLocalTime(timeinfo);
}
