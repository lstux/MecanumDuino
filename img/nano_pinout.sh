#!/bin/sh
red='\e[1;31m'; grn='\e[1;32m'; ylw='\e[1;33m'
blu='\e[1;34m'; mgt='\e[1;35m'; cyn='\e[1;36m'
wht='\e[1;37m'; nrm='\e[0m'


PINSCOUNT=0

pin_display() {
  local name="${1}" func="${2}" pwm="${3}"
  [ -n "${pwm}" ] && pwm="*"
  if [ "$(expr ${PINSCOUNT} % 2)" = "0" ]; then
    printf " ${cyn}%4s${mgt}%1s ${wht}| ${blu}o${nrm} %-3s" "${func}" "${pwm}" "${name}"
  else
    printf "    %3s ${blu}o ${wht}| ${mgt}%1s${cyn}%-4s\n" "${name}" "${pwm}" "${func}"
  fi
  PINSCOUNT="$(expr ${PINSCOUNT} + 1)"
}



printf " %4s%1s ${wht}*----------------*${nrm}\n"
pin_display D13 SCK; pin_display D12 MISO
pin_display 3v3;     pin_display D11 MOSI pwm
pin_display REF;     pin_display D10 CS pwm
pin_display A0;      pin_display D9 "" pwm
pin_display A1;      pin_display D8
pin_display A2;      pin_display D7
pin_display A3;      pin_display D6 "" pwm
pin_display A4 SDA;  pin_display D5 "" pwm
pin_display A5 SCL;  pin_display D4
pin_display A6;      pin_display D3 INT1 pwm
pin_display A7;      pin_display D2 INT0
pin_display 5v;      pin_display GND
pin_display RST;     pin_display RST
pin_display GND;     pin_display D1 RX
pin_display Vin;     pin_display D0 TX
printf " %4s%1s ${wht}*----------------*${nrm}\n"
