# Tone Lab Plugins · 音色实验室插件

[English](README.md) · **中文**

<img src="docs/vst-compatible.png" width="104" align="right" alt="VST Compatible. VST is a registered trademark of Steinberg Media Technologies GmbH">

免费开源的 VST® 3 插件，为**听音乐**而做，不是为混音。它们来自 [HQP Remote](https://github.com/masa17188/hqplayer-remote/blob/main/README.zh-CN.md) 的“音色实验室”，可以单独用在 foobar2000、JRiver Media Center 等能载入 VST 3 插件的软件里。

第一个是 **Pure Tube（纯净胆味）0.9**，Windows 64 位试用版。

**[下载](https://github.com/masa17188/tone-lab-plugins/releases)**

## Pure Tube（纯净胆味）

加上电子管特有的 2 次谐波，有为各种人声和乐器调好的预设。它不会把乐器分离出来：同一音高范围里的其他声音也会加上。

<img src="docs/pure-tube-zh.png" width="600" alt="Pure Tube 窗口：选择人声或乐器、加多少、现在加了多少，以及六项微调">

- **原声不动。** 泛音是单独做出来再叠加上去的。加 0 % 或关闭时，音乐一位不改。
- **按你听的声音来选。** 女声、男声、小提琴、大提琴、拨弦、钢琴、爵士、任何音乐：每个预设定好音高范围和加法。这是预设，不是分离乐器：在这个范围里发声的都会加上，范围以外的尽量不碰。
- **每个音都分到同样的比例。** 普通的电子管曲线对大声和小声的处理不一样，还会让和弦里的音互相干扰。Pure Tube 分成很多窄频段，各自按自己的音量来加，和弦里的音大多能分开。
- **跟随音乐。** 新加的泛音会转到和音乐原有泛音一致的方向，是相加，不是抵消。
- **看得见，也听得见。** 窗口实时显示现在加了多少，点“只听新加的”就只听到加进去的部分。

它**不是**某台胆机或某个电子管的复制品。它是有意加入失真，好不好听由你的耳朵决定。我们没有做过盲听测试。

### 安装
1. 解压下载的文件。
2. 把 `PureTube.vst3` 整个文件夹复制到 `C:\Program Files\Common Files\VST3`；也可以放在任何地方，再把那个位置加到播放软件的插件文件夹里。
3. 让软件重新搜索插件，然后启用 **Pure Tube**。

foobar2000 还需要免费的 [VST 3 组件](https://foobar2000.org/components/view/foo_dsp_vst3)。Roon 和 HQPlayer 不能载入插件，请用 HQP Remote 里的音色实验室，功能相同。

想删除，删掉这个文件夹就行。它不改动电脑的其他地方。

### 第一次听
1. 放一首人声清楚的歌，选**女声**或**男声**。
2. 先用 4 %，再开到 8 %，用**已开启 / 已关闭**按钮对比。
3. 点**只听新加的**，听听它加了什么，然后切回**音乐**。

### 设置
| 设置 | 作用 |
|---|---|
| 加多少 | 2 次谐波加多少，占原音的 0 到 12 % |
| 厚亮 | 往左：中低音更饱满。往右：更亮、更靠前 |
| 强弱跟随 | 往右：高潮时更浓。往左：轻处更浓 |
| 力度（3 次谐波） | 占 2 次谐波的百分比，100 % 以上声音更硬 |
| 余韵 | 只对拨弦和钢琴有用：琴音退下去时，胆味退得慢一点 |
| 峰值压圆 | 把最尖的峰值磨圆。只有这一项会改动原声 |
| 输出 | 降低总音量，方便在一样响的条件下比较 |
| 泛音怎么加 | 跟随音乐、始终同相、始终反相 |

### 检查结果
| | 结果 |
|---|---|
| Steinberg 官方检查程序 | 47 项通过，0 项失败 |
| pluginval 1.0.4 最高等级（10 级） | 连跑 3 次都通过 |
| 加 0 % 和关闭 | 音乐一位不改 |
| 延迟 | 0.25 到 0.36 毫秒，会告诉播放软件 |
| 采样率 | 22.05 到 768 kHz |
| 播放时临时申请内存 | 没有 |

详细数字和重做方法：[CHECKS.md](pure-tube/CHECKS.md)（英文）。

### 需要知道的
- 这是试用版，在 Windows 11 上测试过。还没有苹果电脑版和 Linux 版。
- 文件还没有数字签名，Windows 11 的“智能应用控制”可能会拦住它。发布页上写了文件的 SHA-256 校验码。
- 如果某个软件载入不了，请[提交问题](https://github.com/masa17188/tone-lab-plugins/issues)，写上软件名称和版本。

## 自己编译
步骤见[英文说明](README.md#build-it-yourself)。用 llvm-mingw 20261215 编译出来的 `PureTube.vst3` 和下载包里的逐字节相同，可以验证下载的文件确实来自这份源代码。

声音部分只有一个文件，不依赖任何框架：[puretube.h](pure-tube/core/puretube.h)。

## 许可
[MIT](LICENSE)，作者 [Marcus17](https://github.com/masa17188)，多伦多。用到的其他部件各有许可，见 [THIRD-PARTY.txt](THIRD-PARTY.txt)。

VST 是 Steinberg Media Technologies GmbH 的注册商标。本项目与 Steinberg 及文中提到的其他公司没有关系。
