/*
 * Copyright (c) 2022, Shenzhen CVA Innovation CO.,LTD
 * All rights reserved.
 *
 * Shenzhen CVA Innovation CO.,LTD (CVA chip) is supplying this file for use
 * exclusively with CVA's microcontroller products. This file can be freely
 * distributed within development tools that are supporting such microcontroller
 * products.
 *
 * THIS SOFTWARE IS PROVIDED "AS IS".  NO WARRANTIES, WHETHER EXPRESS, IMPLIED
 * OR STATUTORY, INCLUDING, BUT NOT LIMITED TO, IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE APPLY TO THIS SOFTWARE.
 * CVA SHALL NOT, IN ANY CIRCUMSTANCES, BE LIABLE FOR SPECIAL, INCIDENTAL,
 * OR CONSEQUENTIAL DAMAGES, FOR ANY REASON WHATSOEVER.
 */

/*! \brief This example is a example of secure boot information generation
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/
#include <string.h>
#include "mcu.h"

/*******************************************************************************
 * the defines
 ******************************************************************************/
#define BOOTMODE_NO_BOOT            (0xFFFFFFFFUL)
#define BOOTMODE_SEQ_BOOT           (0x1)
#define BOOTMODE_STRICT_BOOT        (0xA)

#define SIZE_4K                     (0x1000)


#define HARDWARE_EEPROM_ENABLE      (0x00)

#define ENCRYPTED_KEY               (0x00)

/*******************************************************************************
 * the typedefs
 ******************************************************************************/
typedef struct _SecureInfoType_
{
    uint32_t mode;
    uint32_t dataLen;
    uint32_t startAddr;
    uint32_t reserved;
}SecureInfoType;

/*******************************************************************************
 * the globals
 ******************************************************************************/
McuType mcu;

#if ENCRYPTED_KEY
uint8_t masterEcuKey[16] __attribute__((aligned(16)))    = {0xd8, 0xc8, 0x8b, 0x85, 0xd1, 0xb4, 0x85, 0xe7, 0xf8, 0x27, 0xea, 0xa4, 0x30, 0x7b, 0xfc, 0x75};

uint8_t userBootMacKey[16] __attribute__((aligned(16)))  = {0x87, 0x37, 0x2a, 0x29, 0xe7, 0xf6, 0x23, 0x6b, 0x86, 0x25, 0x87, 0x92, 0x64, 0xe8, 0x60, 0xa1};
#else
uint8_t masterEcuKey[16] __attribute__((aligned(16)))    = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f, 0x10};

uint8_t userBootMacKey[16] __attribute__((aligned(16)))  = {0x2b, 0x7e, 0x15, 0x16, 0x28, 0xae, 0xd2, 0xa6, 0xab, 0xf7, 0x15, 0x88, 0x09, 0xcf, 0x4f, 0x3c};
#endif

uint8_t userBootMacVal[16] __attribute__((aligned(16)))  = {0};

uint8_t cseDefaultKey[16] __attribute__((aligned(16)))   = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff};

SecureInfoType    userBootInfo ={ .mode = BOOTMODE_NO_BOOT,
                                .dataLen = 0xB3B0,      /* Data length must be 16-byte aligned */
                                .startAddr = 0x0000     /* start address must be 16-byte aligned */
                               };

/*******************************************************************************
 * the constants
 ******************************************************************************/

/*******************************************************************************
 * the functions
 ******************************************************************************/
/*!
* @brief system tick interrupt handling function
*
* @param[in] : none
*
* @return none
*/
void SysTick_Handler(void)
{
    /* feed watchdog */
    WdgDrv_Refresh(&mcu.wdgDrv);
}

/*! \brief The clock config function.
 * \param[in] none
 * \return none
 */
static void Clock_Config(void)
{
    ClockDrv_ModuleClkConfigType clockConfig;
    uint32_t    coreClock = 0;

    while(!ClockDrv_GetFreq(&mcu.clockDrv, CLOCKDRV_CORE, &coreClock));

    /* Config and Enable the clock for CSE */
    clockConfig.gating = true;
    clockConfig.div = coreClock / 8000000;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_FLS, &clockConfig);

    /* Enable the clock for CSE */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_CSE, &clockConfig);

    /* read watchdog enable state */
    if(WdgReg_IsEnabled(mcu.wdgDrv.reg))
    {
        /* set systick work at 10ms period */
        SysTick_Config(coreClock/100);
    }
}

