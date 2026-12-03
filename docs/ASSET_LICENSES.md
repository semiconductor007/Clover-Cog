# 素材来源与许可核对记录

游戏内 `sprout/Tilled_Dirt_Wide_v2.png` 的耕土边、角与中心在现有 Sprout Lands 图集上重新配色，加入土粒和田垄。Tiled 和运行时使用同一张游戏图，原包保留。

全屏首页的农场场景使用 Cup Nooble 的 Sprout Lands 地图素材拼合。木牌取自 Premium UI 的 `UI Big Play Button.png` 空白两帧，沿用原框绘制绿色选中和按下状态。选中箭头取自 `Triangle Mouse icon 1.png`。三项中文菜单采用 GNU Unifont 16.0.04 渲染为位图，标题沿用确认稿的固定像素字样。美术成品位于 `resources/ui/home/`。[Sprout Lands UI 条款](../resources/ui/NOTICE.txt) · [GNU Unifont](https://unifoundry.com/unifont/index.html)

右上角面板的金币图标 `resources/ui/hud-coins.png` 来自 Cup Nooble 的 Sprout Lands Premium UI Pack（`UI Sprites/Icons/special icons/coins.png`），边框复用已登记的背包图集。[UI 素材许可](../resources/ui/NOTICE.txt)

2026-11-18 砍树新增实际使用图集：resources/trees/fall.png与materials.png分别原样取自
Cup Nooble Sprout Lands Premium包的Objects/Tree animations/tree_fall_animation_sprite_sheet.png、
Objects/Items/tools-n-meterial-items.png，沿用现有Premium许可。斧头角色动作和树桩来自既有图集。
axe_hit.wav和tree_fall.wav由本项目tools/generate_tree_sounds.py原创合成，无原作采样。
用途与听测限制见[砍树](TREE_CHOPPING.md)。

## 储物箱短音效（2026-11-14）

新增 `resources/audio/chest_open.wav` 和 `chest_close.wav`，由本项目
`tools/generate_chest_sounds.py` 确定性合成木质铰链与搭扣声，无外部采样或原作音频。
箱子动画仅使用已经接入的 Cup Nooble Sprout Lands `sprout/Chest.png` 图集，
未上传新的完整素材包。来源、采样矩形和听测限制见[箱子开合](CHEST_ANIMATION.md)。

核对日期：2026-11-11。本文记录能确认的来源与随包条款，不将“文件已经在仓库中”视为授权证明。本次未对外发布新包，也未重新上传原始素材包。

## Sprout Lands 地图与当前季节环境

作者 Cup Nooble，官方来源：[Sprout Lands - Asset Pack](https://cupnooble.itch.io/sprout-lands-asset-pack)。本地完整说明为 [Premium read_me.txt](../sprout/Sprout%20Lands%20-%20Sprites%20-%20premium%20pack/read_me.txt)，Basic 说明也保留在原目录。

本地 Premium 说明允许修改、用于游戏/软件及附署名与条款的开源项目，要求署名 Cup Nooble，禁止将素材包本身重新分发或转卖，并限制 NFT/AI 训练用途。官网区分 Basic 的非商业使用与 Premium 的商业/非商业使用；本项目是课程作业。本次沿用原图和现有许可，未将素材换成项目代码许可证。

季节资源用到的七张原图见 [SEASON_ASSETS](SEASON_ASSETS.md)。新增加的是颜色映射及少量矩形像素装饰，没有复制整套图包。`resources/seasons/NOTICE.txt` 保留署名：Assets -From : Sprout Lands -By : Cup Nooble。来源文件与完整说明继续保留；原 Premium 地图包的购买凭证应由持有人保存，本次没有核验或代替其购买记录。

11 月 12 日修改了广场和道路。石质铺面取自同包的 `Stone_Ground_Tiles.png`，林间踏石取自 `Stone_Path.png`，围栏沿用 `Fences.png`。三者均出自 Cup Nooble，沿用上面的地图素材许可。

## Sprout Lands UI

UI 由 Cup Nooble 制作。Basic 素材沿用[随包说明](../sprout/Sprout%20Lands%20-%20UI%20Pack%20-%20Basic%20pack/read_me.txt)。项目负责人已确认购买 Premium UI，本轮工具栏选用了其中一张物品格图集，原始压缩包与其解压目录保存在本机。[作者页面](https://cupnooble.itch.io/sprout-lands-ui-pack) · [随选用图集保留的署名及许可](../resources/ui/NOTICE.txt)

## Farm RPG FREE 的来源与未决项

已找到与目录/文件包名称相符的作者官方页面：[Tiny Farm RPG - Asset Pack，Maeve](https://maevedevs.itch.io/farm-rpg)。其下载区列有 `Farm RPG FREE 16x16 - Tiny Asset Pack.rar`。本地 Spring/Summer/Fall/Winter 地形图片已检查，冬季图集尺寸与其他季节不同；本次季节方案不引用这些图片。

本地目录未找到完整许可文本；官网许可段落标题为 Full version license。因此尚未确认 FREE 版在本项目开源仓库及独立发布包中的具体再分发范围，不能据此标记“授权核验全部完成”。原来已引用的马铃薯图片和其他 Farm RPG 文件保持；正式对外发布前由团队持有人核对原下载许可/购买记录，必要时向作者确认。本文未联系作者或代作授权承诺。

## 本轮范围

按用户最新要求，后续打包/发布整理暂缓。上述来源、随包说明及未决项先记录，四季资源按既有 Sprout 原图和署名交付；不以本轮素材检查代表完整发布审查。此前已进行的本地部署试验及辅助脚本留在仓库外备份，不纳入本次交付，不继续推进或对外发布。

## 本轮实际选用的界面素材

七格物品栏取自 Cup Nooble 的 Sprout Lands Premium UI Pack，源图为 `emojis/emoji style ui/inventory_example_with_slots.png`（原图 SHA256 为 `60C62708FABFC6DD3FA6847E019035534345C196EB43D823DFF2AC1E746EFCD9`）。游戏使用的 `resources/ui/inventory-hotbar.png` 去除了顶部五颗装饰爱心，沿用源图尺寸及七格坐标。农场底栏、背包和储物界面的随身栏共用 `:/farm-ui/hotbar.png`。

物品格使用 Cup Nooble 的 Sprout Lands Premium UI Pack 中的 `Inventory_Blocks_Spritesheet.png`，仓库文件为 `resources/ui/inventory-slots.png`，QRC 路径为 `:/farm-ui/slots.png`。基础肥料图标取自已有 Sprout Lands 物品图集的首格土壤块。浇水与收获使用本项目新制作的两个短音效，随 `farm-sounds.qrc` 载入。

## 睡醒成功提示音（2026-11-12）

`resources/audio/sleep_success.wav` 原样取自 lxk 分支提交
[`47eea510480ec88a50f71d7d68e2d10858c3c9ca`](https://github.com/semiconductor007/Clover-Cog/commit/47eea510480ec88a50f71d7d68e2d10858c3c9ca)
的 `wav/sleep_success.wav`，提交作者为 SSkanger。原提交中的
[`tools/generate_sleep_chime.ps1`](https://github.com/semiconductor007/Clover-Cog/blob/47eea510480ec88a50f71d7d68e2d10858c3c9ca/tools/generate_sleep_chime.ps1)
使用两个正弦音及起音、衰减包络确定性合成，没有采样《星露谷物语》音效或下载第三方声音。
这是项目成员原创合成的占位资源；来源分支未附独立音频许可声明，本次仅登记来源，不新增或改写音源许可。

音频为 PCM16、单声道、22050 Hz、0.36 秒（7938 帧），Git blob 为
`c6388e7d7ddbbc2ee24bcda943646c253f3f733c`。通过 `farm-sounds.qrc` 登记为
`:/sounds/sleep_success.wav`，由现有 Qt 音效机制预加载，播放音量为 0.35、单次播放。
仅消费 `MainWindow::wakeSaved()`；静音、零音量、资源未就绪、加载失败或无默认输出设备时丢弃通知，
正在播放时不重启、不排队。不等待声音完成，也不阻塞游戏或保存。
是否保存成功、何时天亮及一次睡眠只发一次通知由睡眠存档模块保证；自然跨日不触发该音效。
机器测试中的资源校验和播放状态不代表实体扬声器听感已验收。
