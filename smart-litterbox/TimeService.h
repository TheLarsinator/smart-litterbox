#ifndef TIMESERVICE_H
#define TIMESERVICE_H

#include <Arduino.h>

class TimeService {
private:
  long gmtOffsetSeconds;
  int daylightOffsetSeconds;
  const char* primaryNtpServer;
  const char* secondaryNtpServer;

public:
  TimeService(long gmtOffsetSec, int daylightOffsetSec, const char* primaryServer, const char* secondaryServer);
  void begin();
  bool getLocalTime(struct tm* timeinfo);
};

#endif
