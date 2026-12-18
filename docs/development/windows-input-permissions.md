<!-- SPDX-FileCopyrightText: (C) 2026 Deskflow Developers -->
<!-- SPDX-License-Identifier: MIT -->

# Windows 管理员窗口输入

预览包安装在用户目录，`PrivilegesRequired=lowest`，不安装系统服务；邻接配置使它运行于桌面模式。
`daemon/elevate` 只影响已安装的服务，不能提升此模式的核心进程。GUI 保留 highestAvailable 清单，
但清单只是启动请求，实际权限必须读取进程令牌，标准账户也不保证因此获得管理员权限。

.44 提供“文件 → Windows 输入权限”，分别读取 GUI 和其所启动核心的 TokenElevation。
查不到或未启动的核心显示“未核实”，不会根据 GUI 权限推断核心权限。服务模式不显示桌面重启按钮。

选择“以管理员身份重启”调用 Windows `ShellExecuteExW` 的 `runas` 动词：
本机用户确认后，子进程先等原 GUI 退出（最长15秒），再恢复原配置/状态路径并检查单实例。
取消或启动失败不会停止当前连接；启动确认后保存运行状态、停止核心并关闭 GUI。
重启只传递明确的配置和状态路径，不重放 reset 等原始参数；命令参数采用 Windows 引号规则。
已提权 GUI 遇到同版本残留核心时，通过原有 IPC 停止它并重建，以继承管理员令牌。
不强杀不明进程、不关闭 UAC、不修改系统权限策略。替换用户正在用的 App 和响应真实 UAC 均需本机实际操作。

键盘/鼠标 SendInput 返回失败时记录限频警告（最多每线程每10秒一次），并提示权限诊断入口。
Windows 不保证能通过 GetLastError 判断 UIPI，因此警告不把所有失败断言为权限问题。

验证：WindowsElevationTests 在 Windows 使用 CommandLineToArgvW 检查带空格、中文、引号、尾反斜杠
及 shell 字符的参数往返；读取真实令牌并检查重复调用不泄漏句柄；创建无提权测试子进程验证退出等待。
这些检查不发起真实 runas/UAC，也不证明管理员应用能接收到远程输入；真实用户确认、取消、连接恢复、
中文输入法以及管理员应用操作仍需两机实测。UAC 安全桌面和登录屏幕不在本预览包承诺范围。

来源（2026-12-18查阅）：
- https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-sendinput
- https://learn.microsoft.com/en-us/windows/win32/api/shellapi/nf-shellapi-shellexecuteexw
- https://learn.microsoft.com/en-us/windows/win32/api/shellapi/nf-shellapi-commandlinetoargvw
