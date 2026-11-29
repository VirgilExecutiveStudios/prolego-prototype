# PROLÉGO. — VIRGIL.

Independent Electron interface prototype. Your existing C++ installation, profiles, fictional bank journals and paper brokerage remain separate. This prototype does not import them or reproduce their finance engines. Charts use illustrative data, not live market data. Local player IDs are profile selectors, not authentication.

## Run from source

With Node.js and npm installed, run npm ci and then npm start in this folder. Electron is downloaded at install time. npm run check checks JavaScript syntax. npm pack creates a source package, not an installer. GitHub Actions and GitLab CI configs check source on changes; installed builds do not update automatically.

## Page directory

Loading → Title → Create Account / Resume / Sign In → Home → Cockpit. Quit closes the app. Submit player ID with Enter. Home keeps the portrait and three collapsible panels above the navigation. Cockpit has separate settings for example charts, fund categories, strategies and layout preference. These are UI settings, not simulated orders or connected funds.

The portrait is drawn in code and keeps the same pose as options change. Gender and heritage are profile details, not automatic appearance or finance settings. The private screenshot-derived asset, profiles, financial journals and executables are excluded. No Figma file or remote repository was created by this package.
Reusable libraries: lib/widgets.mjs exports createWidgets(root) for buttons, selects, text and panels. lib/sprite.mjs exports drawSprite(canvas, look) and its option lists. The Courier artwork is original code-generated art, not traced or extracted. Original library code and pixel lettering are MIT licensed; original Courier artwork is offered under CC0 1.0. See LIBRARY-LICENSE.md.

The shared widgets cover Loading, Title, Create Account, Sign In, Home and Cockpit. The custom 3×5 alphabet is drawn as SVG for short headings; body copy and inputs retain readable system text. The original screenshot is not included.

## Cockpit update
The black draggable header uses Electron window operations for minimize, maximize/restore and close. The New Investment picker saves a route and selection, not a trade. A startup notice explains the scope before the title page. Virgil Display is an original uppercase heading font, supplied as fonts/VirgilDisplay.ttf with a FontTools build script. Font metadata credits Virgil Executive Studios. No independent certification, registration or trademark clearance was performed. The font is not included in the existing MIT library grant.

Windows caption buttons are native title-bar-overlay controls, not drawn button substitutes. Runtime behavior still requires testing in Electron on Windows.
