# DevCaddy
A lightweight, extensible C++ desktop toolbox for everyday development tasks, built with CMake and Dear ImGui

[命令行使用手册（接口草案）](docs/DevCaddy-cli-manual.md)

## 命令层级配置

每条 `cmd` 定义都必须填写 `head.parent`。唯一的根命令使用 `"parent": null`，其他命令填写一个父命令的 `id`。例如，`md5_encode` 使用 `"parent": "md5_root"`。旧版 `parents` 数组不再支持。

子命令可以先于父命令注册。所有命令必须组成一棵树，缺少父命令、存在多个根或循环引用时，注册仓库不会导出不完整的命令树。修改命令定义时，请同步更新[内置配置](src/core/cmd/cmd_def_config.h)和[示例配置](docs/cmd.json)。

## Windows 构建

需要 Git、CMake 3.28 或更高版本、Ninja 和 Visual Studio 2022 的“使用 C++ 的桌面开发”工作负载。默认测试还需要 Python 3 和 venv。

在 VS 2022 的 x64 Native Tools Command Prompt 中进入项目根目录，执行以下命令完成 Debug 配置、编译和测试。

```bat
cmake --workflow --preset windows-debug
```

也可以用 VS Code 打开项目，使用 CMake Tools 选择 `windows-debug` 或 `windows-release` 预设并构建。首次配置需要联网，下载和编译依赖可能需要几分钟。如果已有接入 vcpkg 之前的构建目录，先运行一次 `cmake --preset windows-debug --fresh` 刷新配置缓存。

### 安装和运行

```bat
cmake --install out/build/windows-debug --prefix out/install/windows-debug
out\install\windows-debug\bin\DevCaddy.exe
```

### 依赖管理

- CMake 在 `project()` 前按 [vcpkg.json](vcpkg.json) 的 `builtin-baseline` 获取 vcpkg。Windows 下自动下载并校验微软发布的 `vcpkg.exe`，Debug 和 Release 共用 `out/vcpkg/` 下的工具。无需手动安装 vcpkg、设置 `VCPKG_ROOT` 或修改系统 `PATH`。
- vcpkg 将清单中的库安装到各自构建目录的 `vcpkg_installed/`。Windows 预设用 `x64-windows-static-md` 静态链接 OpenSSL，使用动态 MSVC 运行库。其他已有依赖继续由 FetchContent 管理。
- 新增 vcpkg 库时，在清单的 `dependencies` 中声明，再在使用它的 CMake 目标上配置 `find_package` 和 `target_link_libraries`。更新基线时，同步核对 [SetupVcpkg.cmake](cmake/SetupVcpkg.cmake) 中的 Windows 工具版本和 SHA-256，并用 `--fresh` 重新配置。
