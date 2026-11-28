# Attachments: PDFs and technical documentation

This is where binary or reference material goes: datasheets, equipment manuals,
application notes, register-map spreadsheets, screenshots.

## Structure

```
docs/adjuntos/
├── modbus/        official protocol specifications (already loaded, see its README)
├── plataformas/   Arduino / PlatformIO / ESP-IDF / STM32 references (see its README)
├── equipos/       manuals and datasheets per device
├── rapidscada/    SCADA documentation
└── capturas/      images used by the pages in docs/
```

For a specific device, use one folder per model:

```
docs/adjuntos/equipos/
├── max31865/
│   ├── MAX31865-datasheet.pdf
│   └── MAX31865-nota-calibracion.pdf
└── variador-vfd/
    └── VFD-manual-modbus.pdf
```

## Naming convention

- lowercase and hyphens: `max31865-datasheet.pdf`, not `MAX31865 DataSheet (1).PDF`
- no spaces or accents (avoids problems when linking and on Windows)
- versions: `-rev2`, `-2024-05`
- descriptive of the content, not the origin: `vfd-manual-modbus.pdf` rather than
  `manual2.pdf`

## Size: the important rule

Git stores **every version of every binary forever**. A 20 MB PDF replaced three
times leaves 80 MB in the history even if the current file is 20 MB.

- **Up to ~5 MB**: fine, keep it in the repository.
- **More than 5 MB**: prefer a link in the Markdown, or Git LFS.
- **More than 20 MB**: do not commit it; link it.

If a PDF is already in history and you want it out, deleting it from the tree is
not enough: history keeps it. Removing it for real means rewriting history with
`git filter-repo`, which is destructive.

## Licences

Be careful when redistributing third-party documents:

- Manufacturer **datasheets** usually allow full distribution, but cite the
  source and do not modify the file.
- The **Modbus specification** is under a Modbus Organization / Schneider
  Automation EULA. It allows complete copies, with the copyright notices, and
  **accompanied by the EULA**. See [`modbus/modbus-eula.txt`](modbus/modbus-eula.txt).
  If you would rather not take that on, link to
  [modbus.org/specifications](https://www.modbus.org/specifications).
- Manuals of equipment you bought: check whether they are marked confidential.

## How to link them

From a file in `docs/en/modbus/`, the relative path to the attachments is:

```markdown
[MAX31865 datasheet](../../adjuntos/equipos/max31865/MAX31865-datasheet.pdf)
```

From the root `README.md`:

```markdown
[Datasheet](docs/adjuntos/equipos/max31865/MAX31865-datasheet.pdf)
```

GitHub opens PDFs in its viewer without downloading them, so direct links work
well.

## What does NOT go here

- Images already used by the README: those go in `resource/`.
- Code: it goes in `src/` or `examples/`.
- Documentation written in Markdown: it goes in `docs/en/modbus/` or
  `docs/es/modbus/`, not in `adjuntos/`.
