# Host Off

A user plugin for [One ROM](https://github.com/piersfinlayson/one-rom). It is for a
One ROM that stays powered by USB while its host is switched off.

The host's CE, OE and address lines then read low, so One ROM sees the ROM
selected and drives its data pins into the unpowered host.  This plugin puts
One ROM into standby, which leaves the data pins as inputs, once:

- USB power is present, and
- every line One ROM reads to serve the ROM has read low for 2 seconds.

It leaves standby when any of those lines reads high, or USB power goes.

```bash
onerom program --plugin usb --plugin host-off --slot type=27256,file=rom.bin
```

Requires One ROM firmware v0.8.0 or later.

## When not to use it

It can't tell a host which is off from one which holds all those lines low.
Don't use it where a powered host can sit for 2 seconds with every chip select
and address line low, for example a ROM with its chip selects tied low and used
as a lookup table.  One ROM would stop driving the data pins until a line
changed.

It does nothing where a line is pulled high by One ROM itself, as the X pins
can be on a multi or banked slot.

While another plugin holds exclusive mode, such as during a flash write over
USB, this plugin is paused and can't leave standby.

Standby you turn on while One ROM is serving is left alone.  Turning standby on
while the plugin already has it on changes nothing, and the plugin turns it off
when the host comes back.  Standby you turn off while the host is off comes back
after 2 seconds.

## What I tested

Two Fire 28 D boards (firmware v0.8.2, USB plugin 0.3.5) as the 27256 BIOS pair of a 12 MHz 286 PC:

- With the PC switched off, both go into standby and D0-D7 are inputs.
- 25 cold starts reached DOS, 25 out of 25. Three of them came 2 seconds after switching off.
- With the PC running, 4096 reads of the whole 64 KB BIOS gave the same sums every time.
- An Ethernet card (3C509B) in that PC used to keep its volatile station address registers with the mains off,
  because the data pins fed the board. With standby they are gone within 5 minutes.

The time from the first high line to serving hasn't been measured on hardware. I haven't tried other hosts or boards.

## Building

Copy this directory to `plugins/user/host-off` in a One ROM checkout, then run `make TOOLCHAIN=<dir>` there.

## License

MIT, see [LICENSE](LICENSE). The code was written with AI assistance (Claude) and tested on my own hardware.
