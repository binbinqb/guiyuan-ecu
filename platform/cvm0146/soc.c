#include "soc.h"

#include "drivers/cpu/cva/CVM014x.h"
#include "drivers/wdg/wdg_drv.h"

bool soc_disable_watchdog(void)
{
    WdgDrvType watchdog;
    WdgDrv_ConfigureType config;

    WdgDrv_Init(&watchdog, WDG);
    WdgDrv_GetCurrentConfig(&watchdog, &config);
    if (!config.enable) {
        return true;
    }
    if (!config.updateEnable) {
        return false;
    }

    WdgDrv_Disable(&watchdog);
    WdgDrv_GetCurrentConfig(&watchdog, &config);
    return !config.enable;
}
