# Compatibilidad con Rapid Scada

## Cómo lee un registro Rapid Scada

El driver Modbus de Rapid Scada (v6) hace tres cosas, en este orden:

1. Junta los bytes del elemento tal como llegan del cable. Cada registro de 16
   bits aporta dos bytes, el más significativo primero (eso lo manda Modbus).
2. Aplica una **permutación de bytes** configurable llamada `ByteOrder`, por
   ejemplo `3210`.
3. Convierte el buffer resultante con `BitConverter`, que en el servidor es
   **little-endian**.

Fuente: [`ModbusUtils.ApplyByteOrder`](https://github.com/RapidScada/scada-v6/blob/master/ScadaComm/OpenDrivers/DrvModbus.Common/Protocol/ModbusUtils.cs)
y [`ElemGroup.GetElemVal`](https://github.com/RapidScada/scada-v6/blob/master/ScadaComm/OpenDrivers/DrvModbus.Common/Protocol/ElemGroup.cs).

Por el paso 3, un equipo que sigue la convención estándar tiene que
configurarse con un orden de bytes que los invierta.

## La tabla

| Tamaño | Layout de la librería | `byteOrder` en Rapid Scada |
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

**No te olvides de la fila de 16 bits.** Un registro simple también necesita
`10` en Rapid Scada, porque `BitConverter` es little-endian. Es una
configuración del servidor, no un cambio en el equipo.

## De dónde sale la tabla

No es folclore. El mapeo se derivó del propio código de Rapid Scada y se
verificó reproduciendo su algoritmo:

```
bytes del cable  --[ permutación ]-->  buffer  --[ little-endian ]-->  valor
```

`test_rapidscada_compatibility_32bit` y `_64bit` de la batería de tests
implementan ese algoritmo y comprueban que cada combinación documentada
devuelve el valor original. Si alguien edita la tabla sin mirar el código, los
tests fallan.

## Dónde se configura

En Rapid Scada el orden de bytes se configura por plantilla de dispositivo y se
puede sobrescribir por elemento o comando (`DefByteOrder2/4/8` en las opciones
de la plantilla, `byteOrder` en cada elemento). Poné el valor de la tabla y
escribí un valor conocido (`0x12345678` es una buena elección) para confirmarlo
antes de confiar en el escalado.

## Relacionado

- [Orden de registros](orden-de-registros.md) — qué significan
  `ABCD`/`CDAB`/`BADC`/`DCBA`.
- [El protocolo Modbus](protocolo.md) — qué define y qué no la especificación.
