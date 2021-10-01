# 1 "/home/nsd/Nextcloud/Projects/MecanumDuino/lib/HBridge3/examples/Car/Car.ino"
# 2 "/home/nsd/Nextcloud/Projects/MecanumDuino/lib/HBridge3/examples/Car/Car.ino" 2

//PWM PINS : 3 5 6 9 10 11





Car *car;

void setup() {
  Serial.begin(115200);
  car = new Car(2, 4, 3, 5);
  car->begin();
}

void loop() {
  Serial.println("In loop");
  car->demo();
}
