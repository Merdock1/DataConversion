# The Modbus protocol, as far as this library is concerned

Everything on this page was checked against the *MODBUS Application Protocol
Specification V1.1b3*. The document is downloadable from
[modbus.org/specifications](https://www.modbus.org/specifications) after
accepting its licence.

## What the specification fixes

| Topic | What the spec says | Consequence for the library |
| --- | --- | --- |
| Register size | A holding register is 16 bits, `0x0000`–`0xFFFF`, addressed from 0 | Every value is a sequence of `uint16_t` words |
| Byte order | §4.2 *Data Encoding*: "MODBUS uses a ‘big-Endian’ representation for address and data items… the most significant byte is sent first" | With `ABCD` (default) and `CDAB` the library leaves the bytes inside a register untouched: that is the transport's job. `BADC` and `DCBA` reverse them on purpose, for devices that deviate from the standard |
| Frame | ADU = unit id + PDU (+ CRC on serial, + MBAP on TCP) | The library only produces and consumes the **data field** of the PDU |
| FC 03 | Read Holding Registers, up to **125** registers per request | How many values fit in one request is bounded by this |
| FC 06 | Write Single Register, one register | Used for one 16-bit value |
| FC 16 | Write Multiple Registers, up to **123** registers | Used for 32/64-bit values or an array |
| Coils | FC 01/05/15: **one coil per bit, 8 per byte**, LSB of the first byte is the first coil | Not what this library encodes; see below |

## What the specification does NOT define

*   **Multi-register types.** Modbus has no 32-bit or 64-bit type. A device
    that needs one decides the order of its registers. That is why
    `DataConversion::Order` exists and why it has to match the peer.
*   **DATETIME and BCD.** Vendor-specific. The library does not implement them.
*   **ASCII.** Not a register type either. Two characters per register with the
    first in the high byte is the widespread convention, and that is what the
    string functions implement.
*   **Scaling.** Whether a register holds `25` or `25.0` (times ten, times a
    hundred) is a device decision. The library does not guess.

## Coils are not holding registers

This is the most common confusion:

| | Coils (FC 01/05/15) | Bit inside a holding register |
| --- | --- | --- |
| Packing | 8 coils per byte, one bit each | 16 states per register |
| Access | Bit addressed | Whole register read/written, then edit in memory |
| Library support | Not this library | `setBit`, `readBit`, `mergeBoolsToUint16`, … |

A device that "keeps 16 states in a register" is using the right column. A
device that exposes coils uses the left one, and you should use the coil
functions of your Modbus stack.

## Where the library sits

```
[ your data ]  ->  DataConversion  ->  uint16_t words  ->  Modbus stack  ->  bytes on the wire
[ your data ]  <-  DataConversion  <-  uint16_t words  <-  Modbus stack  <-  bytes on the wire
```

The library never touches sockets, serial ports, timeouts or exceptions. If a
frame fails, the Modbus stack tells you; the conversion is a pure function.

## References

The documents themselves are kept in this repository, see
[the index of attached specifications](../../adjuntos/modbus/README.md):

*   [MODBUS Application Protocol Specification V1.1b3 (local copy)](../../adjuntos/modbus/modbusprotocolspecification.pdf) — §4.2 *Data Encoding* and the FC 03/06/16 limits.
*   [MODBUS over Serial Line V1.02 (local copy)](../../adjuntos/modbus/modbusoverserial.pdf) — RTU and ASCII framing.
*   [MODBUS Messaging on TCP/IP Implementation Guide V1.0b (local copy)](../../adjuntos/modbus/messagingimplementationguide.pdf) — MBAP header and port 502.
*   [Modbus Organization — specifications](https://www.modbus.org/specifications)
*   [NI — The Modbus Protocol In-Depth](https://www.ni.com/en-us/innovations/white-papers/14/the-modbus-protocol-in-depth.html)
*   [Industruino — Split 32-bit values into 16-bit registers](https://industruino.com/blog/our-news-1/post/modbus-tips-for-industruino-26)
