# Security status

This source release retains Electron 41.10.7 from the locally tested build. An npm package-lock audit during release reported one high-severity affected dependency (Electron), including GHSA-jr5w-w6x2-84p9 and additional advisories. See https://github.com/advisories/GHSA-jr5w-w6x2-84p9 .

Passing CI is a functional build/test result, not a clean dependency-security audit. Do not present this release as security-certified or ready for unrestricted binary distribution. npm reports a major-version fix is available; upgrading requires a separate runtime download and Windows acceptance regression. It was not silently applied during source publication.

The app loads local content with CSP, sandbox/context isolation, no renderer Node integration, blocked navigation/new windows, and validated main-frame IPC. These reduce exposure but do not negate upstream vulnerabilities. No real brokerage access or credentials are supported.
