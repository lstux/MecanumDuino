# 1 "/home/nsd/Nextcloud/Projects/MecanumDuino/lib/HBridge3/examples/Tank/Tank.ino"
# 2 "/home/nsd/Nextcloud/Projects/MecanumDuino/lib/HBridge3/examples/Tank/Tank.ino" 2

//PWM PINS : 3 5 6 9 10 11
# 12 "/home/nsd/Nextcloud/Projects/MecanumDuino/lib/HBridge3/examples/Tank/Tank.ino"
Tank *tank;

void setup() {
  Serial.begin(115200);
  tank = new Tank(2, 4, 3, 5, 7, 6);
  tank->begin();
}

void loop() {
  Serial.println("In loop");
  tank->demo();
}
