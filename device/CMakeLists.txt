cmake_minimum_required(VERSION 3.22)
set(MOSAICO_UTILS_ROOT "$ENV{RAIN_SDK}/vendor")
set(MOSAICO_BSP_ROOT "$ENV{RAIN_SDK}/bsp")
set(MOSAICO_ESP_IRIS_ROOT "${MOSAICO_UTILS_ROOT}/ESP-Iris")
set(MOSAICO_APP_PROJECT_ID "050e2977c9fe4e89acdc6bbb9d901156")
set(SDKCONFIG "${CMAKE_BINARY_DIR}/sdkconfig")
set(SDKCONFIG_DEFAULTS "${CMAKE_CURRENT_SOURCE_DIR}/sdkconfig.defaults")
list(APPEND EXTRA_COMPONENT_DIRS
    "${MOSAICO_ESP_IRIS_ROOT}/components/esp_iris"
    "${MOSAICO_UTILS_ROOT}/mosaico-tools/components/esp_mosaico_app_recovery")
# Use the existing local component cache even on first configuration.
foreach(driver IN ITEMS bmi270_sensor bmm150 bq27220 button cmake_utilities esp_codec_dev
        esp_lcd_co5300 esp_lcd_touch esp_lcd_touch_cst9220 esp_tinyusb i2c_bus
        led_strip mdns tinyusb touch_button_sensor touch_sensor_fsm touch_sensor_lowlevel usb usb_host_uac)
    list(APPEND EXTRA_COMPONENT_DIRS "$ENV{RAIN_COMPONENTS}/espressif__${driver}")
endforeach()
include("${MOSAICO_UTILS_ROOT}/mosaico-tools/cmake/mosaico_idf_project.cmake")
idf_build_set_property(DEPENDENCIES_LOCK "${CMAKE_BINARY_DIR}/dependencies.lock")
# __FILE__ also appears in packaged firmware through driver diagnostics.
# Keep the build machine and SDK checkout paths out of public artifacts.
foreach(path IN ITEMS RAIN_GAME RAIN_SDK RAIN_COMPONENTS)
    add_compile_options("-ffile-prefix-map=$ENV{${path}}=/rainspire/${path}"
                        "-fmacro-prefix-map=$ENV{${path}}=/rainspire/${path}")
endforeach()
project(rainspire VERSION 1.1.9)
include("${MOSAICO_UTILS_ROOT}/mosaico-tools/cmake/system_update.cmake")
