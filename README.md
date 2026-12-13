# TETRIS.BROCK

A classic-style Tetris clone built in C++ with SFML 3. Features both human play and an autonomous AI bot, customizable controls, configurable Delayed Auto Shift (DAS/ARR), and persistent JSON high-score tracking.

## Features

* **Two Game Modes:** Play manually (`HUMAN`) or watch the built-in 2-ply lookahead beam-search bot (`AI`) play.
* **Modern & Classic Mechanics:** Includes a 7-bag randomizer, Next and Hold piece queues, soft/hard drops, and line-clear animations.
* **Customizable Settings:** Adjust auto-repeat delay/speed (DAS/ARR), toggle animations, and rebind all gameplay keys directly from the in-game pause menu.
* **Persistent Stats:** Automatically records match history, total lines cleared, and human high scores to `PlayerDat.json`.

## Requirements

* **C++17** or newer compiler (required for `std::optional` and SFML 3)
* **[SFML 3.1.0](https://sfml-dev.org)** (`Graphics` and `Window` modules)
* **[nlohmann/json](https://github.com)** (single-header `json.hpp` located at `json/json-develop/single_include/nlohmann/json.hpp`)
* **Assets:** Ensure the `Assets/` folder containing `Background.png` and `ARIAL.TTF` is accessible at runtime (note: update the file paths in `main()` from hardcoded Windows paths to relative paths like `"Assets/Background.png"` when building on other machines).

## How to Run

### Windows
1. Navigate to the release/build folder containing the compiled executable and the `Assets/` directory.
2. Double-click the **`.exe`** file to launch the game.

### macOS
1. Open the project in **Xcode**.
2. Verify that **SFML 3.1.0** headers and libraries are linked in your target's **Build Settings**, and ensure the `nlohmann/json` header path and `Assets/` folder are included in your project directory.
3. Press **Cmd + R** (or click **Product > Run**) to compile and launch the game.

## Default Controls

### Menus
* **Navigate:** `W` / `S` or `Up` / `Down` Arrows
* **Adjust Values:** `A` / `D` or `Left` / `Right` Arrows
* **Confirm / Select:** `Enter`
* **Pause / Back:** `Esc`

### Gameplay *(Rebindable in Settings)*

| Action | Default Key |
| :--- | :--- |
| **Move Left** | `A` |
| **Move Right** | `D` |
| **Soft Drop** | `Space` |
| **Hard Drop** | `S` |
| **Rotate Clockwise** | `Right Arrow` |
| **Rotate Counter-Clockwise** | `Left Arrow` |
| **Hold Piece** | `F` |
