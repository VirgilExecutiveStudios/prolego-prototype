# PROLÉGO. — VIRGIL.

One local learning app: an Electron interface backed by a C++ finance service. The original native project source is preserved in legacy/native/; it is not a second user-facing application.

## Run from source on Windows

Install Node.js 24 and Visual Studio C++ Build Tools (including ARM64 tools on ARM64 Windows). Extract or clone the complete repository to a writable folder. Open a terminal in that folder:

~~~powershell
npm ci
npm run check
.\Start-Prolego.cmd
~~~

npm ci downloads Electron. npm run check compiles the native service using installed build tools and runs syntax, sprite, route and main-process tests. No broker or API credentials are needed. Do not run the attached third-party Pester/Chocolatey examples; they are not dependencies. This is source distribution, not a prebuilt installer. The already-installed local build bundles its own runtime and uses the Desktop launcher.

## What works

Loading and disclaimer, native Windows title-bar controls, fullscreen, local profile selection and creation, character controls, stats metadata, investment-category picker, banking transactions, named schedules and monthly preview/advance, and multiple independent paper-yield portfolios. The UI calls the C++ service with validated IPC and no command shell. Profiles and finance ledgers persist below the application's userData directory; bank and brokerage are separate. IDs are local profile selectors, not authentication.

The schedule model has days 1–28 and advances manually. Paychecks precede same-day bills; unfunded bills are logged missed without overdraft/retry. Portfolio yield is an effective annual percentage (4.5 means 4.5%); idle cash earns no yield. Charts are samples, not market quotes. Choosing a category does not enable a distinct pricing model.

## Tests and limits

Windows ARM64 local validation included nine native scenarios, nine main-process scenarios, 20 sprite variants, three route branches, and three Windows GUI acceptance runs (including installed copy). These historical local results do not mean every platform or future commit is validated. CI compiles and runs non-GUI tests on Linux; native Windows controls are covered by the local acceptance record, not Linux CI. Optional native regression: python native-tests/test_engine.py (python3 on Linux). Graphical acceptance: see tests/acceptance.cjs; it requires --prolego-test and uses isolated fixtures.

Live market feeds, autonomous investment agents, complete legal/tax compliance, every fund pricing model, and automatic legacy-save conversion are not implemented. Existing native saves were preserved, not included or converted. No real trades, filings, accounts or credentials are connected.

## Reuse and contents

See SOURCE-CATALOG.md and LIBRARY-LICENSE.md. The lib/ code is MIT; original Courier artwork output is CC0. fonts/ has its own reserved-rights notice. No blanket license is granted for original legacy source or brand marks. Third-party dependencies retain their own terms.

## Known dependency warning

The retained Electron version has an npm high-severity audit finding. See SECURITY.md. Passing build checks is not a security clearance; a major runtime upgrade and regression testing remain required before broader distribution.
