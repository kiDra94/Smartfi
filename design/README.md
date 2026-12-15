# SmartFi design

This folder holds the UI design of SmartFi (milestone M6). **The files here are the source of truth**; Figma is only where the designs are reviewed and approved.

| Folder / file | Content |
|---------------|---------|
| `mockups/` | Static HTML/CSS mockups, one file per screen (`<screen-id>.html`, IDs from [`docs/ui-screens.md`](../docs/ui-screens.md)), plus `cover.html`, `foundations.html` and `components.html` |
| `mockups/d-*.html`, `mockups/native.css` | Wireframes of the native wx dialogs (D-LOGIN … D-REJECTED): every state with its error messages, the tab order (purple numbers) and the shortcuts. `native.css` only imitates the GTK dialog frame; the real dialogs take their look from the system. |
| `mockups/d-dash.html`, `d-entries.html`, `d-accounts.html`, `d-reports.html`, `webview.css`, `shell.js` | The WebView screens inside the main window (D-SHELL). `shell.js` adds the native frame (menu, toolbar, book switcher, sync status, status bar) and the navigation; `?state=` switches the state (e.g. `negative`, `empty`, `reconcile`, `reverse`, `bookmenu`, `budgets`). They adapt to the window: 1000 × 800 is compact, from 1200 px wide the full layout. |
| `mockups/p-login.html`, `p-dash.html`, `p-quick.html`, `p-outbox.html`, `p-entries.html`, `p-settings.html`, `phone.css`, `phone.js` | The phone screens of the PWA at 390 × 844. Each page shows all states of one screen side by side, with notes on thumb reach, safe areas, the keyboard and the messages. `phone.js` adds the status bar, the tab bar, the keyboard and the annotation overlays (`data-tab`, `data-kb`, `data-ann`, `data-copy`). |
| `components.css` | The components (buttons, fields, cards, entry rows, badges, banners, charts, …) built only from the tokens; every mockup screen uses them. `mockups/components.html` shows each one with all its states and when to use it. |
| `tokens.css` | The design tokens (colours light and dark, typography, spacing, radius, shadows), named like the Tailwind v4 `@theme` variables. `shared/theme.css` for the apps is generated from it with `tools/export_theme.py` (see the main `README.md`). `tools/check_contrast.py` checks every text/background pair against WCAG AA; the CI runs it. |
| `approved/` | Screenshots of the approved screens: `<screen-id>-<theme>-<width>.png`, e.g. `D-DASH-dark-1440.png` |
| `explorations/` | Drafts that led to a decision, e.g. the two style variants of December 2026 (decision D23) |
| `fonts/` | Inter (SIL Open Font License, `OFL-Inter.txt`) |

## Figma

File: [SmartFi](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye). The Figma account is on the free Starter plan with a View seat:

- **Writing into the file is unlimited**: the mockups are pushed into it with the Figma MCP tool `generate_figma_design` (an HTML-to-design capture).
- **Reading is limited** to about 20 calls a month (`get_screenshot`, `get_design_context`, …), and editing with `use_figma` is not available.

So the designs are made in this folder, pushed into Figma for review, and the apps are built from the mockups and the approved screenshots. **Nothing is read back from Figma.** A change requested in Figma is made in the mockup and pushed again.

## Workflow

1. Write or change the mockup in `mockups/`. Use only the tokens from `tokens.css` (include `../tokens.css` and `theme.js`). `?theme=dark` switches to dark mode.
2. Serve the folder locally, e.g. `python3 -m http.server 4173 --directory design` (pushing doesn't work with `file://`).
3. Push the page into Figma:
   - In a scratch copy of the page (not in the repo), add `<script src="https://mcp.figma.com/mcp/html-to-design/capture.js" async></script>` to the `<head>`.
   - Call `generate_figma_design` with the file key to get a capture ID. Each ID is single-use and covers one page; several IDs can run in parallel.
   - Open the page with Playwright (Chromium) at the target size and the capture data in the hash: `…/<page>.html?theme=light#figmacapture=<id>&figmaendpoint=<url-encoded https://mcp.figma.com/mcp/capture/<id>/submit?bindVariables=true&promptId=<prompt-id>>&figmadelay=1500`, then wait about 15 s.
   - Call `generate_figma_design` again with the capture ID until it reports the new frame.
   - Sizes: desktop 1440 × 900 and 1000 × 800, phone 390 × 844; light and dark.
4. The frames are reviewed in Figma. Requested changes go back to step 1.
5. When a screen is approved, save its screenshots in `approved/` and note the frame in `docs/ui-screens.md`.
