# Register order and read-modify-write

## Words are the convention, bytes are the protocol

Modbus fixes the bytes inside a register: 16 bits, most significant byte first.
It does not fix the order of the registers that hold a 32 or 64 bit value.
`DataConversion::Order` selects that order:

| Order | Registers sent for `0x12345678` | Typical use |
| --- | --- | --- |
| `ABCD` (default) | `0x1234 0x5678` | standard "big-endian" convention |
| `CDAB` | `0x5678 0x1234` | devices that reverse the words |
| `BADC` | `0x3412 0x7856` | devices that reverse the bytes |
| `DCBA` | `0x7856 0x3412` | full little-endian |

For a 64-bit value the pattern extends to four registers:

| Order | Registers for `0x123456789ABCDEF0` |
| --- | --- |
| `ABCD` | `0x1234 0x5678 0x9ABC 0xDEF0` |
| `CDAB` | `0xDEF0 0x9ABC 0x5678 0x1234` |
| `BADC` | `0x3412 0x7856 0xBC9A 0xF0DE` |
| `DCBA` | `0xF0DE 0xBC9A 0x7856 0x3412` |

A 16-bit value occupies a single register, so the order does not apply. Strings
do not use `Order` either: the ASCII convention already defines the layout.

## Choosing the order

You do not choose it: the **peer device** does. Read its register map:

* If the map says "MSW first" or "big-endian words", use `ABCD`.
* If it says "LSW first" or "word swapped", use `CDAB`.
* If it says "byte swapped" or "little-endian", use `BADC` or `DCBA`.

When in doubt, write a known value (`0x12345678`) from the device and look at
what arrives. That is exactly what `scripts/sim/` automates for the library.

## Read-modify-write

Modbus has no function that writes a single bit of a holding register. The
register is always written as a whole 16-bit word, so changing one of its 16
states takes three steps:

1. **Read** the register (FC 03).
2. **Modify** the copy in memory (`setBit`, `clearBit`, `toggleBit`).
3. **Write** the whole register back (FC 06 or FC 16).

```cpp
uint16_t hr = readHoldingRegister(REG);   // 1) read the whole word
hr = DataConversion::setBit(hr, 3);       // 2) change only one state
writeHoldingRegister(REG, hr);            // 3) write the whole word back
```

Writing without reading first loses every state that changed in between.

### Atomic alternative: FC 22, Mask Write Register

If the device implements **FC 22 (0x16) Mask Write Register** (§6.16 of the
specification), the server changes only the bits you name and the master does
not need to read first:

```
result = (current AND and_mask) OR (or_mask AND NOT and_mask)
```

* to **set** bit 3: `and_mask = 0xFFF7`, `or_mask = 0x0008`;
* to **clear** bit 3: `and_mask = 0xFFF7`, `or_mask = 0x0000`.

That is atomic from the master's point of view: one request, no
read-modify-write window in which another write can slip in. The masks can be
computed with the bit helpers:

```cpp
const uint16_t andMask = DataConversion::clearBit(0xFFFF, 3); // 0xFFF7
const uint16_t orMask  = DataConversion::setBit(0x0000, 3);   // 0x0008, or 0 to clear
```

The library does not send it: FC 22 belongs to the Modbus stack, not to the
conversion. Not every device implements it, so check its register map first.

## One owner per register

Even doing read-modify-write correctly, two devices writing the same register
race each other: the last write wins and silently discards the other change.
The practical rule is:

* the **device** owns the register and publishes its states; the master only
  reads, or
* the **master** owns the register and writes commands; the device only reads.

If both must write, use a sequence number or a handshake register, not a bare
read-modify-write.

See `examples/ReadModifyWrite` for a Modbus TCP master that performs the three
steps, and `scripts/sim/` for a test that proves the other 15 states survive.
