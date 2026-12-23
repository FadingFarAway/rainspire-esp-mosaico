# 雨钟塔 · Rainspire

**简体中文**　·　[English](README.en.md)　·　[日本語](README.ja.md)

**ESP-Mosaico 上的原创 2.5D 爬塔 RPG**　·　12 层　·　3 种结局　·　中英日三语界面与字幕　·　日语配音

Climb twelve floors to deliver a letter addressed to you.<br>
自分宛ての手紙を届けるため、十二階建ての時計塔を登る。

[下载开发板固件](https://github.com/FadingFarAway/rainspire-esp-mosaico/releases/latest)　·　[安装与更新](#安装与更新)　·　[本地构建](#本地构建)

> 南巷七号，收信人阿澄。<br>
> 邮差看着信封上自己的名字。离午夜只剩一分钟，城里却已经响过了十二声钟。

<p>
  <img src="docs/title.png" alt="雨港钟楼前的阿澄" width="32%">
  <img src="docs/rain.png" alt="第一层雨巷门廊，钥匙、雨滴灵和钟匠" width="32%">
  <img src="docs/clash.png" alt="阿澄与雨滴灵交锋" width="32%">
</p>

画面来自开发板版的 480 × 480 RGB565 帧缓冲。所有场景都实时绘制，人物、装备、雨滴、积水上的光和身后的钟楼会各自动起来。

## 1.1.9 · 选择语言

点标题页右上角的[地球按钮](docs/language.png)，选择 **简体中文、English 或 日本語**。用方向键时，从标题页第一项按上，再按确认。游戏中也可以打开「菜单 → 语言」。切换后立即生效，重启后保留选择。旧存档首次打开时使用简体中文，日语配音保持不变。

在地图上，打不过的敌人会标红并带有叹号。强化后标记会随之更新。菜单列出了三色钥匙和合成材料的数量。遇敌后，阿澄踏步出剑，在对手反扑后跃起收招。双方血条随命中变化，无伤时显示「格挡」。

## 第一封信

从雨巷门廊出发。先找钟匠问路，再去左边取黄钥匙。热茶补充体力，磨刀石加攻击，铜扣加防御。每次交锋都会消耗不同的体力，走错一步可以撤销。

- **送信与选择**　跟随钟匠和渡船人的委托穿过雨港、炉心和月塔。找到残信，修好怀表，便能回到去过的驿站。
- **装备与合成**　第二层会收到第一份材料。选一件装备，或把材料留给后面的配方。武器、披肩和饰品会穿在主角身上，工坊里可以转身试穿。
- **天气与声音**　风向和降水强度随时间变化。雨港有阵雨与雷光，炉心有余烬，月塔会卷起风雪。46 段日语合成对白配中文字幕，四段配乐和 13 种音效均在本地播放。无需联网。

## 怎么玩

| 操作 | 触屏或按键 |
| --- | --- |
| 移动 | 点主角身旁的地面，或在地图上向上、下、左、右滑动。一次滑动只走一格，按住或折返也不会连续走。 |
| 对话、拾取、开门、换层 | 走向目标格。点对话继续，点右上角跳过本段。 |
| 战斗 | 走向敌人，能打赢就自动开战。无法破防或体力不足时留在原地，显示还差多少，不扣体力。 |
| 工坊、残信、撤销 | 点底栏的钥匙、信封或「撤销」。当次运行中最多回退 128 步。 |
| 菜单 | 点右下角「菜单」或按核心板 AI 侧键。可切换语言、声音、战斗速度、光效和振动。 |
| 双键互动板 | 左键返回，右键确认，触屏移动。 |
| 摇杆板 | 先绕外圈再松手回中。推杆移动，1 或 B 确认，2 返回，3 撤销，4 菜单。 |
| 矩阵板 | 前三行依次为「撤销／上／菜单」「左／确认／右」「返回／下／确认」。 |

接入多块扩展板时依次优先选择摇杆、矩阵键盘和双键互动板。没有识别到模块时仍可触屏。矩阵板默认按 4×4 扫描，描述中明确标注 3×3 时使用小矩阵。

<p>
  <img src="docs/snow.png" alt="风雪中的门廊" width="32%">
  <img src="docs/warning.png" alt="体力不足时留在地图上并显示具体缺口" width="32%">
  <img src="docs/menu.png" alt="振动和光效可以单独设置" width="32%">
</p>

移动、拾取、开锁、战斗命中和遇敌提醒有不同长度的振动。对闪光敏感时可切换至「光效 · 柔和」。游戏在重要事件、换层和打开菜单时保存，进度写入开发板本地 NVS。选「存档并返回标题」后可进入「返回设备目录」。

## 安装与更新

**安装会替换当前主应用。** 请先确认设备与下表一致，并按需备份原应用。发布包是本地构建的未签名 ESP-Iris 更新包，仅适用于允许本地更新的相应设备。

| 项目 | 要求 |
| --- | --- |
| 主板 | ESP-Mosaico，ESP32-S31，16 MiB Flash，32 MiB PSRAM |
| 显示与音频 | CO5300 480 × 480 触屏，ES8311 |
| 固件契约 | `esp-mosaico/v2`，Recovery ABI 2，Vibe Mode ≥ 0.3.0 |
| 应用分区 | `main_app` 从 `0x210000` 开始，容量 `0xDF0000` |
| 分区表 SHA-256 | `8d28cdded305dd5f31c4a2aec315e4577e8e55f8ade887775d543306e6eb59a6` |

1. 在 [Releases](https://github.com/FadingFarAway/rainspire-esp-mosaico/releases/latest) 下载 `rainspire.irisfw` 和 `rainspire.irisfw.sha256`，在下载目录运行 `shasum -a 256 -c rainspire.irisfw.sha256`。
2. 使用 USB 数据线连接开发板，首次安装请进入 Vibe Mode。核对产品和分区表。旧版小容量应用布局需要先参考[官方恢复指南](https://github.com/esp-mosaico/esp-mosaico-utils/blob/main/mosaico-tools/docs/recovery.md)，请勿在布局不符的设备上直接刷入。
3. 通过 [Mosaico Tools 的 ESP-Iris 更新流程](https://github.com/esp-mosaico/esp-mosaico-utils/blob/main/mosaico-tools/docs/device-operations.md) 选择目标设备并导入更新包。只有一台兼容板连接时，在已配置的官方工具环境中可使用以下命令，路径改为实际下载位置。

```sh
python mosaico.py iris system-update --bundle /path/to/rainspire.irisfw
```

等待写入、自动重启及健康检查完成。请勿将 `.irisfw` 当作裸 Flash 镜像写入。开发板运行本游戏时保留 ESP-Iris USB 维护接口，后续可从电脑请求进入 Vibe Mode。

## 本地构建

使用 C++17、ESP-IDF 6.2 预览工具链及 ESP32-S31 支持包。下列命令对应 macOS 的本地 SDK 工作目录。仓库提供游戏源码与已打包资源，SDK、工具链及 Espressif 依赖需单独准备。

| `RAIN_SDK` 下的目录或文件 | 内容 |
| --- | --- |
| `idf/`、`esp-tools/`、`env/`、`idfexport.sh` | ESP-IDF、工具链、Python 环境与导出脚本 |
| `bsp/` | [esp-mosaico-bsp](https://github.com/esp-mosaico/esp-mosaico-bsp)，测试修订 `22db95359342` |
| `vendor/` | [esp-mosaico-utils](https://github.com/esp-mosaico/esp-mosaico-utils)，测试修订 `6dd969546739`，包含 ESP-Iris 和 mosaico-tools |
| `.venv/` | 能运行 ESP-Iris 工具及串口客户端的 Python 环境 |

```sh
export RAIN_SDK="$HOME/esp/mosaico"
./device/test.sh
./device/build.sh
python3 -B device/verify.py --assets assets/rain.bin
```

`device/components.lock` 记录依赖的缓存版本。首次构建会从本机 Espressif Component Manager 缓存复制依赖。也可以将 `RAIN_COMPONENTS` 指向已有的、包含对应 `espressif__*` 目录的依赖树。

测试会检查译文、格式占位符和字形，使用三种语言回放触控、存档与重启，再验证 24 组交锋。还覆盖操控板、RGB565、滑动、振动开关和天气。产物为 `out/device/rainspire.irisfw` 与 `out/device/rainspire.bin`。构建和离线校验均不会连接开发板。

### 从正在运行的游戏更新

使用本地构建产物，设置目标板的 USB 序列号，再显式请求更新。

```sh
export BOARD_SERIAL='填入目标板的 USB 序列号'
"$RAIN_SDK/.venv/bin/python" -B device/update.py --serial "$BOARD_SERIAL" --install
```

脚本核对双 USB 端点、设备身份、应用和分区布局。它会从正在运行的雨钟塔请求进入维护模式，只更新 `main_app`，然后核对启动镜像和连续出帧。省略 `--install` 只检查当前设备。同一镜像默认跳过重复写入。刷写会使游戏重启，请留意正在进行的旅程。

## 资源与致谢

感谢 ESP-Mosaico 团队维护硬件支持包、ESP-Iris 和开发工具。本项目为独立游戏，未获得官方背书。游戏字形取自 Noto Sans CJK SC 和 Noto Serif CJK SC，详见 [字体许可](assets/FONT-LICENSE.txt)。
