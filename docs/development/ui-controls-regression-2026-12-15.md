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
