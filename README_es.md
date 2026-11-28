# DataConversion

Utilidad para trabajar con distintos tipos de datos en paquetes de 16 bits, pensada para tablas de registros Modbus.

La librería convierte tipos de C++ a registros de 16 bits (`uint16_t`) y viceversa, **siempre con la palabra más significativa primero** (orden Big Endian de palabras, la convención de Modbus). Las funciones reciben las palabras por referencia, no por array.

![Figura 1: almacenamiento de un registro de 32 bits en dos registros de 16 bits](resource/figura1.png)

## Tipos soportados

| Tipo | Palabras de 16 bits | Notas |
| --- | --- | --- |
| `int8_t` / `uint8_t` | 1 | Dos bytes empaquetados en una palabra |
| `int16_t` / `uint16_t` | 1 | Unidad base |
| `int32_t` / `uint32_t` | 2 | |
| `float` | 2 | IEEE 754 binary32 |
| `int64_t` / `uint64_t` | 4 | |
| `double` | 4 (8 bytes) / 2 (AVR) | Ver la sección siguiente |

Además, cuatro funciones independientes de la plataforma para manipular bits de una palabra: `setBit`, `clearBit`, `readBit` y `toggleBit`. Sirven como reemplazo portátil de `bitRead()` / `bitWrite()` de Arduino.

## El caso `double` en AVR

En AVR (Arduino Uno, Nano, Mega) `double` ocupa **4 bytes**, exactamente igual que `float`. Es una característica del compilador, no de la librería, y no se puede cambiar.

Por eso:

* `splitDoubleToUint16()` solo llena las partes 3 y 4; las partes 1 y 2 valen siempre `0`.
* `mergeUint16ToDouble()` toma el valor de las partes 3 y 4 e ignora las partes 1 y 2.
* Un `double` de 64 bits enviado por un PLC **no es representable** en un AVR: hay que usar precisión `float` u otro tipo.
* La ida y vuelta (`split` y luego `merge`) no pierde información en ninguna plataforma.

`DataConversion::doubleBytes()` devuelve `4` en AVR y `8` en ESP8266, ESP32 y PC.

> Desde la versión 1.1.0 esta situación ya no provoca lecturas fuera de límites: la implementación anterior reinterpretaba un `double` de 4 bytes como un entero de 8 bytes, lo que en AVR leía memoria no válida.

## Tabla de tamaños por plataforma

| Tipo | atmega328p (bytes) | esp32 (bytes) | Palabras en AVR | Palabras en ESP32 |
| --- | --- | --- | --- | --- |
| `bool` | 1 | 1 | 0.5 | 0.5 |
| `char` | 1 | 1 | 0.5 | 0.5 |
| `int` | 2 | 4 | 1 | 2 |
| `long` | 4 | 4 | 2 | 2 |
| `long long` | 8 | 8 | 4 | 4 |
| `float` | 4 | 4 | 2 | 2 |
| `double` | 4 | 8 | 2 | 4 |
| `long double` | 4 | 8 | 2 | 4 |

