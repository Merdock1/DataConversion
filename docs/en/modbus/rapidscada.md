# Rapid Scada compatibility

## How Rapid Scada reads a register

The Modbus driver of Rapid Scada (v6) does three things, in this order:

1. Collects the raw bytes of the element as they arrive from the wire. Each
   16-bit register contributes two bytes, most significant first (this is what
   Modbus mandates).
2. Applies a configurable **byte permutation** called `ByteOrder`, for example
   `3210`.
3. Converts the resulting buffer with `BitConverter`, which is **little-endian**
   on the server.

Source: [`ModbusUtils.ApplyByteOrder`](https://github.com/RapidScada/scada-v6/blob/master/ScadaComm/OpenDrivers/DrvModbus.Common/Protocol/ModbusUtils.cs)
and [`ElemGroup.GetElemVal`](https://github.com/RapidScada/scada-v6/blob/master/ScadaComm/OpenDrivers/DrvModbus.Common/Protocol/ElemGroup.cs).

Because of step 3, a device that follows the standard convention has to be
configured with a byte order that reverses the bytes.

## The table

| Value size | Library layout | Rapid Scada `byteOrder` |
| --- | --- | --- |
| 2 bytes (16-bit) | any | `10` |
| 4 bytes (32-bit) | `ABCD` | `3210` |
| 4 bytes (32-bit) | `CDAB` | `1032` |
| 4 bytes (32-bit) | `BADC` | `2301` |
| 4 bytes (32-bit) | `DCBA` | `0123` |
| 8 bytes (64-bit) | `ABCD` | `76543210` |
| 8 bytes (64-bit) | `CDAB` | `10325476` |
| 8 bytes (64-bit) | `BADC` | `67452301` |
| 8 bytes (64-bit) | `DCBA` | `01234567` |

**Do not forget the 16-bit row.** A plain register also needs `10` in Rapid
Scada, because `BitConverter` is little-endian. It is a server setting, not a
change in the device.

## How the table was obtained

It is not folklore. The mapping was derived from Rapid Scada's own code and
verified by reproducing its algorithm:

```
wire bytes  --[ permutations ]-->  buffer  --[ little-endian ]-->  value
```

`test_rapidscada_compatibility_32bit` and `_64bit` in the test suite implement
that algorithm and assert that every documented combination returns the
original value. If someone edits the table without checking the code, the tests
fail.

## Where to set it

In Rapid Scada, the byte order is configured per device template and can be
overridden per element or command (`DefByteOrder2/4/8` in the template options,
`byteOrder` on each element). Set the value from the table above and write a
known value (`0x12345678` is a good choice) to confirm it before trusting the
scaling.

## Related

* [Register order](register-order.md) — what `ABCD`/`CDAB`/`BADC`/`DCBA` mean.
* [The Modbus protocol](protocol.md) — what the specification does and does not
  define.
