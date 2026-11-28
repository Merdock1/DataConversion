# Adjuntos: PDFs y documentación técnica

Acá van los documentos binarios o de referencia que no son Markdown: PDFs de
hojas de datos, manuales de equipos, notas de aplicación, planillas de mapas de
registros, capturas de pantalla.

## Estructura

```
docs/adjuntos/
├── modbus/        especificaciones oficiales del protocolo (ya cargadas, ver su README)
├── plataformas/   referencias de Arduino / PlatformIO / ESP-IDF / STM32 (ver su README)
├── equipos/       manuales y datasheets por equipo
├── rapidscada/    documentación del SCADA
└── capturas/      imágenes que se usan en las páginas de docs/
```

Para un equipo puntual, usá una subcarpeta por modelo:

```
docs/adjuntos/equipos/
├── max31865/
│   ├── MAX31865-datasheet.pdf
│   └── MAX31865-nota-calibracion.pdf
└── variador-vfd/
    └── VFD-manual-modbus.pdf
```

## Convención de nombres

- minúsculas y guiones: `max31865-datasheet.pdf`, no `MAX31865 DataSheet (1).PDF`
- sin espacios ni acentos (evita problemas al enlazar y en Windows)
- si hay versiones: `-rev2`, `-2024-05`
- descriptivo del contenido, no del origen: `vfd-manual-modbus.pdf` antes que
  `manual2.pdf`

## Tamaño: la regla importante

Git guarda **cada versión de cada binario para siempre**. Un PDF de 20 MB que
reemplazás tres veces deja 80 MB en el historial aunque el archivo actual pese
20.

- **Hasta ~5 MB**: está bien, va en el repo.
- **Más de 5 MB**: mejor un enlace en el Markdown, o Git LFS.
- **Más de 20 MB**: no lo subas al repo; enlazalo.

Si un PDF ya está en el historial y querés sacarlo, alcanza con borrarlo del
árbol: el historial lo conserva. Para eliminarlo de verdad hay que reescribir
la historia con `git filter-repo`, que es una operación destructiva.

## Licencias

Ojo con redistribuir documentos de terceros:

- Los **datasheets** de fabricantes suelen permitir su distribución íntegra,
  pero conviene citar la fuente y no modificar el archivo.
- La **especificación de Modbus** está bajo una EULA de Modbus Organization /
  Schneider Automation. Permite reproducir copias completas, con los avisos de
  copyright, y **acompañadas de la EULA**. Si la subís, agregá también
  `modbus-eula.txt` en la misma carpeta. Si no querés esa responsabilidad,
  enlazá a [modbus.org/specifications](https://www.modbus.org/specifications),
  que es lo que hacemos en `docs/`.
- Los manuales de equipos que compraste: revisá si tienen marca de confidencial.

## Cómo enlazarlos

Desde un archivo en `docs/es/modbus/`, la ruta relativa a los adjuntos es:

```markdown
[Hoja de datos del MAX31865](../../adjuntos/equipos/max31865/MAX31865-datasheet.pdf)
```

Desde el `README.md` de la raíz:

```markdown
[Hoja de datos](docs/adjuntos/equipos/max31865/MAX31865-datasheet.pdf)
```

Los PDFs se abren en el visor de GitHub sin descargarlos, así que enlazarlos
directo funciona bien.

## Lo que NO va acá

- Fotos o capturas que ya están en el README: esas van en `resource/`.
- Código: va en `src/` o `examples/`.
- Documentación escrita en Markdown: va en `docs/en/modbus/` o
  `docs/es/modbus/`, no en `adjuntos/`.
