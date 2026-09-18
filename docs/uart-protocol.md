# HaptiCaster UART Protocol

UART settings: `115200 8N1`, newline-terminated UTF-8/ASCII text.

## Radio to application

```text
SINK_CONNECTED:aa:bb:cc:dd:ee:ff
SINK_DISCONNECTED
SOURCE_CONNECTED:11:22:33:44:55:66
SOURCE_DISCONNECTED
CODEC:SBC
AVRCP_PLAY
AVRCP_PAUSE
AVRCP_NEXT
AVRCP_PREV
AVRCP_VOL:75
META_TITLE:Song Name
META_ARTIST:Artist Name
```

## Application to radio

```text
PAIR_SINK
PAIR_SOURCE
FORGET:aa:bb:cc:dd:ee:ff
DISCONNECT_SINK
DISCONNECT_SOURCE
FWD_AVRCP_PLAY
FWD_AVRCP_PAUSE
FWD_AVRCP_NEXT
FWD_AVRCP_PREV
SET_VOL:75
STATUS?
```

## Framing rules

- One command per line.
- Unknown tags must be ignored and optionally reported as `ERROR:UNKNOWN_TAG`.
- MAC addresses use lowercase hexadecimal pairs separated by colons.
- Values are decimal unless a future command explicitly documents another format.
- Payloads containing arbitrary text must be escaped or length-framed before metadata fields are expanded beyond the initial prototype.
