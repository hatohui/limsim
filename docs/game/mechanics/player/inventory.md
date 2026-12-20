# Inventory and Hotbar

- `libs/world` owns `inventory_slots[]` (item/object IDs, counts, slot capacity) and validates add, remove, select, and drop commands.
- Unity renders the hotbar UI and forwards slot-selection and item-action commands using client keybinds ([controls-and-ui.md](../../gameplay/controls-and-ui.md)).
