# Documentación de DataConversion

Guías extendidas. El punto de entrada del proyecto sigue siendo el
[README](../README.md) (inglés) y el [README en español](../README_es.md); acá
van los temas que no entran cómodos ahí.

## English

| Documento | Contenido |
| --- | --- |
| [The Modbus protocol](en/modbus/protocol.md) | What the specification fixes and what it leaves to the manufacturer |
| [Data types](en/modbus/data-types.md) | 1, 8, 16, 32 and 64 bit values and strings, with ranges and functions |
| [Register order](en/modbus/register-order.md) | ABCD / CDAB / BADC / DCBA and read-modify-write |
| [Rapid Scada](en/modbus/rapidscada.md) | The `byteOrder` setting and how to verify it |

## Español

| Documento | Contenido |
| --- | --- |
| [El protocolo Modbus](es/modbus/protocolo.md) | Qué fija la especificación y qué queda a criterio del fabricante |
| [Tipos de datos](es/modbus/tipos-de-datos.md) | Valores de 1, 8, 16, 32 y 64 bits y cadenas, con rangos y funciones |
| [Orden de registros](es/modbus/orden-de-registros.md) | ABCD / CDAB / BADC / DCBA y leer-modificar-escribir |
| [Rapid Scada](es/modbus/rapidscada.md) | La configuración `byteOrder` y cómo verificarla |

## Adjuntos

PDFs, manuales de equipos, planillas y otra documentación técnica:
[`adjuntos/`](adjuntos/README.md). Ahí están las convenciones de nombre, tamaño
y licencia.

Las especificaciones oficiales de Modbus ya están cargadas en
[`adjuntos/modbus/`](adjuntos/modbus/README.md), con un
[análisis de su contenido](adjuntos/modbus/analisis.md) y la EULA que exige su
licencia.

## Cómo agregar una página

1. Creá el archivo en `en/modbus/` y su par en `es/modbus/` (el repo se mantiene
   bilingüe).
2. Agregá la fila en la tabla de este índice.
3. Enlazá desde el README solo si es un tema que un usuario nuevo necesita
   antes de usar la librería.
