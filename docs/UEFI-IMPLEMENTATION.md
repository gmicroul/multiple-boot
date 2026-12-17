# UEFI 实现与构建

## 组件

选择器基于 [edk2-porting/edk2-msm](https://github.com/edk2-porting/edk2-msm) 和 SimpleInit，主要包括：

- EDK2 UEFI 固件；
- SimpleInit 图形菜单；
- 一加 5 的 `ButtonsDxe`，用于音量键和电源键操作；
- `KernelFdtDxe`，保留 LK 提供的设备树信息；
- 自定义 `OsSelectApp`，按 GPT 分区名复制 Android 启动镜像并重启。

核心应用位置：

```text
edk2-msm/Platform/RenegadePkg/Application/OsSelectApp/
├── OsSelectApp.c
└── OsSelectApp.inf
```

应用 GUID：

```text
7b4c2f10-3f8c-4c0a-9f76-0dd51f0c0a01
```

## 选择器工作流程

`OsSelectApp` 接收 SimpleInit 传入的分区名，例如：

```text
fedora-boot
sailfish-boot
luneos-boot
```

随后执行：

1. 通过 `EFI_PARTITION_INFO_PROTOCOL` 查找源分区和名为 `boot` 的目标分区；
2. 读取 Android boot image 头；
3. 校验 `ANDROID!` 魔数、页大小和各段长度；
4. 计算实际镜像长度，限制最大 64 MiB；
5. 从源分区读取镜像；
6. 写入 `boot` 并调用 `FlushBlocks`；
7. 冷重启，让原 Qualcomm LK 加载该系统。

启动参数通过 SimpleInit 的 `options` 传递。菜单使用 `BOOT_EFI` 和上述应用 GUID，不使用 Sailfish 的直接 Linux 内核跳转。

## 相关修改

本项目对上游源码的主要修改包括：

- `Platform/Oneplus/msm8998/dumpling.fdf.inc`
  - 添加 cheeseburger 的按键驱动，使菜单可用音量键和电源键操作。
- `Platform/Qualcomm/msm8998/msm8998.fdf`
  - 启用 `KernelFdtDxe`；
  - 加入 `OsSelectApp`。
- `Silicon/Qualcomm/QcomPkg/QcomCommonDsc.inc`
  - 将 `OsSelectApp` 加入组件列表。
- `GPLDrivers/Library/SimpleInit/src/boot/bootdef.c`
  - 添加三个系统的菜单入口和各自的分区参数。
- `GPLDrivers/Library/SimpleInit/src/linux-boot/*`
  - 包含调试期间使用的 GPT/BlockIo 读取、地址处理和错误日志改进。

当前正式切换路径是 `OsSelectApp`，不是 SimpleInit 的直接 Linux 启动。

## 构建环境

上游构建需要：

- AArch64 GCC 交叉工具链；
- Clang/LLVM；
- EDK2 子模块；
- GNU make、Python 3；
- gettext (`msgfmt`)；
- `abootimg`。

本项目在 Linux/AArch64 主机上使用项目内的 LLVM 工具目录。若工具路径与当前环境相同，可执行：

```bash
PATH="/home/user/multiple-boot/tools/llvm/bin:$PATH" \
CLANG38_BIN="/home/user/multiple-boot/tools/llvm/bin/" \
LD_LIBRARY_PATH="/home/user/multiple-boot/tools/llvm/root/usr/lib/aarch64-linux-gnu" \
MAX_CONCURRENT_THREAD_NUMBER=2 \
./build.sh \
  --device dumpling \
  --outputdir "/home/user/multiple-boot/build-local" \
  --skip-rootfs-gen
```

在其他主机上，直接使用已安装的工具链，或将上述路径改成实际路径。

## 生成选择器

构建成功后：

```bash
cp build-local/boot-dumpling.img images/recovery-dumpling-osselect.img
sha256sum images/recovery-dumpling-osselect.img
```

当前已验证镜像的 SHA-256：

```text
7690b1479ee6073105e60b318606ce1f771304ea9a67d98bb3fe6f1d75a4a4b5
```

## 上传建议

建议上传：

- 文档；
- `OsSelectApp` 源码；
- SimpleInit 和设备配置的修改；
- 必要的构建配置。

不建议上传：

- `backups/` 中的设备备份；
- `build-local/` 中的编译中间文件；
- `logs/` 中的调试日志；
- 本地 LLVM 和其他工具包；
- 大型解包目录；
- GitHub token、代理凭据或其他本地敏感信息。
