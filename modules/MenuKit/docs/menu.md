# Menus — reference

`menu_config.h`, `menu.h` and `input.h`: what a menu is, the menus a player has open, and what the
player asks of them. None of the three builds a draw type, so a game's simulation holds all of it.

- [The config](#the-config) — `Value`, `Overflow`, `Repeat`, `MenuSounds`, `ItemSounds`, `MenuConfig`, `Item`
- [Menu](#menu) — `Level`, `Step`, `Menu`
- [The rules of a tick](#the-rules-of-a-tick)
- [Sounds](#sounds)
- [A menu followed tick by tick](#a-menu-followed-tick-by-tick)
- [configOf and itemBox](#configof-and-itembox)
- [Input](#input) — `Directions`, `MenuInput`, `ActionName`, `MenuActions`, `readMenuInput`

## The config

```cpp
struct Value {
    std::uint32_t id = 0;
    template <typename E> requires std::is_enum_v<E> || std::is_integral_v<E>
    constexpr Value(E value) noexcept;   // id = static_cast<std::uint32_t>(value)
    bool operator==(const Value&) const = default;
};
```

One of the game's own enumerators, or an integer, naming an item. It is reported as `Step::chosen` when
the item is chosen; `step.chosen == MenuKit::Value{Choice::Resume}` compares an optional value with one.

```cpp
enum class Overflow : std::uint8_t { Pages, Scroll };
```

What a menu with more rows than it shows does: the rows showing are a page (`Pages`), or follow the
cursor a row at a time (`Scroll`). See [the rows showing](#the-rows-showing).

```cpp
struct Repeat {
    std::chrono::nanoseconds delay{};
    std::chrono::nanoseconds every{};
    std::uint32_t delayTicks = 0;   // not 0: `delay` is not read
    std::uint32_t everyTicks = 0;   // not 0: `every` is not read
    retropp::TimingProfile timing = retropp::TweenPlayer<float>::defaultTiming;
};
```

Moving again while a direction stays held: after `delay`, then once per `every`. Each length is a count
of ticks when its `…Ticks` field is not 0, else its time through `timing`, to the nearest tick. `timing`
is whatever `TweenPlayer<float>::defaultTiming` is when the value is built; `EngineConfig::setActive`
sets it to the game's own, so build the repeat after `setActive`. Its `tickPeriodNs` may be any period:
a named preset or `static_cast<retropp::TickPeriodNs>(nanoseconds)`. With no `every`, nothing repeats;
with no delay, the first repeat comes after one `every`.

```cpp
struct MenuSounds {
    std::optional<retropp::AudioId> up, down, left, right;
    std::optional<retropp::AudioId> stopped;
    std::optional<retropp::AudioId> chosen;
    std::optional<retropp::AudioId> refused;
    std::optional<retropp::AudioId> opened;
    std::optional<retropp::AudioId> cancelled;
    std::optional<retropp::AudioId> closed;
};
```

The sounds a menu asks for, one for each thing a tick can do: each a `retropp::AudioId` the game
registered on the engine's `AudioLibrary`, or empty. A menu opened from another reads a field it leaves
empty from the menu beneath it, down to the first, so the sounds set on the first menu are every menu's.
[Sounds](#sounds) has which one each tick reports.

| Field | The sound for |
|---|---|
| `up`, `down`, `left`, `right` | the cursor moving that way |
| `stopped` | a direction that leaves the cursor where it was |
| `chosen` | confirm on an enabled item with a value |
| `refused` | confirm on a disabled item |
| `opened` | this menu's window beginning to open: the first menu on the advance after `open()`, any other on the confirm that opens it |
| `cancelled` | cancel beginning to close this menu |
| `closed` | the last window closing; read from the first menu |

```cpp
struct ItemSounds {
    std::optional<retropp::AudioId> landed;
    std::optional<retropp::AudioId> chosen;
    std::optional<retropp::AudioId> refused;
};
```

An item's own sounds, each played in place of the menu's for the same thing. They belong to that item
alone.

| Field | The sound for |
|---|---|
| `landed` | the cursor moving onto the item, in place of the direction's |
| `chosen` | confirm on the item: in place of the menu's `chosen` for an item with a value, and of the opened menu's `opened` for an item that opens a menu |
| `refused` | confirm on the item while it is disabled, in place of the menu's `refused` |

```cpp
struct MenuConfig {
    retropp::IntRect box{};
    int columns = 1;
    int rows = 0;
    Overflow overflow = Overflow::Pages;
    bool wraps = true;
    bool closesOnCancel = true;
    Repeat repeat{};
    WindowKit::Animation animation{};
    MenuSounds sounds{};
    std::vector<Item> items;
};
```

| Field | Meaning |
|---|---|
| `box` | the menu's window, in the pixels of the layer it is drawn on |
| `columns` | items across; below 1 is read as 1 |
| `rows` | rows showing at once; 0, or more than the items take, shows every row |
| `overflow` | pages or scrolling, when the items take more rows than show |
| `wraps` | past an edge the cursor comes round to the other end; false, it stays |
| `closesOnCancel` | read on the first menu only: false is a first menu cancel does not close. A menu over another always closes on cancel |
| `repeat` | moving again while a direction is held; nothing repeats by default |
| `animation` | how the window opens and closes; a level opened on this menu starts with a copy. Instant unless given a length |
| `sounds` | the sounds `advance` reports for what each tick does; empty by default |
| `items` | the items, in grid order |

```cpp
struct Item {
    std::string label;
    std::optional<Value> value;
    bool enabled = true;
    std::optional<MenuConfig> opens;
    ItemSounds sounds{};
};
```

| Field | Meaning |
|---|---|
| `label` | drawn in the look's font; an empty label draws nothing |
| `value` | reported as `Step::chosen` when the item is chosen |
| `enabled` | false: the cursor lands on the item and confirm is refused |
| `opens` | the menu confirm opens over this one |
| `sounds` | the item's own sounds, in place of the menu's |

On confirm, an item whose `opens` has items opens it, and its value is not reported. An item whose
`opens` is empty, and one with neither `opens` nor `value`, do nothing.

## Menu

```cpp
struct Level {
    std::size_t from = 0;             // the item of the menu beneath that opened it; not read on the first
    std::size_t cursor = 0;           // the item the cursor is on
    std::size_t top = 0;              // the first row showing
    WindowKit::Animation animation;   // its window's
};

struct Step {
    std::optional<Value> chosen;      // confirm on an enabled item that opens nothing: its value
    bool refused = false;             // confirm on a disabled item
    bool moved = false;               // the cursor went to another item
    bool opened = false;              // confirm opened a menu over the one on top
    bool cancelled = false;           // cancel started closing the menu on top
    bool closed = false;              // the last window has closed: no menu shows
    bool stopped = false;             // a direction left the cursor where it was; once for each hold
    std::optional<retropp::AudioId> sound;  // the sound for what the tick did, from the config's sounds
};

class Menu {
public:
    void open(const MenuConfig& config);
    void close() noexcept;
    void back() noexcept;
    Step advance(const MenuConfig& config, const MenuInput& input);
    bool showing() const noexcept;
    std::span<const Level> levels() const noexcept;
};
```

A `Menu` is a value: copyable, and held in a game's state. `levels()` is the open menus, the first at
the bottom; empty while nothing shows.

| Call | What it does |
|---|---|
| `open(config)` | Opens the first menu: one level, cursor 0, top 0, its window opening with a copy of `config.animation`. The next `advance` reports the first menu's `opened` sound. Does nothing while a menu is showing, or when `config` has no items |
| `close()` | Every window starts to close, and no input is read from then on; `advance` reports `closed` on the tick the last has closed. Does nothing while no menu shows |
| `back()` | The window on top starts to close, as cancel would, whatever `closesOnCancel` says — on the first menu, it closes the menu. Does nothing while no menu shows, or after `close()` |
| `advance(config, input)` | One tick, by [the rules below](#the-rules-of-a-tick). `config` is the one the menu was opened on |
| `showing()` | true from `open` until the `advance` that reports `closed` |

`close()` and `back()` start a closing; with an instant animation the window is closed at once and gone
after the next `advance`.

## The rules of a tick

`advance(config, input)` returns an empty `Step` and changes nothing while no menu shows. Otherwise:

1. Every level's animation advances one tick.
2. After `close()`: `confirm` closes every window at once. Nothing else is read.
3. Otherwise, by the phase of the window on top:
   - **opening** — `confirm` opens it at once; the press is spent. Nothing else is read.
   - **closing** — `confirm` closes it at once.
   - **open** — the cursor is brought inside the menu's items (the last item when it is past them) and
     the rows showing settled. Then exactly one of these, in this order:
     - **cancel** — on a menu over another, or on the first menu when its `closesOnCancel` is true, the
       window starts to close and `cancelled` is reported. On a first menu that stays, nothing.
     - **confirm** — on a disabled item, `refused`. On an item whose `opens` has items, a level is pushed
       — `from` the cursor, cursor 0, top 0, its window opening with a copy of that menu's animation — and
       `opened` is reported. On an item with a value and no menu, `chosen` is the value.
     - **a direction** — the one pressed this tick (when several, the first of up, down, left, right), or
       [the repeat](#the-repeat). The cursor [moves](#moving): `moved` when it lands on another item,
       `stopped` when it stays where it is, once for each hold.
4. Every closed window on top is taken off, top down. When none is left, `closed` is reported.

`sound` is the sound for what the tick did, worked out from the flags by the rules in [Sounds](#sounds).
The tick an opening ends on, step 3 reads the window as open. Choosing changes nothing in the menu.
`configOf` throws `std::out_of_range` from `advance` when the config no longer holds the menus open.

### Moving

Up and down move a row, left and right a column, keeping the other. Past the first or last row, or the
first or last column of the cursor's row: with `wraps`, to the other end of that column or row; without,
the cursor stays. A move into the last row at a column it does not have lands on the last item. A
direction that leaves the cursor where it is reports `stopped`, once for each hold: at an edge with
`wraps` false, and along an axis the menu has one row or one column of, whatever `wraps` says.

### The rows showing

With `V` the rows showing and `r` the cursor's row, after every move and on every open tick:

- `Scroll`: `top` becomes `r` when `r < top`, and `r − V + 1` when `r ≥ top + V`; it is never past the
  last `V` rows.
- `Pages`: `top` is `(r / V) · V`.

### The repeat

A direction pressed moves at once and becomes the held direction, its count at 0. On each later tick
with nothing pressed, while that direction is still held and the top menu's repeat has an `every`, the
count rises by one, and the cursor moves again when the count reaches the delay — or one `every` when
there is no delay — and every `every` ticks after. Releasing it, pressing another direction, or another
menu coming on top starts the count over. A tick that reads cancel or confirm does not count.

A direction held against an edge reports `stopped` once: on the press, or on the first repeat that
leaves the cursor in place. The repeats after it report it again only once the cursor has moved, or on
the next press.

In a list of three that stops at its ends:

| Input | Reported |
|---|---|
| on the last item, press down | `stopped` |
| keep holding down, through several repeats | — on every repeat |
| release, then press down again | `stopped` |
| on the first item, press down and hold | `moved` on the press, `moved` on the first repeat, `stopped` on the second, — on the rest |

## Sounds

`Step::sound` is the sound the config names for what the tick did, read from the menus' `MenuSounds`
and the items' `ItemSounds`, and empty when they leave that sound empty. The game plays it:

```cpp
const MenuKit::Step step = pause.advance(config.pause, input.menu);
if (step.sound) {
    audio.play(*step.sound);
}
```

`pause` is the game's `MenuKit::Menu`, `config.pause` its `MenuKit::MenuConfig`, `input.menu` the tick's
`MenuKit::MenuInput`, and `audio` its `retropp::AudioSystem`.

| The tick | Its sound |
|---|---|
| moved the cursor | the `landed` of the item the cursor arrived on, else the direction's `up`, `down`, `left`, or `right` |
| `stopped` | `stopped` |
| `chosen` | the item's `chosen`, else the menu's `chosen` |
| `refused` | the item's `refused`, else the menu's `refused` |
| `opened` a menu by confirm | the item's `chosen`, else the **opened** menu's `opened` |
| was the first advance after `open()` | the first menu's `opened` |
| `cancelled` | the `cancelled` of the menu cancel began closing |
| `closed` | the first menu's `closed` |

Each `MenuSounds` field in the table is the named menu's own, or, when it leaves the field empty, the
menu's beneath it, down to the first. `landed` sounds for a move onto the item: the cursor standing on
item 0 as a menu opens reports the opening.

### One sound a tick

A tick can do two things. With an instant animation, the first advance after `open()` reports the
opening and reads that tick's press too, and cancel on the only menu reports `cancelled` and `closed`
together. `sound` is then the first of these that names a sound:

1. what the press or the repeat did: moved, stopped, chosen, refused, opened, or cancelled;
2. the first menu's `opened`, on the first advance after `open()`;
3. the first menu's `closed`.

A thing whose sound is empty gives way to the next. Every flag of the `Step` is still set: an instant menu
cancelled reports `cancelled` and `closed`, with `cancelled`'s sound, or `closed`'s when the menu's
`cancelled` is empty.

### Silent ticks

| Input | Reported | Sound |
|---|---|---|
| cancel on a first menu whose `closesOnCancel` is false | — | — |
| confirm on an enabled item that holds a label alone, or opens an empty menu | — | —, whatever the item's `ItemSounds` hold |
| confirm while the window on top opens or closes | — | — |
| `close()` or `back()` | — on the advance after the call | `closed` on the tick the last window is gone |

## A menu followed tick by tick

```cpp
MenuKit::MenuConfig moreMenu{.wraps = false, .items = {{.label = "FIVE", .value = 5}, {.label = "SIX", .value = 6}}};
MenuKit::MenuConfig root{.box = {.x = 8, .y = 24, .width = 80, .height = 48}, .rows = 3};
root.animation.ticks = 4;
root.sounds = {.up = kUp, .down = kDown, .left = kLeft, .right = kRight, .stopped = kStopped,
               .chosen = kChosen, .refused = kRefused, .opened = kOpened, .cancelled = kCancelled,
               .closed = kClosed};
root.items = {{.label = "ONE", .value = 1}, {.label = "TWO", .value = 2}, {.label = "THREE", .value = 3},
              {.label = "FOUR", .value = 4}, {.label = "MORE", .opens = moreMenu, .sounds = {.chosen = kMore}}};
MenuKit::Menu menu;
menu.open(root);
```

`kUp` to `kClosed`, and `kMore`, are `retropp::AudioId`s the game registered. Five items in one column
take five rows; three show, in pages of three. `moreMenu` is instant, leaves its sounds empty, and
stops at its ends.

| Tick | Input | Afterward | Reported | Sound |
|---|---|---|---|---|
| — | `open(root)` | one level, cursor 0, top 0, opening | — | — |
| 1 | nothing | opening: 1 tick of 4 | nothing | `kOpened` |
| 2 | confirm | open at once | nothing: the press is spent | — |
| 3 | down | cursor 1 | `moved` | `kDown` |
| 4 | up | cursor 0 | `moved` | `kUp` |
| 5 | up | wraps to cursor 4 (MORE), on row 4: top 3, the second page | `moved` | `kUp` |
| 6 | confirm | a second level, `from` 4, open at once | `opened` | `kMore`, MORE's own |
| 7 | up | the second level's cursor stays on FIVE | `stopped` | `kStopped`, from the first menu |
| 8 | cancel | the second level closed at once, and taken off | `cancelled` | `kCancelled`, from the first menu |
| 9 | `close()`, then nothing | the first window closing: 1 tick of 4 | nothing | — |
| 10, 11 | nothing | closing: 2, then 3 ticks of 4 | nothing | — |
| 12 | nothing | closed, taken off; `showing()` false | `closed` | `kClosed` |

## configOf and itemBox

```cpp
const MenuConfig& configOf(const MenuConfig& root, const Menu& menu, std::size_t level);
```

The config of the menu open at `level`: `root` for level 0, and for each level above, the `opens` of
item `from` of the menu beneath. Throws `std::out_of_range` for a level the menu does not have, or a path
the tree no longer holds.

```cpp
retropp::IntRect itemBox(const MenuConfig& config, const Level& level, const WindowKit::Border& border,
                         std::size_t item) noexcept;
```

The cell `item` is drawn in: the room `WindowKit::inside(config.box, border)` leaves, cut into
`columns` across and the rows showing down (integer division); column c of row r is at the room's
top-left plus `(c · width, (r − top) · height)`. A rectangle of no size for an item whose row is not
showing, an item the menu does not have, or a menu with no items.

Worked: a box `{8, 24, 80, 56}` in an 8-pixel border leaves the room `{16, 32, 64, 40}`. With five items
in one column, all showing, each cell is 64×8, and item 2 is `{16, 48, 64, 8}`. A box `{0, 64, 160, 32}`
three across with six items leaves `{8, 72, 144, 16}`: cells of 48×8, and item 4 — column 1 of row 1 — is
`{56, 80, 48, 8}`.

## Input

```cpp
struct Directions { bool up = false, down = false, left = false, right = false; };

struct MenuInput {
    Directions held{};      // the directions held this tick
    Directions pressed{};   // the directions pressed since the last tick
    bool confirm = false;   // confirm pressed this tick
    bool cancel = false;    // cancel pressed this tick
};

struct ActionName { template <retropp::ActionLike A> constexpr ActionName(A action); };

struct MenuActions { ActionName up, down, left, right, confirm, cancel; };

MenuInput readMenuInput(const retropp::InputState& input, const MenuActions& actions);
```

`readMenuInput` reads player slot 0: `held` through `isHeld`, `pressed`, `confirm` and `cancel` through
`justPressed`, each action written as the game's own enumerator:

```cpp
const MenuKit::MenuInput menu = MenuKit::readMenuInput(
    input, {.up = Action::Up, .down = Action::Down, .left = Action::Left, .right = Action::Right,
            .confirm = Action::Accept, .cancel = Action::Back});
```

`MenuInput` is a plain value, so a game reads it once at its input boundary and its tests build one by
hand.
