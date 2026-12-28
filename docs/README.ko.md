# ZipSoft 0.1.2

[简体中文](../README.md) · [English](README.en.md) · [繁體中文](README.zh-TW.md) · [日本語](README.ja.md) · **한국어** · [Deutsch](README.de.md) · [Français](README.fr.md) · [Español](README.es.md) · [Português](README.pt-BR.md) · [Русский](README.ru.md) · [हिन्दी](README.hi.md) · [العربية](README.ar.md)

**Windows x64 시험판 · 중국어 간체 인터페이스**

ZipSoft는 C++20과 Win32로 만든 가벼운 압축 프로그램입니다. 오프라인에서 실행되며 광고, 계정, 구독이나 상주 서비스가 없습니다.

## 다운로드 · Windows x64 · 0.1.2

| 버전 | 사용 방법 | 체크섬 |
| --- | --- | --- |
| **[설치 버전 · EXE · 4.51 MiB](https://raw.githubusercontent.com/Huangcm119/ZipSoft/release/packages/0.1.2/ZipSoft-0.1.2-x64-Setup.exe)** | 파일 연결 및 탐색기 메뉴를 지원합니다. | [SHA-256](https://raw.githubusercontent.com/Huangcm119/ZipSoft/release/packages/0.1.2/ZipSoft-0.1.2-x64-Setup.exe.sha256) |
| **[포터블 버전 · 2.92 MiB](https://raw.githubusercontent.com/Huangcm119/ZipSoft/release/packages/0.1.2/ZipSoft-0.1.2-x64-Portable.zip)** | 전체 압축을 푼 후 `ZipSoft\ZipSoft.exe`를 실행하세요. | [SHA-256](https://raw.githubusercontent.com/Huangcm119/ZipSoft/release/packages/0.1.2/ZipSoft-0.1.2-x64-Portable.zip.sha256) |

[모든 버전](https://github.com/Huangcm119/ZipSoft/tree/release/packages) · 두 버전 모두 디지털 서명이 없습니다.

## 사용 방법

- 압축 파일을 창에 끌어 놓거나 `Ctrl+O`로 엽니다. `Ctrl+F`로 전체를 검색하고 `Esc`로 검색을 지웁니다.
- `Ctrl+N`으로 ZIP 또는 7z를 만듭니다. 두 형식 모두 AES-256 암호화를 지원합니다. 7z에서는 분할 압축과 파일 이름 암호화도 가능합니다.
- 원하는 항목을 선택하고 `Ctrl+E`로 풉니다. 같은 이름의 파일이 있으면 기본적으로 새 이름을 붙입니다. 스마트 압축 풀기는 최상위 항목이 여러 개일 때 폴더를 만듭니다.
- 일반 ZIP에서는 `Ins`로 추가하고 `F2`로 이름을 바꾸고 `Del`로 삭제합니다. 암호화되었거나 분할된 파일, 주석이 있거나 인코딩을 수동 지정한 파일은 읽기 전용입니다.
- `Ctrl+T`는 무결성을 확인합니다. 악성 코드 검사 기능은 없습니다. ZIP 또는 TAR의 파일 이름이 깨지면 한국어 인코딩을 선택해 보세요.

RAR, RAR5, TAR, TGZ, TBZ2, TXZ, GZ, XZ, ISO, CAB, LZH 및 일부 ZIPX도 읽을 수 있습니다. 분할 파일은 한 폴더에 두고 `.7z.001` 또는 표준 분할 ZIP의 마지막 `.zip`을 엽니다.

## 빌드와 설치

설치 시 확장자 31개에 대해 ‘연결 프로그램’에 등록하고 필요하면 Windows 기본 앱 설정을 엽니다. 기존 메뉴의 ‘用 ZipSoft 解压到当前目录’를 선택하면 압축 파일이 있는 폴더에 풀고 중복되는 이름은 자동으로 변경합니다.

[빌드 안내](BUILD.md)에 따라 `.\build.ps1 -Package`를 실행하면 `dist`에 서명되지 않은 설치 프로그램이 생성됩니다. 현재 사용자에게만 설치됩니다. Windows 11에서는 ‘더 많은 옵션 표시’에서 기존 메뉴를 찾을 수 있습니다. 기본 앱은 사용자가 직접 선택해야 합니다.

여러 언어는 문서에서만 지원합니다. 밖으로 끌어 놓기는 암호화되지 않은 항목을 합계 512 MiB까지 지원합니다. 임시 문서 변경 사항은 압축 파일에 저장되지 않습니다. 중요한 자료는 백업하고 [오류 신고](https://github.com/Huangcm119/ZipSoft/issues) 시 개인정보를 제외하세요.

자체 코드는 [MIT 라이선스](../LICENSE)를 따릅니다. 7-Zip 26.06에는 LGPL, BSD 및 unRAR 추가 조건이 적용됩니다. 설치 프로그램에 해당 소스가 포함됩니다. [외부 구성 요소](../THIRD_PARTY.md)를 참고하세요.
