/*
 * AX58100_Basic - minimal ArduinoEtherCAT example for the ASIX AX58100
 *                 (SPI PDI).
 *
 * Adjust the pin numbers in makeConfig() to match your wiring.
 */
#include <ArduinoEtherCATSlave.h>
#include <HAL/AX58100_HAL.h>

static AX58100_HAL::Config makeConfig() {
  AX58100_HAL::Config c;
  c.spi     = &SPI;
  c.pinSCK  = 5;
  c.pinMOSI = 21;
  c.pinMISO = 20;
  c.pinCS   = 22;
  c.pinIRQ  = 7;      // SINT, -1 if not wired
  c.pinRST  = 4;      // RSTn, -1 if not wired
  c.clockHz = 4000000;
  return c;
}

static AX58100_HAL ax58100{makeConfig()};
ArduinoEtherCATSlave esc(ax58100);

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("ArduinoEtherCAT / AX58100 basic example");
  if (!esc.begin()) {
    Serial.println("AX58100 did not answer");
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
