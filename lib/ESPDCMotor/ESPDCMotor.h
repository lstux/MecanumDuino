#pragma once
#include <Arduino.h>

#define ESPDCMOTOR_UNINVERTED 0
#define ESPDCMOTOR_INVERTED   1

#define ESPDCMOTOR_PWM_HZ 20000  // hors de l'audible, et la puce ne passe pas en veille pendant le PWM

// Pont en H a deux entrees (AT8236, DRV8871...) : la vitesse est un PWM sur IN1/IN2, genere par
// le MCPWM de l'ESP32 (laisse les canaux LEDC libres pour les servos).
// 4 moteurs au maximum sur un ESP32-S3 (2 unites MCPWM x 3 timers : 6 places).
//
// Decroissance lente : un cote reste a 1, l'autre alterne entre 0 (moteur alimente) et 1 (frein).
// Vitesse plus reguliere qu'en decroissance rapide (alternance avec la roue libre).
// Arret = IN1 = IN2 = 0 (roue libre ; l'AT8236 se met en veille apres ~1 ms).
class ESPDCMotor {
  public:
    ESPDCMotor(int in1pin, int in2pin, uint8_t inverted = ESPDCMOTOR_UNINVERTED, int encApin = -1, int encBpin = -1);
    bool begin();               // false : plus de place MCPWM
    void setDirection(uint8_t inverted);
    void setSpeed(int speed);   // speed: -255 to 255
    void stop();
    long getCount() { return this->_encoderCount; }
    void updateCount(uint8_t dir) { if (dir>0) this->_encoderCount++; else this->_encoderCount--; }
    bool isInverted() { return this->_inverted == ESPDCMOTOR_INVERTED; }
    bool hasEncoder() { return this->_encA != -1 && this->_encB != -1; }

  private:
    int     _in1pin;
    int     _in2pin;
    uint8_t _inverted;
    int     _encA;
    int     _encB;
    int8_t  _unit;   // unite MCPWM (0/1), -1 tant que begin() n'est pas appele
    int8_t  _timer;  // timer MCPWM (0..2)
    volatile long _encoderCount;
};
