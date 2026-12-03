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

/*! \brief CSE AES encryption , decrypion operationn use ECB, CBC mode
 *
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include "mcu.h"
#include "drivers/cse/cse_drv.h"

/*******************************************************************************
 * the defines
 ******************************************************************************/

/*******************************************************************************
 * the typedefs
 ******************************************************************************/

/*******************************************************************************
 * the globals
 ******************************************************************************/

McuType mcu;

volatile uint8_t resultBuffer[64] __attribute__((aligned(16))) = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                                  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                                  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                                                  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
/* ECB AEC encrypt / decrypt data */
uint8_t ECB_AES128_plainText[16]  __attribute__((aligned(16))) = {0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff};
uint8_t ECB_AES128_key[16]        __attribute__((aligned(16))) = {0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f};
uint8_t ECB_AES128_CipherText[16] __attribute__((aligned(16))) = {0x69, 0xc4, 0xe0, 0xd8, 0x6a, 0x7b, 0x04, 0x30, 0xd8, 0xcd, 0xb7, 0x80, 0x70, 0xb4, 0xc5, 0x5a};

/* CBC AES encrypt / decrypt data */
uint8_t CBC_AES128_plainText[64]  __attribute__((aligned(16))) = {0x6b, 0xc1, 0xbe, 0xe2, 0x2e, 0x40, 0x9f, 0x96, 0xe9, 0x3d, 0x7e, 0x11, 0x73, 0x93, 0x17, 0x2a,
                                                                  0xae, 0x2d, 0x8a, 0x57, 0x1e, 0x03, 0xac, 0x9c, 0x9e, 0xb7, 0x6f, 0xac, 0x45, 0xaf, 0x8e, 0x51,
                                                                  0x30, 0xc8, 0x1c, 0x46, 0xa3, 0x5c, 0xe4, 0x11, 0xe5, 0xfb, 0xc1, 0x19, 0x1a, 0x0a, 0x52, 0xef,
                                                                  0xf6, 0x9f, 0x24, 0x45, 0xdf, 0x4f, 0x9b, 0x17, 0xad, 0x2b, 0x41, 0x7b, 0xe6, 0x6c, 0x37, 0x10};
uint8_t CBC_AES128_key[16]        __attribute__((aligned(16))) = {0x2b, 0x7e, 0x15, 0x16, 0x28, 0xae, 0xd2, 0xa6, 0xab, 0xf7, 0x15, 0x88, 0x09, 0xcf, 0x4f, 0x3c};
uint8_t CBC_AES128_cipherText[64] __attribute__((aligned(16))) = {0x76, 0x49, 0xab, 0xac, 0x81, 0x19, 0xb2, 0x46, 0xce, 0xe9, 0x8e, 0x9b, 0x12, 0xe9, 0x19, 0x7d,
                                                                  0x50, 0x86, 0xcb, 0x9b, 0x50, 0x72, 0x19, 0xee, 0x95, 0xdb, 0x11, 0x3a, 0x91, 0x76, 0x78, 0xb2,
                                                                  0x73, 0xbe, 0xd6, 0xb8, 0xe3, 0xc1, 0x74, 0x3b, 0x71, 0x16, 0xe6, 0x9e, 0x22, 0x22, 0x95, 0x16,
                                                                  0x3f, 0xf1, 0xca, 0xa1, 0x68, 0x1f, 0xac, 0x09, 0x12, 0x0e, 0xca, 0x30, 0x75, 0x86, 0xe1, 0xa7};
uint8_t initVector[16]            __attribute__((aligned(16))) = {0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f};

bool cryptResult = true;

/*******************************************************************************
 * the declarations
 ******************************************************************************/

static void Clock_Init(void);

/*******************************************************************************
 * the functions
 ******************************************************************************/

/*! \brief The main function for the project.
 * \param[in] none
 * return none
 */
int main(void)
{
    CseDrv_CfgType cseCfg;

    /* MCU init */
    Mcu_Init(&mcu);

    /* CLOCK init */
    Clock_Init();

    /* set configure data for ECB AES-128 encryption */
    cseCfg.cryptEngine   = CSEDRV_CRYPT_ENGINE_AES;
    cseCfg.inputAddr     = (uint32_t)(ECB_AES128_plainText);
    cseCfg.inputLen      = 16;
    cseCfg.inputEndian   = CSEDRV_ENDIAN_LITTLE;
    cseCfg.inputLoadMode = CSEDRV_LOAD_MODE_DMA;
    cseCfg.outputAddr    = (uint32_t)(resultBuffer);
    cseCfg.keyAddr       = (uint32_t)(ECB_AES128_key);
    cseCfg.keyEndian     = CSEDRV_ENDIAN_LITTLE;
    cseCfg.keyLen        = CSEDRV_KEY_LEN_128BIT;
    cseCfg.keyLoadMode   = CSEDRV_LOAD_MODE_DMA;
    cseCfg.initVector[0] = 0;
    cseCfg.initVector[1] = 0;
    cseCfg.initVector[2] = 0;
    cseCfg.initVector[3] = 0;
    cseCfg.intEnable     = 0;

    /* ECB AES-128 encryption */
    CseDrv_EncryptEcb(&mcu.cseDrv, &cseCfg);

    /* check the encrypted data */
    for(uint8_t i = 0; i < 16; i ++)
    {
        if(resultBuffer[i] != ECB_AES128_CipherText[i])
            cryptResult = false;
    }

    /* set configure data for ECB AES-128 encryption */
    cseCfg.inputAddr     = (uint32_t)(ECB_AES128_CipherText);

    /* ECB AES-128 decryption */
    CseDrv_DecryptEcb(&mcu.cseDrv, &cseCfg);

    /* check decrypted data */
    for(uint8_t i = 0; i < 16; i ++)
    {
        if(resultBuffer[i] != ECB_AES128_plainText[i])
            cryptResult = false;
    }

    /* CBC AES-128 encryption */
    cseCfg.inputAddr      = (uint32_t)(CBC_AES128_plainText);
    cseCfg.inputLen       = 64;
    cseCfg.keyAddr        = (uint32_t)(CBC_AES128_key);
    cseCfg.initVector[0]  = *((uint32_t *)(&initVector[0]));
    cseCfg.initVector[1]  = *((uint32_t *)(&initVector[4]));
    cseCfg.initVector[2]  = *((uint32_t *)(&initVector[8]));
    cseCfg.initVector[3]  = *((uint32_t *)(&initVector[12]));
    /* start CBC AES encryption */
    CseDrv_EncryptCbc(&mcu.cseDrv, &cseCfg);
    /* check the encrypted data */
    for(uint8_t i = 0; i < 64; i ++)
    {
        if(resultBuffer[i] != CBC_AES128_cipherText[i])
            cryptResult = false;
    }

    /* CBC AES-128 decryption */
    cseCfg.inputAddr     = (uint32_t)(CBC_AES128_cipherText);
    /* start CBC AES decryption */
    CseDrv_DecryptCbc(&mcu.cseDrv, &cseCfg);
    /* check the encrypted data */
    for(uint8_t i = 0; i < 64; i ++)
    {
        if(resultBuffer[i] != CBC_AES128_plainText[i])
            cryptResult = false;
    }

    while(1)
    {
    }
}

/*! \brief The clock config for the project.
 * \param[in] none
 * \return none
 */
static void Clock_Init(void)
{
    ClockDrv_ModuleClkConfigType clockConfig;

    /* enable CSE clock */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_CSE, &clockConfig);
}
