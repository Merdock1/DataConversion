# Analysis of the attached documents

Review of the PDFs in this folder using `pdftotext` and `pdfinfo`: reading the
cover pages and searching for the exact clauses the library relies on. The date
that counts is the one on the **cover**, not the PDF metadata: two of these
files carry a `CreationDate` from an earlier revision.

## Identification

| File | Document | Version | Cover date | Pages |
| --- | --- | --- | --- | --- |
| `modbusprotocolspecification.pdf` | MODBUS Application Protocol Specification | V1.1b3 | 2012-04-26 | 50 |
| `modbusoverserial.pdf` | MODBUS over Serial Line | V1.02 | 2006-12-20 | 44 |
| `modbusoverseriallegacy.pdf` | MODBUS over Serial Line | V1.0 | 2002-02-12 | 44 |
| `messagingimplementationguide.pdf` | MODBUS Messaging on TCP/IP | V1.0b | 2006-10-24 | 46 |
| `modbussecurityprotocol.pdf` | MODBUS/TCP Security Protocol | v36 | 2021-07-30 | 20 |
| `tcpconformancetestspecv3.0.pdf` | Conformance Test Spec for Modbus TCP | 3.0 | 2009-12-15 | 11 |
| `semi-standard.pdf` | SEMI E54-0306 Sensor/Actuator Network | E54-0306 | 2004 (reapproved) | 361 |

## What each document contains and why it matters

### Application Protocol Specification V1.1b3

The normative document of the protocol. What the library relies on:

- **§4.2 Data Encoding**: "MODBUS uses a ‘big-Endian’ representation for
  addresses and data items… the most significant byte is sent first", with the
  `Register size 16-bits`, `value 0x1234` figure.
- **FC 03**: register count from `1 to 125 (0x7D)`.
- **FC 16**: `1 to 123 (0x7B)` registers.
- **Coils (FC 01/02)**: up to `2000 (0x7D0)` and "packed as one coil per bit of
  the data field… The LSB of the first data byte contains the output addressed
  in the query".
- **Exceptions**: `function_code + 0x80` and the code table in §7.

### MODBUS over Serial Line V1.02

RTU/ASCII framing, RS-485 and the CRC. Facts it confirms:

- Slave addresses **1 to 247**; **address 0 is broadcast**.
- No response to a broadcast, and only write commands are allowed.
- Appendix B: LRC (ASCII) and CRC (RTU) generation.

The `legacy` copy (V1.0) is the same guide in its 2002 revision. The differences
are wording and layout; it is kept only for devices that cite that revision.
**You do not need to read it** unless you are documenting an old device.

### Messaging on TCP/IP Implementation Guide V1.0b

How Modbus travels over TCP: the **MBAP** header, the transaction identifier and
the registered port **502**. It is the reference for understanding why
`scripts/sim/modbus_slave.py` builds the frame the way it does.

### MODBUS/TCP Security v36

The TLS layer over Modbus: port **802**, registered with IANA, TLS requirements
(v1.2) and X.509 authentication. The library does no security — that belongs to
the stack — but this document explains what changes in the transport when TLS is
in place.

### Conformance Test Specification for Modbus TCP V3.0

Defines the tests to declare a Modbus TCP **server** conformant, with the test
suite acting as a client. Useful if a device ever needs certification, not for
day-to-day use of the library.

### SEMI E54-0306 (local only, not published)

A SEMI sensor/actuator network standard; it mentions Modbus **77 times** because
it defines device profiles that use it. **It is not versioned in the
repository**: it is a commercial standard and its licence does not allow
redistribution. It only lives in the local copy and is listed in `.gitignore`.

## What this review fixed

Comparing the documentation against the PDFs found three of our own errors, now
corrected:

| Error | Correction |
| --- | --- |
| We cited data encoding as **§4.3** | It is **§4.2** |
| We quoted it as `big-endian`, lowercase | The document says **`‘big-Endian’`**, with typographic quotes |
| Dates taken from the PDF metadata | The TCP/IP guide is from **2006**, not 2007; the serial V1.02 is from **2006**, even though the PDF says 2002 |

## How to verify any claim in this folder

```bash
pdftotext modbusprotocolspecification.pdf - | grep -n -i "big-Endian"
pdftotext modbusprotocolspecification.pdf - | grep -n "0x7D\|0x7B"
pdfinfo modbusprotocolspecification.pdf | grep Pages
```

If a guide in this repository cites a section, that command has to find it.
That is how the `§4.3` mistake was caught.
