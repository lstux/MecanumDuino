#include "ESPDCMotor.h"
#include "driver/mcpwm.h"  // API MCPWM « historique » : presente dans l'IDF 4.4 (Arduino 2.x) et 5.x (Arduino 3.x)

static uint8_t mcpwm_used = 0;  // places MCPWM deja attribuees (unite = n / 3, timer = n % 3)

ESPDCMotor::ESPDCMotor(int in1pin, int in2pin, uint8_t inverted, int encApin, int encBpin) {
  this->_in1pin = in1pin;
  this->_in2pin = in2pin;
  this->_inverted = inverted;
  this->_encA = encApin;
  this->_encB = encBpin;
  this->_unit = -1;
  this->_timer = -1;
  this->_encoderCount = 0;
}

bool ESPDCMotor::begin() {
  // Entrees a 0 tout de suite : moteur arrete pendant le reste de l'initialisation
  pinMode(this->_in1pin, OUTPUT); digitalWrite(this->_in1pin, LOW);
  pinMode(this->_in2pin, OUTPUT); digitalWrite(this->_in2pin, LOW);
  if (this->hasEncoder()) {
    pinMode(this->_encA, INPUT_PULLUP);
    pinMode(this->_encB, INPUT_PULLUP);
  }
  if (this->_unit < 0) {
    if (mcpwm_used >= 2 * 3) return false;
    this->_unit  = mcpwm_used / 3;
    this->_timer = mcpwm_used % 3;
    mcpwm_used++;
  }
  mcpwm_unit_t unit = (mcpwm_unit_t)this->_unit;
  mcpwm_timer_t timer = (mcpwm_timer_t)this->_timer;
  // Les signaux A/B du timer n se suivent : MCPWM0A, MCPWM0B, MCPWM1A, MCPWM1B...
  mcpwm_gpio_init(unit, (mcpwm_io_signals_t)(MCPWM0A + 2 * this->_timer), this->_in1pin);
  mcpwm_gpio_init(unit, (mcpwm_io_signals_t)(MCPWM0B + 2 * this->_timer), this->_in2pin);
  mcpwm_config_t cfg = {};
  cfg.frequency = ESPDCMOTOR_PWM_HZ;
  cfg.cmpr_a = 0;
  cfg.cmpr_b = 0;
  cfg.counter_mode = MCPWM_UP_COUNTER;
  cfg.duty_mode = MCPWM_DUTY_MODE_0;  // rapport cyclique = temps a l'etat haut
  mcpwm_init(unit, timer, &cfg);
  this->stop();
  return true;
}

void ESPDCMotor::setDirection(uint8_t inverted) {
  this->_inverted = inverted;
}

void ESPDCMotor::stop() {
  if (this->_unit < 0) return;
  mcpwm_unit_t unit = (mcpwm_unit_t)this->_unit;
  mcpwm_timer_t timer = (mcpwm_timer_t)this->_timer;
  mcpwm_set_signal_low(unit, timer, MCPWM_OPR_A);
  mcpwm_set_signal_low(unit, timer, MCPWM_OPR_B);
}

void ESPDCMotor::setSpeed(int speed) {
  if (this->_unit < 0) return;
  speed = constrain(speed, -255, 255);
  if (speed == 0) {
    this->stop();
    return;
  }
  if (this->_inverted) speed = -speed;
  mcpwm_unit_t unit = (mcpwm_unit_t)this->_unit;
  mcpwm_timer_t timer = (mcpwm_timer_t)this->_timer;
  // Cote « fixe » a 1, l'autre en PWM : moteur alimente quand il est a 0.
  // Avant : IN1 = 1, IN2 = PWM (comme IN1 = 1 / IN2 = 0 auparavant).
  mcpwm_operator_t fixed = speed > 0 ? MCPWM_OPR_A : MCPWM_OPR_B;
  mcpwm_operator_t pwm   = speed > 0 ? MCPWM_OPR_B : MCPWM_OPR_A;
  float duty = 100.0f * (255 - abs(speed)) / 255.0f;  // % du temps en frein
  mcpwm_set_signal_high(unit, timer, fixed);
  mcpwm_set_duty(unit, timer, pwm, duty);
  mcpwm_set_duty_type(unit, timer, pwm, MCPWM_DUTY_MODE_0);  // reprend le PWM apres un set_signal_*
}
