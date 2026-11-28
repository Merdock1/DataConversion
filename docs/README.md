# Documentation / Documentación

Guías extendidas. El punto de entrada del proyecto sigue siendo el
[README](../README.md) (inglés) y el [README en español](../README_es.md); acá
van los temas que no entran cómodos ahí.

Extended guides. The entry point of the project is still the
[README](../README.md) (English) and the [Spanish README](../README_es.md); this
folder holds the topics that do not fit there comfortably.

## English

| Document | Content |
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

## Attachments / Adjuntos

PDFs, device manuals, spreadsheets and other technical documentation:
[`adjuntos/`](adjuntos/README.md) (English) · [`adjuntos/`](adjuntos/README.es.md)
(español). Naming, size and licence conventions are explained there.

PDFs, manuales de equipos, planillas y otra documentación técnica:
[`adjuntos/`](adjuntos/README.es.md) (español) ·
[`adjuntos/`](adjuntos/README.md) (English). Ahí están las convenciones de
nombre, tamaño y licencia.

The official Modbus specifications are already loaded in
[`adjuntos/modbus/`](adjuntos/modbus/README.md) ([español](adjuntos/modbus/README.es.md)),
with an [analysis of their content](adjuntos/modbus/analysis.md)
([español](adjuntos/modbus/analysis.es.md)) and the EULA their licence requires.

Platform references — Arduino library specification, PlatformIO `lib_deps`,
ESP-IDF components and STM32 — are in
[`adjuntos/plataformas/`](adjuntos/plataformas/README.md)
([español](adjuntos/plataformas/README.es.md)).

## How to add a page / Cómo agregar una página

1. Add the file under `en/modbus/` and its pair under `es/modbus/` — the repo is
   kept bilingual. / Agregá el archivo en `en/modbus/` y su par en `es/modbus/`:
   el repo se mantiene bilingüe.
2. Add the row to the table above. / Sumá la fila en la tabla de arriba.
3. Link it from the README only if a new user needs it before using the library.
   / Enlazalo desde el README solo si es un tema que un usuario nuevo necesita
   antes de usar la librería.

## Language convention / Convención de idioma

| File | Language |
| --- | --- |
| `README.md`, `docs/en/…`, `X.md` | English |
| `README_es.md`, `docs/es/…`, `X.es.md` | Español |
