# Terminal "cartridge" shape bonus reference

Every official character carries a terminal "cartridge" attribute (终端「卡带」
属性): an extra-shape rule of the form "for each Type-N drive equipped,
<property> +X%" (e.g. 哈尼娅: 每装配一个Ⅲ型驱动，使攻击力百分比增加10%). The
algorithm already expresses this as `extra_shape:{area,buffs}` — one buff per
matching drive module counted by cell count. `terminal_attributes.hpp` exposes
the per-character rule as frozen reference data so the calculation considers
it even when the live slot-rule assertion cannot be verified.

`TerminalAttributeReference()` and `TerminalShapeBonusFor(character_id, out)`
are built from compile-time data in `terminal_attributes.cpp`; there is no
production network request, reference-repository path lookup, or live game
access. Add `terminal_attributes.cpp` to the plugin target (registered in the
root `CMakeLists.txt` next to `reference_stamina_model.cpp`).

## Provenance

The data is extracted from the reference role catalog maintained by
`NTE-tools/NTE-Drive-Calculator`:

- Reference repository: `NTE-tools/NTE-Drive-Calculator`.
- Source: its tracked `data/role_catalog/game_static.sqlite3` (game
  static-data extraction; normalized DataTable rows with source provenance).
- Dataset: `cn_reference_runtime_20261218_v46_defer1044_defer1094`, importer
  71, database schema 46, generated `2026-12-19T22:33:17+00:00`.
- Database SHA-256:
  `c8c334f899f0e1a2ec624a284ee149457388c96aeb6c3251a77e3469c347bea1`.
- Stable model ID: `terminal-shape-bonus-20261218-v71`.
- Tables: `character_annotation`, `logical_character_shape_bonus`,
  `logical_character_shape_bonus_property`, `character`,
  `equipment_attribute`.

The shape-bonus tables derive from the same game DataTable the EquipmentManager
live path reads (`DT_CharacterEquipmentSlotsData` +
`DT_EquipmentModifySlotsEffect`), resolved per logical character through
`character_annotation` exactly like the reference tool's
`character_shape_bonus_service` / `static_game_data_queries` resolution:
`character_annotation.character_id -> logical_character_key ->
logical_character_shape_bonus`. The protagonist's male (1046) and female
(1051) IDs share the `protagonist` rule; combat-transformation variants
resolve to their base character's rule. Only `official_role_profile` rules are
accepted. Attribution: game static data extracted by NTE Drive Calc
(`NTE-tools/NTE-Drive-Calculator`); component licensing follows that
repository's NOTICE. Original game identifiers (`character_id`,
`logical_key`, `shape_label`, `property_id`) are retained verbatim as data;
no display labels are copied.

## Extraction and validation

`update_terminal_attributes.py` (repository root) regenerates
`terminal_attributes.cpp`:

```bash
python3 plugins/EquipmentManager/update_terminal_attributes.py --fetch
```

The script caches the database and its tracked `manifest.json` under
`.temp/nte_drive_calc/` (disposable), verifies the local bytes against the
manifest SHA-256 and size, and fails without writing output when any check
fails:

- every playable character (`character_acquisition_membership`) resolves to a
  rule; `source_kind` is `official_role_profile`;
- `shape_label` `Type-N` agrees with `shape_grid_count`, which stays within
  the algorithm's 1..4 area range;
- every `property_id` exists in `equipment_attribute`; `display_value` is in
  (0, 100] percentage points; every rule has at least one property;
- every buff property has a scoring unit, cross-checked against the
  extraction's `equipment_attribute.score` column;
- a verification report is written to `.temp/terminal_attributes_verify.txt`.

Values are emitted as native fractions (10.0 -> 0.10), matching the
`character_math` contract. After regenerating, reconfigure is not required;
rebuild the plugin target so the committed data reaches the package.

## Scoring units

Optimizer `extra_shape.gold_base_values` normalize the terminal buff against
standard marginal units (native fractions): `CritBase` .01,
`CritDamageBase` .02, `AtkUp`/`HPMaxUp`/`DefUp` and element
`DamageUp*Base` .0125/.0125/.0175/.0125. These follow the reference catalog's
`config/stats.json` `gold_base_values` (percentage points, converted) and the
`character_math` standard marginal units; the script cross-checks each against
the extraction's `equipment_attribute.score`.

## Consumption

**Character model (panel/contributions/replacements).** `game_bridge`
`CharacterModel` keeps the live slot-rule assertion as the primary source.
When the live path cannot assert it (`slot_rule` incomplete, no `extra_shape`),
the reference rule completes the `slot_rule` source: provenance gains
`reference_terminal_shape_bonus`, the source gains a `shape_bonus_reference`
marker, `extra_shape`/`extra_shape_complete` are set, `complete` is recomputed
across sources, and the model gains `terminal_shape_bonus_source` (copied into
the calculation result). A complete live slot rule — including a verified "no
slot rule" character — is never overridden by the reference.

**Optimizer.** `plugin.cpp` `ApplyTerminalShapeBonusPreference` injects
`extra_shape` (`area`, `buffs`, `gold_base_values`) into `/api/optimize`
requests (single, top-k, and per-role in multi groups) when the caller has not
configured an `extra_shape` preference; the caller's own preference always
wins, and roles without a reference rule are untouched. Official single-role
requests resolve the role through the workspace (uid -> role id); software
(custom) roles resolve by their own id and normally have no reference rule.

Graduation (`benchmark_extra_shape`) and blueprint `extra_shape_area` keep
their existing caller-supplied semantics and are unchanged.
