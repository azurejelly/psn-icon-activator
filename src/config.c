#include <errno.h>
#include <inih/ini.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "config.h"
#include "utils.h"

#define CONFIG_FORMAT \
    "[config]\n" \
    "version = %d\n" \
    "debug = %d\n" \
    "\n" \
    "[store]\n" \
    "title = %s\n" \
    "enabled = %d\n" \
    "\n" \
    "[welcome]\n" \
    "title = %s\n" \
    "enabled = %d\n" \
    "\n" \
    "[plus]\n" \
    "title = %s\n" \
    "enabled = %d\n" \
    "\n" \
    "[discover]\n" \
    "title = %s\n" \
    "enabled = %d\n"

int init_cfg(config_t *cfg) {
    if (!has_cfg() && write_cfg(cfg) != 0) {
        notifyf("psn-icon-activator: failed to write default config file to %s", CONFIG_LOCATION);
        return -1;
    }

    if (ini_parse(CONFIG_LOCATION, handle_cfg, cfg) != 0) {
        notifyf(
            "psn-icon-activator: failed to parse config at %s, please check for any syntax errors and resend the payload.",
            CONFIG_LOCATION
        );

        return -1;
    }

    if (cfg->version < CONFIG_VERSION) {
        migrate_cfg(cfg);
    }

    if (cfg->version > CONFIG_VERSION) {
        notifyf("psn-icon-activator: unsupported config version %d. exiting...", cfg->version);
        return -1;
    }

    if (cfg->debug != 0 && cfg->debug != 1) {
        notifyf("psn-icon-activator: expected 0 or 1 for debug, got %d - please check your config file. exiting...", cfg->debug);
        return -1;
    }

    return 0;
}

int handle_cfg(void *v, const char *section, const char *name, const char *value) {
    config_t* cfg = (config_t*) v;

    #define MATCH(s, n) strcmp(section, s) == 0 && strcmp(name, n) == 0
    #define HANDLE_ICON_ENTRY(s, field) \
        if (MATCH(s, "title")) { \
            cfg->field.title = strdup(value); \
        } else if (MATCH(s, "enabled")) { \
            cfg->field.enabled = atoi(value); \
        }

    if (MATCH("config", "version")) {
        cfg->version = atoi(value);
    } else if (MATCH("config", "debug")) {
        cfg->debug = atoi(value);
    }

    else HANDLE_ICON_ENTRY("store", store)
    else HANDLE_ICON_ENTRY("welcome", welcome)
    else HANDLE_ICON_ENTRY("plus", plus)
    else HANDLE_ICON_ENTRY("discover", discover)
    else return 0;

    #undef MATCH
    #undef HANDLE_ICON_ENTRY

    return 1;
}

int migrate_cfg(config_t *cfg) {
    return 0;
}

int has_cfg(void) {
    if (access(CONFIG_LOCATION, F_OK) == 0) {
        return 1;
    } else {
        return 0;
    }
}

int write_cfg(const config_t *cfg) {
    if (mkdir(CONFIG_FOLDER, 0755) != 0 && errno != EEXIST) {
        return -1;
    }

    FILE* f = fopen(CONFIG_LOCATION, "wx");
    if (!f) {
        return -1;
    }

    fprintf(f, CONFIG_FORMAT,
        CONFIG_VERSION,
        DEBUG_MODE,
        STORE_TITLE,
        STORE_STATE,
        WELCOME_TITLE,
        WELCOME_STATE,
        PS_PLUS_TITLE,
        PS_PLUS_STATE,
        DISCOVER_TITLE,
        DISCOVER_STATE
    );

    int result = ferror(f) ? -1 : 0;
    if (fclose(f) != 0) {
        result = -1;
    }

    return result;
}
