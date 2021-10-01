# 1 "/home/nsd/Nextcloud/Projects/MecanumDuino/lib/HBridge3/examples/Mecanum/Mecanum.ino"
# 2 "/home/nsd/Nextcloud/Projects/MecanumDuino/lib/HBridge3/examples/Mecanum/Mecanum.ino" 2

//PWM PINS : 3 5 6 9 10 11
# 21 "/home/nsd/Nextcloud/Projects/MecanumDuino/lib/HBridge3/examples/Mecanum/Mecanum.ino"
Mecanum *mecanum;

void setup() {
  Serial.begin(115200);
  mecanum = new Mecanum(2, 4, 3, 5, 7, 6, 8, 10, 9, 12, 13, 11);
  mecanum->begin();
}

void loop() {
  Serial.println("In loop");
  mecanum->demo();
}
