#!/bin/sh
SCRIPTFILE="$(realpath "${0}")"
SKETCHDIR="$(dirname "${SCRIPTFILE}")"
SKETCHFILE="${SKETCHDIR}/$(basename "${SKETCHDIR}").ino"
SKETCHBOOK_PATH="${SKETCHBOOK_PATH:-}"
BUILD_PATH="${BUILD_PATH:-${SKETCHDIR}/build}"

ARDUINO_BOARD="arduino:avr:nano"
UPLOAD_PORT="${UPLOAD_PORT:-/dev/ttyUSB0}"

if ! [ -d "${SKETCHBOOK_PATH}" ]; then
  PREFERENCES="${HOME}/.arduino15/preferences.txt"
  if [ -e "${PREFERENCES}" ]; then
   SKETCHBOOK_PATH="$(sed -n 's/^sketchbook.path=//p' "${PREFERENCES}")"
   printf "sketchbook.path is '${SKETCHBOOK_PATH}'\n"
  else
    printf "Error : can't define sketchbook.path, set it in '${PREFERENCES}' or export SKETCHBOOK_PATH environement variable\n"
    exit 1
  fi
fi

usage() {
  exec >&2
  printf "Usage : $(basename "${0}") {verify|upload|all|clean|libraries}\n"
  exit 1
}

verify() {
  arduino --verify --verbose --board "${ARDUINO_BOARD}" --pref build.path="${BUILD_PATH}" --pref sketchbook.path="${SKETCHBOOK_PATH}" "${SKETCHFILE}"
}

upload() {
  arduino --upload --verbose --board "${ARDUINO_BOARD}" --port "${UPLOAD_PORT}" --pref build.path="${BUILD_PATH}" --pref sketchbook.path="${SKETCHBOOK_PATH}" "${SKETCHFILE}"
}

libraries() {
  [ -e "${SKETCHDIR}/libraries.txt" ] || { printf "Error : can't find '${SKETCHDIR}/libraries.txt'..." >&2; exit 2; }
  egrep -v "^#" "${SKETCHDIR}/libraries.txt" | while read line; do
    [ -n "${line}" ] && arduino --install-library "${line}"
  done
}

case "${1}" in
  verify)    verify;;
  upload)    upload;;
  clean)     rm -rf "${BUILD_PATH}";;
  all)       verify && upload;;
  libraries) libraries;;
  *)         usage;;
esac
