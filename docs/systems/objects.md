# Objects

Everything that moves is a slot in low RAM. A slot is live when its first byte is not zero. The fields are in `config/structs.yaml` (`obj`, `player`).

## Lists

| Start | Slots | Size | Holds | Run by | Free slot finder |
| --- | --- | --- | --- | --- | --- |
| `$09D8` | 1 | | the player | `$08:9428` | |
| `$0AE8` | 3 | `$20` | special objects, drawn after the front lists and just before the player. They run last in the frame | `update_special_objects` | |
| `$0B48` | 12 | `$20` | effects of shots | `update_shot_effects` | `find_shot_effect_slot` |
| `$0CC8` | 1 | `$50` | the vehicle: type 0 or 1 | `update_vehicle` | |
| `$0D18` | 15 | `$40` | enemies | `update_enemies` | `find_enemy_slot` |
| `$10D8` | 9 | `$40` | player shots | `update_shots` | `find_shot_slot` |
| `$1318` | 8 | `$40` | enemy shots | `update_enemy_shots` | `find_enemy_shot_slot` |
| `$1518` | 16 | `$30` | items and stage parts | `update_items` | `find_item_slot` |
| `$1818` | 40 | `$20` | effects | `update_effects` | `find_effect_slot` |
| `$1D18` | 16 | `$10` | small objects | `update_small_objects` | `find_small_object_slot` |

A finder returns with Z set and X at the slot. `find_slot_by_kind` picks a finder from X: 0 items, 2 effects, 4 small objects, 6 enemies.

## One frame

`update_objects` runs the vehicle, player, shots, enemy shots, items and enemies, then the player's second pass, the camera, the back layer, effects and small objects. `wram_shots_after_enemies` moves the shots behind the enemies.

Each list has its own code table in bank 0, indexed by `OBJ_TYPE`. The object's slot is the direct page. The runner saves the last position for shots, enemy shots, items and enemies, so `OBJ_X - OBJ_LAST_X` is this frame's movement. Vehicles save their own; the other lists do not.

A `wram_freeze_*` byte that is not zero stops its list: the slots are drawn but not run, except small objects, which are not drawn either. A slot whose `OBJ_ACTIVE` has bit 7 set still runs.

## Life

1. `build_spawn_columns` reads the stage's spawn list. `spawn_on_scroll` starts what enters the edge of the screen and stores 1 in the entry's flag byte.
2. The object's routine calls `init_object`, which sets state 2 and looks up the sprite set by type.
3. `remove_and_respawn` clears the flag byte so the object can come back. `remove_for_good` sets it to `$87`, which `build_spawn_columns` leaves alone. `remove_object` leaves it as it is.

## Drawing

`draw_on_screen` and `draw_near_screen` check the position against the camera and add the slot to one of six lists by `OBJ_LAYER`. A list holds 32 slots and drops the rest. A negative layer means the front list. `draw_sprites` sends the lists to the Cx4 in order.

## Animation

`set_anim` starts script A of the object's sprite set. `step_anim` moves it on. A step is three bytes: time, `OBJ_FRAME_FLAGS`, frame. When bit 7 of the flags is set, the next word is a jump from its own address. `load_frame_tiles` queues the tiles of a new frame.

## Touch

`check_overlap` compares two boxes. A box is four bytes in bank 6: centre x, centre y, half width, half height. `OBJ_ATTR` bit 6 mirrors x. It returns carry set on a hit, with the overlap in `$0000-$0007`.

- `hurt_player_on_touch`: the enemy against the player, or, when the player cannot be hurt, against an active vehicle that is not invulnerable.
- `take_shot_hits`: the enemy against every player shot. `take_hit` looks up the damage at `$06:F3A4`, by `OBJ_WEAKNESS` and then shot type. A value with bit 7 set picks a special result: reflected or stopped.
- `damage_player`: body armour takes one off, or two off a hit of 6 or more, and always leaves at least one.
- `collide_terrain`: walls first, then floor or ceiling by the direction of movement.
