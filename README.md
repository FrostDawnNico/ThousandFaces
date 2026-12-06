**Thousand Faces | UE5 Mass Crowd Simulation and Character Personalization**

## 千人千面是什么 | What Is Thousand Faces?

Thousand Faces 是一个从 UE5 第三人称模板起步的角色个性化与联机人群项目。它用一组可复用的角色模型、服装、颜色和脸部或体型参数，组合出外观各异的人群。项目目标是在同一场景中模拟最多 1000 个角色，并在近距离看清个体差异、远距离看清整体人流。

Thousand Faces is a character personalization and networked crowd project built from the ground up on UE5's third-person template. It combines reusable character models, clothing, colors, and face or body settings to create a varied crowd. The goal is to simulate up to 1,000 characters in one scene, with individual differences visible up close and the flow of the crowd readable from a distance.

### 目标演示效果 | What the Demo Will Show

**角色可以现场换装。** 玩家可切换整身模型、衣服和附件，改变配色、体型与表情，然后继续走动，观察这些变化在动作中的效果。

**Change a character's look in real time.** Swap the base model, clothing, and accessories, adjust colors, body shape, and expressions, then move the character to see how those changes look in motion.

**走进一群外观各异、各自行动的角色。** 人群中的角色有不同的服装和体态，有人停留，有人继续走动，也会绕开障碍。拉远镜头仍能辨认人群主要配色、轮廓和移动方向，走近时则能看到换装细节和完整骨骼动画。

**Walk through a crowd with varied looks and movement.** Characters differ in dress and body shape. Some pause while others move through the scene and around obstacles. From farther away, the crowd's colors, silhouettes, and direction of travel remain readable. Up close, the outfits and full skeletal animation become visible.

**在不同客户端看到同一个角色。** 一名玩家更换外观后，其他客户端应看到相同选择。晚加入的玩家也能看到已有角色的外观和当前位置，并继续跟随他们的移动。

**See the same character across clients.** When one player changes their appearance, other clients should see the same selection. Players who join later should see the existing characters' looks and current positions and continue to see them move.

## 详细技术拆解 | Technical Breakdown

下文说明实现上述效果所需的目标架构与验收标准。

The following sections describe the target architecture and validation criteria behind these effects.

### 角色外观 | Data-Driven Character Appearance

`FCharacterAppearanceSpec` 用稳定 ID 和量化值描述角色外观，涵盖整身原型、分槽部件、调色板索引和 Morph 权重。版本化的 `UCharacterAppearanceCatalog` 定义这些选项使用的资产、材质参数、搭配规则与回退配置。同一份配方用于运行时组装、Mass 外观注册、存档迁移和联网复制。联网时传输 Catalog 索引与量化值，接收端用匹配版本的 Catalog 解码，再从本地资产重建角色外观。

`FCharacterAppearanceSpec` describes a character's look through stable IDs and quantized values for the base archetype, parts by slot, palette indices, and morph weights. A versioned `UCharacterAppearanceCatalog` defines the available assets, material parameters, compatibility rules, and fallbacks. The same recipe supports runtime assembly, the Mass appearance registry, save migration, and replication. The network carries catalog indices and quantized values. The receiver decodes them with a matching catalog version and rebuilds the appearance from local assets.

角色可以更换整身模型，按帽子、头发、上衣和背包等槽位组合部件，并通过调色板改变材质颜色。Gameplay Tags 表达搭配规则，例如全盔与长发互斥。Blender Shape Key 导入为 Morph Target，用于调整体型和面部表情。使用独立骨架的原型时，通过 IK 重定向和对应的动画蓝图维持自然的移动与姿态。

Characters can switch base meshes, combine parts across slots such as hats, hair, tops, and backpacks, and change material colors through palettes. Gameplay Tags express compatibility rules, such as preventing a full helmet from being worn with long hair. Blender shape keys are imported as morph targets for body shape and facial expressions. Archetypes with separate skeletons use IK retargeting and dedicated animation blueprints for natural movement and poses.

每次提交先规范化和校验配方，再把 ID 解析成资产软引用、材质颜色和 Morph 权重。组件异步加载网格和材质，把部件接到对应槽位，并通过动态材质实例应用颜色。解析缓存按 Catalog 版本及完整配方确认命中。异步回调核对请求序号和配方哈希，防止快速切换时旧请求覆盖新外观。

Each submission is normalized and validated before its IDs are resolved into soft asset references, material colors, and morph weights. The appearance component loads meshes and materials asynchronously, binds parts to their slots, and applies colors through dynamic material instances. The resolution cache confirms hits against the catalog version and full recipe. Each asynchronous callback checks the request sequence and recipe hash so a slower, older load cannot overwrite a newer selection.

