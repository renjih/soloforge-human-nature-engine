# SoloForge Human Nature Engine · 人性动机引擎 · C++ 0.1.0

A deterministic C++20 NPC decision library with per-observer evidence, commitments and replay. Run `make test` to check behavior and `make demo` to explore delayed evidence.

一个单线程、确定性、可嵌入游戏的 NPC 决策静态库。用 C++20 标准库实现，无需大模型、网络或 Aithena 运行时。首个可验证问题是，玩家能否通过出示旧合同改变订单归属，派单结果又能否通过回信改变下一轮竞争。

## 先看一次分歧

打开 docs/HNE-Replay.html，保留默认的乙有拒绝权、首单后出示、报名费 5。切换回信。页面查阅 C++ 生成的 156 组结果，无需构建。完整原始表见 docs/scenarios.csv。

| 旧合同到达时间 | 首单 | 不发回信的次单 | 发回信的次单 |
| --- | --- | --- | --- |
| 不出示 | 甲 | 甲 | 甲 |
| 首单前 | 乙 | 乙 | 乙 |
| 首单后、次单前 | 甲 | 乙 | 甲 |

最后一行里，公会看过旧合同后更想选乙。乙收到落选回信后预计再报名只值 4，低于费用 5，于是放弃。把费用降至 3，乙又会报名。已结算的首单全程不动。该分歧源于给定的规则和参数，不能用来推断真实人群反应。

## 构建与复跑

Linux 下用 GCC 14.2 和 GNU Make 实测。解压后进入含 Makefile 的目录。

~~~sh
make -j2
make test
make demo
make bench
sh docs/build-replay.sh
~~~

普通构建产物包括 build/libhne.a、hne_demo、hne_tests、hne_observer、hne_bench。最后一条命令刷新 CSV 与回放页。编译库本身无需 shell 脚本。支持检测工具的 Linux 环境可用 make sanitize。在本次环境中，LeakSanitizer 不能完成进程检查，实际通过的命令为 ASAN_OPTIONS=detect_leaks=0 make sanitize。

另附 CMake 配置，本次未实跑。嵌入其他 CMake 项目时用 add_subdirectory 加载目录，再把 hne 链接到游戏目标。独立构建可用以下命令。

~~~sh
cmake -S . -B out
cmake --build out --config Release
ctest --test-dir out -C Release --output-on-failure
~~~

最后一条要求 CMake 3.20 或更高。Windows 未验证。老版 Godot 插件不受影响，本包没有 GDExtension 绑定。

## 最小接入

~~~cpp
#include <hne/engine.hpp>
#include <array>
#include <iostream>
int main() {
    hne::Engine e;
    e.add(1);
    e.add(2);
    hne::Key k{7,2,hne::Topic::present};
    e.publish({k,false,1});
    e.send(k,1,3);
    const std::array<hne::Option,2> options{{{1,0,0,0,true,true},{2,1}}};
    for (hne::Tick t : {2u,3u}) {
        e.advance(t);
        auto d=e.mind(1).choose({7,2},options);
        std::cout << d.choice << '\n';
    }
}
~~~

输出依次为 1 和 2。角色起初想送信，确认对方离开后等待。游戏在收到意图后自行核验距离、时间和资源，执行可能失败。不要把未送达的后台事实放进 Situation、报价、选项列表或费用，避免绕过收件规则。完整场景见 examples/cases.hpp。

## 模块与接口边界

| 文件 | 负责什么 |
| --- | --- |
| include/hne/engine.hpp | 公共类型与 API。游戏持有 Engine，角色策略只接触本人 const Mind |
| src/mind.cpp | 个人记录、证据归责、关系变化、可选性和分项评分 |
| src/engine.cpp | 登记人物、记录事实、投递、转述、过期、派单和回信 |
| src/journal.cpp | 存储命令并按原顺序重放，包括尚在路上的消息 |
| examples/ | 公会派单和延迟军报。角色编号、收益、报价、权限来自场景 |
| tests/ | 行为对照、异常输入、复跑、双渠道归责和 300 候选人基准 |

### 个人判断

- 每个事实由事件编号、当事人编号和主题共同定位。正整数 ID，0 留给缺省值。修订号在同一键内递增。publish 只更新后台。send 捕获发送时的版本。relay 只能转述发件人当时看到的版本，保留原始来源。来源用于追踪，目前不按渠道折扣。
- 时间是宿主定义的整数刻度。advance(t) 处理所有到 t 为止的事件，同刻先过期，再投递，最后回信。当前刻新发的消息需要再次调用 advance。过期上界不包含该时刻，0 表示永久。已经接受过的旧版本不会因新证据过期而复活。要重新确认，发布新修订。没有收到与明确否定可用 optional 区分。
- 知道对方有拒绝权且看到履约才加 4。知道拒绝权、失约和及时通知才扣 4。其余暂记 0。每位旁观者按事件只记一份贡献，修订和过期只更新差额。不自动扩散声誉，不给自己加减分。收到更正后可以纠正误解。
- choose 先排除体力不足、超过危险上限、已知目标不在、需要拒绝权却未获确认的选项。拒绝权按保守策略处理，目标行踪未知则允许尝试。分数为收益减体力与风险代价，履约选项再计入压力、承诺、关系与预期机会。预期机会要求当事人同时知道行为可见和存在奖励。关系项把信任截断到正负 8。每项分解及被排除的原因保存在 Decision.reasons 中。最高分并列选择较小动作编号。无合法动作返回 0，想允许主动不行动时需提供等待选项。
- allocate 按公开报价净值加本地信任排序。报价由宿主提供，必须是评审已知的条件。低于门槛不选，同分取小编号。每个 ticket 只结算一次。Award.ranking 按编号保存当时全部分项，winner 保存中选者。notify 只给实际投标人回自己的结果，同一张票重复回信不累计。
- history 按评审人分别记中选与落选次数。以 Beta(1,1) 起步，预计中选率为 (中选数 + 1) / (收到的结果数 + 2)。预计收益严格高于费用才再次参加。该规则适合演示持续环境中的主观学习。评审规则已变或只有赢家会收到消息时，估计可能有偏。

### 存读与边界

save 与 Engine::load 用 HNE1 明文命令记录重建状态，适合可信的本地测试。重放包含全部写操作和待投递消息。纯查询、选择时宿主给出的选项与独立游戏世界不入档，宿主应另存。平局规则会偏向小编号，当前没有随机性。日志、票据、历史事件与版本水位会随运行增长，尚无长期压缩或淘汰。请勿把日志当作不可信输入解析器或跨版本存档承诺。

当前实现是一套可检验的短规则。尚未建模动态人格、谣言可信度、跨层群体合并或自动关系推断。变量权重、计分和阈值都是场景假设。300 人测试只覆盖这些运算。详见 docs/verification.md。

## License

[Apache-2.0](LICENSE)
