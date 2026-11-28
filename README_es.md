# DataConversion

Utilidad para trabajar con distintos tipos de datos en paquetes de 16 bits, pensada para tablas de registros Modbus.

La librería convierte tipos de C++ a registros de 16 bits (`uint16_t`) y viceversa, **siempre con la palabra más significativa primero** (orden Big Endian de palabras, la convención de Modbus). Las funciones reciben las palabras por referencia, no por array.

![Figura 1: almacenamiento de un registro de 32 bits en dos registros de 16 bits](resource/figura1.png)

## Tipos soportados

| Bits | Tipos | Registros | Funciones |
| --- | --- | --- | --- |
| 1 | `bool`, bobina Modbus | parte de un registro | `mergeBoolToUint16`, `splitUint16ToBool`, `setBit`, `clearBit`, `readBit`, `toggleBit` |
| 8 | `uint8_t`, `int8_t` | 1 (dos bytes empaquetados) | `mergeUint8ToUint16`, `splitUint16ToUint8`, `mergeInt8ToUint16`, `splitUint16ToInt8` |
| 16 | `uint16_t`, `int16_t` | 1 | tipo nativo, más las funciones de bits |
| 32 | `uint32_t`, `int32_t`, `float` | 2 | `split`/`merge`, con y sin `Order` |
| 64 | `uint64_t`, `int64_t`, `double` | 4 (2 en AVR) | `split`/`merge`, con y sin `Order` |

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

## Modelo de transporte y orden de registros

El protocolo Modbus define una cosa y no deja margen: **el registro de retención es una palabra de 16 bits transmitida con el byte más significativo primero**. Por eso esta librería **no toca el orden de los bytes dentro de un registro**: eso pertenece al transporte (la pila Modbus de Arduino/ESP ya lo hace).

Lo que el protocolo *no* define es **el orden de los registros** que forman un valor de 32 o 64 bits. Eso lo elige el fabricante, y es lo que selecciona `DataConversion::Order`:

| Orden | Registros que se envían | Uso típico |
| --- | --- | --- |
| `ABCD` (defecto) | MSW, LSW | convención "big-endian" habitual |
| `CDAB` | LSW, MSW | equipos que invierten las palabras |
| `BADC` | bytes invertidos en cada registro | equipos que invierten los bytes |
| `DCBA` | LSW invertido, MSW invertido | little-endian completo |

Ejemplo con `0x12345678`:

| Orden | Registro 0 | Registro 1 |
| --- | --- | --- |
| `ABCD` | `0x1234` | `0x5678` |
| `CDAB` | `0x5678` | `0x1234` |
| `BADC` | `0x3412` | `0x7856` |
| `DCBA` | `0x7856` | `0x3412` |

Solo las conversiones de 32 y 64 bits tienen la sobrecarga con `Order`; un valor de 16 bits ocupa un solo registro y el orden no aplica.

## Compatibilidad con Rapid Scada

El driver Modbus de Rapid Scada lee los registros a un array de bytes, aplica una **permutación de bytes configurable** (`ByteOrder`) y después convierte con `BitConverter`, que en el servidor es **little-endian**. Por eso un equipo que usa el layout por defecto (`ABCD`) tiene que configurarse en Rapid Scada con el orden invertido:

| Tamaño | Layout | `byteOrder` en Rapid Scada |
| --- | --- | --- |
| 2 bytes (16 bits) | cualquiera | `10` |
| 4 bytes (32 bits) | `ABCD` | `3210` |
| 4 bytes (32 bits) | `CDAB` | `1032` |
| 4 bytes (32 bits) | `BADC` | `2301` |
| 4 bytes (32 bits) | `DCBA` | `0123` |
| 8 bytes (64 bits) | `ABCD` | `76543210` |
| 8 bytes (64 bits) | `CDAB` | `10325476` |
| 8 bytes (64 bits) | `BADC` | `67452301` |
| 8 bytes (64 bits) | `DCBA` | `01234567` |

Ojo: incluso un registro de 16 bits necesita `10` en Rapid Scada, porque su conversor es little-endian. Eso es una configuración del servidor, no un cambio en el equipo.

Los tests replican el algoritmo de Rapid Scada (`test_rapidscada_compatibility_32bit` y `_64bit`) y comprueban que cada combinación documentada devuelve el valor original.

## Plataformas soportadas

