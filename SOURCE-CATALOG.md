# Source catalog and exclusions

- main.cjs / preload.cjs: isolated Electron window, trusted IPC and shutdown handling.
- profile-store.cjs: validated, serialized, atomic local profiles.
- finance.cjs: allowlisted local native subprocess service.
- ui.js / style.css / index.html: one app's pages and navigation.
- lib/: reusable UI, original sprite, custom lettering and finance screens.
- fonts/: Virgil Display TTF, original build source and ownership notice.
- native/: compiled-from-source C++ banking/calendar/portfolio service.
- native-tests/, tests/, *.test.*: isolated unit and Windows acceptance tests.
- legacy/native/: 14 original C++ source files, preserved without private data or bitmap.
- tools/build-native.cjs: platform-appropriate compiler invocation.

## Deliberately excluded

Player profiles, ledgers, real identifiers, device recognition records, credentials, native executables, compiler objects, downloaded Electron runtimes, node_modules, caches, test fixtures, local rollback folders, portrait.bmp and screenshot-derived artwork, market datasets/snapshots with unreviewed redistribution terms.

## Supplied PowerShell attachments

The supplied Pester examples, old Pester documentation, PackageManagement files, psake/NuGet build scripts and Chocolatey installer are third-party infrastructure, not the user's original game. They were reviewed as text and not executed, installed, rebranded, or vendored. The Chocolatey installer can change module locations/PATH and remove unknown target files; the psake build includes Git checkout and a NuGet publishing task. The application does not depend on them. Their notices were not altered.
