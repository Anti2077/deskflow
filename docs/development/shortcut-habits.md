<!-- SPDX-FileCopyrightText: (C) 2026 Deskflow Developers -->
<!-- SPDX-License-Identifier: MIT -->

# 快捷键习惯（实验性）

本功能在 **Windows 接收端的客户端配置** 中设置，面向 Mac 键盘控制 Windows 的场景。
默认关闭，升级或仅选择键位习惯不会自动启用；界面明确标注“实验性”。只有手动勾选“翻译快捷键”并保存才启用，恢复默认值会关闭；不改变 Mac 本机的键位。选择“我习惯 Windows 键位”时按 Ctrl+C 等原有 Windows
组合；选择“我习惯 Mac 键位”时，以下 Command 组合转换为对应 Windows 组合：

| 操作 | Mac 习惯输入 | Windows 输出 |
| --- | --- | --- |
| 复制 / 剪切 / 粘贴 / 全选 | Command+C/X/V/A | Ctrl+C/X/V/A |
| 撤销 / 保存 / 查找 / 打印 | Command+Z/S/F/P | Ctrl+Z/S/F/P |
| 新建标签 / 关闭 | Command+T/W | Ctrl+T/W |
| 切换应用 / 反向切换 | Command+Tab / Shift+Command+Tab | Alt+Tab / Shift+Alt+Tab |

每条规则均可取消勾选；编辑规则在额外按住 Shift、Alt、Ctrl、AltGr 时不匹配；应用切换允许 Shift 反向，其他额外修饰键不匹配。未匹配组合
沿用原始含义，例如 Command 对应 Windows 键。开启本功能时绕过旧的修饰键替换表，避免重复转换；
关闭后恢复既有路径。单独点按 Command 仍对应一次 Windows 键点按。

应用例外使用 Windows 前台进程的文件名，不区分大小写，以英文分号分隔。默认排除
WindowsTerminal.exe、OpenConsole.exe、conhost.exe、mintty.exe 和 mstsc.exe。无法读取前台
进程身份时保持原始输入。终端快捷键、IDE 内嵌终端和第三方远控请按实际情况添加例外；
同一进程内的编辑器和终端目前不能自动区分。不提供重做、退出应用、文本导航
和系统安全组合键的转换预设，也没有 Windows→Mac 翻译。

规则在按下时确定，连按/抬起沿用相同键身份。候选 Command 延迟发送，匹配后生成 Ctrl，
不先发送 Windows 键。真实 Ctrl 与生成的 Ctrl 共享聚合状态，左右真实修饰键保留。
输出按键身份在连接内分配，避免与来源扫描码及合成修饰键碰撞。

离开电脑、断线和配置保存导致的连接重启均释放翻译层状态；已有平台层释放机制继续保留。
进入新电脑时先等待已按住的修饰键全部释放，避免把别处开始的组合带入。保存后先松开按键再继续。
此功能不解决 Windows 管理员窗口或 UAC 安全桌面的既有权限问题。

## 验证入口

- `ShortcutTranslatorTests`：规则、例外、状态、分配与确定随机序列；初始化/清理与行为数分开统计。
- `ClientConfigDialogTests`：设置保存/取消/恢复和滚动布局，可用 `SHORTCUT_TRANSLATION` 指定中文 QM，
  用 `SHORTCUT_SCREENSHOT` 保存界面图。
- 分支工作流 `Shortcut habits native checks`：Windows x64 与 macOS ARM 的完整源码构建及相关测试，
  不生成 Release、不更新应用内更新源。

Linux 环境的可移植测试不等于 Mac→Windows 两机实测。检查 Windows 实际应用是否执行预期操作、
中文输入法、非美式布局、管理员窗口及切屏/断线后继续输入，才能完成实机验收。

## 1.27.0.44 集成

基于 .43 主线 c59f980c 合入候选 822366db，保留横向滚动方向与小增量处理。
打包工作流在 Windows x64 / Mac ARM 运行快捷键核心、按键状态、配置与客户端界面回归，
Mac 另运行 Cocoa 客户端界面检查。上述检查不替代两机应用验收。

## 1.27.0.46 应用切换

Windows 接收端增加可单独关闭的“切换应用 (Tab)”规则。启用实验性翻译、选择 Mac 习惯后，
Command+Tab 输出 Alt+Tab，Shift+Command+Tab 输出 Shift+Alt+Tab。
按住 Command 时保留合成 Alt，反复按 Tab 或自动重复均沿用同一会话；松开 Command 释放 Alt。
切换器打开后焦点可能变为系统界面或排除的应用，已经开始的会话仍保持 Alt，不突然改发 Windows 键；
首次在例外应用中按下 Tab 仍遵守原始输入规则。鼠标事件不提前结束正在进行的切换。
左右 Command、双 Command、真实 Alt 和切屏/断线清理分别检查，实际 Windows 切换器交互仍需两机验证。
保留 .45 的 Mac 授权更新修正；该修正的实机授权验收属于独立范围。
