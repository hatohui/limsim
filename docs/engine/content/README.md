# Content Module Index (`libs/content`)

`src/libs/content/`: game-agnostic loading of a game's content definitions. Depends on `libs/core` only; any game uses it through `libs/world`.

## Owns

- `ContentCatalog`: an immutable-after-load registry of `<content_dir>/<category>/<id>.json` files, kept as raw JSON text. A missing content directory loads as empty; an empty file or a duplicate `category/id` fails the load.
- Lookup by `category` and `id`, and per-category and total counts.
- Typed ids: every entry gets a `ContentId` (`uint32`, 0 invalid, starting at 1, global across categories) in registration order. `id_of(category, id)` maps a string key to its id; `get(id)` maps back. `load_directory` registers files sorted by category, then id, so the same content gives the same ids on every platform.
- Load errors name the file path. A directory that cannot be read fails the load instead of loading part of the content.

Field validation against a schema, with file and field in every error, arrives with the JSON library in ENGINE 14 ([data-driven-content.md](../../patterns/data-driven-content.md)).

## Contents

| File | Info you can find |
|---|---|
| (this README) | `libs/content` ownership and loading rules |
