# Deskflow Anti2077 1.27.0.40

- Defer GUI log delivery to prevent re-entering Qt text layout during startup.
- Keep the system fixed-width log font instead of overriding it with a stylesheet font family.
- Add log-layout regression coverage, including a native Cocoa run before macOS packaging.
- Retain the rebuilt UI, Chinese translations, updater and Windows elevation request.

The macOS 27.2.1 crash reported for 1.27.0.39 still requires confirmation on the affected machine. Windows administrator input and an actual in-app upgrade remain unverified. UAC prompts require local confirmation.
