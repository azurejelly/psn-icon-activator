#include <sys/syscall.h>
#include <ps5/kernel.h>
#include <unistd.h>

#include "config.h"
#include "db.h"
#include "utils.h"

static void update_icon(const int debug, const icon_t *icon) {
    char err[512] = {0};
    int enabled = icon->enabled;

    // TODO: move this to init_cfg/handle_cfg
    if (enabled > 1) {
        enabled = 1;
    } else if (enabled < 0) {
        enabled = 0;
    }

    //int set_title_visible(char *title_id, int visible, char *err, size_t err_size) {vv
    int result = db_set_title_visibility(icon->title, enabled, err, sizeof(err));

    if (!debug) {
        return;
    }

    if (result != 0) {
        notifyf("psn-icon-activator: didn't update visibility for %s - %s", icon->title, err);
    } else {
        notifyf("psn-icon-activator: set %s visibility to %d", icon->title, enabled);
    }
}

int main(void) {
	syscall(SYS_thr_set_name, -1, PAYLOAD_PROCESS_NAME);

    if (kernel_get_fw_version() < PAYLOAD_MIN_FW) {
        notifyf("psn-icon-activator requires firmware 10.00 or higher! the payload will now exit.");
        return 1;
    }

    // the config keeps the title ids just in case they're different between firmwares. i dont think
    // this is the case since https://www.psdevwiki.com/ps5/Title_ID#Internal_Title_IDs matches the
    // ones on my console, but at this point who knows
    config_t cfg = {
        .version = CONFIG_VERSION,
        .debug = DEBUG_MODE,
        .store = {
            .title = STORE_TITLE,
            .enabled = STORE_STATE
        },
        .welcome = {
            .title = WELCOME_TITLE,
            .enabled = WELCOME_STATE
        },
        .plus = {
            .title = PS_PLUS_TITLE,
            .enabled = PS_PLUS_STATE
        },
        .discover = {
            .title = DISCOVER_TITLE,
            .enabled = DISCOVER_STATE
        }
    };

    if (init_cfg(&cfg) != 0) {
        return -1;
    }

    char err[512] = {0};
    int debug = cfg.debug;

    if (db_perform_backup(err, sizeof(err)) != 0) {
        notifyf("psn-icon-activator: database backup failed - %s, exiting...", err);
        return 1;
    } else {
        if (debug) {
            notifyf("psn-icon-activator: database backup was successful");
        }
    }

    // in retrospect maybe i should've simply added something like "enable = NPXS40047,NPXS40037,NPXS40063" 
    // and "disable = NPXS40053" to the config instead of having a separate section for each icon, but whatever.
    // this will do for now
    update_icon(debug, &cfg.store);
    update_icon(debug, &cfg.welcome);
    update_icon(debug, &cfg.plus);
    update_icon(debug, &cfg.discover);
    return 0;
}
