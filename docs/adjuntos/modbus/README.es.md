# Documentación oficial de Modbus

Copias locales de los documentos publicados por la **Modbus Organization**, más
un estándar externo relacionado. Sirven para consultar sin depender de la red.

| Archivo | Documento | Versión | Páginas | Año |
| --- | --- | --- | --- | --- |
| [`modbusprotocolspecification.pdf`](modbusprotocolspecification.pdf) | MODBUS Application Protocol Specification | V1.1b3 | 50 | 2012 |
| [`modbusoverserial.pdf`](modbusoverserial.pdf) | MODBUS over Serial Line — Specification and Implementation Guide | V1.02 | 44 | 2006 |
| [`modbusoverseriallegacy.pdf`](modbusoverseriallegacy.pdf) | MODBUS over Serial Line — Specification and Implementation Guide | V1.0 | 44 | 2002 |
| [`messagingimplementationguide.pdf`](messagingimplementationguide.pdf) | MODBUS Messaging on TCP/IP Implementation Guide | V1.0b | 46 | 2006 |
| [`modbussecurityprotocol.pdf`](modbussecurityprotocol.pdf) | MODBUS/TCP Security Protocol Specification | v36 (2021-07-30) | 20 | 2021 |
| [`tcpconformancetestspecv3.0.pdf`](tcpconformancetestspecv3.0.pdf) | Conformance Test Specification for Modbus TCP | 3.0 | 11 | 2009 |
| `semi-standard.pdf` (sólo local) | SEMI E54-0306 — Sensor/Actuator Network Standard | E54-0306 | 361 | 2004 |

Las fechas son las de la **portada**, no las de los metadatos del PDF: dos de
estos archivos tienen `CreationDate` de una revisión anterior.

> Análisis detallado de cada documento, con las citas verificadas y los errores
> que esa verificación encontró: [analysis.es.md](analysis.es.md) ·
> [English version](analysis.md).

## Cuál usar para qué

- **"¿Cómo viaja un registro de 16 bits?"** → `modbusprotocolspecification.pdf`
  §4.2 *Data Encoding* y la definición del tipo de dato del registro. Es el
  documento que citan las guías de `docs/`.
- **RTU/ASCII y RS-485** → `modbusoverserial.pdf`. La versión `legacy` (V1.0) se
  conserva solo para equipos viejos que citan esa revisión.
- **Modbus TCP, MBAP y puerto 502** → `messagingimplementationguide.pdf`.
- **TLS y seguridad** → `modbussecurityprotocol.pdf`.
- **Probar conformidad de un servidor TCP** → `tcpconformancetestspecv3.0.pdf`.
- **`semi-standard.pdf`** es otro estándar (SEMI), no de la Modbus Organization.
  Define perfiles de red de sensores/actuadores que usan Modbus (lo menciona 77
  veces), pero es un estándar comercial: **no se versiona en el repositorio**,
  queda en la copia local y figura en `.gitignore`.

## Licencia: leer antes de publicar

- Los documentos de la **Modbus Organization** están bajo la EULA de Modbus
  Organization / Schneider Automation. Permite reproducir copias completas
  **si se incluyen los avisos de copyright y la EULA acompaña a cada copia**.
  Para cumplirla, esta carpeta debería tener también el texto de la EULA
  (`modbus-eula.txt`). La versión vigente se descarga desde
  [modbus.org/specifications](https://www.modbus.org/specifications).
- **`semi-standard.pdf` es un estándar comercial de SEMI**, no un documento de
  Modbus. Su licencia normalmente **no permite redistribuirlo**. Si el
  repositorio es público, conviene quitarlo y dejar solo la referencia, o
  confirmar que tenés derecho a publicarlo.
- Los documentos no se modificaron: son copias íntegras tal como se descargaron.

## Cómo se enlazan

Desde `docs/es/modbus/protocolo.md`:

```markdown
[Especificación V1.1b3](../../adjuntos/modbus/modbusprotocolspecification.pdf)
```

GitHub abre los PDFs en su visor, sin descargarlos.
