# ZipSoft 0.1.2

[简体中文](../README.md) · [English](README.en.md) · [繁體中文](README.zh-TW.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · **Deutsch** · [Français](README.fr.md) · [Español](README.es.md) · [Português](README.pt-BR.md) · [Русский](README.ru.md) · [हिन्दी](README.hi.md) · [العربية](README.ar.md)

**Testversion für Windows x64 · Oberfläche auf vereinfachtem Chinesisch**

ZipSoft ist ein schlankes Archivprogramm auf Basis von C++20 und Win32. Es läuft offline, ohne Werbung, Konto, Abo oder Hintergrunddienst.

## Download · Windows x64 · 0.1.2

| Variante | Verwendung | Prüfsumme |
| --- | --- | --- |
| **[Installationsprogramm · EXE · 4,51 MiB](https://raw.githubusercontent.com/Huangcm119/ZipSoft/release/packages/0.1.2/ZipSoft-0.1.2-x64-Setup.exe)** | Registriert Dateitypen und Explorer-Befehle. | [SHA-256](https://raw.githubusercontent.com/Huangcm119/ZipSoft/release/packages/0.1.2/ZipSoft-0.1.2-x64-Setup.exe.sha256) |
| **[Portable ZIP-Datei · 2,92 MiB](https://raw.githubusercontent.com/Huangcm119/ZipSoft/release/packages/0.1.2/ZipSoft-0.1.2-x64-Portable.zip)** | Das ZIP vollständig entpacken und `ZipSoft\ZipSoft.exe` starten. | [SHA-256](https://raw.githubusercontent.com/Huangcm119/ZipSoft/release/packages/0.1.2/ZipSoft-0.1.2-x64-Portable.zip.sha256) |

[Alle Versionen](https://github.com/Huangcm119/ZipSoft/tree/release/packages) · Beide Varianten sind unsigniert.

## Erste Schritte

- Ein Archiv ins Fenster ziehen oder mit `Ctrl+O` öffnen. `Ctrl+F` durchsucht das gesamte Archiv, `Esc` beendet die Suche.
- Mit `Ctrl+N` ein ZIP- oder 7z-Archiv erstellen. Beide Formate unterstützen AES-256. Bei 7z lassen sich auch Dateinamen verschlüsseln und Archive aufteilen.
- Einträge auswählen und mit `Ctrl+E` entpacken. Bei Namenskonflikten vergibt ZipSoft standardmäßig einen neuen Namen. Die intelligente Extraktion legt für mehrere lose Einträge einen Ordner an.
- In einfachen ZIP-Dateien mit `Ins` hinzufügen, mit `F2` umbenennen und mit `Del` löschen. Verschlüsselte, kommentierte und mehrteilige Archive sowie solche mit manuell gewählter Zeichencodierung sind schreibgeschützt.
- `Ctrl+T` prüft die Integrität. Es gibt keinen Malware-Scan. Für ZIP und TAR kann die Zeichencodierung angepasst werden.

Lesbar sind auch RAR, RAR5, TAR, TGZ, TBZ2, TXZ, GZ, XZ, ISO, CAB, LZH und einige ZIPX-Varianten. Alle Teile im selben Ordner ablegen und `.7z.001` oder bei einem geteilten Standard-ZIP die letzte `.zip` öffnen.

## Kompilieren und installieren

Das Installationsprogramm registriert 31 Dateiendungen für „Öffnen mit“ und öffnet bei Bedarf die Windows-Einstellungen zur Bestätigung. „用 ZipSoft 解压到当前目录“ im klassischen Kontextmenü entpackt in den Ordner des Archivs und löst Namenskonflikte durch Umbenennen.

[Build-Anleitung](BUILD.md) befolgen und `.\build.ps1 -Package` ausführen. Das unsignierte Installationsprogramm in `dist` installiert für den aktuellen Benutzer. Unter Windows 11 erscheinen die klassischen Befehle unter „Weitere Optionen anzeigen“. Standard-Apps müssen in Windows bestätigt werden.

Nur die Dokumentation ist mehrsprachig. Beim Herausziehen sind unverschlüsselte Einträge bis insgesamt 512 MiB möglich. Änderungen an temporären Kopien werden nicht ins Archiv übernommen. Wichtige Daten sichern und [Fehlerberichte](https://github.com/Huangcm119/ZipSoft/issues) ohne private Inhalte einreichen.

Der eigene Quellcode steht unter der [MIT-Lizenz](../LICENSE). Für 7-Zip 26.06 gelten LGPL, BSD und zusätzliche unRAR-Bedingungen. Das Installationsprogramm enthält den zugehörigen Quellcode. Siehe [Drittanbieter](../THIRD_PARTY.md).
