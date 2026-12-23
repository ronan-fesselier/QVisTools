# Changelog

## [Unreleased]

### Added

- NIL

### Changed

- NIL

### Deprecated

- NIL

### Removed

- NIL

### Fixed

- NIL

### Security

- NIL

## [0.4.0] - 2026-12-23

### Added

- Enrich the Pmod tab's node tooltips with the node's code, name, path, and the number of Local IDs
- Context menu on the Pmod tab's tree nodes, with Copy code and Copy full path

### Fixed

- Fix PmodTreeModel::rowOfChainStart() computing a wrong row (silently, without crashing) when a node merges upward into its own parent's fused chain while also being the parent of a tag or secondary-group row

## [0.3.2] - 2026-12-19

### Changed

- Only list metadata tag categories actually present in the current Pmod tree in the Pmod tab's legend, and show each codebook's human-readable name next to its prefix (e.g. "Quantity (qty)")
- Debounce rebuilding the Pmod tab's tree after Data Channel List edits instead of rebuilding on every keystroke

### Fixed

- Fix PmodTreeModel::findChainStart() checking the wrong node for tag groups, letting a tagged node be fused into its parent's chain and effectively hidden
- Fix PmodTreeModel::parent() returning the wrong row for a tag row grouped under a SecondaryGroup when its primary node has more than one secondary group
- Report Pmod construction failures (and Data Channels whose primary item doesn't resolve to any Pmod node) in the shared errors panel

## [0.3.1] - 2026-12-18

### Fixed

- Fix Pmod tab's PNG export producing a truncated or near-empty image when the tree view was scrolled before exporting
- Fix Pmod tab's PNG export including the tree view's scrollbars in the rendered image
- Fix PmodTreeModel::parent() computing a wrong row for tag/secondary-group rows under a fused chain whose intermediate node carries tags

## [0.3.0] - 2026-12-17

### Added

- New "Pmod" tab showing the Generic Product Model subtree activated by the current Data Channel List's Local IDs
- Toolbar in the Pmod tab with Collapse All, Expand All, and a Legend button describing the node categories actually visible in the current Pmod tree
- Display each Data Channel's ISO 19848 metadata tags (qty, cnt, calc, state, cmd, type, pos, detail) as child rows under their primary item node in the Pmod tab
- Color-code metadata tag chips in the Pmod tab by their ISO 19848 tag category
- Hide a secondary item's branch in the Pmod tab when it has no measurement of its own (neither itself nor any descendant is a primary item)
- Group a Data Channel's metadata tags onto a single row in the Pmod tab, further grouped by secondary item when present and labeled with the secondary item's common name and path (e.g. "for Main generator engine 1 (511.11-1/C101)")
- Export the Pmod tab's tree as a PNG image, named after the Data Channel List's Ship ID and export timestamp
- Show the Data Channel List's Ship ID next to the Pmod tree's root node

### Changed

- Default the Data Channel List JSON export's file name to the Ship ID and export timestamp

## [0.2.0] - 2026-12-12

### Added

- Highlight custom metadata tags (values outside the standard codebook) in metadata tag rows, the built Local/Universal ID text, and a Data Channel's Local ID field

### Fixed

- Use a fixed, high-contrast selection color for Gmod tree chips instead of the system highlight color

## [0.1.0] - 2026-12-06

### Added

- About dialog with version information
- Gmod (Generic Product Model) loaded at startup, with its VIS version shown in the status bar
- Gmod tree explorer, with a VIS version selector to switch between available Gmod versions
- Gmod tree nodes sorted in natural order (e.g. `400a` before `411a`)
- Gmod tree nodes rendered as color-coded chips by category, with a link icon on mappable nodes and the underlying product type/selection node shown when a node substitutes one
- Gmod search bar, matching nodes by code, name, or definition (including plural/singular word forms), with results shown as ancestor chip paths and jumping straight to the node in the tree
- Tooltips on chip hover (category name) and on tree/search rows (node definition)
- Legend button showing the category/color mapping used by the chips
- Local ID builder, with primary/secondary item slots and metadata tag rows (standard values) for the displayed codebooks. The Local ID is built live as fields change, with a verbose mode, a copy button, and build errors shown in a dedicated panel
- Mapping a Gmod tree node to the Local ID builder's primary/secondary slot from its context menu
- Location individualization dialog for mapped item slots, to set number, side, vertical, transverse, and longitudinal location values on individualizable path segments
- Universal ID builder alongside the Local ID builder, with an IMO number field and its own verbose mode
- Parsing an existing Local or Universal ID to fill the primary/secondary item slots, metadata tags, verbose mode, and IMO number, switching the Gmod explorer's VIS version if needed
- Revealing a mapped primary/secondary item slot's node in the Gmod tree from its context menu
- Converting the Local ID builder's current identifier to another, later VIS version
- Data Channel List tab, with a Header form (ShipID, ConfigurationReference, VersionInformation, Author, DateCreated, CustomHeaders) built live as fields change
- CustomHeaders editor, a reusable key/value grid (typed as String, Number, Boolean, Null, or JSON) for the ISO 19848 `xs:any` extension points, with per-row validation errors
- Shared errors panel below the tabs, showing the errors from the currently active tab
- Data Channel form, to build a Data Channel's identifier (Local ID, ShortID, NameObject) and property (DataChannelType, Format and Restriction, Range, Unit, QualityCoding, AlertPriority, Name, Remarks, CustomProperties), reusing the CustomHeaders editor for every `xs:any` extension point
- Data Channels summary table, accumulating built Data Channels with a per-row Remove button, wired into the Data Channel List tab
- JSON preview of the Header and Data Channels, syntax-highlighted and updated live, with an Export button
- Importing an existing Data Channel List JSON file
- Validating the Header and the exported JSON against the ISO 19848 JSON schema (Draft 2020-12), with errors shown in the shared errors panel

[Unreleased]: https://github.com/ronan-fesselier/QVisTools/compare/v0.4.0...HEAD
[0.4.0]: https://github.com/ronan-fesselier/QVisTools/compare/v0.3.2...v0.4.0
[0.3.2]: https://github.com/ronan-fesselier/QVisTools/compare/v0.3.1...v0.3.2
[0.3.1]: https://github.com/ronan-fesselier/QVisTools/compare/v0.3.0...v0.3.1
[0.3.0]: https://github.com/ronan-fesselier/QVisTools/compare/v0.2.0...v0.3.0
[0.2.0]: https://github.com/ronan-fesselier/QVisTools/compare/v0.1.0...v0.2.0
[0.1.0]: https://github.com/ronan-fesselier/QVisTools/releases/tag/v0.1.0