/*! \brief The CMAC calculate function.
 * \param[in] pSecureInfo:point to secure info
 *                  --mode:secure mode
                    --startAddr:secure data start address
                    --dataLen:secure data length
 *            pCmacResltVal:point to the calculate result
 * \return none
 */
static void UserBootCmacCalculate(SecureInfoType *pSecureInfo, uint8_t *pCmacResltVal)
{
    static uint8_t cmacRefVal[16] __attribute__((aligned(16))) = {0};
    static uint8_t cmacTempVal[16] __attribute__((aligned(16))) = {0};
    static uint8_t cmacTotalVal[16] __attribute__((aligned(16))) = {0};
    bool isAuthOk = false;
    uint32_t tempLen = 0, remainLen = 0, tempAddr = 0;
    uint8_t arrIdx = 0;

    memset(cmacTotalVal, 0, 16);

    /* Make sure the start address and data length is 16-byte aligned */
    if((pSecureInfo->startAddr & 0x0F) || (pSecureInfo->dataLen & 0x0F))
    {
        while(1)
        {
            /* Please make sure the start address and data length is 16-byte aligned!!! */
        }
    }

    tempAddr = pSecureInfo->startAddr;
    remainLen = pSecureInfo->dataLen;

    /* if start address is not x*4K then first calculate from start address to (x+1)*4K-1 */
    if(pSecureInfo->startAddr % SIZE_4K)
    {
        tempLen = SIZE_4K - pSecureInfo->startAddr % SIZE_4K;
        tempLen = remainLen > tempLen ? tempLen : remainLen;
        CseDrv_CMacHandler(&mcu.cseDrv,
                KEY_SECTOR_START_ADD + CSEDRV_KEY_ID_BOOT_MAC_KEY * 16,
                tempAddr,
                tempLen,
                (uint32_t)cmacRefVal,
                (uint32_t)cmacTotalVal,
                &isAuthOk);
        remainLen -= tempLen;
        tempAddr += tempLen;
    }

    /* every calculate from x*4K to (x+1)*4K-1 or end */
    while(remainLen > 0)
    {
        tempLen = (remainLen >= SIZE_4K) ? SIZE_4K : remainLen;
        CseDrv_CMacHandler(&mcu.cseDrv,
                KEY_SECTOR_START_ADD + CSEDRV_KEY_ID_BOOT_MAC_KEY * 16,
                tempAddr,
                tempLen,
                (uint32_t)cmacRefVal,
                (uint32_t)cmacTempVal,
                &isAuthOk);

        for(arrIdx = 0; arrIdx < 16; arrIdx++)
        {
            cmacTotalVal[arrIdx] += cmacTempVal[arrIdx];
        }

        remainLen -= tempLen;
        tempAddr += tempLen;
    }

    /* The input to the last calculation is the sum of the previous calculation results */
    CseDrv_CMacHandler(&mcu.cseDrv,
            KEY_SECTOR_START_ADD + CSEDRV_KEY_ID_BOOT_MAC_KEY * 16,
            (uint32_t)cmacTotalVal,
            16,
            (uint32_t)cmacRefVal,
            (uint32_t)pCmacResltVal,
            &isAuthOk);
}

/*! \brief The flash config info write back function.
 * \param[in] none
 * \return none
 */
static void WriteBackFlashConfigInfo(void)
{
    uint8_t i = 0;
    /*flash configure, For details, see the security configuration fields in the FLASH section of the user manual*/
    uint8_t pflashConfigInfo[40] = {
                                    0x27, 0xc0, 0x8F, 0xD2, 0xA0, 0xD3, 0x4D, 0xDC, /*defined by user*/
                                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, /*defined by requirement*/
                                    0x00, 0x00, 0xFF, 0xFF, 0x00, 0xFF, 0xFE, 0xFF, /*defined by requirement*/
                                    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, /*defined by requirement*/
                                    0xFE, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF  /*fixed*/
                                    };
#if HARDWARE_EEPROM_ENABLE
    /*eeprom enable configure, For details, see the eeprom configuration fields in the FLASH section of the user manual*/
    uint8_t flashCfgEeelnfo[8] = {
                                  0xFD, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF    /*defined by requirement*/
                                 };
#else
    /*eeprom disable configure write, prevent ECC errors*/
    uint8_t flashCfgEeelnfo[8] = {
                                  0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF    /*defined by requirement*/
                                 };
#endif

    /* program flash configure info to phrase0~4 of secure info region(FLASH0 NVR1 sector) */
    for(i = 0; i < 5; i++)
    {
        FlashDrv_ProgramInfoRegion(&mcu.flashDrv, FLASHDRV_INFORG0, i, (uint8_t *)(&pflashConfigInfo[0] + i*8));
    }

    /* program eeprom configure info to phrase0 of program-partition region */
    FlashDrv_ProgramInfoRegion(&mcu.flashDrv, FLASHDRV_INFORG2, 0, (uint8_t *)(&flashCfgEeelnfo[0]));
}

