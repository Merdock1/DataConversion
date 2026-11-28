# Documentación de plataformas (Arduino, PlatformIO, ESP-IDF, STM32)

Referencias oficiales de los entornos a los que apunta la librería, con lo que
este repositorio toma de cada uno.

**No hay PDFs acá a propósito.** Estos proyectos publican su documentación en
HTML, y los únicos PDF grandes son hojas de datos y manuales de referencia de
los fabricantes (decenas de MB), que se enlazan en lugar de copiarse.

## Arduino — especificación de librerías

- [Library specification (formato 1.5, rev. 2.2)](https://arduino.github.io/arduino-cli/1.6/library-specification/)

Qué exige la especificación y qué hace este repositorio:

| Requisito | Qué hace este repo |
| --- | --- |
| `library.properties` en la raíz, `version` semver | Sí, `1.4.2` |
| `category` entre los valores permitidos | `Data Processing`, que está en la lista |
| Código en `src/`, compilado recursivamente | `src/DataConversion.{h,cpp}` |
| Ejemplos en `examples/`, en minúscula exacta | `examples/<Nombre>/<Nombre>.ino` |
| `keywords.txt` en la raíz, separado por tabulador: `KEYWORD1` tipos, `KEYWORD2` funciones, `LITERAL1` constantes | Clase como `KEYWORD1`, métodos como `KEYWORD2` |
| `extras/` para documentación que viaja con la librería | **Usamos `docs/`**, ver abajo |

La especificación define una carpeta **`extras/`** para "documentación u otros
elementos que se empaquetan con la librería", ignorada por el software de
Arduino, y advierte que *"poner un PDF de 20 MB en una librería que pesa unos
pocos kilobytes puede no ser una buena idea"*. Este repositorio usa `docs/`
porque GitHub lo renderiza y PlatformIO lo ignora; el IDE de Arduino no ve
ninguna de las dos. Ojo: `docs/adjuntos/` ya tiene ~6,4 MB de PDFs, así que la
advertencia aplica — el `.zip` que se distribuye desde GitHub los arrastra.

## PlatformIO

- [Dependency Management](https://docs.platformio.org/en/latest/librarymanager/dependencies.html)
- [Opción `lib_deps`](https://docs.platformio.org/en/latest/projectconf/sections/env/options/library/lib_deps.html)

Las formas documentadas son `owner/name @ ^6.19.4`, `me-no-dev/AsyncTCP @ 1.1.1`
y `https://github.com/username/HelloWorld.git#v2.13`. Su lista de "malas
prácticas" es exactamente lo que este repositorio hacía antes: una URL sin tag.

Fijada, que es la forma recomendada:

```ini
lib_deps = https://github.com/Merdock1/DataConversion.git#v1.5.2
```

La configuración de tests (`platformio.ini`) usa `test_dir`, `test_build_src` y
los entornos `native`, `esp32`, `esp8266` y `uno`.

## ESP-IDF

- [Arduino como componente de ESP-IDF](https://docs.espressif.com/projects/arduino-esp32/en/latest/esp-idf_component.html)
- [Sistema de build de ESP-IDF (CMake)](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-guides/build-system.html)

La guía explica cómo agregar una **librería local** como componente: clonarla en
`components/` y crear un `CMakeLists.txt` en la carpeta de la librería con
`idf_component_register(...)`.

Esta librería no incluye `Arduino.h` ni usa ninguna API de Arduino, así que el
componente **no** necesita `REQUIRES arduino-esp32`:

```bash
cd <tu-proyecto-esp-idf>
git clone https://github.com/Merdock1/DataConversion.git components/DataConversion
idf.py build
```

El [`CMakeLists.txt`](../../../CMakeLists.txt) de la raíz es justamente esa
definición. También convive con el componente de Arduino
(`idf.py add-dependency "espressif/arduino-esp32^4.0.0"`): `Arduino.h` queda
disponible para el resto de tu código mientras esta librería sigue usando solo
`<stdint.h>` y `<string.h>`.

## STM32

- [STM32duino — core de Arduino para STM32](https://github.com/stm32duino/Arduino_Core_STM32)
- [Wiki de STM32duino](https://github.com/stm32duino/Arduino_Core_STM32/wiki)

No hay PDF oficial; el core se documenta en su wiki. En este repositorio el
soporte de STM32 se verificó compilando con `arm-none-eabi-g++` para
**Cortex-M0** y **Cortex-M4**, no ejecutando en hardware.

## Qué no está incluido, y por qué

| Documento | Motivo |
| --- | --- |
| Hoja de datos y Technical Reference Manual del ESP32 | Decenas de MB; mejor enlazarlos a Espressif |
| Reference manuals de STM32 (RM0090 y familia) | Decenas de MB cada uno; enlazar |
| Documentación de PlatformIO / ESP-IDF / Arduino | Solo HTML, sin PDF oficial |
| Manual de Rapid Scada | El código fuente que citamos es más preciso que su manual |
