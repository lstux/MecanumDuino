#pragma once
#include <Arduino.h>
#include "driver/mcpwm_prelude.h"  // API MCPWM de l'IDF 5.x / 6.x (Arduino-ESP32 3.x et 4.x)

#define ESPDCMOTOR_UNINVERTED 0
#define ESPDCMOTOR_INVERTED   1

#define ESPDCMOTOR_PWM_HZ 20000  // hors de l'audible, et la puce ne passe pas en veille pendant le PWM

// Pont en H a deux entrees (AT8236, DRV8871...) : la vitesse est un PWM sur IN1/IN2, genere par
// le MCPWM de l'ESP32 (laisse les canaux LEDC libres pour les servos).
// 6 moteurs au maximum sur un ESP32-S3 (2 groupes MCPWM x 3 timers/operateurs).
// Par moteur : 1 timer, 1 operateur, 1 comparateur, 2 generateurs (IN1, IN2).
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
    bool    _ready;  // false tant que begin() n'a pas reussi
    mcpwm_timer_handle_t _timer;
    mcpwm_oper_handle_t  _oper;
    mcpwm_cmpr_handle_t  _cmpr;
    mcpwm_gen_handle_t   _gen1;  // IN1
    mcpwm_gen_handle_t   _gen2;  // IN2
    uint32_t _period;  // periode du PWM en ticks
    volatile long _encoderCount;
};
