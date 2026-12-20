#pragma once

#define DATABASE_PATH         "/system_data/priv/mms/app.db"
#define DATABASE_BACKUP_PATH  "/system_data/priv/mms/app.db.bak"
#define DATABASE_TIMEOUT      5000

#define PAYLOAD_MIN_FW        0x0A000000u
#define PAYLOAD_PROCESS_NAME  "psn-icon-activator.elf"

#define CONFIG_VERSION        1
#define DEBUG_MODE            0

#define STORE_TITLE           "NPXS40047"
#define STORE_STATE           1

#define WELCOME_TITLE         "NPXS40063"
#define WELCOME_STATE         1

#define PS_PLUS_TITLE         "NPXS40037"
#define PS_PLUS_STATE         1

#define DISCOVER_TITLE        "NPXS40053"
#define DISCOVER_STATE        0

#define CONFIG_FOLDER         "/data/psn-icon-activator/"
#define CONFIG_FILE           "config.ini"
#define CONFIG_LOCATION       CONFIG_FOLDER CONFIG_FILE

typedef struct {
    char *title;
    int enabled;
} icon_t;

typedef struct {
    int version;
    int debug;

    icon_t store;
    icon_t plus;
    icon_t welcome;
    icon_t discover;
} config_t;

int init_cfg(config_t *cfg);

int handle_cfg(void *v, const char *section, const char *name, const char *value);

int migrate_cfg(config_t *cfg);

int has_cfg(void);

int write_cfg(const config_t *cfg);