/*! \brief The default user secure info config write function.
 * \param[in] none
 * \return none
 */
static void WriteDefaultSecureInfoConfigInfo(void)
{
    uint8_t i = 0;
    uint8_t secureInfoCfgInfo[16] = {
                                    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
                                    };

    /* default program boot mode , boot size and boot start address to phrase64~65 of secure info region(FLASH0 NVR1 sector) */
    for(i = 0; i < 2; i++)
    {
        FlashDrv_ProgramInfoRegion(&mcu.flashDrv, FLASHDRV_INFORG0, 64 + i, (uint8_t *)(&secureInfoCfgInfo[0] + i*8));
    }
}


/*! \brief The secure info write function.
 * \param[in] pBootMacKey:point to the Master ECU key
 *            pBootMacKey:point to the BOOT MAC key
 * \return none
 */
static void WriteMasterEcuKeyAndBootMacKey(uint8_t *pMasterEcuKey, uint8_t *pBootMacKey)
{
    FlashDrv_Status ret = FLASHDRV_STATUS_SUCCESS;
    CseDrv_CfgType cseCfg;

    memset(&cseCfg, 0, sizeof(CseDrv_CfgType));
    
    /* erase key sector, it will erase all keys of enumerated type CseDrv_KeyIdType */
    FlashDrv_EraseCseSector(&mcu.flashDrv, FLASHDRV_SCTERS_RETRY);

    /********************************************************************************
        write MASTER RCU key and BOOT MAC key into key sector
     ********************************************************************************/
    /* set configure data for ECB AES-128 */
    cseCfg.opMode = CSEDRV_OP_MODE_ECB;                                                     /* operation mode */
    cseCfg.cryptEngine = CSEDRV_CRYPT_ENGINE_AES;                                           /* crypt engine */
    cseCfg.inputLen = 16;                                                                   /* input data length */
    cseCfg.inputEndian = CSEDRV_ENDIAN_LITTLE;                                              /* input endian type */
    cseCfg.inputLoadMode = CSEDRV_LOAD_MODE_DMA;                                            /* input load mode */
    cseCfg.keyEndian = CSEDRV_ENDIAN_LITTLE;                                                /* key endian type */
    cseCfg.keyLen = CSEDRV_KEY_LEN_128BIT;                                                  /* key length */
    cseCfg.keyLoadMode = CSEDRV_LOAD_MODE_DMA;                                              /* key load mode */

    /*ECB AES-128 encrypt/decrypt master key with an all-1 key(cseDefaultKey)*/
    cseCfg.keyAddr = (uint32_t)(&cseDefaultKey[0]);                                         /* key address */

    cseCfg.inputAddr = (uint32_t)(pMasterEcuKey);                                            /* input data address */
    cseCfg.outputAddr = CSE_PRV_CPU_RAM_START_ADD + (16 * CSEDRV_KEY_ID_MASTER_ECU_KEY);    /* output data address */

#if ENCRYPTED_KEY
    /* If the data pointed to by pointer masterEcuKey is ECB AES-128 encrypted, copy it to fast RAM directly */
    memcpy((void *)cseCfg.outputAddr, (void *)cseCfg.inputAddr, 16);
#else
    /* ECB AES-128 encryption, encrypt keys into fast RAM */
    CseDrv_EncryptEcb(&mcu.cseDrv, &cseCfg);
#endif

    /* set configure data for ECB AES-128 */
    cseCfg.inputAddr     = CSE_PRV_CPU_RAM_START_ADD + (16 * CSEDRV_KEY_ID_MASTER_ECU_KEY); /* input data address */
    cseCfg.outputAddr    = CSE_PRV_CSE_RAM_START_ADD + (16 * CSEDRV_KEY_ID_MASTER_ECU_KEY); /* output data address */

    /* ECB AES-128 decryption, decrypt keys into CSE private RAM */
    CseDrv_DecryptEcb(&mcu.cseDrv, &cseCfg);

    /* write the master ECU key into flash key sector */
    ret = FlashDrv_ProgramCseSection(&mcu.flashDrv, (uint32_t *)(KEY_SECTOR_START_ADD + CSEDRV_KEY_ID_MASTER_ECU_KEY * 16), 16);
    if(FLASHDRV_STATUS_SUCCESS != ret)
    {
        while(1)
        {
            /* write MASTER ECU key error!!! */
        }
    }

    /*ECB AES-128 encrypt/decrypt key(other than master key) with master key*/
    cseCfg.keyAddr = (uint32_t)(KEY_SECTOR_START_ADD + CSEDRV_KEY_ID_MASTER_ECU_KEY * 16);  /* key address */

    /* set configure data for ECB AES-128 */
    cseCfg.inputAddr     = (uint32_t)pBootMacKey;                                           /* input data address */
    cseCfg.outputAddr = CSE_PRV_CPU_RAM_START_ADD + (16 * CSEDRV_KEY_ID_BOOT_MAC_KEY);      /* output data address */

#if ENCRYPTED_KEY
    /* If the data pointed to by pointer pCmacKey is ECB AES-128 encrypted, copy it to fast RAM directly */
    memcpy((void *)cseCfg.outputAddr, (void *)cseCfg.inputAddr, 16);
#else
    /* ECB AES-128 encryption, encrypt keys into fast RAM */
    CseDrv_EncryptEcb(&mcu.cseDrv, &cseCfg);
#endif

    /* set configure data for ECB AES-128 */
    cseCfg.inputAddr     = CSE_PRV_CPU_RAM_START_ADD + (16 * CSEDRV_KEY_ID_BOOT_MAC_KEY);   /* input data address */
    cseCfg.outputAddr    = CSE_PRV_CSE_RAM_START_ADD + (16 * CSEDRV_KEY_ID_BOOT_MAC_KEY);   /* output data address */

    /* ECB AES-128 decryption, decrypt keys into CSE private RAM */
    CseDrv_DecryptEcb(&mcu.cseDrv, &cseCfg);

    /* write the boot mac key and boot mac into flash key sector */
    ret = FlashDrv_ProgramCseSection(&mcu.flashDrv, (uint32_t *)(KEY_SECTOR_START_ADD + CSEDRV_KEY_ID_BOOT_MAC_KEY * 16), 16);
    if(FLASHDRV_STATUS_SUCCESS != ret)
    {
        while(1)
        {
            /* write BOOT MAC key error!!! */
        }
    }

    /* If there are other user keys that need to write back, refer to the above method */
}

