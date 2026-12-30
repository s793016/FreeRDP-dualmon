# wfreerdp dual-monitor mode (experimental)

A small change to the FreeRDP Windows client (`wfreerdp`). It is based on FreeRDP 3.35.0.
All credit for FreeRDP goes to its authors, and the license is unchanged (Apache 2.0).

## Why

The Microsoft RDP client reports the monitors of the computer you connect *from*. Connecting
from a laptop turns a two-monitor desktop into a one-monitor desktop, so windows and desktop
icons get rearranged.

This mode always reports two monitors to the server, secondary on the left and primary on the
right, whatever the local computer has. The local window shows one of them at a time.
The remote computer still locks its own screens, because this is a normal RDP session.

## Use

```
wfreerdp.exe /v:HOST /u:USER /dualmon
wfreerdp.exe /v:HOST /u:USER /dualmon:2560x1440
```

| Key | Action |
|---|---|
| Ctrl+Alt+1 | left monitor |
| Ctrl+Alt+2 | right monitor |
| Ctrl+Alt+3 | both side by side |
| Ctrl+Alt+Enter | full screen on the current local monitor, or back to a window |
| Ctrl+Alt+End | Ctrl+Alt+Del on the remote computer |

In full screen a connection bar appears at the top, with buttons for the left, right and
side-by-side views and for Ctrl+Alt+Del. It is pinned at first; unpin it to make it slide away. `/floatbar:...`
changes these defaults.

![Connection bar: pin, left, right, side by side, Ctrl+Alt+Del, host name, minimize, restore, close](connection-bar.png)

The labels are in Chinese: 左 is left, 右 is right, 並排 is side by side. The current view is white.

Full screen scales the picture to fit. A window shows it at actual size, as mstsc does: make the
window smaller to show only a part, and use the scroll bars to choose which. The last item in the
window's system menu (縮放至視窗大小) scales the picture to the window instead. The views are in the
same menu.

The password prompt has a box to remember the password. It is stored in the Windows
Credential Manager as `TERMSRV/HOST` after a successful connection, and removed if the server
refuses it later. It is a generic credential, so other programs run by the same user can read it.

## Limits

- Two monitors of the same size at 100% scaling, secondary on the left. Other layouts need a
  code change in `wf_dualmon_enable()`.
- `/smart-sizing` and `/dynamic-resolution` are turned off in this mode.
- Whether desktop icons stay in place is what this test version is meant to find out.
  `icons.ps1 save` before connecting and `icons.ps1 compare` afterwards show what moved.

## Build

Run `build.cmd`. The program is written to `out\build\client\Windows\cli`.

Provided as is, without support.
