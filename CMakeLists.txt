# ESP-IDF component definition.
#
# Clone or copy this repository into <project>/components/DataConversion and
# ESP-IDF will build it as a component:
#
#   cd <project>
#   git clone https://github.com/Merdock1/DataConversion.git components/DataConversion
#   idf.py build
#
# DataConversion does not include Arduino.h and does not use any Arduino API,
# so there is no REQUIRES arduino-esp32 here on purpose: the component works on
# a plain ESP-IDF project. If your project already uses the Arduino framework
# as a component, adding it to REQUIRES is harmless but not needed.

idf_component_register(
    SRCS "src/DataConversion.cpp"
    INCLUDE_DIRS "src"
)
