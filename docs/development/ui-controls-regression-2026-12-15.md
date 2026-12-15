# Server configuration UI correction — 2026-12-15

Baseline: b1dc2e34a4c03416e1900d9d80d6a07a88e4c88e (master; .40 packages use 2b894a4a).

## Corrected behavior

- Spin boxes and check indicators use the platform style instead of partial complex-control CSS. Scrollbars have slim handles and no boxed arrow buttons.
- The computer canvas has a 240 logical pixel minimum and receives the space previously taken by a bottom spacer. Labels use font metrics and show fewer lines at small zoom levels.
- Wrapped settings pages preserve their layout minimum so headings are not compressed.
- Restore server input limits, increments, and MB/ms suffixes from pre-rebuild 5d3673fc. This prevents Qt defaults from clamping 250/300/5000 to 99 or Mac scrolling 120 to 99.99.

## Verification actually executed

Linux / Qt 6.8.3: three ServerConfigDialogTests behavioral cases pass, plus initialization and cleanup (five QtTest entries). The Chinese run also passes. The tests open the dialog, click the Advanced navigation button, check visible page geometry, enable controls, step a number, and toggle the external-file group.

The same behavioral cases fail against the unchanged baseline: clamped values, canvas height 74, and failed stepping. This is evidence that the regression detects the original defects.

Chinese screenshots were inspected locally. Translation refresh is stable on a second run; Chinese lrelease reports 419 finished, zero unfinished active entries. REUSE lint and clang-format 20 checks pass locally.

## Platform acceptance

The preview workflow runs the new tests on Windows and Mac, with a separate native Cocoa run before packaging. Cocoa screenshots are retained in deskflow-macos-ui-regression. At the time of this local record the new native run has not completed. Linux screenshots do not establish Mac appearance or affected-machine acceptance.

Still pending: installation and UI acceptance on the reported macOS 27.2.1 machine, Windows administrator/UAC behavior, and an actual in-app upgrade.

## Build integration correction

The initial .41 CI (49465772915 and 49465699696) failed compiling the new test because ServerConfigDialog.h depended on the GUI library's private include directory. Windows, Debian and FreeBSD logs all report missing ComputerSetupModel.h. The local review executable had that directory on its include path and masked the issue.

Use includes rooted at src/lib in ServerConfigDialog.h so consumers can compile it using the exported include path. Verify the test translation unit with the GUI-private include directory omitted before rebuilding.


## Minimum-width correction after CI 49468030976

Windows x64/ARM64, FreeBSD, Debian and other completed non-Flatpak jobs now build and test successfully. The preview Mac ARM job did not acquire a runner; annotations explicitly report capacity constraints. It was retried separately.

Both Flatpak architectures compile successfully but fail the existing advanced-page regression under Qt 6.11.3 / QPA minimal: horizontal range 82, expected zero. This was reproduced exactly on local Qt 6.8.3 with QPA minimal; the offscreen-only local run had missed it. The hidden horizontal scrollbar did not propagate the page's minimum width, and the explicit dialog minimum prevented automatic growth.

Forward the page minimum width and vertical-scrollbar allowance through the scroll area's minimumSizeHint, then expand the server dialog's baseline minimum to its content minimum after loading controls. Keep the existing zero-overflow assertion.

Executed locally: the unchanged baseline fails with 82 pixels of horizontal overflow; all three behavioral cases pass on the corrected code under minimal and offscreen, in English and Chinese (initialization/cleanup are separate). This is a focused local executable using the production sources; full repository configuration was attempted but the local toolchain lacks OpenSSL development dependencies, so the actual repository test target remains for CI verification. No translation strings changed; lrelease reports 419 finished, zero unfinished. Native Cocoa, package verification, affected-machine acceptance and the other platform limitations above remain pending.
