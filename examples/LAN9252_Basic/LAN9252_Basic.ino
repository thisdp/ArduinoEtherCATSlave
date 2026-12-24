/*
 * LAN9252_Basic - minimal ArduinoEtherCAT example for the Microchip LAN9252
 *                 (SPI PDI).
 *
 * Adjust the pin numbers in makeConfig() to match your wiring.
 */
#include <ArduinoEtherCATSlave.h>
#include <HAL/LAN9252_HAL.h>

static LAN9252_HAL::Config makeConfig() {
  LAN9252_HAL::Config c;
  c.spi     = &SPI;
  c.pinSCK  = 5;
  c.pinMOSI = 21;
  c.pinMISO = 20;
  c.pinCS   = 22;
  c.pinIRQ  = 7;      // IRQ, -1 if not wired
  c.pinRST  = 4;      // RST#, -1 if not wired
  c.clockHz = 4000000;
  return c;
}

static LAN9252_HAL lan9252{makeConfig()};
ArduinoEtherCATSlave esc(lan9252);

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("ArduinoEtherCAT / LAN9252 basic example");
  if (!esc.begin()) {
    Serial.println("LAN9252 did not answer");
    return;
  }
  Serial.printf("%s answered, AL state 0x%02X\n", esc.name(), esc.alState());
}

void loop() {
  static uint32_t last = 0;
  if (millis() - last >= 1000) {
    last = millis();
    Serial.printf("AL=%s code=0x%04X link p0/p1=%d/%d\n",
                  ArduinoEtherCATSlave::stateName(esc.alState()), esc.alStatusCode(),
                  esc.linkUp(0), esc.linkUp(1));
  }
}
