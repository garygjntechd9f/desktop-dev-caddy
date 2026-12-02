# DevCaddy 命令行使用手册

> **状态：接口草案。** 下文描述计划提供的命令及预期结果，可据此编写单元测试和回归测试。当前源码仍是启动占位程序。

## 启动方式

从 Windows 资源管理器双击 `DevCaddy.exe` 会直接打开桌面主窗口。从启动到退出，均不会出现额外的控制台窗口或控制台闪现。从终端无参数运行 `.\DevCaddy.exe` 也会打开桌面界面。

传入任意用户参数时，程序在图形初始化前进入命令行模式，执行一次后退出。帮助、版本和用法错误也走命令行模式。该模式无需显示环境，且不会打开应用窗口或对话框。

首批命令覆盖 JSON、字符串编码、UUID、哈希和文件编码检测。屏幕拾色通过桌面界面使用。 [需求清单](../plan/DevCaddy-personal-requirements-v0.1.md)

## 命令和选项总表

命令格式为 `DevCaddy.exe <模块> <子命令> [选项]`。全局选项单独调用，带值选项使用 `--选项 值` 的形式。表中列出了本草案的全部选项。

| 作用范围 | 选项 | 必填与默认值 | 用途 |
| --- | --- | --- | --- |
| 全局 | `--help` | 单独调用 | 显示用法、模块、子命令和选项 |
| 全局 | `--version` | 单独调用 | 输出当前构建的应用版本 |
| `json format`、`json minify` | `--input <路径>` 或 `--input -` | 必填 | 读取 UTF-8 JSON 文件。值为 `-` 时从标准输入读取至结束 |
| `encoding bytes` | `--target <编码>` | 必填 | 取值为 `utf-8`、`utf-16le` 或 `utf-16be` |
| `encoding bytes` | `--text <文本>` | 必填。允许空字符串 | 指定要转换的 Unicode 文本 |
| `uuid generate` | `--count <数量>` | 可选。默认 `1` | 指定要生成的 UUID v4 个数。数量为正整数，且受 GUI 和 CLI 共用的上限约束 |
| `hash sha256` | `--text <文本>` | 必填。允许空字符串 | 按 UTF-8 编码计算文本的 SHA-256 |
| `file-encoding detect` | `--input <路径>` | 必填 | 只读检查文件原始字节。需要实际文件路径，`-` 在此命令中是用法错误 |

模块名、子命令、选项及编码标识按表中的小写形式传入。同一选项至多出现一次。命令内的具名选项可以交换顺序。文件路径应非空，含空格时用双引号括起。

### 标准流与退出码

| 退出码 | 含义 | `stdout` | `stderr` |
| --- | --- | --- | --- |
| `0` | 命令成功 | 结果、帮助或版本 | 空 |
| `1` | 执行失败，例如文件不可读或 JSON 不合法 | 空 | 可定位问题的诊断 |
| `2` | 用法错误，例如未知命令、缺少选项或选项值无效 | 空 | 指明错误并提示修正方式 |

文件和标准流中的文本按 UTF-8 处理，文本结果使用无 BOM 的 UTF-8。回归测试可以将 `CRLF` 和 `LF` 统一为同一种行尾。文件编码检测保留原始字节用于判断。

### 示例的运行环境

