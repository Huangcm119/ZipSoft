# ZipSoft 0.1.2

[简体中文](../README.md) · [English](README.en.md) · [繁體中文](README.zh-TW.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Deutsch](README.de.md) · [Français](README.fr.md) · **Español** · [Português](README.pt-BR.md) · [Русский](README.ru.md) · [हिन्दी](README.hi.md) · [العربية](README.ar.md)

**Versión de prueba para Windows x64 · Interfaz en chino simplificado**

ZipSoft es un gestor ligero de archivos comprimidos desarrollado con C++20 y Win32. Funciona sin conexión, anuncios, cuentas, suscripciones ni servicios en segundo plano.

## Descargas · Windows x64 · 0.1.2

| Versión | Uso | Verificación |
| --- | --- | --- |
| **[Instalador · EXE · 4,51 MiB](https://raw.githubusercontent.com/Huangcm119/ZipSoft/release/packages/0.1.2/ZipSoft-0.1.2-x64-Setup.exe)** | Registra los tipos de archivo y los comandos del Explorador. | [SHA-256](https://raw.githubusercontent.com/Huangcm119/ZipSoft/release/packages/0.1.2/ZipSoft-0.1.2-x64-Setup.exe.sha256) |
| **[ZIP portátil · 2,92 MiB](https://raw.githubusercontent.com/Huangcm119/ZipSoft/release/packages/0.1.2/ZipSoft-0.1.2-x64-Portable.zip)** | Extrae todo el ZIP y ejecuta `ZipSoft\ZipSoft.exe`. | [SHA-256](https://raw.githubusercontent.com/Huangcm119/ZipSoft/release/packages/0.1.2/ZipSoft-0.1.2-x64-Portable.zip.sha256) |

[Todas las versiones](https://github.com/Huangcm119/ZipSoft/tree/release/packages) · Ambas versiones se distribuyen sin firma digital.

## Primeros pasos

- Arrastra un archivo comprimido a la ventana o ábrelo con `Ctrl+O`. Busca en todo el contenido con `Ctrl+F` y borra la búsqueda con `Esc`.
- Crea un ZIP o 7z con `Ctrl+N`. Ambos admiten cifrado AES-256. Con 7z también puedes dividir el archivo en volúmenes y cifrar los nombres.
- Selecciona elementos y pulsa `Ctrl+E` para extraerlos. Si un nombre ya existe, se asigna otro de forma predeterminada. La extracción inteligente crea una carpeta si hay varios elementos sueltos en la raíz.
- Usa `Ins`, `F2` y `Supr` para añadir, renombrar y borrar en un ZIP sencillo. Los archivos cifrados, divididos, con comentarios o con codificación elegida manualmente son de solo lectura.
- `Ctrl+T` comprueba la integridad. No hay análisis de software malicioso. Puedes ajustar la codificación de los nombres en ZIP y TAR.

También lee RAR, RAR5, TAR, TGZ, TBZ2, TXZ, GZ, XZ, ISO, CAB, LZH y algunas variantes de ZIPX. Guarda los volúmenes juntos y abre `.7z.001` o el último `.zip` de un ZIP dividido estándar.

## Compilación e instalación

El instalador registra 31 extensiones en «Abrir con» y abre la configuración de Windows cuando hace falta confirmar las aplicaciones predeterminadas. En el menú clásico, «用 ZipSoft 解压到当前目录» extrae en la carpeta del archivo y cambia automáticamente los nombres repetidos.

Sigue la [guía de compilación](BUILD.md) y ejecuta `.\build.ps1 -Package`. El instalador sin firma de `dist` se aplica al usuario actual. En Windows 11, los comandos clásicos aparecen en «Mostrar más opciones». Confirma las aplicaciones predeterminadas en Windows.

Solo la documentación está traducida. Puedes arrastrar hacia fuera hasta 512 MiB de contenido sin cifrar. Los cambios en copias temporales no se guardan en el archivo original. Conserva copias de seguridad y elimina los datos privados antes de [informar de un problema](https://github.com/Huangcm119/ZipSoft/issues).

El código propio se distribuye bajo la [licencia MIT](../LICENSE). A 7-Zip 26.06 se le aplican LGPL, BSD y condiciones adicionales de unRAR. El instalador incluye las fuentes correspondientes. Consulta los [componentes de terceros](../THIRD_PARTY.md).
