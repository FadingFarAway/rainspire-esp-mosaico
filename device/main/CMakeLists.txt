get_filename_component(root "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
if(NOT CMAKE_SCRIPT_MODE_FILE)
    file(GLOB sources CONFIGURE_DEPENDS "${root}/core/*.cpp" "${root}/art/*.cpp")
endif()
idf_component_register(
    SRCS "main.cpp" ${sources}
    INCLUDE_DIRS "." "${root}"
    PRIV_REQUIRES espressif__esp_tinyusb espressif__tinyusb esp_mosaico_app_recovery esp_iris esp_driver_gpio esp_lcd esp_timer nvs_flash
        espressif__esp_lcd_touch espressif__esp_codec_dev)
target_add_binary_data(${COMPONENT_LIB} "${root}/assets/rain.bin" BINARY RENAME_TO rain_data)
target_compile_options(${COMPONENT_LIB} PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:-std=gnu++17>" -O3 -fno-math-errno -fno-trapping-math)