除标明 CMD 的示例外，命令使用 PowerShell 写法，并假定当前目录包含 `DevCaddy.exe` 和示例文件。涉及空字符串传参时使用 PowerShell 7.4 或以上版本，并保留默认的原生命令传参模式。在 PowerShell 中用 `$LASTEXITCODE` 读取退出码，在 CMD 中用 `%ERRORLEVEL%`。 [PowerShell 原生命令参数传递](https://learn.microsoft.com/en-us/powershell/module/microsoft.powershell.core/about/about_parsing#passing-arguments-to-native-commands)

## 帮助与版本

```powershell
.\DevCaddy.exe --help
.\DevCaddy.exe --version
```

帮助应列出语法、五个模块和各命令的选项。版本输出为一行应用版本号，例如 `0.1.0`。测试时以对应构建的版本为准。两个命令均返回 `0`。

## JSON 格式化与单行化

将 `{"name" : "中"}` 保存为 UTF-8 的 `示例 文件.json`。两个子命令都需要 `--input`。

```powershell
.\DevCaddy.exe json format --input "示例 文件.json"
.\DevCaddy.exe json minify --input "示例 文件.json"
```

`format` 使用两空格缩进，示例输出为

```json
{
  "name": "中"
}
```

`minify` 输出一行 `{"name":"中"}`。两个命令均返回 `0`，输出可重新解析且保持输入数据语义。测试多键 JSON 时，可以比较解析后的数据，再单独断言缩进或行数。

在 **CMD** 中可用 `--input -` 从标准输入读取同一个 UTF-8 文件，将处理结果重定向到 `output.json`。

```bat
DevCaddy.exe json minify --input - < "示例 文件.json" > output.json
echo %ERRORLEVEL%
```

`output.json` 包含一行 UTF-8 JSON `{"name":"中"}`，退出码为 `0`。在 **PowerShell 7.4 或以上版本**，可以通过管道把原始文件字节交给 `format`，也可以用 `>` 保留 `minify` 的原始输出字节。两条命令均返回 `0`。 [PowerShell 重定向](https://learn.microsoft.com/en-us/powershell/module/microsoft.powershell.core/about/about_redirection#example-7-redirecting-binary-data-from-a-native-command) · [Get-Content 读取文件字节](https://learn.microsoft.com/en-us/powershell/module/microsoft.powershell.management/get-content#example-8-get-file-contents-as-a-byte-array)

```powershell
Get-Content -LiteralPath "示例 文件.json" -AsByteStream -Raw | .\DevCaddy.exe json format --input -
.\DevCaddy.exe json minify --input "示例 文件.json" > output.json
$LASTEXITCODE
```

错误样例可将 `{"name":"中",}` 保存为 `非法.json`。运行 `.\DevCaddy.exe json minify --input "非法.json"` 返回 `1`，标准错误指出 JSON 解析失败。路径不存在也返回 `1`，标准错误指出文件读取失败。

## 字符串编码

`encoding bytes` 需要 `--target` 和 `--text`。输出第一行是 `hex=` 加大写十六进制字节，字节之间用一个空格分隔。第二行是 `bytes=` 加十进制字节数。UTF-16LE 和 UTF-16BE 的字节结果均不含 BOM。

| 调用 | 第一行 | 第二行 |
| --- | --- | --- |
| `.\DevCaddy.exe encoding bytes --target utf-8 --text "中"` | `hex=E4 B8 AD` | `bytes=3` |
| `.\DevCaddy.exe encoding bytes --target utf-16le --text "中"` | `hex=2D 4E` | `bytes=2` |
| `.\DevCaddy.exe encoding bytes --text "中" --target utf-16be` | `hex=4E 2D` | `bytes=2` |
| `.\DevCaddy.exe encoding bytes --target utf-16le --text "😀"` | `hex=3D D8 00 DE` | `bytes=4` |
| `.\DevCaddy.exe encoding bytes --target utf-8 --text ""` | `hex=` | `bytes=0` |

以上命令均返回 `0`。`--target ascii` 超出当前取值范围，返回 `2`。如果后续纳入无法表示所有 Unicode 字符的编码，转换遇到无法表示的字符应返回 `1`，并在标准错误指出目标编码和失败原因。

## UUID v4 生成

```powershell
.\DevCaddy.exe uuid generate
.\DevCaddy.exe uuid generate --count 3
```

两个命令均返回 `0`，分别输出 1 行和 3 行 UUID v4。每行是单个小写 UUID，例如 `7d9a5f17-d7d1-4655-a590-43b0887e27c1`。测试应断言行数、36 字符格式、版本位 `4` 和变体位 `8`、`9`、`a` 或 `b`。每次生成的具体值会变化。

`--count 0`、`--count abc` 和超过配置上限的数量均返回 `2`。数量上限确定后，可直接用上限和上限加一作为成对边界样例。

## SHA-256 文本摘要

`hash sha256` 需要 `--text`。程序将收到的文本编码为 UTF-8，保留文本中的空白和换行。标准输出是一行 64 个小写十六进制字符。

| 调用 | 预期摘要 |
| --- | --- |
| `.\DevCaddy.exe hash sha256 --text "abc"` | `ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad` |
| `.\DevCaddy.exe hash sha256 --text ""` | `e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855` |
| `.\DevCaddy.exe hash sha256 --text "中"` | `a567bdaa11367f260f0708391f4d10766b5962f565d9e432f17981a3584fe1e2` |

以上命令均返回 `0`。`.\DevCaddy.exe hash sha256 --text` 缺少值，返回 `2`。空文本的摘要按零字节输入计算。

## 文件编码检测

`file-encoding detect` 需要 `--input` 指定文件路径。命令输出以 `status=` 开头，状态为 `detected`（有明确证据）、`possible`（列出候选）或 `unknown`（无法确定）。候选行同时包含编码标识和依据，例如 `candidate=utf-8 evidence=bom`。输出 `unknown` 时用一行 `evidence=` 说明原因。

按下表的原始字节准备样本。每格中的字节均为十六进制，样本不附加换行。

| 文件名 | 原始字节 | 预期标准输出内容 |
| --- | --- | --- |
| `示例 文本.txt` | `EF BB BF E4 B8 AD` | `status=detected` 与 `candidate=utf-8 evidence=bom` |
| `utf16le.txt` | `FF FE 2D 4E` | `status=detected` 与 `candidate=utf-16le evidence=bom` |
| `utf16be.txt` | `FE FF 4E 2D` | `status=detected` 与 `candidate=utf-16be evidence=bom` |
| `utf8.txt` | `E4 B8 AD E6 96 87 E7 BC 96 E7 A0 81` | `status=possible` 与 `candidate=utf-8 evidence=valid-utf-8`。可有其他候选 |
| `ascii.txt` | `61 62 63` | `status=unknown` 与 `evidence=ascii` |
| `empty.txt` | 零字节 | `status=unknown` 与 `evidence=empty` |

```powershell
.\DevCaddy.exe file-encoding detect --input "示例 文本.txt"
.\DevCaddy.exe file-encoding detect --input "utf8.txt"
.\DevCaddy.exe file-encoding detect --input "ascii.txt"
.\DevCaddy.exe file-encoding detect --input "empty.txt"
```

完成读取和判断即返回 `0`，包括报告 `unknown` 的情况。文件不存在或无法读取时返回 `1`。回归测试可同时比较检测前后的文件字节。

## 用法错误样例

| 调用 | 标准错误应指出的问题 |
| --- | --- |
| `.\DevCaddy.exe unknown` | 未知模块 |
| `.\DevCaddy.exe json` | 缺少子命令 |
| `.\DevCaddy.exe json pretty` | 未知子命令 |
| `.\DevCaddy.exe json format` | 缺少 `--input` |
| `.\DevCaddy.exe json format --input` | 缺少 `--input` 的值 |
| `.\DevCaddy.exe json format --input "示例 文件.json" --indent 4` | 未知选项 `--indent` |
| `.\DevCaddy.exe encoding bytes --text "中"` | 缺少 `--target` |
| `.\DevCaddy.exe uuid generate --count 1 --count 3` | 重复指定 `--count` |
| `.\DevCaddy.exe file-encoding detect --input -` | 此命令要求文件路径 |
| `.\DevCaddy.exe --help --version` | 全局选项须单独调用 |

以上调用均返回 `2`，`stdout` 为空，且保持命令行模式。

在 PowerShell 中可分开重定向两条标准流。下例的 `result.txt` 为空，`error.txt` 记录缺少 `--input` 的诊断，退出码为 `2`。

```powershell
.\DevCaddy.exe json format > result.txt 2> error.txt
$LASTEXITCODE
```

## 将示例用于测试

- **单元测试**使用示例中的参数数组、输入文本或文件字节，检查参数解析和工具核心结果。可断言 JSON 语义与缩进、编码字节数、UUID 版本和变体、SHA-256 向量、BOM 与不确定样本。
- **命令行回归测试**启动实际可执行文件，分别捕获 `stdout`、`stderr` 和退出码。覆盖帮助和版本、成功结果、用法错误、执行失败、中文及含空格的路径、空文本参数、标准输入和重定向。
- **Windows 桌面冒烟测试**从资源管理器双击同一个可执行文件，确认主窗口打开并可正常关闭。观察启动到退出期间是否出现控制台窗口，包括一闪而过的窗口。 [M00 启动验收](../plan/DevCaddy-milestone-plan-v0.1.md#m00--打通-cmake双模式启动与最小工具壳)

## 待确认的接口细节

| 事项 | 待确认内容 |
| --- | --- |
| Windows 启动方式 | 同一可执行文件怎样兼顾双击时无控制台窗口与终端调用时的同步执行、标准流和退出码 |
| JSON 输入 | 是否接受带 UTF-8 BOM 的输入文件和标准输入 |
| 字符串编码 | 是否纳入 GBK、GB18030，以及纳入时的编码标识和不可表示字符样本 |
| UUID | GUI 与 CLI 共用的数量上限具体取值 |
| 摘要 | 是否纳入文件 SHA-256 和 MD5。纳入后再确定相应子命令、输入选项和测试向量 |
| 文件编码检测 | 支持的候选范围、候选排序，以及如何判定短样本、混合编码和二进制样本并报告依据 |
