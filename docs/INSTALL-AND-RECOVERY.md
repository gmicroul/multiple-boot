# 安装与恢复

## 前置条件

- 一加 5T（`dumpling`），bootloader 已解锁。
- 已备份原 Fedora `boot.img` 和原 recovery。
- 三个系统及其启动、根分区已按 README 中的布局创建。
- 电脑已安装可用的 `fastboot`。

以下命令中的路径均相对于项目工作目录。

## 备份

当前验证过的备份：

```text
backups/fedora-original/boot.img
backups/pre-multiboot/recovery.img
```

原始 Fedora 启动镜像的 SHA-256：

```text
eb5af70e36e896a367be0dbe7d856e7eaf959a95f333148c419cd156803c8761
```

原始 recovery 的 SHA-256：

```text
5d48bb7f6fece90d11e01e3d71d271adc15963dbd49d33983de16a9a4b1db4e8
```

如设备上已有数据，请先用 TWRP/ADB 或其他只读方式自行备份，不要直接覆盖。

## 安装多系统选择器

将 UEFI 选择器写入 `recovery`：

```bash
fastboot flash recovery images/recovery-dumpling-osselect.img
```

如需让正常开机默认进入 Fedora，可将原 Fedora 镜像写入 `boot`：

```bash
fastboot flash boot backups/fedora-original/boot.img
```

然后正常重启，或在 bootloader 中选择 `RECOVERY` 进入选择器。

**不要执行以下命令：**

```bash
fastboot flash boot images/recovery-dumpling-osselect.img
```

`boot` 应保存待启动的操作系统，而不是选择器。

## 恢复原始状态

### 恢复原 recovery

```bash
fastboot flash recovery backups/pre-multiboot/recovery.img
```

### 恢复原 Fedora 启动镜像

```bash
fastboot flash boot backups/fedora-original/boot.img
```

### 仅临时启动 Fedora，不写分区

```bash
fastboot boot backups/fedora-original/boot.img
```

### 重新安装选择器

```bash
fastboot flash recovery images/recovery-dumpling-osselect.img
```

## 已验证状态

- Fedora：经选择器写入 `fedora-boot` 后成功进入桌面。
- Sailfish OS：经选择器写入 `sailfish-boot` 后成功进入初始配置。
- LuneOS：经选择器写入 `luneos-boot` 后成功启动。
- Ubuntu Touch：尚未安装，磁盘尾部保留未分配空间。

## 常见错误

### 菜单返回 bootloader，却没有进入系统

确认选择器写入的是对应系统的 `*-boot` 分区，而不是把 UEFI 写进 `boot`。检查系统启动镜像是否完整、分区名是否匹配。

### Sailfish 提示找不到 data 分区

已验证该设备的根分区设备节点为：

```text
/dev/sda16
```

Sailfish 启动参数应包含：

```text
datapart=/dev/sda16
```

不要使用 `/dev/block/sda16`，当前 Halium initramfs 中没有这个节点。

### 无法进入选择器

可在电脑执行：

```bash
fastboot boot images/recovery-dumpling-osselect.img
```

若 UEFI 菜单中的 `Reboot into bootloader` 不生效，请使用设备按键进入 bootloader，再选择 `RECOVERY`。
