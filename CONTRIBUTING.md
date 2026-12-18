# Contributing to Devi

Thank you for contributing to Devi!

## Development Standards
1. **Language & Style:** C++20 for Devi modules (`/W4 /utf-8`), C++17 compatibility inside `third_party/vanni_speech`. Follow RAII ownership and avoid raw `new`/`delete` without Qt parent ownership or smart pointers.
2. **Thread Safety:** Never block the Qt GUI event loop. Run UIA, screen capture, speech decoding, and automation on background workers and marshal results via `Qt::QueuedConnection` or `QMetaObject::invokeMethod`.
3. **Security & Privacy:** Never log API keys, tokens, or password fields. All new AI providers must read keys from `CredentialStore` and pass `PrivacyGuard` gates before screen capture.
4. **No Dead UI Controls:** Every QML control must bind to a real ViewModel property/action.
5. **Tests Required:** Every PR modifying core, AI, screen, automation, or speech behavior must pass all `CTest` suites (`.\scripts\run_build.ps1 -Config Debug -Test`).