### 人群模拟 | Mass Crowd Simulation

服务端在 NavMesh 上选取可达且满足最小间距的出生位置，并把世界级目标人数分摊给各个 Spawner。10、100、500、1000 四档使用可调的搜索半径、单批数量和准备时间预算，把寻点、生成外观和创建实体的工作分散到多帧。

The server chooses reachable spawn points on the NavMesh, enforces minimum spacing, and divides the world-level population target across its spawners. The 10-, 100-, 500-, and 1,000-entity presets have configurable search radii, batch sizes, and preparation budgets. Batching spreads spawn-point searches, appearance generation, and entity creation across frames.

持久角色 ID 和全局种子共同决定原型、部件、Morph 和调色板的随机组合。视觉哈希用于查找可能重复的组合，再比较实际选项。去重次数用完后可以接受合法重复，始终找不到合法组合时使用回退配方。完整配方保存在世界级注册表中，Mass 实体只携带本地句柄和模拟所需的数据。切换或回收可视代理时，同一个实体及其身份继续保留。

A persistent character ID and a global seed drive reproducible combinations of archetypes, parts, morphs, and palettes. An appearance hash finds possible duplicates, and the actual selections confirm a match. If the retry budget is exhausted, the generator can accept a valid repeat. It uses a fallback recipe when it finds no valid combination. Full recipes live in a world-level registry, and each Mass entity carries a local handle and the data needed for simulation. The entity keeps its identity when its visual proxy is replaced or recycled.

Wander 以等待和移动两个状态组织行为。等待结束后，它选取可达目标，在每帧寻路预算内请求路径，再提交短路径和目标速度。Mass 的导航、转向、避障和移动处理器推进实体位置，邻近分离减少角色持续重叠。服务端负责这些模拟，客户端用复制来的位置和朝向驱动本地表现。

Wander alternates between waiting and moving. When the wait ends, it chooses a reachable destination, requests a route within the per-frame pathfinding budget, and supplies a short path and desired speed. Mass navigation, steering, avoidance, and movement processors advance the entities, while local separation reduces persistent overlap. The server owns the simulation, and clients use replicated position and yaw to drive local presentation.

### 多人同步 | Multiplayer Replication

玩家外观由服务端初始化。拥有角色的客户端通过 Owner RPC 请求换装，服务端校验 Catalog、授权白名单和请求频率，接受后分配权威修订号。服务端拒绝时会返回原因。权威外观以 Catalog 索引和量化值下发，各端使用匹配版本的目录还原配方。载荷早于外观组件就绪时，应用阶段等待组件与目录完成绑定。

The server initializes each player's appearance. The owning client submits changes through an owner RPC, and the server checks the catalog, entitlement rules, and request rate before assigning an authoritative revision. Server rejections return a reason to the client. The server replicates catalog indices and quantized values, and each peer decodes the recipe with a matching catalog version. Payloads that arrive early are applied once the appearance component and catalog are bound.

人群在每个客户端的 Mass 复制范围内使用两条 Fast Array 通道。稳定通道传输持久 ID、Entity 模板、压缩外观，以及初始位置、朝向、玩法状态和表现请求，供晚加入或重连的客户端重建相关实体。高频通道更新位置、朝向和短期状态，位置更新按复制 LOD 节流。客户端解码外观后，将配方登记到本地 World 的注册表，为实体取得本地外观句柄。客户端保留先到的状态更新，并对离散位置和朝向样本做插值。

The crowd uses two Fast Arrays within each client's Mass replication bubble. The stable stream carries the persistent ID, entity template, compressed appearance, and initial position, yaw, gameplay state, and representation request so clients can rebuild relevant entities when joining late or reconnecting. The frequently updated stream carries position, yaw, and transient state, with position updates throttled by replication LOD. Each client decodes the appearance and registers it in its own world to obtain a local appearance handle. Clients retain early state updates and interpolate between discrete position and yaw samples.

实体首次进入某个客户端的相关范围时，发送队列按连接限制条目数量和估算字节量，并根据表现需求及等待时间调度。世界级编码缓存让多个连接共享相同外观的压缩结果。外观资源预取则针对即将切换到 Actor 表现的实体，提前准备网格和材质。

When entities first become relevant to a client, that connection's queue budgets the number of additions and their estimated bytes, prioritizing entries by representation needs and time spent waiting. A world-level payload cache shares encoded appearances across connections. Separately, asset prefetching prepares meshes and materials for entities that are likely to transition to an Actor representation.

