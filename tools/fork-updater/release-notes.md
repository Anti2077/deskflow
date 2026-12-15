# Deskflow Anti2077 1.27.0.42

- Restore native number controls and check indicators; remove incomplete stylesheet arrows and switch tracks.
- Use slim scrollbars without boxed arrow buttons.
- Let the computer layout canvas fill its page; adapt labels to the available zoom level.
- Keep settings headings and rows at their minimum height inside scrolling pages.
- Reserve settings-page width for the active font and translation, preventing clipping with hidden horizontal scrollbars.
- Restore the input ranges, steps and MB/ms units lost during the UI rebuild.
- Add server settings regressions on both platforms and a native Cocoa run before Mac packaging.
- Retain the .40 deferred logging startup fix, Chinese translations, updater and Windows elevation request.

Native CI checks do not replace acceptance on the affected macOS 27.2.1 machine. Windows administrator input and an actual in-app upgrade remain unverified. UAC prompts require local confirmation.
