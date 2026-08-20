# Device settings

`device-settings.local.json` is a local backup for one instrument. It uses the
same JSON structure accepted by the firmware's `/api/config` endpoint and USB
configuration channel.

Passwords, OpenSky credentials, and other API secrets are intentionally absent.
When this partial configuration is applied, omitted passwords and credentials
remain unchanged on the device.

`device-settings.example.json` is safe to keep with the source or publish in a
fork after replacing its placeholders locally. The repository `.gitignore`
prevents the local file and any future local credentials file from being
committed.

Hardware and memory settings remain in `sdkconfig.defaults`; they are build
configuration, not user/device settings.
