# PSN Icon Activator

A PS5 ELF payload that allows you to toggle the PS Plus, Welcome and Discover icons in your PS5 home screen, quickly and without any web servers in the process (unlike a certain other vibecoded payload).

> [!CAUTION]
> This payload requires firmware version 10.00 or higher and has only been tested on 13.40, so use it at your own risk!

## Usage

Download the ELF from the [releases page](https://github.com/azurejelly/psn-icon-activator/releases), then install it onto Payload Manager or send it using elfldr. Once the payload is done doing its job, it will exit silently.

> [!TIP]
> You might need to open and close System Settings or log out and back in for changes to apply.

https://github.com/user-attachments/assets/b56f0e4f-03d5-49f9-bfae-cdcad7761701

## Settings

The default settings will activate the PS Store, PS Plus and Welcome icons, while at the same time disabling the Discover icon on the Media tab. If these are not of your liking, you can always change them under `/data/psn-icon-activator/config.ini`:

```ini
[config]
version = 1
debug = 0

[store]
title = NPXS40047
enabled = 1

[welcome]
title = NPXS40063
enabled = 1

[plus]
title = NPXS40037
enabled = 1

[discover]
title = NPXS40053
enabled = 0
```

To enable an icon, set its `enabled` value to `1`. To disable it, change it to a `0`. Other values inside of this configuration file should not be changed unless you know what you're doing.

## Building

Clone the repository:
```shell
$ git clone https://github.com/azurejelly/psn-icon-activator
$ cd psn-icon-activator/
```

Assuming you know what you're doing and already have all dependencies installed:
```sh
$ export PS5_PAYLOAD_SDK=/opt/ps5-payload-sdk
$ make
```

You will find the ELF file under the `build/` folder.

## Credits

- [WelcomeHubActivator](https://github.com/ghost1372/WelcomeHubActivator), for making me do this out of spite