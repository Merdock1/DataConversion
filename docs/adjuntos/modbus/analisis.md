# Análisis de los documentos adjuntos

Revisión de los PDFs de esta carpeta hecha con `pdftotext` y `pdfinfo`, leyendo
portadas y buscando las cláusulas concretas que usa la librería. La fecha que
vale es la de la **portada**, no la de los metadatos del PDF: dos de estos
archivos tienen `CreationDate` de una versión anterior.

## Identificación

| Archivo | Documento | Versión | Fecha de portada | Págs |
| --- | --- | --- | --- | --- |
| `modbusprotocolspecification.pdf` | MODBUS Application Protocol Specification | V1.1b3 | 26/04/2012 | 50 |
| `modbusoverserial.pdf` | MODBUS over Serial Line | V1.02 | 20/12/2006 | 44 |
| `modbusoverseriallegacy.pdf` | MODBUS over Serial Line | V1.0 | 12/02/2002 | 44 |
| `messagingimplementationguide.pdf` | MODBUS Messaging on TCP/IP | V1.0b | 24/10/2006 | 46 |
| `modbussecurityprotocol.pdf` | MODBUS/TCP Security Protocol | v36 | 30/07/2021 | 20 |
| `tcpconformancetestspecv3.0.pdf` | Conformance Test Spec for Modbus TCP | 3.0 | 15/12/2009 | 11 |
| `semi-standard.pdf` | SEMI E54-0306 Sensor/Actuator Network | E54-0306 | 2004 (reaprobado) | 361 |

## Qué contiene cada uno y qué nos importa

### Application Protocol Specification V1.1b3

Es el documento normativo del protocolo. Lo que la librería usa:

- **§4.2 Data Encoding**: "MODBUS uses a ‘big-Endian’ representation for
  addresses and data items… the most significant byte is sent first", con el
  ejemplo gráfico `Register size 16-bits`, `value 0x1234`.
- **FC 03**: cantidad de registros de `1 to 125 (0x7D)`.
- **FC 16**: `1 to 123 (0x7B)` registros.
- **Bobinas (FC 01/02)**: hasta `2000 (0x7D0)` y "packed as one coil per bit of
  the data field… The LSB of the first data byte contains the output addressed
  in the query".
- **Excepciones**: `function_code + 0x80` y la tabla de códigos de la §7.

### MODBUS over Serial Line V1.02

Tramado RTU/ASCII, RS-485 y el CRC. Datos que confirma:

- Direcciones de esclavo **1 a 247**; la **dirección 0 es broadcast**.
- En broadcast no hay respuesta y sólo se admiten comandos de escritura.
- Apéndice B: generación de LRC (ASCII) y CRC (RTU).

La versión `legacy` (V1.0) es la misma guía en su revisión de 2002. Las
diferencias son de redacción y formato; se conserva sólo por equipos que citan
esa revisión. **No hace falta leerla** salvo que estés documentando un equipo
antiguo.

### Messaging on TCP/IP Implementation Guide V1.0b

Cómo se transporta Modbus sobre TCP: cabecera **MBAP**, identificador de
transacción, y el puerto registrado **502**. Es la referencia para entender por
qué `scripts/sim/modbus_slave.py` arma el frame de la forma en que lo arma.

### MODBUS/TCP Security v36

La capa TLS sobre Modbus: puerto **802** registrado en IANA, requisitos de TLS
(v1.2), autenticación con X.509. La librería no hace seguridad — eso es del
stack — pero el documento explica qué cambia en el transporte cuando hay TLS.

### Conformance Test Specification for Modbus TCP V3.0

Define las pruebas para declarar conformidad de un **servidor** Modbus TCP,
actuando el test como cliente. Útil si en algún momento se quiere certificar un
equipo, no para el uso diario de la librería.

### SEMI E54-0306 (sólo local, no se publica)

Estándar de red de sensores/actuadores de SEMI; menciona Modbus **77 veces**
porque define perfiles de dispositivo que lo usan. **No se versiona en el
repositorio**: es un estándar comercial y su licencia no permite
redistribuirlo. Vive sólo en la copia local y está listado en `.gitignore`.

## Lo que esta revisión corrigió

Contrastar la documentación con los PDFs encontró tres errores nuestros, ya
corregidos:

| Error | Corrección |
| --- | --- |
| Citábamos la codificación de datos como **§4.3** | Es la **§4.2** |
| Escribíamos la cita como `big-endian` en minúscula | El documento dice **`‘big-Endian’`**, entre comillas tipográficas |
| Fechas tomadas de los metadatos del PDF | La guía TCP/IP es de **2006**, no 2007; la serial V1.02 es de **2006**, aunque el PDF diga 2002 |

## Cómo verificar cualquier afirmación de esta carpeta

```bash
pdftotext modbusprotocolspecification.pdf - | grep -n -i "big-Endian"
pdftotext modbusprotocolspecification.pdf - | grep -n "0x7D\|0x7B"
pdfinfo modbusprotocolspecification.pdf | grep Pages
```

Si una guía del repositorio cita una sección, tiene que poder encontrarse con
esos comandos. Así se detectó el `§4.3`.
