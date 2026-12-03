# 当前接口约定

TREE-001：WorldState::previewTreeChop/commitTreeChop按整树生命/阶段复核；
MapWidget::chopTree只接受范围内斧头输入，EconomyService::collectWoodWithAction先验证
木材格位再提交，动画不发物品。SavedTreeState与woodCount/woodInChest为v4可选扩展，
旧档默认完整树/零木材。稳定物品ID斧头1003、木材4002，不改现有ID或七列UI。
跨域文件、兼容限制和验证见[砍树](TREE_CHOPPING.md)。

## 2026-11-18 站点与睡眠

2026-11-18 的 MAP-005 恢复 lxk 的睡眠规则。床边一格内按 F 打开确认。06:00–23:59 休息到次日 06:00，00:00–01:59 休息到当天 06:00；02:00 昏倒后回到自家床边。读档处于 02:00–05:59 也走同一恢复流程。午夜只结算一次，醒来显示中文晨报。E / Tab 打开背包，F 用于站点，Esc 暂停或关闭面板。

主窗口以商店、收购摊、储物箱和床铺的实际家具图块计算一格交互范围，含斜角。交易与存取在提交前使用同一范围复查。地图绘制保留家具与箱盖动画，站点范围和常驻文字提示由绘制层隐藏。

`WakeSummaryPage` 消费主窗口传入的日期、结算统计与保存结果，在游戏内整页显示。晨报期间暂停时钟和农场输入。`continueRequested()` 向主窗口请求返回农场；日结算、写档与失败重试由主窗口调度。

`SleepConfirmationOverlay` 只接收目标日期并发出休息或取消意图。主窗口负责暂停时钟、锁住农场输入，并在确认时复查床边距离。金币 HUD 只读金币余额，背包容量由库存系统管理。

## 历史交接记录

2026-11-14 箱子表现增量：`MapWidget::setStorageChestOpen(bool)` / `resetStorageChest()`
只管理展示帧；`storageChestOpened()` 通知主窗口完成开盖，`storageChestCue(bool)`
请求开/关音效。主窗口拥有待打开请求、位置和活动状态校验、菜单生命周期；动画回调不能
更改库存或触发存档。MapRenderer 新增可选的箱子格位和帧参数，旧消费者默认行为不变。
C（地图）/D（储物）/E（主窗口音频）/A（QRC）的接入窗口与验证见
[箱子开合](CHEST_ANIMATION.md)，团队消费者审查仍待完成。

2026-11-14 格位契约：新增 `InventoryStack`、`StackMove`、`EconomyService::moveStack()`、bagSlots/chestSlots只读查询与revision；拖动必须经主窗口活动状态和站点校验。ItemBar由实际首排格位选择，而非固定工具类型推测位置；库存总量与格位分配由服务一致维护。v4存档可选格位字段与校验、失败语义及C/D/E文件窗口详见[拖动实现](INVENTORY_DRAG.md)。不改变B的作物规则或游戏容量数值，团队消费者审查未被自测代替。

2026-11-14 用户指定七格 UI：`PlayableTools` 改为七项真实物品，空手独立保留，ToolType ID 不变。`ItemBar::setStock(const EconomyService&)` 只更新数量显示快照，不拥有资产。背包第一排同序并发选用意图，主窗口将其同步到角色与物品栏。空手由0/再次点击当前物品栏格/背包独立按钮选择。详见[背包记录](INVENTORY_INTERACTION.md)，C/D/E/A 的必要接入窗口及审查归属在该文档记录。

## 2026-11-14 角色操作距离补充（用户本轮明确要求）

C 的 PlayerController 新增 `setTilePositionGetter()` / `canReachTile()`：从角色实时读取格坐标，目标与角色横纵差均不得超过1，允许斜角与脚下。无角色位置源、无效坐标或无有效地图均拒绝。直接使用角色工具与 MapWidget 鼠标入口都检查此契约；鼠标入口在收获/资产回调前拒绝远程操作，避免收获绕过工具检查。消费者是 ImageMovementWidget 与 MapWidget；不需要修改 qmake。

本次为 C 输入/地图支援，相关测试与文件窗口见 [操作距离实现记录](INTERACTION_REACH.md)。底层 WorldState 和 MapWidget 的农田服务方法保留不依赖角色的用途（初始化、农田规则及测试准备）；玩家命令必须经上述输入入口。原有站点标记区和 F 交互不扩展，背包不受地块距离限制。

2026-11-06 修订：本轮增加四季与可操作背包。B 负责作物/四季规则，D 负责背包/商店，E 完整负责时间/昼夜绘制/睡眠，C 不再承担昼夜。B 规则已于 2026-11-08 实现，C/D/E 的新增界面与调度仍待实现；状态及首版规则以 [DEVELOPMENT.md](DEVELOPMENT.md) 第 0 节为准。

版本：v1.2 B 实现交接（消费者审查待确认）。本文区分已有接口与本轮待实现要求；尚未创建的自动化、物流和离线接口不在本版本中设计。

## GameClock（E 主责）

- `elapsedGameMinutes()`、`day()`、`hour()`、`minute()` 提供统一时间查询。
- `sleepTargetMinute()` 计算下一个 06:00，支持白天休息。
- `passOutDeadline(from, to)` 返回推进区间中的首个 02:00，或 02:00–05:59 内的逾期起点。主窗口统一处理关面板、床边碰撞、结算与保存；晨报只展示快照。
- 时间昼夜连续流逝，午夜自然进入次日。
- 自然跨日和睡眠跳时均由主窗口统一调用日结算，按已跨过日期顺序处理，同一日期不能重复处理。
- 场景夜色读取统一时间，绘制不能触发日结算。在家中床边按 F 发起睡眠确认。

## WorldState / MapWidget

