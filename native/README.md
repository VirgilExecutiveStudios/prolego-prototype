# Local paper-finance subprocess bridge

Built and runtime-tested on Windows ARM64 with installed Visual Studio Community 2026 MSVC. No additional dependencies or runtimes installed. Native files are local integration work, not a published release. No Desktop saves, screenshot assets, datasets, or prebuilt Desktop executables were copied. The three finance headers are unmodified copies; finance-core.hpp is the prefix of existing main.cpp through `Ledger load`, before `void status`, preserving its calculation/journal APIs. bridge.cpp adds validated argv commands and JSON serialization.

## Build and test

From the `prolego-finished` directory in PowerShell:

```powershell
& .\native\build.cmd arm64
python .\native-tests\test_engine.py
```

Windows build.cmd discovers Visual Studio through vswhere, initializes the requested ARM64 or x64 tools, and invokes MSVC with C++17 and the static runtime. npm run build:native builds for the current architecture. On Linux it invokes g++ and keeps the prolego-engine.exe filename for the IPC contract; this is an ELF executable on Linux, not a Windows binary. Windows ARM64 was locally validated; x64 parity is not claimed.

Nine Python unittest scenarios passed, exit code 0; each exercises multiple requests/assertions. Logs: `native-tests/test-results.txt`, `build-results.txt`, and `executable-sha256.txt`. Tests create disposable unique fixtures exclusively under native-tests and remove them afterwards. Covered: read-only defaults, independent roots, banking cents arithmetic, rejected inputs with unchanged ledger hashes, preview nonmutation, same-day ordering, missed bills, month persistence, schedule deletion, quoted/backslash/Unicode names, APY reference, bank/brokerage isolation, corrupt data, stale lock and pending-file preservation. Symlink/junction rejection is implemented, not exercised by the suite (Windows link privilege varies). No GUI interaction is claimed here.

## Invocation

```text
prolego-engine.exe --root ABSOLUTE_PER_PLAYER_DIRECTORY COMMAND [ARGUMENTS]
```

Use `execFile` or `spawn` with an argument array, `shell:false`, UTF-8 decoding, `windowsHide:true`. Every argument including a schedule name is a separate argv item. Root must be absolute; it may contain spaces or Unicode. No implicit cwd data access. Ancestor symlinks/junctions and linked ledger files are rejected. This guard is not a sandbox against a malicious local process racing filesystem changes. Do not pass original Desktop save directories. Parent owns identity/path allowlisting, sanitized player/portfolio IDs and preserving/importing original saves. Many independent portfolios work by selecting different roots.

Parent convention: bank/calendar root `<player>/bank`; portfolio roots `<player>/portfolios/<id>`. Each root can hold `bank.ledger` and/or `portfolio.ledger`, but no automatic money transfer connects them. `state` creates nothing. Mutation needs explicit init. Existing unrelated ledgers at a root are validated before mutation.

The program writes exactly one compact JSON line to stdout and exits. Success exit 0 with `ok:true`; rejection exit 1 with `{"ok":false,"error":"human-readable message"}`. It never prints banners/prompts. JSON escapes quotes, slashes and control characters, preserves valid UTF-8, and byte-escapes invalid text from corrupt journals. No stderr on normal protocol errors. Wrong command counts or invalid numeric/kind/day/name arguments fail before ledger replacement. Existing lock or pending files cause failure and are preserved. Successful saves use the reused atomic MoveFileExW pending-file replacement. On I/O failure a pending file can remain for manual recovery: therefore the guarantee is unchanged committed ledgers, not zero filesystem effects under disk/OS failure.

## Commands

