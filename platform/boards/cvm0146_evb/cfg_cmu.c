#include "cfg_cmu.h"

/* EVB diagnostics: SDK monitor examples use SIRC, 5000 cycles and 5%. */
const hal_cmu_cfg_item_t hal_cmu_cfg[] = {
    { HAL_CMU_CH_PLL, true, 5000U, 5U, HAL_CMU_EVENT_OFF, NULL },
    { HAL_CMU_CH_FIRC, true, 5000U, 5U, HAL_CMU_EVENT_OFF, NULL },
    { HAL_CMU_CH_SOSC, true, 5000U, 5U, HAL_CMU_EVENT_OFF, NULL },
};
const uint16_t hal_cmu_cfg_num = sizeof(hal_cmu_cfg) / sizeof(hal_cmu_cfg[0]);
