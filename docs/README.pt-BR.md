# ZipSoft 0.1.2

[简体中文](../README.md) · [English](README.en.md) · [繁體中文](README.zh-TW.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Deutsch](README.de.md) · [Français](README.fr.md) · [Español](README.es.md) · **Português** · [Русский](README.ru.md) · [हिन्दी](README.hi.md) · [العربية](README.ar.md)

**Versão de teste para Windows x64 · Interface em chinês simplificado**

ZipSoft é um gerenciador leve de arquivos compactados, desenvolvido com C++20 e Win32. Funciona offline, sem anúncios, conta, assinatura ou serviço em segundo plano.

## Baixar · Windows x64 · 0.1.2

| Versão | Uso | Verificação |
| --- | --- | --- |
| **[Instalador · EXE · 4,51 MiB](https://raw.githubusercontent.com/Huangcm119/ZipSoft/release/packages/0.1.2/ZipSoft-0.1.2-x64-Setup.exe)** | Registra associações de arquivos e comandos do Explorador. | [SHA-256](https://raw.githubusercontent.com/Huangcm119/ZipSoft/release/packages/0.1.2/ZipSoft-0.1.2-x64-Setup.exe.sha256) |
| **[ZIP portátil · 2,92 MiB](https://raw.githubusercontent.com/Huangcm119/ZipSoft/release/packages/0.1.2/ZipSoft-0.1.2-x64-Portable.zip)** | Extraia todo o ZIP e execute `ZipSoft\ZipSoft.exe`. | [SHA-256](https://raw.githubusercontent.com/Huangcm119/ZipSoft/release/packages/0.1.2/ZipSoft-0.1.2-x64-Portable.zip.sha256) |

[Todas as versões](https://github.com/Huangcm119/ZipSoft/tree/release/packages) · As duas versões estão sem assinatura digital.

## Primeiros passos

- Arraste um arquivo compactado para a janela ou abra-o com `Ctrl+O`. Use `Ctrl+F` para pesquisar todo o conteúdo e `Esc` para limpar a busca.
- Crie um ZIP ou 7z com `Ctrl+N`. Ambos oferecem criptografia AES-256. O 7z também permite dividir o arquivo em volumes e criptografar nomes de arquivos.
- Selecione itens e pressione `Ctrl+E` para extrair. Se o nome já existir, o programa usa outro por padrão. A extração inteligente cria uma pasta quando há vários itens soltos na raiz.
- Use `Ins`, `F2` e `Del` para adicionar, renomear e excluir em um ZIP simples. Arquivos criptografados, divididos, com comentários ou com codificação escolhida manualmente são somente leitura.
- `Ctrl+T` verifica a integridade. Não há verificação de malware. É possível ajustar a codificação dos nomes em ZIP e TAR.

O programa também lê RAR, RAR5, TAR, TGZ, TBZ2, TXZ, GZ, XZ, ISO, CAB, LZH e algumas variantes de ZIPX. Mantenha os volumes juntos e abra `.7z.001` ou o último `.zip` de um ZIP dividido padrão.

## Compilação e instalação

O instalador registra 31 extensões em “Abrir com” e abre as configurações do Windows quando é necessário confirmar os aplicativos padrão. No menu clássico, “用 ZipSoft 解压到当前目录” extrai na pasta do arquivo e renomeia os itens em caso de conflito.

Siga o [guia de compilação](BUILD.md) e execute `.\build.ps1 -Package`. O instalador sem assinatura em `dist` instala para o usuário atual. No Windows 11, os comandos clássicos ficam em “Mostrar mais opções”. Confirme os aplicativos padrão no Windows.

Apenas a documentação está traduzida. É possível arrastar para fora até 512 MiB de itens sem criptografia. Alterações em cópias temporárias não voltam ao arquivo compactado. Faça backup dos dados importantes e retire informações privadas ao [relatar problemas](https://github.com/Huangcm119/ZipSoft/issues).

O código próprio usa a [licença MIT](../LICENSE). O 7-Zip 26.06 segue LGPL, BSD e condições adicionais do unRAR. O instalador inclui o código-fonte correspondente. Consulte os [componentes de terceiros](../THIRD_PARTY.md).