| Command and arguments | Behavior |
|---|---|
| `state` | Read-only state; bank and portfolio null until initialized. |
| `bank-init CHECKING SAVINGS DEBT` | One-time fictional opening bank balances, dollar strings including 0; rejects existing bank journal. |
| `bank-post OP DOLLARS` | OP is paycheck, bill, save, credit. Positive dollars with at most 2 decimal places. Paycheck adds checking; bill spends checking; save transfers checking to savings; credit reduces checking and debt equally. Insufficient checking or overpayment rejected. |
| `schedule-set ID KIND FIRST SECOND DOLLARS NAME` | KIND paycheck or bill. ID 0 creates; existing ID updates. FIRST 1..28, SECOND 0 for once/month or distinct day 1..28. DOLLARS 0 deletes an existing schedule, never creates one. NAME 1..32 UTF-8 bytes without control characters. At most 32 active schedules. Use IDs returned in state, not array indices. |
| `budget-preview` | Read-only hypothetical next 28-day month, plus preview object. Requires bank initialized. |
| `budget-advance` | Recomputes current preview, commits month and events, returns new state plus the applied preview. Requires an active schedule. |
| `portfolio-init CASH APY` | One-time positive paper cash and hypothetical annual APY 0..25. NAV starts 100. |
| `portfolio-status` | Read-only, requires initialized portfolio. |
| `portfolio-buy DOLLARS` | Buy fractional paper shares with idle paper cash. |
| `portfolio-sell SHARES_OR_all` | Sell exact share quantity or `all`. |
| `portfolio-advance DAYS` | Positive integer 1..36500, cumulative maximum 365000. Applies effective annual rate to NAV; idle cash earns nothing. |
| `portfolio-deposit DOLLARS` | Add fictional paper cash; unrelated to bank. |
| `portfolio-withdraw DOLLARS` | Remove only idle paper cash; unrelated to bank. |
| `portfolio-set-apy APY` | Set 0..25 hypothetical annual APY for future days. |

State response (all successful commands return these keys):

```json
{"ok":true,"bank":{"checkingCents":10000,"savingsCents":5000,"debtCents":2500,"cashCents":15000},"month":0,"schedules":[{"id":3,"kind":"bill","name":"Rent","first":1,"second":0,"amountCents":5000}],"portfolio":null}
```

bank is null before bank init. Portfolio is null before portfolio init; otherwise it is an object with numeric `cash`, `shares`, `nav`, `apy`, `day`, `equity`, `flows`, `pnl`. Portfolio money fields are dollars, not cents; shares/NAV use floating point with JSON precision up to 12 decimals. Format dollar UI values to 2 decimals, but never round shares before sending `sell`; `all` avoids residual shares. Bank and schedule money fields are integer cents. `cashCents` is checking+savings, not net of debt.

Both budget commands additionally include:

```json
{"preview":{"end":{"checkingCents":7500,"savingsCents":5000,"debtCents":2500,"cashCents":12500},"report":"Readable fictional calendar report","missed":false,"events":["paycheck 5000 506179"]}}
```

`events` are legacy journal strings (amount cents and hex-encoded name), intended for audit only; display `report` or structured end balances. `budget-advance` returns post-advance month, while preview describes the month just applied. Paychecks post before bills on the same day. Unaffordable bills are marked missed, not subtracted and not retried later in the month. Month maximum 1200. Bank total cash cap is 100,000,000,000 cents. Portfolio arithmetic caps follow legacy MAX=1e12 dollars. Bank journal max 10001 rows and portfolio max 100000 rows are enforced.

## Bounded limitations / integration responsibilities

- Educational fiction only: no real orders, broker connection, credentials, custody, withdrawals of real funds or market-data network access.
- Budget months are 28-day practice periods, not Gregorian calendar dates. No bank APY, new credit draw, savings withdrawal, real credit scoring, or automatic bank-to-brokerage transfers.
- Existing Desktop profiles/saves are untouched and are NOT auto-migrated by this executable. Parent must not claim original finance state was imported without a separate reviewed migration.
- Portfolio is the existing fixed-hypothetical-APY model. No new ETF replay or live prices were added; existing external data sources are not consumed here.
- Parent should serialize commands per root and disable duplicate mutation clicks. Journal file locks protect individual mutations; a returned `state` can reflect a concurrent later change. Budget advance recomputes its preview and checks its own locked snapshot, but does not accept a token binding it to a previously displayed preview; require confirmation in UI and prevent other app writes between preview/advance.
- Local roots are not authentication and no encryption is provided. All supplied player data is fictional. Writes require directory permissions; disk/antivirus failures are reported without weakening security.
