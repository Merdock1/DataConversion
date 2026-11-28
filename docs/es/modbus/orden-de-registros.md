# Orden de registros y leer-modificar-escribir

## Las palabras son convención, los bytes son protocolo

Modbus fija los bytes dentro de un registro: 16 bits, el más significativo
primero. No fija el orden de los registros que forman un valor de 32 o 64 bits.
`DataConversion::Order` elige ese orden:

| Orden | Registros para `0x12345678` | Uso típico |
| --- | --- | --- |
| `ABCD` (defecto) | `0x1234 0x5678` | convención "big-endian" habitual |
| `CDAB` | `0x5678 0x1234` | equipos que invierten las palabras |
| `BADC` | `0x3412 0x7856` | equipos que invierten los bytes |
| `DCBA` | `0x7856 0x3412` | little-endian completo |

Para 64 bits el patrón se extiende a cuatro registros:

| Orden | Registros para `0x123456789ABCDEF0` |
| --- | --- |
| `ABCD` | `0x1234 0x5678 0x9ABC 0xDEF0` |
| `CDAB` | `0xDEF0 0x9ABC 0x5678 0x1234` |
| `BADC` | `0x3412 0x7856 0xBC9A 0xF0DE` |
| `DCBA` | `0xF0DE 0xBC9A 0x7856 0x3412` |

Un valor de 16 bits ocupa un solo registro, así que el orden no aplica. Las
cadenas tampoco usan `Order`: la convención ASCII ya define el layout.

## Cómo elegir el orden

No lo elegís vos: lo elige **el equipo del otro lado**. Leé su mapa de
registros:

- Si dice "MSW primero" o "big-endian words", usá `ABCD`.
- Si dice "LSW primero" o "word swapped", usá `CDAB`.
- Si dice "byte swapped" o "little-endian", usá `BADC` o `DCBA`.

Ante la duda, escribí un valor conocido (`0x12345678`) y mirá qué llega. Eso es
justo lo que automatiza `scripts/sim/` para la librería.

## Leer, modificar, escribir

Modbus no tiene una función que escriba un solo bit de un registro de
retención. El registro se escribe siempre como una palabra completa de 16 bits,
así que cambiar uno de sus 16 estados lleva tres pasos:

1. **Leer** el registro (FC 03).
2. **Modificar** la copia en memoria (`setBit`, `clearBit`, `toggleBit`).
3. **Escribir** el registro completo de vuelta (FC 06 o FC 16).

```cpp
uint16_t hr = leerRegistro(REG);          // 1) leer la palabra completa
hr = DataConversion::setBit(hr, 3);       // 2) cambiar un solo estado
escribirRegistro(REG, hr);                // 3) escribir la palabra completa
```

Escribir sin leer antes pierde todos los estados que cambiaron mientras tanto.

### Alternativa atómica: FC 22, Mask Write Register

Si el equipo implementa **FC 22 (0x16) Mask Write Register** (§6.16 de la
especificación), el servidor cambia solo los bits que le indicás y el maestro no
necesita leer antes:

```
resultado = (actual AND and_mask) OR (or_mask AND NOT and_mask)
```

- para **encender** el bit 3: `and_mask = 0xFFF7`, `or_mask = 0x0008`;
- para **apagarlo**: `and_mask = 0xFFF7`, `or_mask = 0x0000`.

Es atómico desde el punto de vista del maestro: una sola petición, sin ventana
de leer-modificar-escribir donde se pueda colar otra escritura. Las máscaras se
calculan con las funciones de bits:

```cpp
const uint16_t andMask = DataConversion::clearBit(0xFFFF, 3); // 0xFFF7
const uint16_t orMask  = DataConversion::setBit(0x0000, 3);   // 0x0008, o 0 para apagar
```

La librería no la envía: FC 22 pertenece a la pila Modbus, no a la conversión.
No todos los equipos la implementan, así que conviene mirar su mapa de registros.

## Un solo dueño por registro

Aun haciendo bien el leer-modificar-escribir, dos equipos que escriben el mismo
registro compiten: gana el último y descarta el cambio del otro sin avisar. La
regla práctica es:

- el **equipo** es dueño del registro y publica sus estados; el maestro solo
  lee, o
- el **maestro** es dueño del registro y escribe comandos; el equipo solo lee.

Si los dos tienen que escribir, usá un número de secuencia o un registro de
handshake, no un leer-modificar-escribir desnudo.

Ver `examples/ReadModifyWrite` para un maestro Modbus TCP que hace los tres
pasos, y `scripts/sim/` para una prueba que demuestra que los otros 15 estados
sobreviven.
