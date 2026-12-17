# OnePlus 5T 多系统启动（Fedora / Sailfish OS / LuneOS）

本项目在一加 5T（`dumpling`，MSM8998）上实现多系统启动。已实测以下系统均可进入桌面或初始配置界面：

- Fedora Linux
- Sailfish OS 5.3.0.10（Tammela）
- LuneOS

后续可为 Ubuntu Touch 预留扩展入口，目前尚未安装。

## 启动架构

一加 5T 没有 A/B 槽位。本项目采用下面的结构，而不是让 UEFI 直接启动所有内核：

```text
recovery 分区：EDK2 UEFI + SimpleInit + OsSelectApp
        │
        │ 用户选择系统
        ▼
将对应的 *-boot 分区中的 Android boot.img 写入 boot 分区
        │
        ▼
自动重启，由原 Qualcomm LK 启动所选系统
```

`boot` 分区保存的是**最近一次选择的系统**，不是 UEFI。正常开机会进入最近选择的系统；需要切换时，在 bootloader 中选择 `RECOVERY` 进入多系统菜单。

Sailfish 使用 Qualcomm Android/Halium 内核。当前 SimpleInit 的直接内核交接与其不兼容，因此三个系统统一通过原 LK 启动，避免对 Android 内核做不受支持的跳转。

## 当前分区布局

设备使用 **4096 字节 GPT 扇区**，修改分区时不能按 512 字节扇区计算。

| 编号 | 名称 | 大小 | 用途 |
|---:|---|---:|---|
| 13 | `userdata` | 76 GiB | Fedora 根文件系统，卷标 `FEDORA_ROOT` |
| 14 | `esp` | 512 MiB | UEFI/SimpleInit 配置 |
| 15 | `sailfish-boot` | 64 MiB | Sailfish 启动镜像 |
| 16 | `sailfish-root` | 12 GiB | Sailfish/Halium 根文件系统 |
| 17 | `luneos-boot` | 64 MiB | LuneOS 启动镜像 |
| 18 | `luneos-root` | 10 GiB | LuneOS 外层 userdata，内含 `rootfs.img` |
| 19 | `fedora-boot` | 64 MiB | Fedora 原始启动镜像 |
| 空闲 | 未分配 | 约 14.5 GiB | 预留给 Ubuntu Touch 或其他系统 |

## 日常使用

1. 在 bootloader 中选择 `RECOVERY`。
2. 等 UEFI/SimpleInit 菜单出现。
3. 用音量上下键选择 Fedora、Sailfish OS 或 LuneOS。
4. 按电源键进入该项，移动到最下面的 `Boot`，再按电源键确认。
5. 选择器写入对应启动镜像并自动重启。
6. 下次正常开机时，进入最近一次选择的系统。

也可以从电脑临时启动选择器：

```bash
fastboot boot images/recovery-dumpling-osselect.img
```

**不要把 UEFI 再刷入 `boot`，否则会覆盖最近选择的系统。**

## 重要文件

| 文件 | 说明 |
|---|---|
| `images/recovery-dumpling-osselect.img` | 可写入 recovery 的多系统选择器 |
| `backups/fedora-original/boot.img` | 原始 Fedora 启动镜像备份 |
| `backups/pre-multiboot/recovery.img` | 原始 recovery 备份 |
| `analysis/sailfish/packed/boot-original-initrd-correct-sda16.img` | 已验证的 Sailfish 启动镜像 |
| `configs/simpleinit.static.uefi.cfg` | SimpleInit 配置参考 |
| `edk2-msm/Platform/RenegadePkg/Application/OsSelectApp/` | 选择器 UEFI 应用源码 |

选择器镜像 SHA-256：

```text
7690b1479ee6073105e60b318606ce1f771304ea9a67d98bb3fe6f1d75a4a4b5
```

已验证的 Sailfish 镜像 SHA-256：

```text
864c5a82118fef60d43115e1702aaf5a7ef4ebe3d2effd2aea20beabcbbe2015
```

## 文档

- [安装与恢复](docs/INSTALL-AND-RECOVERY.md)
- [UEFI 实现与构建](docs/UEFI-IMPLEMENTATION.md)
- [后续添加 Ubuntu Touch](docs/ADDING-UBUNTU-TOUCH.md)

## 注意事项

- 每次切换都会把一个小型启动镜像写入 `boot`，不会重写系统根分区。
- 原 recovery 会被选择器覆盖，安装前必须备份。
- UEFI 菜单中的 `Reboot into bootloader` 在部分测试固件上不可靠，优先使用设备按键或 bootloader 菜单。
- 上传 GitHub 前，不要上传个人备份、日志、编译中间文件或任何 token。仓库根目录的 `.gitignore` 已列出建议排除项。
