# Fork Notice, Credits & Progress (`lakemonth/ios-hyper`)

本仓库是基于 [`melvincarroz/ios-hyper`](https://github.com/melvincarroz/ios-hyper) 的个人维护分支（Xiaomi 17 Pro Max / `popsicle` / SM8850），用于记录充电协议调试、系统崩溃修复以及配套 HyperOS Root 工具箱 APK 的持续迭代。

- **Fork 维护与 Android 工具箱署名**：**Miles**（[`lakemonth/ios-hyper`](https://github.com/lakemonth/ios-hyper)）
- **基线同步点**：上游 `melvincarroz/ios-hyper`（`main` @ `1d7ffdf` + `signin-url` @ `d140bc3`）与 `jiuyan660/ios-hyper`（`main` @ `0b73340`）
- **最近更新日期**：2026-12-25（`new17` 与 `9.7V 3.8A` 快充实测同步版）

---

## 1. 开源借用声明与致谢名单（Attribution & Credits）

本项目的工作建立在以下开源仓库与贡献者的成果之上，特此致谢：

1. **[`chashaochang/nx789j-hackios`](https://github.com/chashaochang/nx789j-hackios)**
   - 参考了高通平台移植经验、电源/系统调优思路与相关生态适配方案。
2. **[`melvincarroz/ios-hyper`](https://github.com/melvincarroz/ios-hyper)**
   - 本仓库直接上游基线，提供 Xiaomi 17 Pro Max (`popsicle` / SM8850) 运行 iOS 27 的核心内核、驱动、构建系统与双系统切换基础框架。
3. **[`jiuyan660/ios-hyper`](https://github.com/jiuyan660/ios-hyper)**
   - 融合了 `main` 分支（`3be9755`、`0c1f247`、`0b73340`）的移植与修复：Wi-Fi 160 MHz (`Peach*`)、SM8850 省电调度、双系统互切（`IOSHNEXTios`）、FFmpeg VP9/AV1 软解、音频插件、`RedwoodEdgeBack`、天气样式修复、相机重入保护、通话 UI 基础实现，以及 **SM8850 真有线 Apple USB Mode 1（`0x05AC:0x12A8`）+ `hakios-usbmuxd` + iOS 27 `lockdownd` 修复**。

> **合规声明**
> - 本仓库**不包含** Apple IPSW、个人设备密钥、从手机提取的私有固件（`fw-camera/` 等）、`sm8850_adsp_*.h` 校准头文件、`ios-hyper.conf` 或签名私钥（`debug.keystore`）。
> - 本仓库代码改动仅限学习、研究与个人真机调试，所有借用代码与思路均归原作者及原项目所有，请遵守上游仓库原有许可证条款。

---

## 2. 当前可用进度（基于实机日志 `new7`–`new16` 与用户真机确认）

| 模块 | 状态 | 说明与实测数据 |
| :--- | :--- | :--- |
| **Type-C PD/PPS `2:1` 电荷泵** | ✅ 实机稳跑 **~37 W**（Stage B 已合入） | `new16` 证实 `r11=0` 零故障：**`eff=3790 mA` / `vbus=8883 mV`，电池净入电 `28.74 W`（`6659 mA @ 4316 mV`，`31°C`）**（`r=103` 曾现 1 次 `CP_EXIT(chg_en dropped)`）；Stage B（`BUS_OCP=5.5 A`、`fastchg_cp_ma=4800`）已刷入实测 `9.7V / 3.8A ≈ 37 W`（约 2 min，未明显拉高，后续待抓日志复核 `vmax`/`bma`/`CP_EXIT`）。 |
| **有线快充（`MDY-10-EX` USB-A 45W）** | ✅ `9V` 已实机验证 / 🟡 `12V` 待测 | 稳跑 **25.17–25.22 W**（`8468 mV × 2972 mA`, `type=4 sts=4 pd=10`），入电芯峰值电流 `3961 mA`；`QC 12V` 探测（`fastchg_qc12=1`）待低电量 40–60% 实测。 |
| **无线充电 RX（`nu1671@34`）** | 🟡 遥测已验证，清中断待实测 | `new8`/`new9` 已抓到 ~5 W（`11 V × 0.45 A`）并在约 1 分钟后断开，锁定 `INT_LO` (`0x20` bit 0) 未清中断。`wls_clr=1` 与 1 s 轮询已编译进镜像，待放无线板验证。 |
| **Apple USB Mode 1（`0x05AC:0x12A8`）** | ✅ 已实机验证 | 融合 `jiuyan660/ios-hyper` `0b73340` 并修复 `root26-darwin.sh` 中 `/hakios/bin/sh` → `/var/jb/bin/sh`；Windows 识别 `VID_05AC&PID_12A8`、`usbmuxd` 配对成功，**已可在 iOS 运行下通过 `com.apple.syslog_relay` 实时直读 `kernel.development[0]` 与系统日志**。 |
| **Wi-Fi（`PDCN` / 失联断开 / `Ten1233`）** | ✅ `PDCN` 已通 / 🟡 `Ten1233` 待查 | `PeachHtt 0x05` 已实机验证 `PDCN` 正常；已合入 30 s 失联/弱信号看门狗（`pk.c`）与 `case 29` `DEAUTH` + `set_join failed` 诊断（`apple80211.c`）。`new17` 实测 `Ten1233`（WPA+WPA2 混合）在 `wifid` 用户态 `_performAssociation` 即返回 `-3903`（未进入内核 `set_join`）且 `GET 29` 返回 `-1`，待后续专项排查。 |
| **截图预览与 Markup（`HakiosMetal`）** | ✅ 已实机验证 | 合并 `origin/main` `1d7ffdf`（`HM_SHOWN` 加入 `ScreenshotServicesService,MarkupPrivateExtension,`）并重编 `metal27.sh`；用户实测截图预览正常、不再闪烁/闪退。 |
| **相机与显示管线（三轮优化 + `TU_CACHED_MAP=1`）** | ✅ 已实机验证大幅提速 | `new14` 实测 `copy out` `12.9–17.8 ms -> 0.3 ms`（25–30×）、相机下显示 `109–120 fps`、`frames to the panel` `53.5 -> 20.5 s / 30 s`（-62%）、`cameracaptured` `kCFNull` 崩溃 `0`。 |
| **电量计校准（`bq27z561`）** | ✅ 已实机审计真实一致 | `new17` 交叉核查：`bq27z561` 实报 `70%` / `rm=4706/6812 mAh (69.08%)`、`4092->4021 mV`、`cyc=44`，背屏 `70%`，`IOPMPowerSource` `69%`，HyperOS 重启后 `70%` / `4037 mV` / `cyc=44`，确认非假电量/非偏移补丁。 |
| **通话全屏 UI（`InCallService`）& 删除键** | ✅ 已实机验证 | 修复 `requestFullScreenSpringBoardPresentationWithCompletion:` 崩溃（统一为上游 `^(__unused BOOL done) { }` 签名），补齐拨号删除键布局；崩溃次数 `0`。（灵动岛最小化/恢复待补测。） |
| **`ScreenTimeAgent` CPU 占用** | ✅ 已实机验证 | 默认禁用（可通过 `ENABLE_SCREENTIME=1` 开启），`new10`–`new15` 均为 `0` 条。 |
| **AppStore 中国大陆区** | 🟡 已排除 `groupings/` 强改，待测 | 已修复畸形 `94,29 -> 143465-19,29`、重写 `/v1/{editorial,catalog,recommendations}/us -> /cn`（本轮排除 `^/v1/editorial/us/groupings/` 避免数字 grouping ID 在国区 `404`）；Arcade 在国区本身不可用，应用页待复测。 |
| **Apple 账号登录验证码地址（`anisette_url.txt`）** | 🟡 已合并，待测 | 已合并 `origin/signin-url` `d140bc3`（修正 `var.skel` 源路径 `/var/hakios_sapd/anisette_url.txt`）。 |
| **Siri** | ❌ 当前不可用 | 本地 WSL 构建环境缺少 `external/anisette-deps` 静态库，回退至桩实现。 |
| **HyperOS Root 工具箱 APK（`SwitchToIos-v2.6.apk`）** | ✅ 已实机长期验证 | 用户多次实测确认完美可用：安全刷入/备份 `boot_b`、一键切换 iOS 27、8 分类日志导出到 `/sdcard/Documents`、双语/日夜主题/致谢跳转均正常。 |

---

## 3. 2026-12-25 全部提交与改动清单

按时间从旧到新（基线 `5de1690` 之上）：

| Commit | 说明 |
| :--- | :--- |
| `b01f737` | 充电栈：保存 `QC 9V`、Type-C `2:1` PPS Stage A、`nu1671@34` 无线遥测与 PD 适配器身份探测 |
| `4aaae11` | 合并 `jiuyan660/ios-hyper` (`3be9755`, `0c1f247`)，保留本地充电栈与国区 Store 配置 |
| `a79c3ae` | 修复 `InCallService` 传 `nil` completion 崩溃；默认禁用高占用 `ScreenTimeAgent`；`QC 9V` 探测延后 1 轮（`!edge`）解开 `1734 mA` 限流墙（解锁 `25.2 W`） |
| `f1c85d9` | 新增 `nu1671` 中断清除序列（`wls_clr=1`）与受控单次 `QC 12V` 探测（`fastchg_qc12=1`） |
| `bc7d951` | 修复 XNU 内核 `soccp.c` 中 `strstr` 未声明问题（改为 `strnstr`） |
| `e84cd84` | `SwitchToIos` Android 工具箱升级至 **v2.0**（`boot_b` 安全刷写 + 8 分类日志查看器） |
| `1cb6d49` | **v2.1**：内置 `IOSHNEXTios` 切换引擎（脱离外部 `restart-to-ios.sh`）与 App 自诊断日志导出 |
| `7619c2b` | **v2.2**：改用块对齐 `dd bs=1M skip=8` 读取 `IOSHBOOT` 魔数 |
| `fe4785f` | **v2.3**：直接按十六进制校验 `IOSHBOOT`（`494f5348424f4f54`）并记录 `dd` 诊断信息（**实机可用**） |
| `ea5db8d` | **v2.4**：日志默认导出至 `/sdcard/Documents`；顶部 **Miles** 署名徽章；中/英双语自适应；按钮精简为「`从 Download 选`」与圆角/水波纹优化；顶部刷新旁新增日/夜主题切换；底部 GitHub 致谢卡片 |
| `84130d5` | **v2.5**：修复 `v2.4` 在 `setContentView()` 前调用 `getInsetsController()` 导致的启动闪退，并增加启动异常兜底堆栈页 |
| `34676aa` | **v2.6**：调整 APK 与 `FORK_NOTICE.md` 致谢名单 |
| `9a9dab4` | **v2.6**：恢复 `jiuyan660/ios-hyper` 至 APK 与 `FORK_NOTICE.md` 致谢名单（版本号保持 `v2.6`；已实机多次验证完美可用） |
| `3a504c1` | 充电：修复无线 15 s 轮询/3 min 日志缺口、新增 `QC12` 延迟与保护、强化 `cp2to1` 退出与 `bq` 校验 |
| `3dfb50e` | 商店与拨号：拦截畸形 `94,29 -> 143465-19,29`、详情页本地化、补齐拨号删除键布局 |
| `9671f97` | 充电：`pd_type` 变化时重读 PD PDO 并记录至 `chg_hist` |
| `4a935ab` | 商店：国区 storefront 下重写 `/v1/{editorial,catalog}/us -> /cn` |
| `43c216a` | 合并 `jiuyan660/ios-hyper`（`0b73340`）：SM8850 Apple USB Mode 1 + `hakios-usbmuxd` + iOS 27 `lockdownd` 修复 |
| `8e39680` | 合并 `melvincarroz/ios-hyper`（`1d7ffdf`）：通话页 `^(__unused BOOL done) { }` + 截图/Markup Metal 列表 |
| `c5414c6` | 合并 `melvincarroz/ios-hyper`（`d140bc3`）：修复 `var.skel` 中 `anisette_url.txt` 源路径 |
| `9d8bb90` | 整合相机三轮优化 + `TU_CACHED_MAP=1` + `kCFNull` 防护、`sc8585` `REG_05=0x2e`（`11.9V/5.0V`）、AppStore `/v1/recommendations/cn` + `store-lang-cache-v3` |
| `0e76e66` | `new15` 四项根因修复并真机验证：USB `usb-autostart.sh` 改 `/var/jb/bin/sh`、`cp2to1` 改用 `eff_ibus_ma = ibus_ma + raw[0]*1.875`（息屏实测 **`10V / 3.7A` ≈ 37 W**）、`PeachHtt.c` 放行 4 字节 `HTT_T2H_MSG_TYPE_RX_ADDBA (0x05)`（Wi-Fi 正常）；重编 `HakiosMetal`（截图预览正常） |
| `e5fd8a6` | 更新 `FORK_NOTICE.md`（`new16` 验证结果） |
| *(本次)* | Wi-Fi 失联看门狗（`pk.c`）、`case 29` `DEAUTH` + `set_join failed`（`apple80211.c`）、PD/PPS `2:1` Stage B（`vbat.c` `BUS_OCP=5.5 A` / `soccp.c` `fastchg_cp_ma=4800`）、AppStore 排除 `^/v1/editorial/us/groupings/`（`hakios_get.m`）；同步 `new17` 电量审计与 `Ten1233` `-3903` 分析 |

---

## 4. 配套 APK 下载与校验

仓库内附带已签名的最新 APK：

- **路径**：`tools/ios-hyper/switch-os/android/releases/SwitchToIos-v2.6.apk`
- **版本**：`v2.6`（`versionCode=8`，`45,621 B`，APK Signature Scheme v3，`minSdk=31`，`targetSdk=34`）
- **SHA-256**：`0e8456792f4ab9b2abf0ff4afed5813e58c0803adbc36794b1a2b76fd44ab126`
- **校验文件**：`tools/ios-hyper/switch-os/android/releases/SHA256SUMS`

> **刷写安全提示**：工具箱仅在 `ro.boot.slot_suffix=_a` 且校验通过（`96 MiB`、`IOSHBOOT` 魔数、`SHA-256`）时才会备份并写入 `boot_b`，刷后自动全盘回读校验；`system27.apfs` 当前仅提供只读检查。

---

## 5. 排除在 Git 之外的本地文件

为避免泄露私钥、厂商固件或构建垃圾，以下本地内容已明确排除在提交之外：
- `tools/ios-hyper/switch-os/android/debug.keystore`（本地调试签名私钥）
- `tools/ios-hyper/switch-os/android/out/`（APK 构建中间产物）
- `fw-camera/`（相机固件相关本地目录）
- `kernel/overlay/bsd/kern/ubc_subr.c`、`kernel/overlay/bsd/sys/`（本地临时文件）

---

## 6. 后续待办

- [x] ~~实机安装验证 `SwitchToIos-v2.6.apk`（双语、日/夜切换、文档导出、致谢跳转与无闪退）~~（多次测试全部正常）
- [x] ~~接入 Type-C PD/PPS 充电头实测 `2:1` 电荷泵 Stage A（目标 `36–40 W`）~~（息屏实测 `10V / 3.7A` ≈ 37 W，亮屏 `9.1V / 2.7A` ≈ 24.6 W）
- [x] ~~验证 SM8850 Apple USB Mode 1（`0x05AC:0x12A8`）与 iOS 实时 `syslog_relay` 日志直读~~（已实测跑通）
- [x] ~~验证 Wi-Fi `PDCN` 连接（`HTT 0x05`）与截图预览/Markup（`HakiosMetal`）~~（均已实测正常）
- [x] ~~提取 `ios-log-new16.bin` 复核 `10V / 3.7A` 全程 `r11` / `btc` / `cp=` / `eff=`~~（已确认 `r11=0`, `eff=3790 mA`, `28.74 W` 净入电, `31°C`；`r=103` 出现 1 次 `CP_EXIT(chg_en dropped)`）
- [x] ~~审查 `new17` 电量真实性~~（`bq27z561` 实读 `69–70%` / `cyc=44` vs HyperOS `70%` / `cyc=44`）
- [ ] 拉取 Stage B `9.7V / 3.8A`（≈ 37 W）实测日志，定位未拉至 `45–48 W` 的具体门限（`vmax`/`bma`/`CP_EXIT`/`pps5_max_ma`）
- [ ] 排查 `Ten1233`（WPA+WPA2 混合）在 `wifid` `_performAssociation` 报 `-3903`（未进内核 `set_join`）及 `GET 29` 返回 `-1`
- [ ] 复测 AppStore「应用」页（`groupings/` 排除强改后）与离开 `PDCN` >30 s 自动断链
- [ ] 低电量（40–60%）下实测 `MDY-10-EX` 的 `QC 12V` 探测日志，以及无线充电板 `nu1671` `wc=` 清中断日志
- [ ] 补测通话时灵动岛最小化/点击返回行为，以及相机录像与回放日志
