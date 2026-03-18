#ifndef OTASERVICE_H
#define OTASERVICE_H

#include <Arduino.h>

class OtaService {
private:
  const char* otaHostname;
  const char* otaPassword;

public:
  OtaService(const char* hostname, const char* password);
  void begin();
  void update();
};

#endif
