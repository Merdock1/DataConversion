# Official Modbus documentation

Local copies of the documents published by the **Modbus Organization**, plus a
related external standard. They let you check the protocol without going
online.

| File | Document | Version | Pages | Year |
| --- | --- | --- | --- | --- |
| [`modbusprotocolspecification.pdf`](modbusprotocolspecification.pdf) | MODBUS Application Protocol Specification | V1.1b3 | 50 | 2012 |
| [`modbusoverserial.pdf`](modbusoverserial.pdf) | MODBUS over Serial Line — Specification and Implementation Guide | V1.02 | 44 | 2006 |
| [`modbusoverseriallegacy.pdf`](modbusoverseriallegacy.pdf) | MODBUS over Serial Line — Specification and Implementation Guide | V1.0 | 44 | 2002 |
| [`messagingimplementationguide.pdf`](messagingimplementationguide.pdf) | MODBUS Messaging on TCP/IP Implementation Guide | V1.0b | 46 | 2006 |
| [`modbussecurityprotocol.pdf`](modbussecurityprotocol.pdf) | MODBUS/TCP Security Protocol Specification | v36 (2021-07-30) | 20 | 2021 |
| [`tcpconformancetestspecv3.0.pdf`](tcpconformancetestspecv3.0.pdf) | Conformance Test Specification for Modbus TCP | 3.0 | 11 | 2009 |
| `semi-standard.pdf` (local only) | SEMI E54-0306 — Sensor/Actuator Network Standard | E54-0306 | 361 | 2004 |

[Versión en español](README.es.md)

Dates are the ones on the **cover page**, not the PDF metadata: two of these
files carry a `CreationDate` from an earlier revision.

> Detailed analysis of each document, with the verified quotes and the mistakes
> that verification found: [analysis.md](analysis.md) ·
> [análisis en español](analysis.es.md).

## Which one to use for what

- **"How does a 16-bit register travel?"** → `modbusprotocolspecification.pdf`
  §4.2 *Data Encoding* and the register data type definition. It is the document
  the guides in `docs/` cite.
- **RTU/ASCII and RS-485** → `modbusoverserial.pdf`. The `legacy` (V1.0) copy is
  kept only for old devices that cite that revision.
- **Modbus TCP, MBAP and port 502** → `messagingimplementationguide.pdf`.
- **TLS and security** → `modbussecurityprotocol.pdf`.
- **Testing conformance of a TCP server** → `tcpconformancetestspecv3.0.pdf`.
- **`semi-standard.pdf`** is another standard (SEMI), not from the Modbus
  Organization. It defines sensor/actuator network profiles that use Modbus (it
  mentions it 77 times), but it is a commercial standard: **it is not versioned
  in the repository**, it stays in the local copy and appears in `.gitignore`.

## Licence: read before publishing

- The **Modbus Organization** documents are under the Modbus Organization /
  Schneider Automation EULA. It allows reproducing complete copies **if the
  copyright notices are kept and the EULA accompanies every copy**. To comply,
  this folder also carries [`modbus-eula.txt`](modbus-eula.txt). The current
  version is downloadable from
  [modbus.org/specifications](https://www.modbus.org/specifications).
- **`semi-standard.pdf` is a commercial SEMI standard**, not a Modbus document.
  Its licence normally **does not allow redistribution**. Since the repository
  is public, it was removed from the tree and ignored by git.
- The documents were not modified: they are complete copies as downloaded.

## How they are linked

From `docs/es/modbus/protocolo.md`:

```markdown
[Especificación V1.1b3](../../adjuntos/modbus/modbusprotocolspecification.pdf)
```

GitHub opens the PDFs in its viewer, without downloading them.
