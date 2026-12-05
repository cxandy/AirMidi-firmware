# USB MIDI Host (s3direct only)
if(IDF_TARGET STREQUAL "esp32s3")
    idf_component_register(SRCS "usb_midi_host.c" INCLUDE_DIRS "include"
                           REQUIRES airmidi_core
                           PRIV_REQUIRES board bus esp_system esp_hw_support esp_timer usb)
else()
    idf_component_register(SRCS "usb_midi_host_none.c" INCLUDE_DIRS "include")
endif()