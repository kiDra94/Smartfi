// @file    theme.js
// @brief   Mockups: ?theme=dark switches to the dark tokens
// @author  Drazen Plavsic
// @date    2026-12-15
document.documentElement.dataset.theme =
    new URLSearchParams(location.search).get("theme") === "dark" ? "dark" : "light";
