# ZipSoft 0.1.2

[简体中文](../README.md) · [English](README.en.md) · [繁體中文](README.zh-TW.md) · **日本語** · [한국어](README.ko.md) · [Deutsch](README.de.md) · [Français](README.fr.md) · [Español](README.es.md) · [Português](README.pt-BR.md) · [Русский](README.ru.md) · [हिन्दी](README.hi.md) · [العربية](README.ar.md)

**Windows x64 用テスト版 · 画面は簡体字中国語**

ZipSoft は C++20 と Win32 で開発した軽量な圧縮・展開ツールです。オフラインで動作し、広告、アカウント登録、定期購入、常駐サービスはありません。

## ダウンロード · Windows x64 · 0.1.2

| 種類 | 使い方 | チェックサム |
| --- | --- | --- |
| **[インストーラー · EXE · 4.51 MiB](https://raw.githubusercontent.com/Huangcm119/ZipSoft/release/packages/0.1.2/ZipSoft-0.1.2-x64-Setup.exe)** | ファイルの関連付けとエクスプローラーのメニューに対応します。 | [SHA-256](https://raw.githubusercontent.com/Huangcm119/ZipSoft/release/packages/0.1.2/ZipSoft-0.1.2-x64-Setup.exe.sha256) |
| **[ポータブル版 · 2.92 MiB](https://raw.githubusercontent.com/Huangcm119/ZipSoft/release/packages/0.1.2/ZipSoft-0.1.2-x64-Portable.zip)** | ZIP 全体を展開し、`ZipSoft\ZipSoft.exe` を起動します。 | [SHA-256](https://raw.githubusercontent.com/Huangcm119/ZipSoft/release/packages/0.1.2/ZipSoft-0.1.2-x64-Portable.zip.sha256) |

[全バージョン](https://github.com/Huangcm119/ZipSoft/tree/release/packages) · いずれもデジタル署名はありません。

## 基本操作

- 書庫をドラッグするか `Ctrl+O` で開きます。`Ctrl+F` で書庫全体を検索し、`Esc` で検索を解除します。
- `Ctrl+N` で ZIP または 7z を作成します。どちらも AES-256 に対応し、7z では分割とファイル名の暗号化も選べます。
- 項目を選び `Ctrl+E` で展開します。同名ファイルは既定で別名になります。スマート展開では、最上位に複数の項目がある場合にフォルダーを作成します。
- 通常の ZIP では `Ins` で追加、`F2` で名前変更、`Del` で削除できます。暗号化、分割、コメント付き、文字コードを手動指定した書庫は読み取り専用です。
- `Ctrl+T` で整合性を調べます。マルウェア検査機能はありません。ZIP や TAR の文字化けには日本語の文字コードを選択できます。

RAR、RAR5、TAR、TGZ、TBZ2、TXZ、GZ、XZ、ISO、CAB、LZH、一部の ZIPX も読み込めます。分割書庫は全ファイルを同じ場所に置き、`.7z.001` または標準分割 ZIP の末尾の `.zip` を開きます。

## ビルドとインストール

インストール時に 31 種類の拡張子を「プログラムから開く」に登録し、必要に応じて Windows の既定のアプリ設定を開きます。従来の右クリックメニューで「用 ZipSoft 解压到当前目录」を選ぶと、書庫と同じ場所に展開し、同名ファイルには別名を付けます。

[ビルド手順](BUILD.md)に従って `.\build.ps1 -Package` を実行すると、`dist` に未署名のインストーラーが生成されます。対象は現在のユーザーです。Windows 11 の従来のメニューは「その他のオプションを確認」にあります。既定のアプリは Windows で指定してください。

多言語対応は文書のみです。外部へのドラッグは暗号化されていない合計 512 MiB 以下の項目が対象です。一時コピーの変更は書庫に反映されません。重要なデータはバックアップし、[不具合報告](https://github.com/Huangcm119/ZipSoft/issues)には個人情報を含めないでください。

独自コードは [MIT ライセンス](../LICENSE) です。7-Zip 26.06 は LGPL、BSD、unRAR の追加条件が適用され、対応するソースをインストーラーに同梱しています。[第三者ライセンス](../THIRD_PARTY.md)もご確認ください。
