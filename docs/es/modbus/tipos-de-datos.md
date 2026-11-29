# Tipos de datos

Todo valor se expresa como una secuencia de palabras de 16 bits. La librería
cubre los tamaños que puede tener una tabla de registros Modbus, más el texto.

| Bits | Tipos | Palabras | Funciones |
| --- | --- | --- | --- |
| 1 | `bool` | parte de un registro | `mergeBoolToUint16`, `splitUint16ToBool`, `mergeBoolsToUint16`, `splitUint16ToBools`, `setBit`, `clearBit`, `readBit`, `toggleBit` |
| 8 | `uint8_t`, `int8_t` | 1 (dos bytes empaquetados) | `mergeUint8ToUint16`, `splitUint16ToUint8`, `mergeInt8ToUint16`, `splitUint16ToInt8` |
| 16 | `uint16_t`, `int16_t` | 1 | tipo nativo, más las funciones de bits |
| 32 | `uint32_t`, `int32_t`, `float` | 2 | `split`/`merge`, con y sin `Order` |
| 64 | `uint64_t`, `int64_t`, `double` | 4 (2 en AVR, donde `double` = `float`) | `split`/`merge`, con y sin `Order` |
| texto | ASCII | techo(caracteres / 2) | `splitStringToUint16`, `mergeUint16ToString` |

## Rangos

| Tipo | Mínimo | Máximo |
| --- | --- | --- |
| `uint16_t` | 0 | 65535 |
| `int16_t` | -32768 | 32767 |
| `uint32_t` | 0 | 4 294 967 295 |
| `int32_t` | -2 147 483 648 | 2 147 483 647 |
| `int64_t` | -9 223 372 036 854 775 808 | 9 223 372 036 854 775 807 |
| `float` | -3,40e+38 | +3,40e+38 |
| `double` (8 bytes) | -1,79e+308 | +1,79e+308 |

Los valores positivos normales más chicos son `1,18e-38` (`float`) y `2,23e-308`
(`double`). `float` mantiene 7 dígitos significativos y `double`, 15-16.

## Tamaños por plataforma

| Tipo | AVR (bytes) | ESP8266/ESP32/STM32 (bytes) |
| --- | --- | --- |
| `int` | 2 | 4 |
| `long` | 4 | 4 |
| `long long` | 8 | 8 |
| `float` | 4 | 4 |
| `double` | **4** | 8 |
| `long double` | 4 | 8 |

La librería usa tipos de ancho fijo a propósito: `int` mide 16 bits en AVR y 32
en ESP, así que confiar en él daría layouts de registros distintos en cada
placa.

## El caso `double` en AVR

En AVR `double` ocupa 4 bytes: lo mismo que `float`. Es una propiedad del
compilador y no se puede cambiar. Por eso:

- `splitDoubleToUint16()` deja el valor en dos de las cuatro partes: en las
  partes 3 y 4 con `Order::ABCD` (por defecto) o `BADC`, y en las partes 1 y 2
  con `CDAB` o `DCBA`, que invierten los registros. Las otras dos valen `0`.
- `mergeUint16ToDouble()` toma el valor de esas mismas dos partes e ignora el
  resto.
- Un `double` de 64 bits enviado por un PLC **no es representable** en un AVR.
- La ida y vuelta (`split` y luego `merge`) no pierde información en ninguna
  plataforma.

`DataConversion::doubleBytes()` devuelve el tamaño real en tiempo de ejecución.

## Cadenas

Dos caracteres por registro, el primero en el byte alto:

```
"SPRY"  ->  0x5350  0x5259
```

`splitStringToUint16()` rellena con ceros el último registro cuando el texto
tiene una cantidad impar de caracteres, y `mergeUint16ToString()` corta en el
primer byte nulo, que es ese relleno.
