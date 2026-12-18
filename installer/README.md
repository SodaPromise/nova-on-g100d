# NOVA G100D installer: engine and assets

**English** · [简体中文](#zh-cn)


The Python host engine behind both camera routes. It targets Windows x64 with Python 3.12 and the two pinned USB
packages in `requirements.txt`; `ram-card`, `flash-card` and tests need no USB packages or camera.

- `g100d_installer.py` — user entry: RAM install/status/undo, V1.5-gated Flash key staging, RAM/Flash SD card preparation.
- `service.py` — `04DA:2370` service transport (`0x5C` read block, `0x9B` read halfword, `0x9C` write halfword).
- `ram_image.py` — pinned V1.5 addresses, 92-byte Stage-1, 62-halfword plan and allow-list.
- `flash_assets/` — project-signed `key`, `loader`, `restore` containers (Git LFS / Release attachments).
- `flash_manifest.json`, `project_public_key.json` — public hashes, versions and public verification point only.
- `tests/` — hardware-free mock USB, state-machine and card-staging tests.

Run from the repository root:

```powershell
python -B installer/g100d_installer.py --help
python -B installer/tests/test_installer.py
```

Everything technical is explained in [../developer/INSTALLER.md](../developer/INSTALLER.md). The user guide is
[../docs/installation-first-time.md](../docs/installation-first-time.md); route references are
[../docs/ram-mode.md](../docs/ram-mode.md) and [../docs/flash-mode.md](../docs/flash-mode.md).

---

<a id="zh-cn"></a>
# NOVA G100D 安装器：引擎与资源

这是为两条相机路线提供支持的 Python 主机引擎。它面向 Windows x64、Python 3.12，并使用 `requirements.txt` 中固定的两个 USB 软件包；`ram-card`、`flash-card` 和测试不需要 USB 软件包或相机。

- `g100d_installer.py` — 用户入口：RAM 安装/状态查询/撤销、受 V1.5 门控的 Flash 密钥暂存、RAM/Flash SD 卡准备。
- `service.py` — `04DA:2370` 服务传输（`0x5C` 读取块，`0x9B` 读取半字，`0x9C` 写入半字）。
- `ram_image.py` — 固定的 V1.5 地址、92 字节 Stage-1、62 半字计划与允许列表。
- `flash_assets/` — 由项目签名的 `key`、`loader`、`restore` 容器（Git LFS / Release 附件）。
- `flash_manifest.json`、`project_public_key.json` — 仅包含公开哈希、版本和公开验证点。
- `tests/` — 无硬件的模拟 USB、状态机与制卡暂存测试。

在仓库根目录中运行：

```powershell
python -B installer/g100d_installer.py --help
python -B installer/tests/test_installer.py
```

所有技术内容均在 [../developer/INSTALLER.md](../developer/INSTALLER.md) 中说明。用户指南是 [../docs/installation-first-time.md](../docs/installation-first-time.md)；路线参考见 [../docs/ram-mode.md](../docs/ram-mode.md) 和 [../docs/flash-mode.md](../docs/flash-mode.md)。

