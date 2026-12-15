# SmartFi

[![CI](https://github.com/kiDra94/Smartfi/actions/workflows/ci.yml/badge.svg?branch=development)](https://github.com/kiDra94/Smartfi/actions/workflows/ci.yml?query=branch%3Adevelopment)

**SmartFi** is a lightweight, cross-platform desktop application for managing your personal finances. Featuring an intuitive user interface based on **wxWidgets**, SmartFi helps you keep track of your income and expenses without ever having to upload your data to the cloud.

## Download (Linux)

Pre-compiled binaries will be available here once the first stable version is released.

## Features

* **Easy Tracking:** Quickly record transactions (income & expenses).
* **Double-Entry Bookkeeping:** For those who want maximum precision.
* **Categorization:** Assign your expenses to categories (e.g., Rent, Groceries, Leisure).
* **Comprehensive Dashboards:** Keep an eye on your current balance and monthly reports.
* **Privacy First:** Your financial data is stored locally – no cloud required.
* **Native Performance:** Built with C++ and wxWidgets for a fast and resource-efficient experience.


## Design

The UI design lives in [`design/`](design/README.md) (HTML mockups, design tokens, approved screenshots). The screens are reviewed in the Figma file [SmartFi](https://www.figma.com/design/eaEVHCKWRFfaK1PirG9Eye); the list of all screens is in [`docs/ui-screens.md`](docs/ui-screens.md), the specs for building them in [`docs/ui-handoff.md`](docs/ui-handoff.md).

### Theme for the apps

Both apps (the WebView of the desktop app and the PWA) use Tailwind v4 with the SmartFi theme in [`shared/theme.css`](shared/theme.css). That file is **generated** from the design tokens, so never edit it by hand:

1. Change the token in `design/tokens.css` (light value in `:root`, dark value in `[data-theme="dark"]`).
2. Check the contrast: `tools/check_contrast.py`
3. Write the theme: `tools/export_theme.py` (also copies the Inter font to `shared/fonts/`)
4. Commit `design/tokens.css` and `shared/` together. The CI runs `tools/export_theme.py --check` and fails if `shared/theme.css` is out of date.

In the app's CSS, import it after Tailwind: `@import "tailwindcss"; @import "<path>/shared/theme.css";`. Then utilities such as `bg-surface`, `text-income`, `rounded-lg` or `shadow-card` use the tokens; Tailwind's default colours are switched off. Dark mode follows the system; `<html data-theme="light">` or `"dark"` forces one.

## Tech-Stack

* **Language:** C++17
* **GUI Framework:** [wxWidgets](https://www.wxwidgets.org/)
* **Build System:** CMake

## Installation & Build (Developers)

### Prerequisites

- **OS:** Linux (Ubuntu/Debian recommended)
- **Build Tools:** CMake (>= 3.19), `build-essential` (g++, make), and `git` (required to fetch Catch2 automatically).
- **Libraries:** wxWidgets 3.2+ (including core, base, net, and webview modules) and WebKit2GTK development files.

Install all required dependencies via `apt`:
```bash
sudo apt update
sudo apt install build-essential cmake git libwxgtk3.2-dev libwxgtk-webview3.2-dev libwebkit2gtk-4.1-dev
```

### Build Instructions

- Clone or download the repository, then navigate to the project root directory.

- Build the main application and unit tests using CMake:
```bash
mkdir build && cd build
cmake ..
make
```

To run the application:
```bash
./smartfi
```

To run the unit tests (Catch2 Framework):
```bash
ctest
```

Every source file in `src/core` and `src/server` needs a test file next to it (`money.cpp` → `money_test.cpp`). To check that none is missing, run this from anywhere inside the repository:
```bash
tools/check_tests.sh
```
It prints `missing test: <path>` for every file without a test and exits with 1, otherwise it exits with 0. Pure interfaces that need no test are listed in `tools/test_exempt.txt`, one path per line.


## Screenshots

In progress!


## Contributing

Contributions are more than welcome! 

1.  Fork the project.
2.  Create a feature branch (`git checkout -b feature/[issue-nbr]/AmazingFeature`).
3.  Commit your changes (`git commit -m '#[issue-nbr]: Add some amazing feature'`).
4.  Push to the branch (`git push origin feature/[issue-nbr]/AmazingFeature`).
5.  Open a Pull Request.


## License

Apache License 2.0 © 2026 SmartFi Contributors

See the [LICENSE](LICENSE) file for details.


## Contact

Created by [@Drazen Plavsic](https://github.com/kiDra94) and [@Martin Orthacker](https://github.com/martinorthacker)