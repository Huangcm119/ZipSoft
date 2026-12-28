# ZipSoft 0.1.2

[简体中文](../README.md) · [English](README.en.md) · [繁體中文](README.zh-TW.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Deutsch](README.de.md) · **Français** · [Español](README.es.md) · [Português](README.pt-BR.md) · [Русский](README.ru.md) · [हिन्दी](README.hi.md) · [العربية](README.ar.md)

**Version de test pour Windows x64 · Interface en chinois simplifié**

ZipSoft est un gestionnaire d’archives léger écrit en C++20 avec Win32. Il fonctionne hors ligne, sans publicité, compte, abonnement ni service en arrière-plan.

## Téléchargement · Windows x64 · 0.1.2

| Édition | Utilisation | Somme de contrôle |
| --- | --- | --- |
| **[Installateur · EXE · 4,51 MiB](https://raw.githubusercontent.com/Huangcm119/ZipSoft/release/packages/0.1.2/ZipSoft-0.1.2-x64-Setup.exe)** | Ajoute les associations de fichiers et les commandes de l’Explorateur. | [SHA-256](https://raw.githubusercontent.com/Huangcm119/ZipSoft/release/packages/0.1.2/ZipSoft-0.1.2-x64-Setup.exe.sha256) |
| **[ZIP portable · 2,92 MiB](https://raw.githubusercontent.com/Huangcm119/ZipSoft/release/packages/0.1.2/ZipSoft-0.1.2-x64-Portable.zip)** | Extrayez tout le ZIP puis lancez `ZipSoft\ZipSoft.exe`. | [SHA-256](https://raw.githubusercontent.com/Huangcm119/ZipSoft/release/packages/0.1.2/ZipSoft-0.1.2-x64-Portable.zip.sha256) |

[Toutes les versions](https://github.com/Huangcm119/ZipSoft/tree/release/packages) · Les deux versions sont sans signature numérique.

## Prise en main

- Déposez une archive dans la fenêtre ou ouvrez-la avec `Ctrl+O`. Utilisez `Ctrl+F` pour chercher dans toute l’archive et `Échap` pour effacer la recherche.
- Créez un ZIP ou un 7z avec `Ctrl+N`. Les deux formats proposent le chiffrement AES-256. Le format 7z permet aussi le découpage en volumes et le chiffrement des noms de fichiers.
- Sélectionnez les éléments et appuyez sur `Ctrl+E`. Par défaut, les fichiers en conflit sont renommés. L’extraction intelligente crée un dossier si plusieurs éléments se trouvent à la racine.
- Dans un ZIP simple, utilisez `Inser`, `F2` et `Suppr` pour ajouter, renommer et supprimer. Les archives chiffrées, fractionnées, commentées ou dont l’encodage a été choisi manuellement sont en lecture seule.
- `Ctrl+T` vérifie l’intégrité. Le logiciel ne recherche pas les programmes malveillants. Vous pouvez régler l’encodage des noms pour ZIP et TAR.

Lecture également possible pour RAR, RAR5, TAR, TGZ, TBZ2, TXZ, GZ, XZ, ISO, CAB, LZH et certaines variantes de ZIPX. Placez les volumes ensemble et ouvrez `.7z.001` ou le dernier `.zip` d’un ZIP fractionné standard.

## Compilation et installation

L’installation ajoute 31 extensions à « Ouvrir avec » et ouvre au besoin les paramètres Windows pour confirmer vos choix. Dans le menu classique, « 用 ZipSoft 解压到当前目录 » extrait dans le dossier de l’archive et renomme les fichiers en cas de conflit.

Suivez le [guide de compilation](BUILD.md) et lancez `.\build.ps1 -Package`. Le programme non signé dans `dist` installe ZipSoft pour l’utilisateur actuel. Sous Windows 11, les commandes classiques se trouvent sous « Afficher plus d’options ». Confirmez les applications par défaut dans Windows.

Seule la documentation est multilingue. Le glisser-déposer vers l’extérieur est limité à 512 Mio de données non chiffrées. Les modifications d’une copie temporaire ne sont pas réintégrées. Sauvegardez vos données et retirez toute information privée avant de [signaler un problème](https://github.com/Huangcm119/ZipSoft/issues).

Le code de ZipSoft est sous [licence MIT](../LICENSE). La bibliothèque 7-Zip 26.06 relève des licences LGPL et BSD et des conditions supplémentaires unRAR. L’installateur inclut les sources correspondantes. Voir les [composants tiers](../THIRD_PARTY.md).
