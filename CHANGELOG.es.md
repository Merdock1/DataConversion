# Historial de cambios

El formato sigue [Keep a Changelog](https://keepachangelog.com/es-ES/1.1.0/) y el
versionado sigue [SemVer](https://semver.org/lang/es/).

Las versiones 1.1.0 y 1.2.0 se desarrollaron con la colaboración de
**DeepSeek Harness** (DeepSeek V4.1 Flash, razonamiento High).

## [1.7.2] - 2026-11-29

Revisión de v1.7.1: quedan cerrados los siete hallazgos A1–A7 de la auditoría
externa.

### Corregido

- `scripts/sim/rmw_master.cpp` validaba las respuestas a medias: `transact()`
  leía `response[1]` para formatear una excepción Modbus sin comprobar que
  hubieran llegado dos bytes, `readHolding()` miraba el código de función antes
  que el largo, y FC 06 / FC 16 solo comprobaban el código de función, no la
  dirección ni el valor o la cantidad devueltos. Ahora una respuesta truncada o
  que no coincide se rechaza, en lugar de leerse fuera de lo recibido o darse
  por buena.
- El binario de tests nativo devuelve la cantidad de fallos como código de
  salida: `runAllTests()` retorna `UNITY_END()` y `main()` lo devuelve. Antes,
  una aserción fallida terminaba con estado 0 y ocultaba el fallo a cualquier
  cosa que ejecutara `./.pio/build/native/program`.
- `scripts/sim/run_sim.sh` y `scripts/build_examples.sh` crean sus logs con
  `mktemp` y los borran en el trap de `EXIT`. Dos ejecuciones a la vez ya no
  comparten `/tmp/dataconv_*.log`, y los archivos no quedan tirados.

### Cambiado

- CI: el job de Windows ya no se limita a compilar la librería. Trae Unity en la
  versión que resuelve PlatformIO (v2.6.1), compila la suite completa con MSVC y
  `/W4` y la ejecuta; el job falla en la primera aserción que no pase. `/WX`
  sigue apagado, así los avisos de MSVC se ven antes de convertirlos en errores.
- CI: el paso de STM32 (Cortex-M4) usa ahora la misma exigencia que el paso de
  host: `-Wconversion -Wsign-conversion -Wshadow -Werror`.

### Documentado

- `splitDoubleToUint16()` ya no dice que llena "solo las partes 3 y 4": con
  `CDAB` o `DCBA`, que invierten los registros, el valor cae en las partes 1
  y 2. Corregido en los dos README y en `docs/en|es/modbus/data-types`.
- El orden de los bytes dentro de un registro solo queda intacto con `ABCD` y
  `CDAB`; `BADC` y `DCBA` sí invierten esos bytes, a pedido, para equipos que se
  apartan del estándar.
- La tabla de rangos numéricos ya no muestra el menor valor normal positivo como
  mínimo de `float` y `double`: muestra `-3.40e+38` y `-1.79e+308`, y las
  magnitudes normales más chicas (`1.18e-38` y `2.23e-308`) pasan a una nota
  debajo de la tabla.
- La fila de 64 bits de la tabla de tipos aclara por qué en AVR son dos
  palabras: ahí `double` ocupa 4 bytes, igual que `float`.

## [1.7.1] - 2026-11-28

### Agregado

- `CMakeLists.txt` ahora permite configurar el repositorio directamente
  (`cmake -S . -B build`): `cmake_minimum_required()` y `project()` están
  dentro de la rama que no es ESP-IDF, así que el componente queda intacto.
  Además exporta el alias `DataConversion::DataConversion`.
- Ejemplo nuevo `ArrayOverloads`: las tres formas de la misma conversión (por
  referencias, con `Order` y con un array) y una ida y vuelta de 64 bits. Corre
  en cualquier placa, incluido Arduino Uno.

### Corregido

- `README.md` decía "17 unit tests" en el ejemplo de comandos; la suite tiene 42.
- `scripts/sim/rmw_master.cpp`: las cinco llamadas a `readHolding()` se
  comprueban igual que las de escritura, así un fallo de comunicación se
  informa como tal y no como un valor incorrecto.
- Dos avisos de conversión de signo en `src/DataConversion.cpp`
  (`splitUint16ToBools` y `readBit`), que aparecieron al activar `-Wconversion`.
- `uno-sim`: `stdbuf -oL` delante de `simavr`. Un simavr que guarde la salida en
  un búfer deja a PlatformIO esperando para siempre, porque el firmware de test
  no vuelve nunca de `loop()`.
- `test_double_special_values` ya no informa un aprobado vacío en AVR: el cuerpo
  se compila solo con `DBL_MANT_DIG == 53` y el caso de AVR se informa como
  omitido.
- `test_array_null_pointers` cubre las seis funciones `split`, no dos.

### Cambiado

- CI: la librería se compila con `-Werror -Wconversion -Wsign-conversion` en
  C++11 y C++17; el job `avr-sim` tiene caché y `timeout-minutes`; hay un job de
  Windows que compila con MSVC y `/W4`; cada job usa su propia clave de caché.
- Los comentarios Doxygen de `src/DataConversion.h`, los de
  `src/DataConversion.cpp` y los de `CMakeLists.txt` quedaron en inglés. La
  documentación en español sigue en `README_es.md` y `docs/es/`.
- **Cambio de comportamiento en plataformas no soportadas:** la librería ahora
  comprueba en compilación que `float` y `double` son IEEE 754 (`<float.h>`).
  Una plataforma con otra representación compilaba antes y ahora falla con un
  mensaje claro en lugar de generar registros incorrectos en ejecución.

### Documentado

- `README.md` y `README_es.md` alineados con el código: `Order`, las sobrecargas
  con array, el retorno `size_t` de `splitStringToUint16`, las placas que
  necesita cada ejemplo y la cantidad de ejemplos.
- La nota de ASCII ya no se contradice: la especificación de Modbus no define
  cómo se empaqueta texto en registros, la librería pone el primer carácter en
  el byte alto (`"AB"` queda `0x4142`) y algunos equipos hacen lo contrario.
- La tabla de tipos aclara que los de más de 16 bits (UINT32, INT64,
  DATETIME…) son convención de fabricante, no parte del estándar.

### Tests

- Casos nuevos de NaN e infinitos para `double` (42 en total, 41 en placa).

## [1.7.0] - 2026-11-28

### Agregado

- **Sobrecargas con array** para todas las conversiones de 32 y 64 bits:
  reciben o dejan `uint16_t words[]`, que es la forma en que las pilas Modbus
  entregan los datos, con `Order` en `ABCD` por defecto. Un puntero nulo se
  ignora (las de unión devuelven 0), así que un buffer faltante no puede tumbar
  el equipo.
- 3 tests nuevos (41 en total, 40 en placa).

## [1.6.1] - 2026-11-28

### Agregado

- `[env:uno-sim]`: ejecuta la suite sobre un AVR simulado con simavr
  (`pio test -e uno-sim --without-uploading`). La CI instala `simavr` y lo
  corre en cada push.

### Tests

- Cierra la brecha del informe unificado: la rama AVR de
  `test_double_avr_layout`, que comprueba que en AVR los datos van en las
  partes 3 y 4, ahora se ejecuta. Pasan 37 casos en AVR, igual que en la PC.

## [1.6.0] - 2026-11-28

### Agregado

- `CMakeLists.txt` ahora también define un target de CMake común cuando no lo
  construye ESP-IDF (`if(ESP_PLATFORM)` / `else()` con `add_library`), así que
  la librería se puede usar con `add_subdirectory()` en cualquier proyecto
  CMake.
- `DataConversion() = delete`, para que la clase no se pueda instanciar.

### Corregido

- Un archivo de bytecode de Python (`scripts/sim/__pycache__/*.pyc`) había
  quedado versionado. Se saca del árbol y `__pycache__/` y `*.pyc` pasan a
  ignorarse.
- `scripts/sim/rmw_master.cpp`: límites de Modbus (PDU de 253 bytes, 125
  registros en FC 03, 123 en FC 16), validación del transaction id y del
  protocol id de la respuesta, cierre del socket si falla la conexión, y la
  aserción de los 16 estados ahora compara el arreglo desarmado en lugar de
  comparar un valor consigo mismo.
- `scripts/sim/modbus_slave.py`: longitudes de PDU exactas, largo del MBAP
  acotado a 254 y timeout de socket, para que un cliente mudo no bloquee al
  esclavo.
- CI: PlatformIO fijado en `6.2.0` y los dos jobs comparten la misma clave de
  caché.

### Cambiado

- Se quitó el guard `#if __cplusplus >= 201103L` de los `static_assert`: el
  header ya exige C++11.

### Tests

- 7 casos nuevos (38 en total, 37 en placa): NaN e infinitos, orden de registros
  para `int32`, `int64`, `float` y `double`, el límite de 16 estados, una
  regresión para cadenas de más de 65535 caracteres y un `size_t` que se
  estrechaba.

## [1.5.2] - 2026-11-28

### Corregido

- `splitStringToUint16()` usaba un contador `uint16_t`, que daba la vuelta
  pasados los 65535 caracteres y devolvía una cuenta errónea. El contador y el
  tipo de retorno ahora son `size_t`.
- `modbus_slave.py`: una petición FC 16 cuyo payload era más corto que
  `byte_count` lanzaba `struct.error`; ahora responde excepción 03.
- `doubleToBits()`/`bitsToDouble()`: un compilador que no define
  `__SIZEOF_DOUBLE__` (MSVC) chocaba con un `static_assert`. Ahora hay un
  fallback seguro que decide con `sizeof(double)`, con copias del tamaño
  correcto en las dos ramas.
- CI: el paso de ejemplos decía "11 ejemplos"; hay 13.

### Cambiado

- La CI declara `permissions: contents: read`.
- `scripts/build_examples.sh` fija modbus-esp8266 en el tag `4.1.0` en lugar de
  seguir la rama por defecto.

### Seguridad

- La auditoría encontró credenciales WiFi reales en el historial de 2023
  (commits `545f477`, `8636683`, `23fd7e3`, `7ba6354`, en `include/*.cpp` y el
  README de esa época). El árbol de trabajo solo tenía placeholders.
- El 28/11/2026 se reescribió el historial con `git filter-repo` y se publicó
  con force-push: esas cadenas ya no están en ningún commit alcanzable desde
  `main` ni desde los tags, y las credenciales involucradas están en desuso.
  **Todos los SHA cambiaron** en ese momento, así que los hashes que aparecen
  en notas anteriores ya no resuelven.
- Lo que queda en GitHub es `refs/pull/1/head`, que todavía apunta a la punta
  de la rama vieja. Un `git clone` normal no lo trae; borrar el PR #1 o pedirle
  a GitHub Support una purga lo eliminaría.

## [1.5.1] - 2026-11-28

### Corregido

- Documentación de `splitDoubleToUint16()`: en AVR solo dos de las cuatro
  partes llevan datos, pero cuáles depende del orden — partes 3 y 4 con
  `ABCD`/`BADC`, partes 1 y 2 con `CDAB`/`DCBA`.
- `doubleToBits()`/`bitsToDouble()`: la elección entre 32 y 64 bits se resuelve
  en tiempo de compilación con `__SIZEOF_DOUBLE__`. La rama descartada copiaba
  `sizeof(double)` bytes en un `uint32_t`, lo que desbordaría si llegara a
  ejecutarse.
- Ejemplo `ReadModifyWrite`: comprueba el valor que devuelven `readHreg()` y
  `writeHreg()` (0 significa que la petición fue rechazada) y tiene su propio
  tiempo límite, así que ya no puede quedarse esperando para siempre.
- `modbus_slave.py`: una cantidad fuera de rango responde excepción 03 (valor
  inválido) en lugar de 02, y una trama corta ya no lanza una excepción de
  Python.
- `test/README` decía 24 tests; hay 31.
- `keywords.txt`: se agregaron `Order` (`KEYWORD1`) y
  `ABCD`/`CDAB`/`BADC`/`DCBA` (`LITERAL1`) para que el IDE de Arduino los
  resalte.

### Documentado

- FC 22 *Mask Write Register* como alternativa atómica a leer-modificar-
  escribir, con las máscaras para encender y apagar un bit, en los dos idiomas.

## [1.5.0] - 2026-11-28

### Agregado

- Soporte de ESP-IDF: un `CMakeLists.txt` en la raíz registra la librería como
  componente nativo. Como ya no usa ninguna API de Arduino, no necesita
  `REQUIRES arduino-esp32`, así que se puede copiar en `components/` de un
  proyecto ESP-IDF sin más.
- Especificaciones oficiales de Modbus en `docs/adjuntos/modbus/`, con la EULA
  que exige su licencia.
- Referencias de plataformas en `docs/adjuntos/plataformas/`: especificación de
  librerías de Arduino (y la convención `extras/`), fijado de versiones en
  `lib_deps` de PlatformIO, componentes de ESP-IDF y STM32.
- Todo el conjunto de documentación es bilingüe: `X.md` en inglés y `X.es.md`
  en español.

### Documentado

- Auditoría contra los PDFs oficiales, que corrigió tres afirmaciones nuestras:
  la codificación de datos es la **§4.2** (no §4.3), la cita es `‘big-Endian’`
  y dos documentos tienen fechas de metadatos desactualizadas.

### Cambiado

- La API no cambió: es compatible hacia atrás con 1.4.x.

## [1.4.2] - 2026-11-28

### Agregado

- `scripts/sim/`: prueba de integración con un esclavo Modbus TCP en Python
  (`modbus_slave.py`, sin dependencias) y un maestro en C++ con g++
  (`rmw_master.cpp`) que usa la librería y verifica las tramas reales.
- `run_sim.sh` y un job de CI que ejecuta la simulación en cada push.

### Documentado

- Sección de prueba de integración en ambos README: qué verifica y cómo
  correrla.

## [1.4.1] - 2026-11-28

### Agregado

- Ejemplo `ReadModifyWrite`: maestro Modbus TCP que lee un registro de un
  equipo remoto, cambia uno de sus 16 estados y escribe la palabra completa de
  vuelta (FC 03 + FC 06), con una máquina de estados que no encima pedidos.

### Documentado

- Recomendación **leer, modificar, escribir**: Modbus no permite escribir un
  bit suelto de un registro de retención, así que cambiar un estado exige
  leer el registro completo, modificarlo en memoria y escribirlo de vuelta.
  Se explica por qué escribir sin leer pierde cambios y por qué cada registro
  debe tener un solo dueño.

## [1.4.0] - 2026-11-28

### Agregado

- `mergeBoolsToUint16()` y `splitUint16ToBools()`: empaquetan y extraen hasta
  16 estados de 1 bit en un mismo registro de retención (bit 0 = primer
  estado). Es el patrón de muchos equipos que guardan alarmas y estados en un
  HR en lugar de usar bobinas.
- Ejemplo `BitStatesInRegister`: 16 estados dentro de un HR, editados bit a
  bit y empaquetados de una vez. Corre en cualquier placa, incluido Arduino Uno.
- 4 tests nuevos (total 31).

### Documentado

- Sección "1 bit dentro de un registro de retención" en ambos README, con las
  dos formas del patrón: un estado por registro (0/1) y 16 estados
  empaquetados.

## [1.3.0] - 2026-11-28

### Agregado

- `splitStringToUint16()` y `mergeUint16ToString()`: empaquetan y recuperan
  cadenas ASCII con dos caracteres por registro, el primero en el byte alto.
  Con esto la librería cubre 1, 8, 16, 32 y 64 bits y texto: cualquier dato
  que pueda viajar en registros de retención y volver.
- Sección de auditoría contra la *MODBUS Application Protocol Specification
  V1.1b3* en el README (en inglés y en español).

### Documentado

- Diferencia entre una bobina (FC 01/05/15, empaquetada 8 por byte) y un
  booleano dentro de un registro de retención: los helpers de `bool` de la
  librería son para lo segundo.
- Límites de petición de la especificación: FC 03 hasta 125 registros, FC 16
  hasta 123.
- Qué define la especificación (orden de bytes, tamaño de registro) y qué no
  (tipos de 32/64 bits, DATETIME, BCD).
- README_es.md reescrito completo, con paridad con el README en inglés.

## [1.2.0] - 2026-11-28

### Agregado

- `DataConversion::Order` con los cuatro órdenes de registro que se usan en
  Modbus (`ABCD`, `CDAB`, `BADC`, `DCBA`) y sobrecargas para todas las
  conversiones de 32 y 64 bits. `ABCD` sigue siendo el valor por defecto, así
  que el código existente no cambia.
- `mergeBoolToUint16()` y `splitUint16ToBool()` para valores de 1 bit
  (bobinas/booleanos), completando la cobertura de 1, 8, 16, 32 y 64 bits.
- Tabla de equivalencia entre `Order` y el campo `byteOrder` del driver Modbus
  de Rapid Scada, con el algoritmo de Rapid Scada replicado en los tests.

### Documentado

- Modelo de transporte Modbus: el registro de 16 bits es big-endian por
  protocolo; la librería solo elige el orden de los registros.
- Tabla de tipos por tamaño (1, 8, 16, 32 y 64 bits) y de plataformas
  soportadas (AVR, ESP8266, ESP32, STM32 y PC).
- Bibliografía revisada: se reemplazó el enlace de Schneider Electric (devuelve
  403) por la especificación oficial de Modbus y por el código fuente de
  Rapid Scada.
- Comentarios obsoletos de los ejemplos ("estas funciones son redundantes",
  "usadas en bitRead/bitWrite").
- `test/README` describe los 24 tests reales, en lugar del texto de plantilla
  de PlatformIO. Se eliminaron `include/` y `lib/`, que solo contenían los
  README de plantilla y no se usan en una librería de Arduino.

## [1.1.0] - 2026-11-28

### Corregido

- **Crítico:** `splitDoubleToUint16()` leía 8 bytes de un `double` de 4 bytes
  en AVR (lectura fuera de límites). Ahora copia solo `sizeof(double)`.
- `mergeUint16ToInt32()` y `mergeUint16ToInt64()` desplazaban valores con signo:
  comportamiento indefinido cuando cambiaba el bit 31/63.
- `setBit()`, `clearBit()` y `toggleBit()` usaban `1 << 15` con `int` de 16 bits
  en AVR: comportamiento indefinido.
- `float` y `double` se convertían con `reinterpret_cast` y `union`, violando
  las reglas de strict aliasing; ahora usan `memcpy`.

### Cambiado

- La librería ya no depende de `Arduino.h`: se compila como C++ estándar.
- Estructura al formato de librería de Arduino 1.5 (`library.properties`,
  `keywords.txt` y `examples/` en la raíz). El `.zip` ya instala correctamente.
- `keywords.txt`: la clase es `KEYWORD1` y los métodos `KEYWORD2`.
- `platformio.ini` orientado a `pio test` (una librería no tiene `main()`, por
  eso `pio run` fallaba al enlazar).

### Agregado

- `doubleBytes()` para consultar el tamaño de `double` en tiempo de ejecución.
- 24 tests con Unity, ejecutables en el host con UBSan y ASan.
- `scripts/build_examples.sh` y CI que compila AVR, ESP8266, ESP32, STM32 y los
  11 ejemplos.
- README y README_es corregidos: ejemplo 3 (`setBit` sobre un bit ya encendido),
  placas soportadas por cada ejemplo y el caso `double` en AVR.

## [1.0.0]

- Versión inicial: conversiones de 8, 16, 32 y 64 bits y manipulación de bits.
