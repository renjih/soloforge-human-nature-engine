# SoloForge Human Nature Engine

**人性动机引擎 · C++20 · v0.2.0**

How much does keeping a promise reveal when everyone gets a bonus? HNE lets game characters reason from the evidence they receive. It separates private choices, outcomes, testimony, contract awards and replies. Run `make test reproduce` to compare fixed trust scores with a reward-aware contract model. No external inference service or third-party library is required.

假设两个人都按时交货。甲可以拒绝，乙必须交付。如果当时几乎人人都有足够高的奖金，甲履约这件事还能说明多少？v0.2 让公会根据自己收到的旧制度公告、合同和交货记录，判断下一单该给谁，以及是否值得花钱查档。

## Build and replay

~~~sh
make -j2
make test
make reproduce
make demo
~~~

The static library is `build/libhne.a`. Include [hne/engine.hpp](include/hne/engine.hpp) and link against it. For CMake consumers, use `add_subdirectory` and link target `hne`. The project also provides CTest targets when built standalone. The tested build here used GNU Make and GCC 14.2 on Linux.

| 入口 | 用途 |
| --- | --- |
| [最小合同示例](examples/contract_demo.cpp) | 生成合同凭证，决定是否购买，按实际到达时间派单 |
| [决策实现](src/contract.cpp) | 计算个人后验、预期收益和查证价值 |
| [两组对照](experiments/compare.cpp) | 同一条行为路径交给两套派单规则，独立复测无奖履约 |
| [实验说明与边界](docs/contracts.md) | 模型假设、反例、临界点、存档与测试结果 |
| [旧版接口与示例](docs/v0.1.md) | 人物、信息传递、归责、历史回信和固定分数基线 |

## What changed

The previous allocator used a fixed trust adjustment. The new contract path recomputes the chance of completing an **unrewarded** job given the incentive policy that applied to the **old** job. Both policies remain available so games can choose explicitly.

| 旧单发奖概率 | 均交货路径 / 枚举路径 | v0.1 平均收益 | v0.2 平均收益 | v0.2 拿到凭证后 |
| --- | ---: | ---: | ---: | --- |
| 0% | 100 / 200 | 24 | 24 | 旧单可拒绝者 |
| 20% | 120 / 200 | 20 | 20 | 旧单可拒绝者 |
| 40% | 140 / 200 | 17.14 | 18 | 稳定备选 |
| 60% | 160 / 200 | 15 | 18 | 稳定备选 |
| 80% | 180 / 200 | 13.33 | 18 | 稳定备选 |
| 100% | 200 / 200 | 12 | 18 | 稳定备选 |

These are exact finite synthetic cases, with displayed means rounded. The third option guarantees 18 units. The two candidates yield 24 on fulfillment and zero otherwise. Proof is free in this comparison. The independent role-swap control still scores 2/4 with proof and 2/4 without it. Identical observations cannot distinguish the swapped motives.

**接入时请显式使用 `Engine::allocate_contract`。** 旧的 `allocate` 继续按原规则工作。公告没有送达时，评审不会读取后台概率。当前版本假定两人中恰有一人能拒绝旧单，且奖金足以改变原本不愿履约者的行为。它不从玩家行为自动识别制度，也不为真实人群预测人格。

## License

[Apache-2.0](LICENSE). See [the design notes](docs/verification.md) for the comparison with Aithena. HNE does not bundle Aithena code.