Fuente: [Luis Llamas](https://www.luisllamas.es/tamanos-de-variables-en-esp32-arduino-raspberry-pi-windows-y-linux/ "Tamaños de variables en ESP32, Arduino, Raspberry Pi, Windows y Linux").

Rangos de los tipos más usados:

| Tipo | Mínimo | Máximo |
| --- | --- | --- |
| Registro de 16 bits | `0b0000000000000000` | `0b1111111111111111` |
| `uint16_t` | 0 | 65535 |
| `int16_t` | -32768 | 32767 |
| `uint32_t` | 0 | 4 294 967 295 |
| `int32_t` | -2 147 483 648 | 2 147 483 647 |
| `int64_t` | -9 223 372 036 854 775 808 | 9 223 372 036 854 775 807 |
| `float` | aprox. 1,18e-38 (7 dígitos) | aprox. 3,40e+38 (7 dígitos) |
| `double` (64 bits) | aprox. 2,23e-308 (15-16 dígitos) | aprox. 1,79e+308 (15-16 dígitos) |

## Orden de bytes y de palabras

Esta librería ordena **las palabras** (la más significativa primero). No toca el orden de los **bytes dentro de cada palabra**: eso lo maneja la pila Modbus. Los microcontroladores son Little Endian, así que la librería Modbus que uses debe encargarse del intercambio de bytes; las de Arduino y ESP lo hacen automáticamente.

## Instalación

Desde la versión 1.1.0 el repositorio respeta la especificación de librerías de Arduino: `library.properties`, `keywords.txt` y `examples/` en la raíz, y el código en `src/`. Por eso la instalación por `.zip` funciona.

1. Descargá el `.zip` del repositorio.
2. En el IDE de Arduino: `Programa` > `Incluir librería` > `Añadir biblioteca .ZIP...`.

Instalación manual: copiá la carpeta `DataConversion` a `Documentos/Arduino/libraries/` y reiniciá el IDE.

En PlatformIO, como dependencia:

```ini
lib_deps = https://github.com/Merdock1/DataConversion.git#v1.1.0
```

## Uso

```cpp
#include <DataConversion.h>

void setup() {
  Serial.begin(115200);

  // 1) Separar un uint32_t en dos palabras
  uint32_t valor = 0xABCDEF12;
  uint16_t alta, baja;
  DataConversion::splitUint32ToUint16(valor, alta, baja);
  // alta = 0xABCD (MSW), baja = 0xEF12 (LSW)

  // 2) Unir dos palabras en un float
  float temperatura = DataConversion::mergeUint16ToFloat32(0x41F0, 0x0000); // 30.0

  // 3) Manipular bits
  uint16_t registro = 0b1010101010101010;      // 0xAAAA
  registro = DataConversion::setBit(registro, 2);   // 0b1010101010101110 = 0xAAAE
  bool estado = DataConversion::readBit(registro, 2); // true
  registro = DataConversion::clearBit(registro, 2);
  registro = DataConversion::toggleBit(registro, 15);
}
```

## API

Todas las funciones son estáticas de la clase `DataConversion`.

**Conversiones**

* `mergeInt8ToUint16` / `splitUint16ToInt8`
* `mergeUint8ToUint16` / `splitUint16ToUint8`
* `mergeUint16ToInt32` / `splitInt32ToUint16`
* `mergeUint16ToUint32` / `splitUint32ToUint16`
* `mergeUint16ToFloat32` / `splitFloat32ToUint16`
* `mergeUint16ToInt64` / `splitInt64ToUint16`
* `mergeUint16ToUint64` / `splitUint64ToUint16`
* `mergeUint16ToDouble` / `splitDoubleToUint16`
* `doubleBytes()` — tamaño de `double` en bytes (`4` en AVR, `8` en el resto)

**Bits (sobre `uint16_t`)**

* `setBit(data, posicion)`
* `clearBit(data, posicion)`
* `readBit(data, posicion)`
* `toggleBit(data, posicion)`

Las posiciones válidas son `0..15`. Si se pasa una posición fuera de rango, la función devuelve el valor sin modificar (`readBit` devuelve `false`).

## Ejemplos

En `examples/` hay un ejemplo por carpeta, como pide el IDE de Arduino:

* `NewBitManipulation` — **el único que corre en cualquier placa**, incluido Arduino Uno: solo usa `Serial`.
* `BitTo16bitRegister` — lectura y escritura de bits en un registro Modbus.
* `ExampleAll` — demostración completa de todas las conversiones y de los bits.
* `SplitMerge*` — un ejemplo por cada tipo de dato.

Los otros diez ejemplos usan `ModbusIP_ESP8266.h` de la librería [modbus-esp8266](https://github.com/emelianov/modbus-esp8266) y WiFi, así que **necesitan ESP8266 o ESP32**; no funcionan en AVR.

## Compilar y probar

La librería no tiene `setup()`/`loop()` propios, por eso el comando es `pio test` (no `pio run`, que antes fallaba al enlazar):

```bash
pio test -e native                      # 17 tests en la PC, con UBSan y ASan
pio test -e esp32                       # los mismos tests en una placa ESP32
pio test -e uno                         # los mismos tests en un Arduino Uno
pio test -e uno --without-uploading     # solo compila, sin placa
./scripts/build_examples.sh             # compila los 11 ejemplos
./scripts/build_examples.sh ExampleAll  # compila uno solo
```

Los tests cubren la ida y vuelta de todos los tipos, los casos límite de bits (bit 15, posiciones fuera de rango) y el diseño de `double` en AVR.

## Licencia

MIT. Ver [LICENSE](LICENSE).