- `WorldState::cropAt(tile)` 只读查询该格的作物类型、整天进度、反季半日余量和当天浇水状态。空格返回 `CropType::None`。`MapWidget` 用同一份数据刷新悬停提示。
- `cultivateTile()`、`plantSeed()`、`waterTile()` 执行土地操作。
- `MapWidget::waterTile()` 通过 `EconomyService::waterWithAction()` 浇水，地块首次成功浇湿才扣一份水。井边按 F 调用 `refillWater()`。商店通过 `upgradeCan()` 和 `upgradeAxe()` 各扣款一次。
- `advanceDay(completedDay)` 根据刚结束那天的季节与浇水状态推进农田。适季一次浇水日计一个生长日，非适季两次计一个。作物快照的 `offSeasonHalfGrowth` 保留不足一天的进度，旧档缺省为假。
- `harvest()` 只返回成熟作物的类型和整格产量。
- MapWidget 负责地图输入和绘制，收获入包由外部 `harvestHandler` 决定。

## 四季查询（B 已实现，E 接入待做）

- `SeasonCalendar::dateForDay(qint64)` / `dateForMinutes(qint64)` 返回 `SeasonDate { year, season, dayOfSeason }`，只读换算、不计时。
- 首轮 `DaysPerSeason=7`，日 0 为第一年春季第 1 天，日 28 为第二年春季第 1 天；季长仍待试玩确认。
- `CropCatalog::canPlant(type, season)` / `canPlantOnDay(type, day)` 与 WorldState 共同校验新播种；非适季失败不扣种，已有作物跨季继续成长。
- E 必须按顺序逐日调用 `advanceDay(completedDay)`，同日重复调用无效；该入口不自动补结算遗漏日期。时钟、睡眠、HUD 和环境仍属 E 待开发。

## 施肥

`WorldState::fertilize(tile)` 返回 `FertilizeResult {success, failure}`。每株未成熟作物可施肥一次，下次累计满一个生长日时额外增长一天，期间漏浇仍保留奖励。`EconomyService::fertilizeWithItem()` 仅在施肥成功后扣一份。`isFertilized()` 和 `hasPendingFertilizerBonus()` 供界面查询，日结算通过 `fertilizerBonusesUsed` 返回实际用掉的加速次数。

## CropCatalog

已包含 Wheat=1、Potato=2、Carrot=3、Beet=4；原枚举值保留。目录提供稳定 id、displayName/localizedName、生长天数、产量、种子价格、出售价格、stageGids、plantingSeasons、seedIcon/harvestIcon。`cropTypes()` 枚举全部品种，`fromId()` 解析存档 ID，`stageGid()` 按有效生长日取图。配置和矩形清单见 [CROP_CATALOG](CROP_CATALOG.md)，新增价格待 D 复核，UI 不复制数值。

## Inventory / EconomyService

- `EconomyService::sellWood(quantity, playerTile, marketArea)` 按 `WoodSellPrice` 结算随身木材。返回值沿用 `SaleResult`，份数、站点和余额校验成功才扣货加钱。`sellAll()` 的范围仍为农产品。
- `Inventory` 负责容量、增加、扣除和恢复。
- `EconomyService::collectHarvest()` 先检查容量，再一次性入包。
- `EconomyService::sellCrop(crop, quantity, playerTile, marketArea)` 按品种和数量卖出随身农产品，数量必须在 1 到背包实有份数之间；`sellAll()` 卖出全部随身农产品。两者均校验站点、库存与金币余额上限，成功后才扣货加钱，不动箱内物品。
- `EconomyService::buySeeds()` 先检查金币和数量，失败时状态不变。
- 工具、金币、种子和肥料不计入农产品背包容量。
- D 背包面板读取同一库存，分类展示农产品/种子/肥料，选中只发选择意图，由 C 同步当前工具并在有效目标施用。面板不扣数量，不提供随地出售。
- 面板打开屏蔽地图输入，时间继续，跨日后刷新真实状态；关闭恢复焦点。

## SaveManager

当前 v2 在 SavedCropState/JSON 增加 fertilizerApplied、fertilizerBonusPending 布尔字段；只接受新版本，旧档保留、不迁移。非法标志或快照恢复失败时不改变活动状态。D 后续汇总存档，包含累计游戏时间、已处理日期、玩家位置、容量及农产品/种子/肥料数量、世界和施肥状态。季节从日期推导，必要时记录季节配置版本，不保存第二份可漂移的当前季节计数。写入使用临时文件替换，并保留 `.bak`；加载失败时不能静默覆盖有效存档。

## UI 约束

UI 只调用上述服务并显示返回结果，不保存第二份业务状态。面板打开时应屏蔽地图输入；按钮、动画和绘制回调不能直接发放物品或金币。

## 未来扩展原则

新作物、扩图、肥料和分类出售必须复用现有服务。肥料成功作用于有效目标后才扣除数量，失败保持道具与地块状态不变，由 D/B 对齐操作契约和保存字段。自动化、运输和离线收益若未来立项，先单独冻结接口和存档字段，再实现业务。

## 季节环境资源 v1（A 已交付，C/E 待接入）

`:/seasons/manifest.json` 提供与 SeasonCalendar 一致的四季 ID、七张原始纹理绑定和精确 RGB 映射；`:/seasons/decorations.json` 提供四种矩形像素图案及十二个可达草地点。只处理白名单环境图，保留 alpha/尺寸/旧 GID；原始纹理按季节生成缓存，地图、作物和存档不重置。装饰在地图后、角色/HUD 前绘制，有锄地/作物则跳过，无碰撞和业务效果。完整字段与渲染参考见 [SEASON_ASSETS](SEASON_ASSETS.md)，消费者审查和游戏实际联调待进行。