/*! \brief The secure info write function.
 * \param[in] pSecureInfo:point to secure info
 *                  --mode:secure mode
                    --startAddr:secure data start address
                    --dataLen:secure data length
 *            pBootMacVal:point to the BOOT MAC Value
 * \return none
 */
static void WriteUserBootSecureInfo(SecureInfoType *pSecureInfo, uint8_t *pBootMacVal)
{
    FlashDrv_Status ret = FLASHDRV_STATUS_SUCCESS;
    CseDrv_CfgType cseCfg;
    uint8_t *pData = (uint8_t *)(pSecureInfo);

    memset(&cseCfg, 0, sizeof(CseDrv_CfgType));
    
    /********************************************************************************
        write BOOT MAC reference value into key sector
     ********************************************************************************/
    /* set configure data for ECB AES-128 */
    cseCfg.opMode = CSEDRV_OP_MODE_ECB;                                                     /* operation mode */
    cseCfg.cryptEngine = CSEDRV_CRYPT_ENGINE_AES;                                           /* crypt engine */
    cseCfg.inputLen = 16;                                                                   /* input data length */
    cseCfg.inputEndian = CSEDRV_ENDIAN_LITTLE;                                              /* input endian type */
    cseCfg.inputLoadMode = CSEDRV_LOAD_MODE_DMA;                                            /* input load mode */
    cseCfg.keyEndian = CSEDRV_ENDIAN_LITTLE;                                                /* key endian type */
    cseCfg.keyLen = CSEDRV_KEY_LEN_128BIT;                                                  /* key length */
    cseCfg.keyLoadMode = CSEDRV_LOAD_MODE_DMA;                                              /* key load mode */

    /*ECB AES-128 encrypt/decrypt key(other than master key) with maser key*/
    cseCfg.keyAddr = (uint32_t)(KEY_SECTOR_START_ADD + CSEDRV_KEY_ID_MASTER_ECU_KEY * 16);  /* key address */
    /* set configure data for ECB AES-128 */
    cseCfg.inputAddr     = (uint32_t)(pBootMacVal);                                         /* input data address */
    cseCfg.outputAddr    = CSE_PRV_CPU_RAM_START_ADD + (16 * CSEDRV_KEY_ID_BOOT_MAC);       /* output data address */

#if ENCRYPTED_MAC_VALUE
    /* If the data pointed to by pointer pCmacVal is ECB AES-128 encrypted, copy it to fast RAM directly */
    memcpy((void *)cseCfg.outputAddr, (void *)cseCfg.inputAddr, 16);
#else
    /* ECB AES-128 encryption, encrypt keys into fast RAM */
    CseDrv_EncryptEcb(&mcu.cseDrv, &cseCfg);
#endif

    /* set configure data for ECB AES-128 */
    cseCfg.inputAddr     = CSE_PRV_CPU_RAM_START_ADD + (16 * CSEDRV_KEY_ID_BOOT_MAC);       /* input data address */
    cseCfg.outputAddr    = CSE_PRV_CSE_RAM_START_ADD + (16 * CSEDRV_KEY_ID_BOOT_MAC);       /* output data address */

    /* ECB AES-128 decryption, decrypt keys into CSE private RAM */
    CseDrv_DecryptEcb(&mcu.cseDrv, &cseCfg);

    /* write the boot mac key and boot mac into flash key sector */
    ret = FlashDrv_ProgramCseSection(&mcu.flashDrv, (uint32_t *)(KEY_SECTOR_START_ADD + CSEDRV_KEY_ID_BOOT_MAC * 16), 16);
    if(FLASHDRV_STATUS_SUCCESS != ret)
    {
        while(1)
        {
            /* write CMAC value error!!! */
        }
    }

    /********************************************************************************
        write boot mode & boot size & boot start address
     ********************************************************************************/
    /* program boot mode , boot size and boot start address to phrase64~65 of secure info region(FLASH0 NVR1 sector) */
    ret = FlashDrv_ProgramInfoRegion(&mcu.flashDrv, FLASHDRV_INFORG0, 64, pData);
    if(FLASHDRV_STATUS_SUCCESS != ret)
    {
        while(1)
        {
            /* write boot info error!!! */
        }
    }
    ret = FlashDrv_ProgramInfoRegion(&mcu.flashDrv, FLASHDRV_INFORG0, 65, pData+8);
    if(FLASHDRV_STATUS_SUCCESS != ret)
    {
        while(1)
        {
            /* write boot info error!!! */
        }
    }
}

/*! \brief The main function for the project.
 * \param[in] none
 * \return none
 */
int main(void)
{
    /* MCU init */
    Mcu_Init(&mcu);

    /* CLOCK config */
    Clock_Config();

    /* The flash configuration information is erased when erase all block is executed. Therefore, write back is required */
    WriteBackFlashConfigInfo();

    /* if secure boot enable,then calculate CMAC value */
    if(BOOTMODE_NO_BOOT != userBootInfo.mode)
    {
        /* write master ECU key and boot MAC key into key sector */
        WriteMasterEcuKeyAndBootMacKey(masterEcuKey, userBootMacKey);

        /* calculate CMAC value */
        UserBootCmacCalculate(&userBootInfo, userBootMacVal);

        /* write user boot secure info to the corresponding zone */
        WriteUserBootSecureInfo(&userBootInfo, userBootMacVal);
    }
    else
    {
        /* write default user boot secure info to prevent ECC errors */
        WriteDefaultSecureInfoConfigInfo();
    }

    while(1)
    {
        ;
    }
}