### 表现分级与视觉一致性 | Representation and Visual Continuity

角色的身份、模拟状态和外观配方跨表现层级保留。实体切换到 Actor 表现时，系统从对象池取得或创建代理，用实体的外观句柄取回完整配方，并恢复玩法状态。回收前会把需要保留的状态写回实体，取消尚未完成的外观请求并清理代理的表现绑定。Actor 升级和回收各有每帧预算，用于限制大量实体同时切换时的开销尖峰。

A character's identity, simulation state, and appearance recipe persist across representation changes. When an entity needs an Actor, the system acquires or creates a proxy, retrieves the full recipe through the entity's appearance handle, and restores gameplay state. Before recycling the proxy, it writes persistent state back to the entity, cancels pending appearance requests, and clears the visual bindings. Separate per-frame budgets for Actor upgrades and recycling limit spikes when many entities change representation together.

近景使用完整的骨骼 Actor，保留换装细节、面部 Morph 和交互。中景使用简化骨骼网格，并按显著度调整动画更新频率。远景以实例化静态网格（ISM）配合顶点动画纹理（VAT）合批，通过每实例参数保留配色、播放相位和速度。Off 档释放可视代理，实体继续在 Mass 中保留模拟状态。表现层为骨骼网格合并和 Mutable 等可选后端保留接入点，两者可消费同一份外观配方。

Close-up characters use full skeletal Actors for outfit detail, facial morphs, and interaction. Mid-distance characters use simplified skeletal meshes and update their animation based on significance. Distant characters are batched with instanced static meshes (ISM) and vertex animation textures (VAT), using per-instance data for palette colors, playback phase, and speed. The Off tier releases the visual proxy while the entity retains its simulation state in Mass. The representation layer can accommodate optional backends such as skeletal mesh merging or Mutable through the same appearance recipe.

各级表现使用同一份配色，并保留角色的主要轮廓。距离滞回减少阈值附近的反复切换，资源预取和就绪后再换代理减少切换时突然消失。骨骼附件则在绑定前验证骨架兼容性，必要时使用兼容部件或空槽回退。镜头拉近和拉远时，还要检查走跑姿态、动作交接和配色是否连续。

Each tier uses the same palette and preserves the character's recognizable silhouette. Distance hysteresis reduces repeated switches near an LOD threshold. Prefetching assets and waiting for the replacement proxy to be ready reduce disappearing characters during transitions. Skeletal attachments are checked for compatibility before binding and fall back to a compatible part or an empty slot when needed. Camera tests also check for continuity in locomotion poses, animation handoffs, and colors as the view moves in or out.

### 性能与功能验收 | Performance and Functional Validation

性能测试按 10、100、500、1000 四档记录 Unreal Insights Trace。采样器等待 Spawner 完成生成、复制积压回落，以及实体数和表现分布稳定，再预热并记录正式窗口的墙钟帧时间。报告分别判定人群状态正确性与帧时间表现，记录平均、P95、最大帧时间和卡顿率。CPU Scope、Counter 和 Bookmark 分别用来定位耗时、核对工作量和标记有效测量区间。

Profiling uses Unreal Insights traces at 10, 100, 500, and 1,000 entities. The sampler waits for spawning to finish, the replication backlog to subside, and the entity count and representation breakdown to stabilize. It then warms up the scene before recording wall-clock frame intervals. Its report evaluates crowd correctness and frame-time performance separately, tracking mean, P95, maximum frame time, and hitch rate. CPU scopes identify expensive work, counters show how much work was performed, and bookmarks mark the measurement window.

千人档先确认单机或服务端实际达到 **1000 个 Mass Entity**，并单独记录各档可视代理数。联机时按客户端的相关范围核对复制实体数。性能目标为 P95 帧时间不超过 16.67 ms，且 50 ms 及以上的帧占比不超过 1%。测试固定硬件、地图、镜头和画质，并记录寻路失败与复制积压。功能验收还覆盖快速换装、晚加入或重连后的外观一致性，以及镜头移动时的 LOD 切换。帧率结论以本工程的实测为准。

The 1,000-character test first verifies that the standalone game or server actually has **1,000 Mass entities**, and records the visual proxy count for each tier separately. In multiplayer, the expected client count is checked against each client's relevance range. The performance target is a P95 frame time of 16.67 ms or less, with no more than 1% of frames taking 50 ms or longer. Tests hold the hardware, map, camera, and graphics settings constant and record pathfinding failures and replication backlog. Functional checks also cover rapid outfit changes, appearance consistency after joining late or reconnecting, and LOD transitions as the camera moves. Frame-rate claims will be based on measurements from this project.
