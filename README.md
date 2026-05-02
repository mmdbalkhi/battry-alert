# Battery Alert Daemon

A lightweight Linux daemon that monitors battery status and sends desktop notifications when the battery level is low.

## Features

- Listens to Linux power supply uevents
- Sends notifications at:
  - 30%
  - 20%
  - 10%
  - 5% (critical)
- Resets notification levels when AC power is connected
- Uses `libnotify` for desktop notifications
- Graceful shutdown on SIGINT / SIGTERM

## Requirements

- meson
- libnotify
- glib


* Install dependencies

```sh
sudo xbps-install -S meson libnotify-devel libglib-devel
```

## Buildling


```sh
meson setup build
ninja -C build
```


