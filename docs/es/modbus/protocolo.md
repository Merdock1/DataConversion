# El protocolo Modbus, en lo que respecta a esta librería

Todo lo de esta página se contrastó con la *MODBUS Application Protocol
Specification V1.1b3*. El documento se descarga desde
[modbus.org/specifications](https://www.modbus.org/specifications) aceptando su
licencia.

## Lo que la especificación fija

| Tema | Qué dice la especificación | Consecuencia para la librería |
| --- | --- | --- |
| Tamaño del registro | El registro de retención es de 16 bits (`0x0000`–`0xFFFF`) y se direcciona desde 0 | Todo valor es una secuencia de palabras `uint16_t` |
| Orden de bytes | §4.2 *Data Encoding*: "MODBUS uses a ‘big-Endian’ representation for address and data items… the most significant byte is sent first" | Con `ABCD` (por defecto) y `CDAB` la librería deja intactos los bytes dentro de un registro: eso es del transporte. `BADC` y `DCBA` los invierten a propósito, para equipos fuera de norma |
| Trama | ADU = unit id + PDU (+ CRC en serie, + MBAP en TCP) | La librería solo produce y consume el **campo de datos** del PDU |
| FC 03 | Leer registros de retención, hasta **125** por pedido | Cuántos valores entran en un pedido queda acotado por esto |
| FC 06 | Escribir un registro | Para un valor de 16 bits |
| FC 16 | Escribir varios registros, hasta **123** | Para valores de 32/64 bits o arrays |
| Bobinas | FC 01/05/15: **una bobina por bit, 8 por byte**, el LSB del primer byte es la primera bobina | No es lo que codifica esta librería; ver abajo |

## Lo que la especificación NO define

- **Tipos de más de un registro.** Modbus no tiene un tipo de 32 ni de 64 bits.
  El equipo que necesita uno decide el orden de sus registros. Por eso existe
  `DataConversion::Order` y por eso tiene que coincidir con el otro lado.
- **DATETIME y BCD.** Son de cada fabricante. La librería no los implementa.
- **ASCII.** Tampoco es un tipo de registro. Dos caracteres por registro, el
  primero en el byte alto, es la convención difundida, y es lo que implementan
  las funciones de cadena.
- **Escalado.** Si un registro guarda `25` o `25,0` (por diez, por cien) es
  decisión del equipo. La librería no adivina.

## Las bobinas no son registros de retención

Es la confusión más común:

| | Bobinas (FC 01/05/15) | Bit dentro de un registro de retención |
| --- | --- | --- |
| Empaquetado | 8 bobinas por byte, un bit cada una | 16 estados por registro |
| Acceso | Direccionado a bit | Se lee y escribe el registro completo, y se edita en memoria |
| Soporte de la librería | No | `setBit`, `readBit`, `mergeBoolsToUint16`, … |

Un equipo que "guarda 16 estados en un registro" usa la columna derecha. Un
equipo que expone bobinas usa la izquierda, y ahí hay que usar las funciones de
bobina de la pila Modbus que estés usando.

## Dónde está la librería

```
[ tus datos ]  ->  DataConversion  ->  palabras uint16_t  ->  pila Modbus  ->  bytes en el cable
[ tus datos ]  <-  DataConversion  <-  palabras uint16_t  <-  pila Modbus  <-  bytes en el cable
```

La librería no toca sockets, puertos serie, timeouts ni excepciones. Si una
trama falla, lo dice la pila Modbus; la conversión es una función pura.

## Bibliografía

Los documentos están en el repositorio, ver
[el índice de especificaciones adjuntas](../../adjuntos/modbus/README.es.md):

- [MODBUS Application Protocol Specification V1.1b3 (copia local)](../../adjuntos/modbus/modbusprotocolspecification.pdf) — §4.2 *Data Encoding* y los límites de FC 03/06/16.
- [MODBUS over Serial Line V1.02 (copia local)](../../adjuntos/modbus/modbusoverserial.pdf) — tramado RTU y ASCII.
- [MODBUS Messaging on TCP/IP Implementation Guide V1.0b (copia local)](../../adjuntos/modbus/messagingimplementationguide.pdf) — cabecera MBAP y puerto 502.
- [Modbus Organization — especificaciones](https://www.modbus.org/specifications)
- [NI — The Modbus Protocol In-Depth](https://www.ni.com/en-us/innovations/white-papers/14/the-modbus-protocol-in-depth.html)
- [Industruino — Split 32-bit values into 16-bit registers](https://industruino.com/blog/our-news-1/post/modbus-tips-for-industruino-26)
