# macOS 更新后重新授权候选实现

更新时间：2026-12-18 北京时间15:12左右。基线8987067a2c5ad27d570db1b4129c31b6a6fdc1e9，候选版本1.27.0.45。

## 用户决定与行为

用户于2026-12-18选择plan2：每次更新清理Deskflow旧辅助功能授权，新版重新授权一次；没有授权时保留引导，不直接退出，授权后继续启动。

- 更新助手在包哈希、版本、标识、签名、架构检查完成，旧GUI/core退出且替换成功后，执行限定命令 `tccutil reset Accessibility org.deskflow.deskflow`。
- 不在下载、取消、检查失败、旧进程仍在运行时清理授权。其他应用和其他隐私权限不变。
- 成功后记录版本与安装路径；新版读同一记录避免重复清理。
- 旧版助手首次升级到候选版没有清理能力。新版在主窗口创建前对比已运行版本与当前版本，缺少已处理记录时补做一次清理，后续普通启动不重复清理。
- 启动引导使用AXIsProcessTrusted检查实际授权状态。未授权时保持窗口，提供系统设置、重新检查、清理旧授权与退出按钮；获准后在同一GUI进程继续创建主窗口，再启动输入核心。
- 嵌套引导期间关闭quitOnLastWindowClosed，防止引导关闭导致整个应用提前退出。用户主动选择退出仍会结束启动。
- 清理失败时显示可恢复错误并继续观察系统设置中的授权变化。授权不能由程序自动代替用户授予。

## 本人实际验证

Local VM / Linux / Qt6.8.3：

- 实际gui静态库编译成功；新授权窗口源码与回归可执行程序编译、链接成功。
- 授权界面7项行为检查通过，英/中文分别运行；每轮另有init/cleanup两项。覆盖已有授权、未授权保持窗口、获准后继续、失败重试、先清理旧授权、引导关闭后继续事件循环和主动退出。
- 中文翻译实际加载并断言窗口标题/状态；461条活跃翻译无unfinished，重复lupdate内容不变。查看中文隔离截图，文字和操作项可见。
- portable helper flow九项通过：成功替换后清理一次；坏hash/版本/签名/架构不清理；GUI/core存活不清理；清理失败仍启动恢复界面；启动失败回滚。
- 上述流程检查保留生产shell的文件替换/回滚与哈希/版本判断，但系统签名、挂载、进程枚举、打开应用和TCC接口使用隔离替身，不是macOS原生授权证据。
- 现有ForkUpdaterTests20个行为/数据行通过，另init/cleanup两项。
- shell语法、REUSE、clang-format20、actionlint与diff检查通过。

## 未完成的验证与交付

- MacAccessibility.mm原生编译、Cocoa授权引导、Mac真实DMG辅助检查及真实TCC状态变化尚未运行。
- Local VM的部分GUI依赖使用platform/net接口占位，直接链接完整gui测试会缺少TLS符号；因此本地gui仅声明静态库编译通过，新窗口测试独立链接相同生产源码。完整实际应用/test target链接必须交给目标平台CI。
- 本轮共享Mac访问返回“only a conversation started by the person who shared it can”，没有绕过；Local VM git push dry-run提示未登录，无法写GitHub。
- 已把新窗口测试加入Windows/Mac打包回归及Mac Cocoa步骤，并扩展Mac真实包fixture（其TCC调用始终替换为记录桩，绝不改测试机实际授权）；这些原生检查尚待CI执行。
- 没有新workflow run、Release或更新源；候选版本号不表示可App内更新。没有操作用户安装或重置真实权限。

## 恢复步骤

1. 使用现有获准GitHub写入环境推候选到功能分支，执行目标平台构建和原生检查。
2. 检查原生失败后修正，再按授权范围快进主线和打包分支，发布时核对安装包大小与SHA256。
3. 在用户Mac验收旧版→新版：旧授权清理、新窗口持续存在、用户授权后同进程继续、GUI/core均可用；再从候选版升级下一版本，确认助手清理与记录不重复。
4. 回滚能恢复旧App文件，但清理过的系统授权不能自动恢复，回滚后可能仍需用户重新授权。不能承诺所有macOS版本固定零额外重启。

源码：Local VM `/home/cua/workspace/repos/deskflow-permission-update-20261218`。
本地证据：Local VM `/home/cua/workspace/permission-update-review-20261218`。
