# gshift

Change what every button on a Logitech G402 does, in the mouse itself.

![gshift showing both button layers of a G402 and a keyboard to pick shortcuts from](docs/screenshot.png)

A replacement for Logitech's Onboard Memory Manager on Linux. Bindings are
stored on the mouse, so they work on any computer with nothing running.

- Custom shortcuts on any button: press them on your keyboard, or click them.
- **G-shift**: hold one button and every other button does something else. Both
  layers are always in view, side by side.
- Macros, typed text, media keys, DPI functions, extra mouse buttons.
- DPI levels, polling rate, and the DPI lights.
- Hold G-shift or press a thumb button and the window follows, and shows what
  the mouse really sent.
- Presets, undo, and a copy of the mouse's memory from before every save.

## Install

On Arch or [Omarchy](https://omarchy.org):

```sh
git clone https://github.com/atharvrawal/gshift
cd gshift
bin/install
```

This builds a package with `makepkg` and installs it with the launcher entry and
the udev rule that lets you configure the mouse without root. Nothing runs in the
background: open it to change something, and close it when you're done.

On other distributions, `bin/build` needs a recent Qt 6 (6.12 here; base, declarative,
Wayland client, with private headers) and wayland-protocols. Then copy
`pkgbuild/70-gshift.rules` to `/etc/udev/rules.d/` and plug the mouse in again.
This hasn't been tried outside Arch.

Only the G402 (USB ID `046d:c07e`) is supported.

## Good to know

- **A G-shift slot set to Nothing really does nothing.** The mouse doesn't fall
  back to the normal binding, and that includes left click. The window warns
  about it and can fix it with one click.
- **Macros run once or repeat while held.** The mouse also has a "repeat until
  canceled", but on the G402 pressing the button again only restarts it, so
  gshift won't create one.
- Left, right, and wheel click are locked until you unlock them, and a layout
  with no left click is never saved.
- For games, bind Back, Forward, or ordinary keys the game doesn't use, such as
  the numpad. Windows only knows five mouse buttons, so games running in Proton
  don't see Button 6 and up, and many miss F13 to F24.
- F13 to F19 suit desktop shortcuts. Linux gives F20 to F22 to the microphone and
  the touchpad.
- Macros share 1022 bytes. A key press takes 6 and a pause takes 3.
- The mouse sends keys by their place on a US keyboard. On another layout, typed
  text comes out as if you had pressed those places.
- The logo's breathing light is only controllable while software is running, so
  it isn't here.

## Shortcuts

| Keys | |
|---|---|
| Ctrl+S | Save to mouse |
| Ctrl+R | Press a shortcut to record it |
| Ctrl+↑ / Ctrl+↓ | Previous or next button |
| Ctrl+← / Ctrl+→ | On its own, or with G-shift |
| Ctrl+Z / Ctrl+Shift+Z | Undo / redo |
| Ctrl+1 / 2 / 3 | Buttons, DPI, Presets |
| Ctrl+Q | Quit |
| ? | Show these |

## Command line

```sh
gshift status                              # what is on the mouse
gshift set g5 ctrl+shift+t                 # one button
gshift set g5 --shift super+1              # the same button, with G-shift held
gshift set g7 "macro once: ctrl+c wait:50 ctrl+v"
gshift set g8 "type:gg wp"
gshift export coding.json
gshift import coding.json
gshift monitor                             # presses, and what the mouse sends
```

`gshift help` lists every action. Buttons are `left`, `right`, `middle`, `g4`
(back), `g5` (forward), `g6` (sniper), `g7` (DPI down), and `g8` (DPI up).

Presets are in `~/.config/gshift/presets`, and backups in
`~/.local/state/gshift/backups`.

## How it works

The G402 speaks Logitech's HID++ 2.0 over `/dev/hidraw*`. Its settings live
behind feature `0x8100` in 1 KB sectors, each ending in a CRC: a directory, one
profile with two banks of button bindings, and one sector for macros. gshift
changes only the bytes it means to, reads every write back, and leaves everything
it doesn't recognize as it was. It refuses mice with any other memory format.

The format was worked out by [libratbag](https://github.com/libratbag/libratbag),
[Solaar](https://github.com/pwr-Solaar/Solaar), and
[hidpp](https://github.com/cvuchener/hidpp), and checked here against a G402 with
firmware 90.03.

`bin/build` builds, and `bin/test` runs the tests against a simulated mouse.

## License

MIT. This project isn't affiliated with or endorsed by Logitech.
