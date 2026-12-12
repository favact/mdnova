<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="images/wordmark-dark.png">
    <img src="images/wordmark-light.png" alt="MDNova" width="360">
  </picture>
</p>

<p align="center"><strong>Markdown notes, organized as a tree.</strong></p>

<p align="center">
  <a href="LICENSE"><img alt="License: GPL v3" src="https://img.shields.io/badge/license-GPLv3-blue.svg"></a>
  <img alt="Qt 6" src="https://img.shields.io/badge/Qt-6-41cd52.svg">
  <img alt="C++17" src="https://img.shields.io/badge/C%2B%2B-17-00599c.svg">
  <img alt="Platform: Linux" src="https://img.shields.io/badge/platform-Linux-lightgrey.svg">
</p>

MDNova is a free desktop application for taking notes in Markdown. Notes are organized in a hierarchy of notes and sub-notes, written in an editor with syntax highlighting, and can be viewed as rendered HTML with a single click. Everything is stored locally in one SQLite database: no account, no cloud, no sync service.

<!--
Screenshots: save your images in docs/screenshots/ and uncomment this block.

## Screenshots

| Dark theme | Light theme | Rendered view |
|---|---|---|
| ![Dark theme](docs/screenshots/screenshot-1.png) | ![Light theme](docs/screenshots/screenshot-2.png) | ![Rendered HTML view](docs/screenshots/screenshot-3.png) |
-->

## Features

- **Hierarchical notes.** Organize notes as a tree of notes and sub-notes. Reorder and nest them with drag and drop.
- **Markdown syntax highlighting.** Headings, bold, italic, inline code, fenced code blocks, links, quotes, lists, tables and horizontal rules are highlighted while you type.
- **Formatting toolbar.** Insert bold, italic, headings (levels 1 to 6), bullet and numbered lists, quotes, links, code blocks, tables and horizontal rules with one click. Shortcuts: `Ctrl+B` (bold), `Ctrl+I` (italic) and `Ctrl+L` (link).
- **Raw or rendered view.** Switch between the Markdown source and the rendered HTML with one button.
- **Autosave.** Notes are saved a moment after you stop typing, and also when you switch notes or close the application.
- **Search.** Find notes by title or content. The matching branches of the tree stay visible and expand automatically.
- **Export.** Export any note to Markdown (`.md`) or HTML (`.html`).
- **Light and dark themes.** Choose the theme and the editor font in the settings dialog, and optionally enable horizontal scrolling instead of line wrapping.
- **Remembers your workspace.** Window size and position, panel layout, font, theme and the last open note are restored on the next start.
- **Local storage.** All notes live in a single SQLite file on your computer.

## Use cases

- **Personal knowledge base:** topics, sub-topics and individual notes in a tree that mirrors how you think.
- **Study notes:** organize by course, subject and lesson, and search across everything when you review.
- **Technical notes and documentation:** snippets, commands and how-tos with code blocks and tables, exportable to Markdown or HTML.
- **Journal and meeting notes:** a structured log with autosave, so nothing is lost.
- **Private, offline notes:** your data never leaves your machine.

## Installation

### Debian / Ubuntu (.deb package)

Download the latest `.deb` from the [Releases](../../releases) page and install it:

```bash
sudo apt install ./mdnova_1.1.0_amd64.deb
```

Then start MDNova from your application menu, or run `mdnova` in a terminal.

### Build from source

**Requirements:** a C++17 compiler, CMake 3.16 or newer, and Qt 6 with the Widgets and Sql modules. At runtime Qt also needs its SQLite driver and SVG support (for the icons).

On Debian / Ubuntu:

```bash
sudo apt install build-essential cmake qt6-base-dev libxkbcommon-dev \
                 libqt6sql6-sqlite libqt6svg6
```

Build and run:

```bash
git clone https://github.com/<your-user>/MDNova.git
cd MDNova
cmake -S . -B build
cmake --build build
./build/MDNova
```

Build the `.deb` package:

```bash
cd build
cpack
```

## Where your data is stored

- **Notes:** a single SQLite file named `mdnova.db` in the application data folder (on Linux, under `~/.local/share/`).
- **Settings:** an `.ini` file in your user configuration folder (on Linux, under `~/.config/`).

To back up your notes, copy the `mdnova.db` file.

## Project structure

| Path | Purpose |
|---|---|
| `main.cpp` | Application entry point |
| `mainwindow.*` | Main window: note tree, editor, HTML view, toolbar, autosave, search and export |
| `settings.*` | Settings dialog (theme, font, horizontal scroll) |
| `about.*` | "About" window |
| `notetreewidget.*` | Tree widget with drag and drop |
| `markdownhighlighter.*` | Markdown syntax highlighting with light and dark themes |
| `databasemanager.*` | SQLite access (single `notes` table) |
| `images.qrc`, `images/` | Icons and logo |
| `packaging/` | Files for the `.deb` package (desktop entry, copyright, changelog) |
| `CMakeLists.txt` | Build, install and CPack rules |

## Contributing

Bug reports, ideas and pull requests are welcome. For larger changes, please open an issue first so we can discuss the approach.

## License

MDNova is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 3. It is distributed in the hope that it will be useful, but without any warranty. See [LICENSE](LICENSE) for the full text.
