# Mac 横向滚动方向修正 · 2026-12-17

## 范围与依据

基线为 master `4b7736fb35b0dac0fbd38e5705e262f384daa47d`（.42的源码与CI发布条件修正）。用户报告Mac触控板向Windows横向滚动反向，要求修正并通过应用内更新交付。

查阅路径：`OSXComputer::handleCGInputEvent` → `Server::onMouseWheel` → `ClientProxy1_3::mouseWheel` → `ServerProxy::mouseWheel` → `MSWindowsComputer::fakeMouseWheel` → `MSWindowsDesks` 的 `MOUSEEVENTF_HWHEEL`。协议 `ProtocolTypes.h` 的 DMWM 文档定义水平正数为右，Windows输出直接使用此增量；Mac现有精细与普通Quartz捕获直接传递原始X，缺少原生方向转换。旧Carbon路径已有X反号。

修正仅发生在Mac捕获处，由 `OSXScrollDelta` 统一处理Quartz/AppKit X反号；Y原样传递。没有读取/改写系统自然滚动选项，不修改接收端人工反向选项，不改变协议、Windows注入或其他平台。保留120单位/档、点数校准、INT16限幅、分数累积、阶段/连接代数清理和惯性事件路径。极端普通滚轮INT32_MIN作饱和转换，避免有符号溢出。

若此前手动开启Windows接收端的“反向横向滚动”来补偿旧问题，更新后应恢复该选项。针对Windows双机实际手感的验证仍需用户环境；其他平台既有方向差异不在本补丁的修复声明中。

## 本轮验证

- Linux Qt6.8.3实际common目标和输入/设置测试：方向9项行为/数据行、既有InputDelta17项行为/数据行、Settings11项行为通过；Qt框架各另有init/cleanup两项，不算行为用例。
- Mac Apple Silicon：使用真实CGEventCreateScrollWheelEvent与NSEvent转换，在独立临时目录编译运行同一生产转换器及`OSXScrollDirectionTests.mm`，行/像素、正/负/零X及上下Y的12组转换通过。不发布输入事件，不替换当前安装、不重启Deskflow。
- 同一原生检查使用旧“不反转X”的测试副本失败，证明回归针对旧方向行为。
- clang-format20.1.0、工作流actionlint、REUSE及diff检查另见执行记录。
- Mac完整应用编译、Windows完整构建、两端输入/更新器回归、安装包和清单由fork-preview CI负责；CI结果未到时不声称这些已完成。
- 没有实际在Windows应用上执行双指横向拖动验收；原生事件字段检查不等于两机端到端测试。

## 交付

版本1.27.0.43，沿用自家`fork-preview/update.json`。当前用户Mac已确认运行.42，具备帮助菜单的分支更新入口；.43发布并推进清单后可以检查获取。现有安装器仍有首次签名/系统权限的限制，真实升级和权限延续需实测。

本版未合入快捷键习惯翻译候选；原生触控板手势、141逻辑像素逐屏切换仍未交付。Windows管理员窗口和UAC安全桌面验证边界保持既有记录。
