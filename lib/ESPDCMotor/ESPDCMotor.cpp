#include "ESPDCMotor.h"

#define ESPDCMOTOR_RES_HZ 10000000  // 10 MHz : 500 ticks par periode a 20 kHz
// ESP32-S3 : 2 groupes MCPWM de 3 timers (les macros SOC_MCPWM_* ne sont plus publiques en IDF 6)
#define ESPDCMOTOR_GROUPS 2
#define ESPDCMOTOR_TIMERS_PER_GROUP 3

static uint8_t mcpwm_used = 0;  // places MCPWM deja attribuees (groupe = n / 3)

ESPDCMotor::ESPDCMotor(int in1pin, int in2pin, uint8_t inverted, int encApin, int encBpin) {
  this->_in1pin = in1pin;
  this->_in2pin = in2pin;
  this->_inverted = inverted;
  this->_encA = encApin;
  this->_encB = encBpin;
  this->_ready = false;
  this->_timer = nullptr;
  this->_oper = nullptr;
  this->_cmpr = nullptr;
  this->_gen1 = nullptr;
  this->_gen2 = nullptr;
  this->_period = ESPDCMOTOR_RES_HZ / ESPDCMOTOR_PWM_HZ;
  this->_encoderCount = 0;
}

// Generateur : passe a 1 au debut de chaque periode, a 0 sur le comparateur.
static bool new_generator(mcpwm_oper_handle_t oper, mcpwm_cmpr_handle_t cmpr, int pin, mcpwm_gen_handle_t *gen) {
  mcpwm_generator_config_t cfg = {};
  cfg.gen_gpio_num = pin;
  if (mcpwm_new_generator(oper, &cfg, gen) != ESP_OK) return false;
  // Sortie forcee a 0 avant toute autre chose : moteur arrete
  mcpwm_generator_set_force_level(*gen, 0, true);
  return mcpwm_generator_set_action_on_timer_event(*gen,
           MCPWM_GEN_TIMER_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, MCPWM_TIMER_EVENT_EMPTY, MCPWM_GEN_ACTION_HIGH)) == ESP_OK
      && mcpwm_generator_set_action_on_compare_event(*gen,
           MCPWM_GEN_COMPARE_EVENT_ACTION(MCPWM_TIMER_DIRECTION_UP, cmpr, MCPWM_GEN_ACTION_LOW)) == ESP_OK;
}

bool ESPDCMotor::begin() {
  // Entrees a 0 tout de suite : moteur arrete pendant le reste de l'initialisation
  pinMode(this->_in1pin, OUTPUT); digitalWrite(this->_in1pin, LOW);
  pinMode(this->_in2pin, OUTPUT); digitalWrite(this->_in2pin, LOW);
  if (this->hasEncoder()) {
    pinMode(this->_encA, INPUT_PULLUP);
    pinMode(this->_encB, INPUT_PULLUP);
  }
  if (this->_ready) {
    this->stop();
    return true;
  }
  if (mcpwm_used >= ESPDCMOTOR_GROUPS * ESPDCMOTOR_TIMERS_PER_GROUP) return false;
  int group = mcpwm_used / ESPDCMOTOR_TIMERS_PER_GROUP;

  mcpwm_timer_config_t tcfg = {};
  tcfg.group_id = group;
  tcfg.clk_src = MCPWM_TIMER_CLK_SRC_DEFAULT;
  tcfg.resolution_hz = ESPDCMOTOR_RES_HZ;
  tcfg.count_mode = MCPWM_TIMER_COUNT_MODE_UP;
  tcfg.period_ticks = this->_period;
  if (mcpwm_new_timer(&tcfg, &this->_timer) != ESP_OK) return false;

  mcpwm_operator_config_t ocfg = {};
  ocfg.group_id = group;
  if (mcpwm_new_operator(&ocfg, &this->_oper) != ESP_OK) return false;
  if (mcpwm_operator_connect_timer(this->_oper, this->_timer) != ESP_OK) return false;

  mcpwm_comparator_config_t ccfg = {};
  ccfg.flags.update_cmp_on_tez = true;  // nouveau rapport cyclique pris en compte en debut de periode
  if (mcpwm_new_comparator(this->_oper, &ccfg, &this->_cmpr) != ESP_OK) return false;
  mcpwm_comparator_set_compare_value(this->_cmpr, 0);

  if (!new_generator(this->_oper, this->_cmpr, this->_in1pin, &this->_gen1)) return false;
  if (!new_generator(this->_oper, this->_cmpr, this->_in2pin, &this->_gen2)) return false;

  if (mcpwm_timer_enable(this->_timer) != ESP_OK) return false;
  if (mcpwm_timer_start_stop(this->_timer, MCPWM_TIMER_START_NO_STOP) != ESP_OK) return false;
  mcpwm_used++;
  this->_ready = true;
  this->stop();
  return true;
}

void ESPDCMotor::setDirection(uint8_t inverted) {
  this->_inverted = inverted;
}

void ESPDCMotor::stop() {
  if (!this->_ready) return;
  mcpwm_generator_set_force_level(this->_gen1, 0, true);
  mcpwm_generator_set_force_level(this->_gen2, 0, true);
}

void ESPDCMotor::setSpeed(int speed) {
  if (!this->_ready) return;
  speed = constrain(speed, -255, 255);
  if (speed == 0) {
    this->stop();
    return;
  }
  if (this->_inverted) speed = -speed;
  // Cote « fixe » a 1, l'autre en PWM : moteur alimente quand il est a 0, freine quand il est a 1.
  // Avant : IN1 = 1, IN2 = PWM.
  mcpwm_gen_handle_t fixed = speed > 0 ? this->_gen1 : this->_gen2;
  mcpwm_gen_handle_t pwm   = speed > 0 ? this->_gen2 : this->_gen1;
  uint32_t brake = this->_period * (uint32_t)(255 - abs(speed)) / 255;  // ticks a 1 (frein)
  mcpwm_generator_set_force_level(fixed, 1, true);
  if (brake == 0) {
    mcpwm_generator_set_force_level(pwm, 0, true);  // pleine vitesse : pas de PWM
    return;
  }
  mcpwm_comparator_set_compare_value(this->_cmpr, brake);
  mcpwm_generator_set_force_level(pwm, -1, true);  // rend la main au PWM
}
