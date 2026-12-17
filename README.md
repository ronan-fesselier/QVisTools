# QVisTools

[![GitHub](https://img.shields.io/github/license/ronan-fesselier/QVisTools?style=flat-square)](LICENSE)
[![Build and Test](https://img.shields.io/github/actions/workflow/status/ronan-fesselier/QVisTools/build-and-test.yml?branch=main&label=build%20and%20test&style=flat-square)](https://github.com/ronan-fesselier/QVisTools/actions/workflows/build-and-test.yml)
[![CodeQL](https://img.shields.io/github/actions/workflow/status/ronan-fesselier/QVisTools/codeql.yml?branch=main&label=codeql&style=flat-square)](https://github.com/ronan-fesselier/QVisTools/actions/workflows/codeql.yml)
[![Release](https://img.shields.io/github/v/release/ronan-fesselier/QVisTools?style=flat-square)](https://github.com/ronan-fesselier/QVisTools/releases/latest)

Qt6 desktop application for exploring DNV VISTA's Generic Product Model (GMOD),
building Local/Universal IDs (ISO 19848 Annex C, `dnv-v2` naming rule),
and editing Data Channel Lists (ISO 19848).

## What it does

- **Gmod explorer**: interactive tree of the Generic Product Model, with VIS
  version selector, natural-order node sorting, color-coded category chips,
  search by code/name/definition, and category/definition tooltips.
- **Local/Universal ID builder** (ISO 19848 Annex C, `dnv-v2` naming rule):
  map nodes from the tree to primary/secondary slots, edit the 8 metadata
  codebooks, individualize location segments, convert between VIS versions,
  parse existing IDs. Built live, with per-field validation errors.
- **Data Channel List builder**: edit the ISO 19848 Header, manage a list of
  Data Channels (identifier + property + restrictions + `xs:any` custom
  fields exposed generically), import/export JSON named after the Ship ID,
  with a syntax-highlighted live preview.
- **JSON Schema validation**: validate the Data Channel List against the
  ISO 19848 Draft 2020-12 schema.
- **Pmod explorer**: the Generic Product Model subtree activated by the
  current Data Channel List's Local IDs, read-only, with the Ship ID shown
  on its root node. Each Data Channel's ISO 19848 metadata tags are shown
  as color-coded chips grouped by secondary item, and the tree can be
  exported as a PNG image.

## Download

Pre-built binaries are available on the [Releases](https://github.com/ronan-fesselier/QVisTools/releases/latest) page:

- `QVisTools-*-linux-x86_64.tar.gz`: Requires Qt 6.8 runtime installed on the
  system (the archive bundles `QVisTools` and the `dnv-vista-sdk` shared library)
- `QVisTools-*-windows-x86_64.zip`: Windows portable, no Qt install required

## Architecture

The project is split into two layers:

- **`viscore`** (`src/viscore/`): portable C++20 library, **zero Qt dependency**.
  Provides Gmod navigation, codebook helpers, Local/Universal ID builders,
  ISO 19848 datachannel builders, and a search index. Consumable by any
  C++ front-end (CLI, server, tests, bindings).
- **`qvistools`** (`src/app/`): Qt6 Widgets GUI on top of `viscore`.

## Installation

### Prerequisites

- **CMake** 3.25 or later
- **C++20 compiler**
- **Qt6** (Widgets) 6.8 or later

### Build from Source

```bash
git clone https://github.com/ronan-fesselier/QVisTools.git
cd QVisTools

cmake -B build -S . -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

The `dnv-vista-sdk` dependency is resolved via `find_package`, falling back to `FetchContent` if not found on the system.

### Build options

| Option                          | Default | Description                                                |
| ------------------------------- | ------- | ---------------------------------------------------------- |
| `QVIS_TOOLS_BUILD_TESTS`        | `OFF`   | Build the `viscore` core test suite                        |
| `QVIS_TOOLS_WARNINGS`           | `OFF`   | Enable strict compiler warnings                            |
| `QVIS_TOOLS_WARNINGS_AS_ERRORS` | `OFF`   | Treat warnings as errors. Implies `QVIS_TOOLS_WARNINGS=ON` |

### Development build

Configure, build, and run the test suite with strict warnings enabled:

```bash
cmake -B build -S . \
    -DCMAKE_BUILD_TYPE=Debug \
    -DQVIS_TOOLS_BUILD_TESTS=ON \
    -DQVIS_TOOLS_WARNINGS=ON \
    -DQVIS_TOOLS_WARNINGS_AS_ERRORS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## Changelog

See [CHANGELOG.md](CHANGELOG.md) for a history of changes to this project.

## License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

### Third-party dependencies licenses

- **[DNV Vista SDK](https://github.com/dnv-opensource/vista-sdk)**: C++ implementation of DNV Vista SDK for VIS and ISO 19848 standard (MIT License). Built from [DNV Vista SDK C++ fork](https://github.com/ronan-fesselier/vista-sdk/tree/feature/cpp/cpp)
- **[Qt6](https://www.qt.io)**: Widgets module (GNU Lesser General Public License v3) - linked dynamically
- **[Icons8](https://icons8.com)**: Icons used throughout the application

### Development dependencies licenses

- **[doctest](https://github.com/doctest/doctest)**: Testing framework (MIT License) - Development only
