# 后续添加 Ubuntu Touch

目前磁盘尾部保留约 **14.5 GiB 未分配空间**，可在不再次缩小 Fedora 的情况下创建 Ubuntu Touch 分区。

## 建议布局

根据最终刷机包大小调整，初始建议：

| 名称 | 建议大小 | 用途 |
|---|---:|---|
| `ubuntu-boot` | 64～128 MiB | Ubuntu Touch 的 Android boot.img |
| `ubuntu-root` | 12～14 GiB | Ubuntu Touch 根文件系统或外层 userdata |

如果包内包含较大的 Android system/vendor 镜像，应适当增加根分区；若保留当前空闲空间不足，再重新评估分配，而不是覆盖现有系统。

## 刷机包需要满足的条件

- 明确支持 `dumpling`（一加 5T），不能只凭包名判断。
- 不执行 `fastboot -w`、全盘整格式化或覆盖 `boot`/`userdata` 的安装脚本。
- 启动镜像与根文件系统配套，包含正确的内核、initramfs 和 DTB。
- 根分区定位不硬编码为 `/dev/sda13` 或其他系统的分区。
- 允许指定独立根分区，例如 `ubuntu-root`。
- 不默认修改其他系统的 `/etc/fstab`、vendor 或启动镜像。

## 接入选择器

将启动镜像写入 `ubuntu-boot` 后，在 `bootdef.c` 中增加菜单项：

- `mode = BOOT_EFI`
- `efi_fv_guid = 7b4c2f10-3f8c-4c0a-9f76-0dd51f0c0a01`
- `options = ubuntu-boot`

重新构建选择器并写入 `recovery`。选择 Ubuntu Touch 时，`OsSelectApp` 会把 `ubuntu-boot` 的镜像复制到 `boot`，然后由原 Qualcomm LK 启动。

## 验证顺序

1. 离线解包并确认设备代号、镜像格式和安装脚本。
2. 确认 initramfs 的根分区路径，不指向 Fedora、Sailfish 或 LuneOS。
3. 先通过原 LK 临时启动 Ubuntu Touch，验证包本身可用。
4. 再添加到选择器，验证 Ubuntu Touch 能启动。
5. 最后验证其余三个系统仍然可以切换，避免菜单修改影响现有系统。
