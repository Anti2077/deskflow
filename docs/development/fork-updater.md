# Anti2077 分支应用内更新

支持 Mac Apple Silicon（当前测试包要求 macOS 15+）和 Windows x64 用户安装。
首次须手动安装包含本功能的版本；旧版 1.27.0.35 无法自动获得新更新入口。

## 用户流程

帮助菜单 → 检查本分支更新 → 阅读说明 → 下载更新 → 安装并重启。
启动时是否检查继续使用既有偏好；手动检查不受该偏好影响。
检查和下载均不会自行安装；只有点击“安装并重启”才启动安装。

更新清单固定为 `https://github.com/Anti2077/deskflow/releases/download/fork-preview/update.json`。
它表示维护者发布的 preview 通道，不等于 Git 分支每次提交都适合安装。
只接受本仓库 `anti-v<四段版本号>` 下本平台的指定安装包，按四段数字比较，拒绝降级。
下载使用 HTTPS，校验清单中的大小和 SHA256，启动安装前再次校验。
这套校验信任 GitHub 仓库和 HTTPS，未实现独立签名的清单。

## 安装行为

- Mac：拒绝从挂载卷直接自更新，要求应用与父目录可写。助手从应用外运行，重新核对 DMG 哈希、bundle ID、版本、arm64 架构及代码签名完整性；在同一文件系统暂存，等待 GUI 退出，并确认旧 GUI/core 无占用后替换。失败保留旧版；替换后启动失败会回退。`open` 接受启动后即视作安装完成，未实现新进程崩溃健康检查。失败日志在 `~/Library/Logs/Deskflow/fork-updater.log`。
- Mac 测试包仍为 ad-hoc 签名、未公证。代码签名完整性验证不等于开发者身份签名或公证。更新后的辅助功能权限是否需重新授权，须以真实安装验收为准。
- Windows：沿用12月3日用户安装版的 AppId，使用现有程序目录，保留设置。启动 Inno 用户安装器，安装完成后重新运行程序，不要求系统重启。本流程不解决 UAC/管理员窗口控制问题。
- 退出前保存窗口、连接配置和核心原运行状态，避免升级后因停核覆盖自动启动偏好。

## 维护与构建

1. 修改 `tools/fork-updater/preview-version.txt`，使用严格递增的四段版本，每段不超过65535；修改 `release-notes.md`。
2. `.github/workflows/fork-preview.yml` 在 `build/fork-updater-*` 分支推送或手动运行时构建。默认只生成两平台安装包与清单附件，不修改已发布更新源。
3. `FORK_RELEASE_VERSION` 强制统一两平台程序、安装器、清单的版本号，避免 Git 提交数产生不同版本。CI 使用 Qt 6.8.3。
4. 两端构建、既有输入相关测试、更新模块测试必须成功。Mac 另运行临时应用的安装助手检查，Windows 安装器需补真实升级验收。
5. 完成验收后，在该提交手动运行工作流并明确选中 `publish`，才发布不可覆盖的 `anti-v<版本>` 包，最后推进 `fork-preview/update.json`。更新源只允许前进，不覆盖同版本包；同一时间仅一个发布任务写入。
6. 下载 `fork-preview-complete` 附件可获得两个安装包、`update.json`、SHA256 与源提交记录。首次手动分发该安装包作为引导版本。

## 可重复检查

```sh
cmake -S tools/fork-updater/tests -B build-updater-tests -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8.3
cmake --build build-updater-tests
ctest --test-dir build-updater-tests --output-on-failure
python3 tools/fork-updater/tests/test_manifest.py
# 仅在 Apple Silicon Mac 上，使用临时夹和微型应用，不操作已安装 Deskflow：
python3 tools/fork-updater/tests/mac_helper_test.py
```

更新模块测试使用模拟网络与非执行安装包字节，覆盖四段版本、源与资产限制、下载完整性、取消重试、缓存篡改和界面不自动安装。
Mac 助手测试使用真实系统挂载和签名命令、微型临时应用；启动失败通过测试副本注入错误，不能代替真实 Deskflow 的两端升级验收。
原生触控板手势尚未接入安装包；当前精细滚动源码不因本功能改动。
