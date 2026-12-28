# ZipSoft

**简体中文** · [English](docs/README.en.md) · [繁體中文](docs/README.zh-TW.md) · [日本語](docs/README.ja.md) · [한국어](docs/README.ko.md) · [Deutsch](docs/README.de.md) · [Français](docs/README.fr.md) · [Español](docs/README.es.md) · [Português](docs/README.pt-BR.md) · [Русский](docs/README.ru.md) · [हिन्दी](docs/README.hi.md) · [العربية](docs/README.ar.md)

**Windows x64 · 0.1.0 测试版 · 简体中文界面**

ZipSoft 是一个用 C++20 和 Win32 开发的桌面压缩工具。把压缩包拖进窗口就能浏览，选择一组文件就能新建 ZIP 或 7z。程序可离线使用，无广告、无账号、无订阅、无常驻服务。项目与其他压缩软件厂商无隶属关系。

## 日常使用

| 要做的事 | 操作 |
| --- | --- |
| 浏览或搜索 | 按 `Ctrl+O` 打开，双击进入文件夹，按 `Backspace` 返回。按 `Ctrl+F` 搜索整个包，按 `Esc` 清空 |
| 创建压缩包 | 按 `Ctrl+N` 或拖入文件和文件夹。支持 ZIP、7z、五档压缩级别、可选 AES-256 密码和 7z 分卷。要隐藏文件名，请选 7z 并设置密码 |
| 解压部分或全部文件 | 选择项目后按 `Ctrl+E`。可取消“仅解压选中的项目”以解压整个包。同名文件默认自动改名 |
| 智能解压 | 单文件或有共同顶级目录时直接解到当前目录，多项散落时创建同名文件夹。此操作处理整个包 |
| 修改普通 ZIP | 按 `Ins` 添加、`F2` 改名、`Del` 删除。先写入并测试新包，成功后再替换原件。加密、分卷、带注释或手选编码的包只读 |
| 修正乱码 | ZIP 和 TAR 可在“视图 → 文件名编码”里选择 UTF-8、GBK、Big5、日文、韩文等编码，切换只影响读取 |
| 检查完整性 | 按 `Ctrl+T`。程序检查压缩数据，不扫描恶意软件 |

可读取 ZIP、7z、RAR / RAR5、TAR、TGZ、TBZ2、TXZ、GZ、XZ、ZIPX 的部分方法、ISO、CAB、LZH 等。RAR 仅解压。7z 分卷请打开 `.7z.001`，标准分卷 ZIP 请打开末尾的 `.zip`，其余分卷放在同一目录。

## 安装和构建

当前测试版可[从源码构建](docs/BUILD.md)。在安装了 MinGW-w64、CMake、Ninja 和 Inno Setup 6 的 Windows x64 上运行以下命令。

```powershell
.\build.ps1 -Package
```

安装包输出到 `dist`。按当前用户安装，不需要预装 7-Zip。安装器提供桌面快捷方式、经典右键菜单和 Windows 默认应用设置入口。Windows 11 的经典菜单可在“显示更多选项”中找到，默认双击方式需要用户自行确认。也可将构建目录中的 `ZipSoft.exe` 和 `7z.dll` 放在同一目录直接运行。

## 测试版边界

- 当前以 Windows 11 x64 为测试平台。多语言版本仅覆盖说明文档。安装包未做代码签名。
- 经典右键命令支持单选。多文件请拖入窗口。向外拖放会使用临时目录，加密包和超过 512 MiB 的选择请使用“解压”。部分文档双击后可打开临时副本，修改不回写，副本可能保留在系统临时目录。
- 解压跳过受限路径和识别出的链接。中途取消可能保留已完成的文件。复合 TAR 包需要临时空间，内层暂限 64 GiB 或临时盘剩余空间的一半，取较小值。
- 当前版本不创建 RAR、ISO、标准分卷 ZIP 或自解压 EXE，不提供修复功能。对重要数据请保留备份。

遇到问题可在 [Issues](https://github.com/Huangcm119/ZipSoft/issues) 提交系统版本、压缩格式、操作步骤和复现结果。请勿上传含个人资料或密码的压缩包。

## 许可

ZipSoft 自研源码和图标生成代码采用 [MIT 许可](LICENSE)。外部压缩引擎 7-Zip 26.06 单独分发，含 LGPL、BSD 和 unRAR 附加限制。安装包同时提供对应源码及许可文本，详见[第三方组件](THIRD_PARTY.md)。