| Plataforma | `double` | Enteros de 64 bits | Verificado |
| --- | --- | --- | --- |
| AVR (ATmega328P) | 4 bytes | sí | compilado con avr-g++ 7.3 |
| ESP8266 | 8 bytes | sí | compilado con xtensa-lx106 |
| ESP32 | 8 bytes | sí | compilado con xtensa-esp32 |
| STM32 (Cortex-M0/M4) | 8 bytes | sí | compilado con arm-none-eabi-g++ 7.2 |
| PC (x86-64) | 8 bytes | sí | 24 tests con UBSan + ASan |

La librería usa tipos de ancho fijo (`uint8_t`, `int32_t`, ...) y nunca supone que `int` sea de 16 o 32 bits, así que se comporta igual en AVR, ESP y STM32.

## Instalación

Desde la versión 1.1.0 el repositorio respeta la especificación de librerías de Arduino: `library.properties`, `keywords.txt` y `examples/` en la raíz, y el código en `src/`. Por eso la instalación por `.zip` funciona.

1. Descargá el `.zip` del repositorio.
2. En el IDE de Arduino: `Programa` > `Incluir librería` > `Añadir biblioteca .ZIP...`.

Instalación manual: copiá la carpeta `DataConversion` a `Documentos/Arduino/libraries/` y reiniciá el IDE.

En PlatformIO, como dependencia:

```ini
lib_deps = https://github.com/Merdock1/DataConversion.git#v1.2.0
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

* `mergeBoolToUint16` / `splitUint16ToBool` (1 bit)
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

Cada conversión de 32 y 64 bits tiene además una sobrecarga con un último argumento `DataConversion::Order` (`ABCD`, `CDAB`, `BADC` o `DCBA`). La versión sin ese argumento usa `Order::ABCD`, así que el código existente sigue funcionando igual:

```cpp
uint16_t alta, baja;
DataConversion::splitUint32ToUint16(0x12345678u, alta, baja, DataConversion::Order::CDAB);
// alta = 0x5678, baja = 0x1234
```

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

## Bibliografía

* [Modbus Organization — especificaciones del protocolo](https://modbus.org/ "Modbus Application Protocol V1.1b3"): define el registro de retención como palabra de 16 bits big-endian. Es la norma que sigue la librería para los bytes *dentro* de cada registro.
* [National Instruments — The Modbus Protocol In-Depth](https://www.ni.com/en-us/innovations/white-papers/14/the-modbus-protocol-in-depth.html "¿Qué es el protocolo Modbus y cómo funciona?"): tipos de registro y convenciones de orden de palabras para valores de 32 bits.
* [Industruino — Split 32-bit values into 16-bit registers](https://industruino.com/blog/our-news-1/post/modbus-tips-for-industruino-26 "Modbus tips"): ejemplos de los layouts ABCD / CDAB / BADC / DCBA que implementa `Order`.
* [Luis Llamas — Tamaños de variables en ESP32, Arduino, Raspberry Pi, Windows y Linux](https://www.luisllamas.es/tamanos-de-variables-en-esp32-arduino-raspberry-pi-windows-y-linux/ "Tamaños de variables"): origen de la tabla de tamaños.
* [Rapid Scada v6 — `ModbusUtils.ApplyByteOrder`](https://github.com/RapidScada/scada-v6/blob/master/ScadaComm/OpenDrivers/DrvModbus.Common/Protocol/ModbusUtils.cs "ApplyByteOrder"): la permutación de bytes que se aplica a los registros.
* [Rapid Scada v6 — `ElemGroup.GetElemVal`](https://github.com/RapidScada/scada-v6/blob/master/ScadaComm/OpenDrivers/DrvModbus.Common/Protocol/ElemGroup.cs "GetElemVal"): cómo se convierte el buffer permutado con `BitConverter`.
* [Documentación de Rapid Scada](https://rapidscada.org/documentation/ "Rapid Scada docs"): referencia general de configuración.

## Historial de cambios

Ver [CHANGELOG.md](CHANGELOG.md).

## Colaboradores

* **Fernando Montes de Oca** — autor y mantenedor.
* **DeepSeek Harness** (DeepSeek V4.1 Flash, razonamiento High) — colaborador de IA: revisión de código, las correcciones de memoria y comportamiento indefinido de la 1.1.0, el orden de registros configurable, la batería de tests con Unity y la documentación de la 1.2.0.

## Licencia

MIT. Ver [LICENSE](LICENSE).
