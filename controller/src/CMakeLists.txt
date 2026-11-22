idf_component_register(
    SRCS "main.c" "oled.c" "hid_parser.c" "usb_joystick.c" "local_inputs.c" "ui.c" "channels.c" "espnow_link.c"
    INCLUDE_DIRS "." "../../common"
)
