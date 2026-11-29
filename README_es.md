# DataConversion

[![CI](https://github.com/Merdock1/DataConversion/actions/workflows/ci.yml/badge.svg)](https://github.com/Merdock1/DataConversion/actions/workflows/ci.yml)
[![Licencia: MIT](https://img.shields.io/badge/licencia-MIT-blue.svg)](LICENSE)

Librería para **convertir cualquier tipo de dato en registros de retención (HR) de Modbus y reconstruirlo de vuelta**, sin pérdida, del lado del equipo.

Cada registro de Modbus es una palabra de 16 bits. La librería empaqueta valores de 1, 8, 16, 32 y 64 bits y cadenas ASCII en una secuencia de palabras, y los recupera exactamente igual. Está pensada para armar y desarmar paquetes compatibles con tablas de registros Modbus.

## Documentación

Las guías extendidas están en [`docs/`](docs/README.md): [el protocolo Modbus](docs/es/modbus/protocolo.md) · [tipos de datos](docs/es/modbus/tipos-de-datos.md) · [orden de registros](docs/es/modbus/orden-de-registros.md) · [Rapid Scada](docs/es/modbus/rapidscada.md). Los adjuntos técnicos (hojas de datos, manuales, PDFs) van en [`docs/adjuntos/`](docs/adjuntos/README.es.md).

## Características

- Conversión en los dos sentidos para: `bool`, `int8_t`, `uint8_t`, `int16_t`, `uint16_t`, `int32_t`, `uint32_t`, `float`, `int64_t`, `uint64_t`, `double` y cadenas ASCII.
- **Orden de registros configurable** (`ABCD`, `CDAB`, `BADC`, `DCBA`) para hablar con equipos que invierten las palabras o los bytes.
- Funciones de bits independientes de la plataforma: `setBit`, `clearBit`, `readBit`, `toggleBit`.
- Sin dependencias: no necesita `Arduino.h`, se compila como C++ estándar.
- Verificada en AVR, ESP8266, ESP32, STM32 y PC, con 42 tests automáticos.

## Tipos cubiertos

| Bits | Tipos | Registros | Funciones |
| --- | --- | --- | --- |
| 1 | `bool` dentro de un **registro de retención**: un estado por registro (0/1) o **16 estados empaquetados** en uno | parte de un registro | `mergeBoolToUint16`, `splitUint16ToBool`, `mergeBoolsToUint16`, `splitUint16ToBools`, `setBit`, `clearBit`, `readBit`, `toggleBit` |
| 8 | `uint8_t`, `int8_t` | 1 (dos bytes empaquetados) | `mergeUint8ToUint16`, `splitUint16ToUint8`, `mergeInt8ToUint16`, `splitUint16ToInt8` |
| 16 | `uint16_t`, `int16_t` | 1 | tipo nativo, más las funciones de bits |
| 32 | `uint32_t`, `int32_t`, `float` | 2 | `split`/`merge`, con y sin `Order` |
| 64 | `uint64_t`, `int64_t`, `double` | 4 (2 en AVR, donde `double` = `float`) | `split`/`merge`, con y sin `Order` |
| texto | ASCII | techo(caracteres / 2) | `splitStringToUint16`, `mergeUint16ToString` |

### 1 bit dentro de un registro de retención

Muchos equipos guardan sus señales binarias en registros de retención en vez de bobinas: alarmas, posiciones de válvulas, límites, marcas de marcha/paro. La librería soporta las dos formas de ese patrón.

**Un estado por registro** (el registro vale `0x0000` o `0x0001`):

```cpp
uint16_t hr = DataConversion::mergeBoolToUint16(true);   // 0x0001
bool activo = DataConversion::splitUint16ToBool(hr);     // true
```

**Dieciséis estados empaquetados en un registro**, bit 0 = primer estado, bit 15 = último:

```cpp
bool estados[16] = {true, false, true, true};                 // se usan 4
uint16_t hr = DataConversion::mergeBoolsToUint16(estados, 4); // 0x000D

bool leidos[16];
DataConversion::splitUint16ToBools(hr, leidos, 16);           // leidos[0] = true, leidos[1] = false

hr = DataConversion::setBit(hr, 7);    // activar un estado
hr = DataConversion::clearBit(hr, 7);  // reconocerlo
```

### Leer, modificar, escribir

Modbus no tiene una función que escriba un solo bit de un registro de retención: el HR se escribe siempre como una palabra completa de 16 bits. Por eso, la única forma segura de cambiar uno de los 16 estados, o un campo de un valor de 32/64 bits, es:

1. **Leer** el registro (FC 03).
2. **Modificar** la copia en memoria con `setBit()`, `clearBit()` o `toggleBit()`.
3. **Escribir** el registro completo de vuelta (FC 06 o FC 16).

```cpp
uint16_t hr = leerRegistro(REG);          // 1) leer la palabra completa
hr = DataConversion::setBit(hr, 3);       // 2) cambiar un solo estado
escribirRegistro(REG, hr);                // 3) escribir la palabra completa
```

Escribir sin leer antes pierde todos los estados que cambiaron mientras tanto. Y si dos equipos escriben el mismo registro, uno pisa al otro sin avisar. La regla práctica es: **cada registro tiene un solo dueño** — o el equipo publica sus estados y el maestro solo lee, o el maestro escribe comandos y el equipo solo lee.

`examples/ReadModifyWrite` es un maestro Modbus TCP completo que hace los tres pasos contra un equipo remoto.

En `examples/BitStatesInRegister` hay un sketch completo que corre en cualquier placa.

> **Importante:** el `bool` de esta librería es un **0/1 dentro de un registro de retención**. Las *bobinas* de Modbus (FC 01/05/15) son otra cosa: van **empaquetadas de a un bit, 8 por byte**. Para bobinas hay que usar las funciones de bobina de la librería Modbus que estés usando.

## Representación de datos en Modbus

En las tablas de registros Modbus aparecen estos tipos:

| Nombre | Descripción | Alcance |
| --- | --- | --- |
| UINT | Entero de 16 bits sin signo (1 registro) | 0…65535 |
| INT | Entero de 16 bits con signo (1 registro) | -32768…+32767 |
| UINT32 | Entero de 32 bits sin signo (2 registros) | 0…4 294 967 295 |
| INT32 | Entero de 32 bits con signo (2 registros) | -2 147 483 648…+2 147 483 647 |
| INT64 | Entero de 64 bits con signo (4 registros) | -9 223 372 036 854 775 808…9 223 372 036 854 775 807 |
| Float32 | Punto flotante de 32 bits (2 registros) | -3,4028E+38…+3,4028E+38 |
| ASCII | Carácter alfanumérico de 8 bits | Tabla ASCII |
| BITMAP | Campo de 16 bits (1 palabra) | – |
| DATETIME | Definido por el fabricante | – |

> Los tipos de más de 16 bits de esta tabla (UINT32, INT64, DATETIME…) son la
> convención habitual de los fabricantes, no parte de la especificación de
> Modbus: el estándar define registros de 16 bits y códigos de función, nada más.

**Notas:**

- `Float32` es precisión simple: 1 bit de signo, 8 de exponente y 23 de mantisa.
- **Modbus no define cómo se empaqueta texto en registros.** Esta librería pone
  dos caracteres por registro con el **primero en el byte alto**: `"AB"` queda
  `0x4142`, y los tests lo comprueban. Algunos equipos usan la convención
  inversa; en ese caso hay que intercambiar los dos bytes de cada registro (el
  `Order` no aplica a cadenas).
- Los registros se transmiten con los bytes en **big-endian**: el byte más significativo primero. Eso lo hace la pila Modbus, no esta librería.
- Las variables de 32 bits ocupan dos palabras en **big-endian de palabras**: la palabra más significativa se transmite primero. Igual para las de 64 bits en cuatro palabras.

### Endianness: qué hace y qué no hace esta librería

Esta librería implementa **orden big-endian de palabras** para los valores de más de 16 bits: al separar un `uint32_t`, la primera palabra es la más significativa (MSW).

Lo que **no** hace es tocar el orden de los **bytes dentro de cada palabra**. En Modbus el registro de 16 bits viaja siempre MSB primero, así que eso es responsabilidad del transporte. Los microcontroladores son little-endian y las pilas Modbus de Arduino/ESP hacen el intercambio automáticamente.

![Figura 1: almacenamiento de un registro de 32 bits en dos registros de 16 bits](resource/figura1.png)

Figura 1.

## Tamaños de datos por plataforma

| Tipo | atmega328p (bytes) | esp32 (bytes) | rpi 3 ARM32 | Win x64 | Linux x64 |
| --- | --- | --- | --- | --- | --- |
| `bool` | 1 | 1 | 1 | 1 | 1 |
| `char` | 1 | 1 | 1 | 1 | 1 |
| `int` | 2 | 4 | 4 | 4 | 4 |
| `long` | 4 | 4 | 4 | 4 | 8 |
| `long long` | 8 | 8 | 8 | 8 | 8 |
| `float` | 4 | 4 | 4 | 4 | 4 |
| `double` | 4 | 8 | 8 | 8 | 8 |
| `long double` | 4 | 8 | 8 | 8 | 16 |

Fuente: [Luis Llamas — Tamaños de variables](https://www.luisllamas.es/tamanos-de-variables-en-esp32-arduino-raspberry-pi-windows-y-linux/ "Tamaños de variables en ESP32, Arduino, Raspberry Pi, Windows y Linux").

En cantidad de palabras de 16 bits:

| Tipo | atmega328p | esp32 |
| --- | --- | --- |
| `int` | 1 | 2 |
| `long` | 2 | 2 |
| `long long` | 4 | 4 |
| `float` | 2 | 2 |
| `double` | 2 | 4 |

Rangos de los tipos más usados:

| Tipo | Mínimo | Máximo |
| --- | --- | --- |
| Registro de 16 bits | `0b0000000000000000` | `0b1111111111111111` |
| `uint16_t` | 0 | 65535 |
| `int16_t` | -32768 | 32767 |
| `uint32_t` | 0 | 4 294 967 295 |
| `int32_t` | -2 147 483 648 | 2 147 483 647 |
| `int64_t` | -9 223 372 036 854 775 808 | 9 223 372 036 854 775 807 |
| `float` | aprox. -3,40e+38 | aprox. 3,40e+38 |
| `double` (64 bits) | aprox. -1,79e+308 | aprox. 1,79e+308 |

Los valores positivos normales más chicos son `1,18e-38` para `float` y `2,23e-308` para `double`. `float` mantiene 7 dígitos significativos y `double`, 15-16.

## Precisión de punto flotante

La precisión de un número de punto flotante es cuántos dígitos significativos puede representar sin perder exactitud. Un `float` de precisión simple representa con exactitud entre 6 y 7 dígitos decimales: si guardás un número con más de 7 dígitos, el valor almacenado puede no ser igual al original.

La precisión se cuenta sobre el total de dígitos, no solo los decimales. Por ejemplo, `123456.789` tiene 9 dígitos en total, así que en un `float` podés perder precisión.

Si necesitás más de 7 dígitos, usá `double` (unos 15-16 dígitos decimales), teniendo en cuenta que en AVR `double` es igual a `float` (ver más abajo).

El signo no cuenta como dígito de precisión: se almacena aparte y no afecta la precisión del número.

## El caso `double` en AVR

En AVR (Arduino Uno, Nano, Mega) `double` ocupa **4 bytes**, exactamente igual que `float`. Es una característica del compilador, no de la librería, y no se puede cambiar.

Por eso:

- `splitDoubleToUint16()` deja el valor en dos de las cuatro partes: en las partes 3 y 4 con `Order::ABCD` (por defecto) o `BADC`, y en las partes 1 y 2 con `CDAB` o `DCBA`, que invierten los registros. Las otras dos valen siempre `0`.
- `mergeUint16ToDouble()` toma el valor de esas mismas dos partes e ignora el resto.
- Un `double` de 64 bits enviado por un PLC **no es representable** en un AVR: hay que usar precisión `float` u otro tipo.
- La ida y vuelta (`split` y luego `merge`) no pierde información en ninguna plataforma.

`DataConversion::doubleBytes()` devuelve `4` en AVR y `8` en ESP8266, ESP32, STM32 y PC.

> Desde la versión 1.1.0 esta situación ya no provoca lecturas fuera de límites: la implementación anterior reinterpretaba un `double` de 4 bytes como un entero de 8 bytes, lo que en AVR leía memoria no válida.

## Modelo de transporte y orden de registros

El protocolo Modbus define una cosa y no deja margen: **el registro de retención es una palabra de 16 bits transmitida con el byte más significativo primero**. Por eso esta librería **no toca el orden de los bytes dentro de un registro** con `Order::ABCD` (por defecto) ni con `CDAB`: eso pertenece al transporte. Con `BADC` y `DCBA` los invierte a pedido, para equipos que no siguen el estándar.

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

Solo las conversiones de 32 y 64 bits tienen la sobrecarga con `Order`; un valor de 16 bits ocupa un solo registro y el orden no aplica. Las cadenas tampoco usan `Order`: el orden lo define la convención ASCII (dos caracteres por registro).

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

## Auditoría contra la especificación de Modbus

Todo lo anterior se contrastó con la *MODBUS Application Protocol Specification V1.1b3* de la Modbus Organization. El documento se descarga desde [modbus.org/specifications](https://www.modbus.org/specifications) aceptando su licencia.

### Lo que la especificación fija

| Tema | Qué dice la especificación | Qué hace esta librería |
| --- | --- | --- |
| Orden de bytes | §4.2 *Data Encoding*: "MODBUS uses a ‘big-Endian’ representation for address and data items… the most significant byte is sent first" | Con `ABCD` y `CDAB` no reordena los bytes dentro de un registro: el `uint16_t` sale MSB primero y eso lo hace la pila Modbus. `BADC` y `DCBA` los invierten a pedido |
| Tamaño del registro | El registro de retención es de 16 bits (`0x0000`–`0xFFFF`) y se direcciona desde 0 | Todo se expresa como una secuencia de palabras `uint16_t` |
| Bobinas (1 bit) | FC 01/05/15: las bobinas van **empaquetadas de a un bit, 8 por byte**, y el bit menos significativo del primer byte es la primera bobina | `mergeBoolToUint16`/`splitUint16ToBool` **no** son para bobinas: codifican un 0/1 dentro de un registro de retención. Para bobinas hay que usar las funciones de bobina de la pila Modbus |
| Límites de petición | FC 03 lee como máximo 125 registros; FC 16 escribe como máximo 123 | Un valor de 64 bits ocupa 4 registros, así que la cantidad de valores por petición queda acotada por esos límites |

### Lo que la especificación NO define

- **Tipos de más de un registro.** Modbus no tiene un tipo de 32 o 64 bits: el registro siempre es de 16 bits. El orden de los registros que forman un valor de 32/64 bits es convención del fabricante. Por eso existe `Order` (`ABCD`/`CDAB`/`BADC`/`DCBA`) y por eso tiene que coincidir con el equipo del otro lado.
- **DATETIME y BCD** son específicos de cada fabricante. Esta librería no los implementa: hay que codificarlos siguiendo la documentación del equipo.
- **ASCII** tampoco es un tipo de registro. Dos caracteres por registro, el primero en el byte alto, es la convención más difundida, y es lo que implementan `splitStringToUint16`/`mergeUint16ToString`.

### Prueba de integración: esclavo en Python y maestro en C++

Los tests unitarios comprueban las conversiones, pero no los bytes que viajan. `scripts/sim/` cubre ese hueco con una conversación Modbus TCP real:

- `modbus_slave.py` — esclavo Modbus TCP mínimo (FC 03, 06 y 16), sin más dependencias que la biblioteca estándar de Python.
- `rmw_master.cpp` — maestro en C++ compilado con `g++` que enlaza esta librería y hace la secuencia completa.
- `run_sim.sh` — arranca el esclavo, compila el maestro, corre las comprobaciones y muestra cada trama que recibió el esclavo.

```bash
./scripts/sim/run_sim.sh
```

Comprueba que leer-modificar-escribir preserva los otros 15 estados, que `CDAB` deja realmente `0x5678 0x1234` en el cable para `0x12345678`, que un valor de 64 bits sobrevive cuatro registros y que una cadena ASCII vuelve idéntica. Corre en cada push en la CI.

## Plataformas soportadas

| Plataforma | `double` | Enteros de 64 bits | Verificado |
| --- | --- | --- | --- |
| AVR (ATmega328P) | 4 bytes | sí | compilado con avr-g++ 7.3 |
| ESP8266 | 8 bytes | sí | compilado con xtensa-lx106 |
| ESP32 | 8 bytes | sí | compilado con xtensa-esp32 |
| STM32 (Cortex-M0/M4) | 8 bytes | sí | compilado con arm-none-eabi-g++ 7.2 |
| PC (x86-64) | 8 bytes | sí | 42 tests con UBSan + ASan |

La librería usa tipos de ancho fijo (`uint8_t`, `int32_t`, …) y nunca supone que `int` sea de 16 o 32 bits, así que se comporta igual en AVR, ESP y STM32.

## Instalación

Desde la versión 1.1.0 el repositorio respeta la especificación de librerías de Arduino: `library.properties`, `keywords.txt` y `examples/` en la raíz, y el código en `src/`. Por eso la instalación por `.zip` funciona.

### Arduino IDE

1. Descargá el `.zip` del repositorio.
2. `Programa` > `Incluir librería` > `Añadir biblioteca .ZIP...`.

Instalación manual: copiá la carpeta `DataConversion` a `Documentos/Arduino/libraries/` y reiniciá el IDE.

### PlatformIO

```ini
lib_deps = https://github.com/Merdock1/DataConversion.git#v1.7.2
```

### ESP-IDF

La librería no usa ninguna API de Arduino, así que funciona como componente
nativo de ESP-IDF (ver [`CMakeLists.txt`](CMakeLists.txt)):

```bash
cd <tu-proyecto-esp-idf>
git clone https://github.com/Merdock1/DataConversion.git components/DataConversion
```

## Uso

```cpp
#include <DataConversion.h>

void setup() {
  Serial.begin(115200);

  // 1) Separar un uint32_t en dos registros
  uint32_t valor = 0xABCDEF12;
  uint16_t alta, baja;
  DataConversion::splitUint32ToUint16(valor, alta, baja);
  // alta = 0xABCD (MSW), baja = 0xEF12 (LSW)

  // 2) Unir dos registros en un float
  float temperatura = DataConversion::mergeUint16ToFloat32(0x41F0, 0x0000); // 30.0

  // 3) Con un equipo que invierte las palabras
  uint16_t w1, w2;
  DataConversion::splitUint32ToUint16(valor, w1, w2, DataConversion::Order::CDAB);
  // w1 = 0xEF12, w2 = 0xABCD

  // 4) Cadenas ASCII: dos caracteres por registro
  uint16_t texto[4];
  DataConversion::splitStringToUint16("SPRAY", texto, 4);   // 0x5350 0x5241 0x5900 0x0000
  char leido[16];
  DataConversion::mergeUint16ToString(texto, 4, leido, sizeof(leido)); // "SPRAY"

  // 5) Bits
  uint16_t registro = 0b1010101010101010;           // 0xAAAA
  registro = DataConversion::setBit(registro, 2);   // 0b1010101010101110 = 0xAAAE
  bool estado = DataConversion::readBit(registro, 2); // true
  registro = DataConversion::clearBit(registro, 2);
  registro = DataConversion::toggleBit(registro, 15);
}
```

## API

Todas las funciones son estáticas de la clase `DataConversion`.

**Conversiones**

- `mergeBoolToUint16` / `splitUint16ToBool` (1 bit, un estado por registro)
- `mergeBoolsToUint16` / `splitUint16ToBools` (16 estados en un registro)
- `mergeInt8ToUint16` / `splitUint16ToInt8`
- `mergeUint8ToUint16` / `splitUint16ToUint8`
- `mergeUint16ToInt32` / `splitInt32ToUint16`
- `mergeUint16ToUint32` / `splitUint32ToUint16`
- `mergeUint16ToFloat32` / `splitFloat32ToUint16`
- `mergeUint16ToInt64` / `splitInt64ToUint16`
- `mergeUint16ToUint64` / `splitUint64ToUint16`
- `mergeUint16ToDouble` / `splitDoubleToUint16`
- `splitStringToUint16` / `mergeUint16ToString` (ASCII)
- `doubleBytes()` — tamaño de `double` en bytes (`4` en AVR, `8` en el resto)

**Bits (sobre `uint16_t`)**

- `setBit(data, posicion)`
- `clearBit(data, posicion)`
- `readBit(data, posicion)`
- `toggleBit(data, posicion)`

Las posiciones válidas son `0..15`. Si se pasa una posición fuera de rango, la función devuelve el valor sin modificar (`readBit` devuelve `false`).

Cada conversión de 32 y 64 bits tiene tres formas: la de referencias, la que agrega un `DataConversion::Order` y una **versión con array** que recibe o deja `uint16_t words[]`, que es como las pilas Modbus entregan los datos:

```cpp
uint16_t palabras[2];
DataConversion::splitUint32ToUint16(0x12345678u, palabras, DataConversion::Order::CDAB);
uint32_t valor = DataConversion::mergeUint16ToUint32(palabras, DataConversion::Order::CDAB);
```

El orden (`ABCD`, `CDAB`, `BADC` o `DCBA`) vale `ABCD` si se omite. La versión sin ese argumento usa `Order::ABCD`, así que el código existente sigue funcionando igual:

```cpp
uint16_t alta, baja;
DataConversion::splitUint32ToUint16(0x12345678u, alta, baja, DataConversion::Order::CDAB);
// alta = 0x5678, baja = 0x1234
```

## Ejemplos

En `examples/` hay un ejemplo por carpeta, como pide el IDE de Arduino:

- `NewBitManipulation` — corre en cualquier placa, incluido Arduino Uno: solo usa `Serial`.
- `BitStatesInRegister` — 16 estados (alarmas, válvulas, límites) dentro de un registro de retención, empaquetados y desarmados con `mergeBoolsToUint16()`/`splitUint16ToBools()` y editados bit a bit. **Corre en cualquier placa**, incluido Arduino Uno.
- `ReadModifyWrite` — maestro Modbus TCP que lee un registro de un equipo remoto, cambia uno de sus 16 estados y escribe la palabra completa de vuelta (FC 03 + FC 06). Necesita ESP8266/ESP32 y un esclavo en la red.
- `ArrayOverloads` — las tres formas de la misma conversión (por referencias, con `Order` y con un array `uint16_t words[]`), más una ida y vuelta de 64 bits por cuatro registros. Corre en cualquier placa, incluido Arduino Uno.
- `BitTo16bitRegister` — lectura y escritura de bits en un registro Modbus.
- `ExampleAll` — demostración completa de todas las conversiones y de los bits.
- `SplitMerge*` — un ejemplo por cada tipo de dato.

Los otros once ejemplos usan `ModbusIP_ESP8266.h` de la librería [modbus-esp8266](https://github.com/emelianov/modbus-esp8266) y WiFi, así que **necesitan ESP8266 o ESP32**; no funcionan en AVR.

## Compilar y probar

La librería no tiene `setup()`/`loop()` propios, por eso el comando es `pio test` (no `pio run`, que antes fallaba al enlazar):

```bash
pio test -e native                      # 42 tests en la PC (41 en placa), con UBSan y ASan
pio test -e esp32                       # los mismos tests en una placa ESP32
pio test -e uno                         # los mismos tests en un Arduino Uno
pio test -e uno --without-uploading     # solo compila, sin placa
pio test -e uno-sim --without-uploading # ejecuta la suite en AVR con simavr (apt install simavr)
./scripts/build_examples.sh             # compila los 14 ejemplos
./scripts/build_examples.sh ExampleAll  # compila uno solo
```

Los tests cubren la ida y vuelta de todos los tipos, los cuatro órdenes de registro en todos los tipos, la compatibilidad con Rapid Scada, las cadenas ASCII (incluida una de más de 65535 caracteres), NaN e infinitos, el empaquetado de 16 estados de 1 bit en un registro, los casos límite de bits (bit 15, posiciones fuera de rango) y el diseño de `double` en AVR.

## Bibliografía

- [Modbus Organization — especificaciones del protocolo](https://www.modbus.org/specifications "Modbus Application Protocol V1.1b3"): define el registro de retención como palabra de 16 bits big-endian (§4.2) y los límites de las funciones 03 y 16.
- [National Instruments — The Modbus Protocol In-Depth](https://www.ni.com/en-us/innovations/white-papers/14/the-modbus-protocol-in-depth.html "¿Qué es el protocolo Modbus y cómo funciona?"): tipos de registro y convenciones de orden de palabras.
- [Industruino — Split 32-bit values into 16-bit registers](https://industruino.com/blog/our-news-1/post/modbus-tips-for-industruino-26 "Modbus tips"): ejemplos de los layouts `ABCD`/`CDAB`/`BADC`/`DCBA`.
- [Luis Llamas — Tamaños de variables en ESP32, Arduino, Raspberry Pi, Windows y Linux](https://www.luisllamas.es/tamanos-de-variables-en-esp32-arduino-raspberry-pi-windows-y-linux/ "Tamaños de variables"): origen de la tabla de tamaños.
- [Rapid Scada v6 — `ModbusUtils.ApplyByteOrder`](https://github.com/RapidScada/scada-v6/blob/master/ScadaComm/OpenDrivers/DrvModbus.Common/Protocol/ModbusUtils.cs "ApplyByteOrder"): la permutación de bytes que se aplica a los registros.
- [Rapid Scada v6 — `ElemGroup.GetElemVal`](https://github.com/RapidScada/scada-v6/blob/master/ScadaComm/OpenDrivers/DrvModbus.Common/Protocol/ElemGroup.cs "GetElemVal"): cómo se convierte el buffer permutado con `BitConverter`.
- [Documentación de Rapid Scada](https://rapidscada.org/documentation/ "Rapid Scada docs"): referencia general de configuración.

> Nota: el PDF oficial de la especificación se descarga desde modbus.org aceptando su licencia, por eso no se enlaza directamente.

## Historial de cambios

Ver [CHANGELOG.es.md](CHANGELOG.es.md) ([English version](CHANGELOG.md)).

## Colaboradores

- **Fernando Montes de Oca** — autor y mantenedor.
- **DeepSeek Harness** (DeepSeek V4.1 Flash, razonamiento High) — colaborador de IA: revisión de código, las correcciones de memoria y comportamiento indefinido de la 1.1.0, el orden de registros configurable, la batería de tests con Unity y la documentación de la 1.2.0.

## Versionado

La librería sigue [SemVer](https://semver.org/lang/es/):

- **parche**: correcciones que no cambian la API pública;
- **menor**: funciones nuevas, enums nuevos, o un cambio de tipo de retorno
  (pasar de `uint16_t` a `size_t` es compatible en el código, pero sigue siendo
  un cambio de API);
- **mayor**: funciones eliminadas o renombradas.

Excepción conocida: la `v1.5.2` cambió el tipo de retorno de
`splitStringToUint16()` de `uint16_t` a `size_t` dentro de una versión de
parche. Se documentó como corrección porque arreglaba un desborde; de ahora en
adelante, un cambio así va en una versión menor.

## Contribuir

Las contribuciones son bienvenidas: abrí un issue o mandá un pull request. Si agregás un tipo de dato o un orden nuevo, agregá su test en `test/test_dataconversion/` y actualizá la tabla de auditoría.

## Licencia

MIT. Ver [LICENSE](LICENSE).
