# 1 "/home/nsd/Nextcloud/Projects/MecanumDuino/lib/HBridge3/examples/HBridge/HBridge.ino"
# 2 "/home/nsd/Nextcloud/Projects/MecanumDuino/lib/HBridge3/examples/HBridge/HBridge.ino" 2

//PWM PINS : 3 5 6 9 10 11




HBridge *bridge;

void setup() {
  Serial.begin(115200);
  bridge = new HBridge(2, 4, 3);
  bridge->begin();
}

void loop() {
  Serial.println("In loop");
  bridge->demo();
}
