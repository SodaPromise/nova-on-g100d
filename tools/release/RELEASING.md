# Releasing NOVA on G100D (maintainer checklist)

**English** · [简体中文](#zh-cn)


This candidate uses preview versioning (`V0.913 Preview`). A source push, a downloadable release and an installer-accepted
release are separate milestones. The V0.913 application and all its implemented functions, including Video, are already
hardware-tested by the maintainer. Do not mark the new host installer or packaged Flash sequence accepted until their
checks are recorded in [`developer/TESTPLAN.md`](../../developer/TESTPLAN.md).

## 1. Candidate review

- [ ] Review the release candidate against the existing public repository. Start from the real public history; never
      push or squash the private development repository, its `out/`, `secrets/`, archives or keys.
- [ ] Keep one top-level `README.md` as the project landing page. User docs live in `docs/`, developer docs in
      `developer/`, installer engine/assets/tests in `installer/`, release metadata in `tools/release/`.
- [ ] Confirm the bilingual `README.md` and every user/developer Markdown document resolve locally and contain both languages. Check no local
      workstation paths, private keys, key backups, decrypted firmware or AES content keys entered the tree.
- [ ] Confirm `src/` no longer exists at root as a duplicate; candidate source is under `developer/src` and simulator
      under `developer/simulator`.

## 2. Build and offline checks

- [ ] Fresh isolated copy of candidate; `python -B developer/src/build_app.py ../nova-main` with supported ARM GCC,
      Pillow and local CJK fonts. Compare BIN with `dist/firmware-v0.913/G100DLDR.BIN`.
- [ ] Expected core BIN: 279,828 B, SHA-256 `a689e068c0a1e47ecc652f3f73fb3ff74b8e9e075cfb370d28bfb1e730b580a2`.
- [ ] Expected optional pack: 721,120 B, SHA-256 `bd14acf9eec5be24b6e6ba1f49c0d7b253ea66fe0b229aa640fe01d9875343a8`.
- [ ] `python -B installer/tests/test_installer.py` passes 17/17.
- [ ] PC simulator functional regression passes with `dist/.../NOVALUTS.BIN` and your separate `TEALORNG.CUB` fixture;
      optional no-pack `--smoke` produces four 960×640 captures.
- [ ] Markdown link checker reports no missing relative target or image.
- [ ] Binary scan confirms no private scalar or AES firmware key in public text/JSON; public key JSON has public
      material only.
- [ ] Confirm the original-firmware decryption key is absent from the tree, history, release assets and CI artifacts;
      research access requests are directed to **sodaxunuo@gmail.com**.

## 3. Package and store large assets

- [ ] `git lfs install` in the public worktree. `.gitattributes` routes `installer/flash_assets/**/*.bin` through LFS.
- [ ] Verify all three containers against [`installer/flash_manifest.json`](../../installer/flash_manifest.json):

  | Package | SHA-256 |
  |---|---|
  | key | `362b4721507ff5942ab5aca05cc4f745c601a84008bb4f3abfe4797c36baedc9` |
  | loader | `8d80a2acaa9c4469bf7cbf7972d583ffea8ae906e151f5ff186afe8c2eb510cc` |
  | restore | `f28827b302a72abb31da747dcfb61c699bc476b236a248bec4dbd70458932a4b` |

- [ ] Stage the three ~100.5 MiB files as LFS pointers, commit, push and verify LFS objects uploaded. Alternatively/
      additionally attach exact copies to a GitHub Release with checksums; never store them as ordinary Git blobs.
- [ ] Fresh clone test without developer workspace: clone, `flash-assets-v1.5.zip` from GitHub Release, confirm actual package size
      and hash, run offline installer tests, `ram-card` and `flash-card` against a temporary directory containing
      `DCIM/` (the card-root guard).
- [ ] Confirm RAM-only clone works without fetching Flash assets; `ram-card`/`ram` must not require them.

## 4. Commit, push and publish preview

- [ ] Update [`CHANGELOG.md`](CHANGELOG.md) date/version and any changed hashes. Archive optional pack data lineage or
      font notices if binary provenance changed.
- [ ] Commit on a clean public worktree. Do not amend or rewrite old public history merely to remove this project's
      unrelated draft files. Tag only after review (for example an explicitly preview tag; current code identifies
      V0.913 Preview).
- [ ] Push branch/commit, upload LFS or Release attachments, check GitHub renders English and Chinese README, logo,
      screenshots, relative links and downloads.
- [ ] Keep release notes accurate: “V0.913 application hardware-tested; new host installer and packaged Flash update
      sequence awaiting hardware acceptance as this exact package” until section 5 is completed.

## 5. Installer hardware acceptance before claiming a packaged route verified

Performed only with the owner's explicit approval for each physical action. Details and pass criteria are in
[`developer/TESTPLAN.md`](../../developer/TESTPLAN.md).

- [ ] RAM R2: A1–A10 recorded on stock V1.5, including Fn4 assigned to AF/AE LOCK, four-session progress/resume,
      normal app startup, removal-of-battery recovery, reactivation and absent/wrong-file fallback. The app features
      themselves already have maintainer hardware acceptance and do not need a second feature sign-off for this list.
- [ ] If publishing Flash as verified: separately approved R3 checks B1–B12, including header 1.51/1.52 updates,
      stock fallback, persistent loader, restore header 1.53 and observed camera version display. Stop immediately on
      any abnormal update/boot.
- [ ] Record actual app/package hashes and results. Update installer status tables from pending to observed evidence,
      then publish the installer-accepted tag/release.

The first push can proceed after sections 1–4 are checked. A public release may remain a clearly labelled preview while
section 5 is open; hiding an unchecked item is not an option.

---

<a id="zh-cn"></a>
# 在 G100D 上发布 NOVA（维护者核对清单）

本候选版本采用预览版版本编号（`V0.913 Preview`）。推送源代码、发布可下载版本和发布已获安装器验收的版本是三个独立的里程碑。维护者已对 V0.913 应用程序及其所有已实现功能（包括 Video）完成实机验收。在相关检查记录到 [`developer/TESTPLAN.md`](../../developer/TESTPLAN.md) 之前，请勿将新的主机安装器或封装 Flash 流程标记为已验收。

## 1. 候选版本审查

- [ ] 对照现有的公共仓库审查发布候选版。从真实的公共历史开始；切勿推送或压缩合并私有开发仓库、其 `out/`、`secrets/`、归档或密钥。
- [ ] 保留一个位于顶层的 `README.md` 作为项目落地页。用户文档位于 `docs/`，开发者文档位于 `developer/`，安装器引擎/资产/测试位于 `installer/`，发布元数据位于 `tools/release/`。
- [ ] 确认双语 `README.md` 以及每一份用户/开发者 Markdown 文档均可在本地解析，并且都包含两种语言。检查代码树中未混入任何本地工作站路径、私钥、密钥备份、解密后的固件或 AES 内容密钥。
- [ ] 确认根目录下不再存在作为重复副本的 `src/`；候选版本的源代码位于 `developer/src`，模拟器位于 `developer/simulator`。

## 2. 构建与离线检查

- [ ] 在全新的隔离副本中进行候选版本检查：使用受支持的 ARM GCC、Pillow 和 本地 CJK 字体运行 `python -B developer/src/build_app.py ../nova-main`。将 BIN 与 `dist/firmware-v0.913/G100DLDR.BIN` 比较。
- [ ] 预期的核心 BIN：279,828 B，SHA-256 `a689e068c0a1e47ecc652f3f73fb3ff74b8e9e075cfb370d28bfb1e730b580a2`。
- [ ] 预期的可选资源包：721,120 B，SHA-256 `bd14acf9eec5be24b6e6ba1f49c0d7b253ea66fe0b229aa640fe01d9875343a8`。
- [ ] `python -B installer/tests/test_installer.py` 通过 17/17。
- [ ] PC 模拟器功能回归测试在使用 `dist/.../NOVALUTS.BIN` 和你单独准备的 `TEALORNG.CUB` 测试夹具时通过；不带资源包的可选 `--smoke` 检查生成四张 960×640 的截取画面。
- [ ] Markdown 链接检查器报告没有缺失的相对目标或图片。
- [ ] 二进制扫描确认公开文本/JSON 中没有私有标量或 AES 固件密钥；公钥 JSON 仅包含公开材料。
- [ ] 确认代码树、历史、发布资产和 CI 产物中均无原厂固件解密密钥；研究用途的获取申请统一引导至 **sodaxunuo@gmail.com**。

## 3. 打包并存储大型资产

- [ ] 在公共工作树中运行 `git lfs install`。`.gitattributes` 将 `installer/flash_assets/**/*.bin` 交给 LFS 管理。
- [ ] 对照 [`installer/flash_manifest.json`](../../installer/flash_manifest.json) 验证全部三个容器：

  | 包 | SHA-256 |
  |---|---|
  | key | `362b4721507ff5942ab5aca05cc4f745c601a84008bb4f3abfe4797c36baedc9` |
  | loader | `8d80a2acaa9c4469bf7cbf7972d583ffea8ae906e151f5ff186afe8c2eb510cc` |
  | restore | `f28827b302a72abb31da747dcfb61c699bc476b236a248bec4dbd70458932a4b` |

- [ ] 将这三个约 100.5 MiB 的文件作为 LFS 指针暂存、提交并推送，然后验证 LFS 对象已上传。另一种做法（或补充做法）是将完全相同的副本连同校验和附加到 GitHub Release；切勿将它们存为普通 Git blob。
- [ ] 在没有开发者工作区的情况下进行全新克隆测试：克隆仓库，运行 从 GitHub Release 下载 `flash-assets-v1.5.zip` 并解压，确认实际的包大小和哈希，运行离线安装器测试，并针对包含 `DCIM/` 的临时目录运行 `ram-card` 和 `flash-card`（卡根目录保护检查）。
- [ ] 确认仅用于 RAM 模式的克隆无需获取 Flash 资产即可正常工作；`ram-card`/`ram` 不得依赖这些资产。

## 4. 提交、推送并发布预览版

- [ ] 更新 [`CHANGELOG.md`](CHANGELOG.md) 中的日期/版本以及任何有变更的哈希。如果二进制来源发生变化，请归档可选资源包的数据来源沿革或字体声明。
- [ ] 在干净的公共工作树上提交。不要仅为移除此项目中无关的草稿文件而修订或重写旧的公共历史。仅在审查后打标签（例如使用明确标注为预览版的标签；当前代码标识为 V0.913 Preview）。
- [ ] 推送分支/提交，上传 LFS 对象或 Release 附件，检查 GitHub 上英文和中文 README、Logo、截图、相对链接及下载的呈现均正常。
- [ ] 在第 5 节完成之前，保持发布说明准确：“V0.913 应用程序已通过实机验收；新的主机安装器和封装 Flash 更新流程仍待作为这一确切发布包完成实机验收。”

## 5. 在宣称封装路线已验证前完成安装器实机验收

每一项实际操作均须事先获得所有者的明确批准后方可执行。详细内容与通过标准见 [`developer/TESTPLAN.md`](../../developer/TESTPLAN.md)。

- [ ] RAM R2：在原厂 V1.5 上记录 A1–A10，包括将 Fn4 分配给 AF/AE LOCK、四会话的进度保存/恢复、应用程序正常启动、取出电池后的恢复、再次激活，以及文件缺失/文件错误时的回退。应用程序功能本身已获维护者实机验收，本清单无需再次签核这些功能。
- [ ] 如果将 Flash 作为已验证路线发布：在另行批准后执行 R3 的 B1–B12 检查，包括标头 1.51/1.52 的更新、回退到原厂版本、持久化加载器、恢复容器的 1.53 标头，以及实际观察到的相机版本显示。更新或启动一旦出现任何异常，立即停止。
- [ ] 记录实际的应用程序/包哈希与结果。将安装器状态表从待定状态更新为依据实测证据的状态，然后发布安装器验收通过的标签/发布版。

第 1–4 节核对完毕后即可进行首次推送。第 5 节尚未完成时，公开发布版可以保持为明确标注的预览版；绝不可隐藏未勾选的项目。
