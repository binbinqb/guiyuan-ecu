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

/*! \brief a bootloader asw project
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/
#include <string.h>
#include <stdbool.h>
#include "mcu.h"
#include "uds_user.h"

/*******************************************************************************
 * the defines
 ******************************************************************************/
/* the client requests PID */
#define CLIENT_REQUEST_PID   (0x3C)

/* the server response PID */
#define SERVER_RESPONSE_PID  (0x7D)

/* server listens for physical (1:1) messages on this LIN NAD */
#define SRV_LIN_PHYS_NAD     (0x12)

/* server listens for functional (1:n) messages on this LIN NAD */
#define SRV_LIN_FUNC_NAD     (0x7E)

/* server listens for broadcast (1:n) messages on this LIN NAD */
#define SRV_LIN_BRDCAST_NAD  (0x7F)

/* uds receive buffer size */
#define UDS_RECV_BUF         (2080)
/* uds send buffer size */
#define UDS_SEND_BUF         (512)

/* one lin frame data size */
#define LIN_DATA_BUFFER_SIZE (8u)
/* lin frame sync header */
#define LIN_SYNC_HEADER      (0x55)

/* the max time of lin communication timeout */
#define LIN_COM_TIMEOUT      (3)

/* Indication value with boot loader request from asw */
#define ASW_BOOT_REQ_ACTIVE   (0x55AAAA55ul)
/* Asw code head id to show asw is not empty */
#define ASW_HEAD_MASK         (0xAABBCCDDul)

/*******************************************************************************
 * the typedefs
 ******************************************************************************/
typedef struct
{
    uint8_t syncHeader;
    uint8_t pid;
    uint8_t data[LIN_DATA_BUFFER_SIZE];
    uint8_t dataLen;
    uint8_t checkSum;
} Lin_FrameType;

typedef enum
{
    LIN_STATE_IDLE = 0u,
    LIN_STATE_BREAK,
    LIN_STATE_SYNC_HEDADER,
    LIN_STATE_PID,
    LIN_STATE_DATA,
    LIN_STATE_CHECKSUM
} LinDemo_StateType;

typedef enum
{
    LINSTACK_CHECKSUM_CLASSIC = 0,
    LINSTACK_CHECKSUM_ENHANCED,
    LINSTACK_CHECKSUM_NUM
} LinStack_CheckSumType;

/*******************************************************************************
 * the function prototypes
 ******************************************************************************/
int64_t GetCurTimeStamp(void);
int8_t  SendLinMessage(const uint8_t *pData, const uint8_t size);
bool    IsLinMsgSendComplete(void);

/*******************************************************************************
 * the globals
 ******************************************************************************/
McuType mcu;

static uint32_t         sAswBoot_Req __attribute__((used, section(".bss.no_init"))) = 0;
volatile const uint32_t sAswHeader __attribute__((used, section(".asw_header"))) = ASW_HEAD_MASK;

McuType           mcu;
volatile uint32_t gSystick1msEvent = 0, gSystick1msCnt = 0, gTestRunCnt = 0, gTestIoEn = 0, gSysTick1sCnt = 0;
uint32_t          gCpuClockFrequency = 0;
uint8_t           aswVersion         = 1;
int64_t           timer_1ms          = 0, timer1ms = 0;

UdsType udsObj;

Lin_FrameType linRxFrame = {0};
Lin_FrameType linTxFrame = {0};

/* Lin send or receive state */
LinDemo_StateType linState = LIN_STATE_IDLE;

/* Lin send date complete flag, true -- send complete, false -- sending or wait for send */
bool linSendIsComplete = true;

/* the max timeout time of lin communication */
volatile int64_t linComTimeout = 0;

uint8_t udsSendBuf[UDS_SEND_BUF] = {0};
uint8_t udsRecvBuf[UDS_RECV_BUF] = {0};

Uds_ParamsType udsParam = {
    .isotpParams.physNad = SRV_LIN_PHYS_NAD,
    .isotpParams.funcNad = SRV_LIN_FUNC_NAD,
    .isotpParams.broadcastNad = SRV_LIN_BRDCAST_NAD,
    .isotpParams.sendBuf = udsSendBuf,
    .isotpParams.sendBufSize = UDS_SEND_BUF,
    .isotpParams.recvBuf = udsRecvBuf,
    .isotpParams.recvBufSize = UDS_RECV_BUF,
    .isotpParams.debug = NULL,
    .isotpParams.sendLinMsg = SendLinMessage,
    .isotpParams.isLinSendComplete = IsLinMsgSendComplete,
    .isotpParams.getTimeMs = GetCurTimeStamp,
    .p2Server_ms = 50,
    .p2xServer_10ms = 2000,
    .s3Server_ms = 5000,
};

const uint32_t crc32_table[] = {
    0x00000000uL,
    0x77073096uL,
    0xEE0E612CuL,
    0x990951BAuL,
    0x076DC419uL,
    0x706AF48FuL,
    0xE963A535uL,
    0x9E6495A3uL,
    0x0EDB8832uL,
    0x79DCB8A4uL,
    0xE0D5E91EuL,
    0x97D2D988uL,
    0x09B64C2BuL,
    0x7EB17CBDuL,
    0xE7B82D07uL,
    0x90BF1D91uL,
    0x1DB71064uL,
    0x6AB020F2uL,
    0xF3B97148uL,
    0x84BE41DEuL,
    0x1ADAD47DuL,
    0x6DDDE4EBuL,
    0xF4D4B551uL,
    0x83D385C7uL,
    0x136C9856uL,
    0x646BA8C0uL,
    0xFD62F97AuL,
    0x8A65C9ECuL,
    0x14015C4FuL,
    0x63066CD9uL,
    0xFA0F3D63uL,
    0x8D080DF5uL,
    0x3B6E20C8uL,
    0x4C69105EuL,
    0xD56041E4uL,
    0xA2677172uL,
    0x3C03E4D1uL,
    0x4B04D447uL,
    0xD20D85FDuL,
    0xA50AB56BuL,
    0x35B5A8FAuL,
    0x42B2986CuL,
    0xDBBBC9D6uL,
    0xACBCF940uL,
    0x32D86CE3uL,
    0x45DF5C75uL,
    0xDCD60DCFuL,
    0xABD13D59uL,
    0x26D930ACuL,
    0x51DE003AuL,
    0xC8D75180uL,
    0xBFD06116uL,
    0x21B4F4B5uL,
    0x56B3C423uL,
    0xCFBA9599uL,
    0xB8BDA50FuL,
    0x2802B89EuL,
    0x5F058808uL,
    0xC60CD9B2uL,
    0xB10BE924uL,
    0x2F6F7C87uL,
    0x58684C11uL,
    0xC1611DABuL,
    0xB6662D3DuL,
    0x76DC4190uL,
    0x01DB7106uL,
    0x98D220BCuL,
    0xEFD5102AuL,
    0x71B18589uL,
    0x06B6B51FuL,
    0x9FBFE4A5uL,
    0xE8B8D433uL,
    0x7807C9A2uL,
    0x0F00F934uL,
    0x9609A88EuL,
    0xE10E9818uL,
    0x7F6A0DBBuL,
    0x086D3D2DuL,
    0x91646C97uL,
    0xE6635C01uL,
    0x6B6B51F4uL,
    0x1C6C6162uL,
    0x856530D8uL,
    0xF262004EuL,
    0x6C0695EDuL,
    0x1B01A57BuL,
    0x8208F4C1uL,
    0xF50FC457uL,
    0x65B0D9C6uL,
    0x12B7E950uL,
    0x8BBEB8EAuL,
    0xFCB9887CuL,
    0x62DD1DDFuL,
    0x15DA2D49uL,
    0x8CD37CF3uL,
    0xFBD44C65uL,
    0x4DB26158uL,
    0x3AB551CEuL,
    0xA3BC0074uL,
    0xD4BB30E2uL,
    0x4ADFA541uL,
    0x3DD895D7uL,
    0xA4D1C46DuL,
    0xD3D6F4FBuL,
    0x4369E96AuL,
    0x346ED9FCuL,
    0xAD678846uL,
    0xDA60B8D0uL,
    0x44042D73uL,
    0x33031DE5uL,
    0xAA0A4C5FuL,
    0xDD0D7CC9uL,
    0x5005713CuL,
    0x270241AAuL,
    0xBE0B1010uL,
    0xC90C2086uL,
    0x5768B525uL,
    0x206F85B3uL,
    0xB966D409uL,
    0xCE61E49FuL,
    0x5EDEF90EuL,
    0x29D9C998uL,
    0xB0D09822uL,
    0xC7D7A8B4uL,
    0x59B33D17uL,
    0x2EB40D81uL,
    0xB7BD5C3BuL,
    0xC0BA6CADuL,
    0xEDB88320uL,
    0x9ABFB3B6uL,
    0x03B6E20CuL,
    0x74B1D29AuL,
    0xEAD54739uL,
    0x9DD277AFuL,
    0x04DB2615uL,
    0x73DC1683uL,
    0xE3630B12uL,
    0x94643B84uL,
    0x0D6D6A3EuL,
    0x7A6A5AA8uL,
    0xE40ECF0BuL,
    0x9309FF9DuL,
    0x0A00AE27uL,
    0x7D079EB1uL,
    0xF00F9344uL,
    0x8708A3D2uL,
    0x1E01F268uL,
    0x6906C2FEuL,
    0xF762575DuL,
    0x806567CBuL,
    0x196C3671uL,
    0x6E6B06E7uL,
    0xFED41B76uL,
    0x89D32BE0uL,
    0x10DA7A5AuL,
    0x67DD4ACCuL,
    0xF9B9DF6FuL,
    0x8EBEEFF9uL,
    0x17B7BE43uL,
    0x60B08ED5uL,
    0xD6D6A3E8uL,
    0xA1D1937EuL,
    0x38D8C2C4uL,
    0x4FDFF252uL,
    0xD1BB67F1uL,
    0xA6BC5767uL,
    0x3FB506DDuL,
    0x48B2364BuL,
    0xD80D2BDAuL,
    0xAF0A1B4CuL,
    0x36034AF6uL,
    0x41047A60uL,
    0xDF60EFC3uL,
    0xA867DF55uL,
    0x316E8EEFuL,
    0x4669BE79uL,
    0xCB61B38CuL,
    0xBC66831AuL,
    0x256FD2A0uL,
    0x5268E236uL,
    0xCC0C7795uL,
    0xBB0B4703uL,
    0x220216B9uL,
    0x5505262FuL,
    0xC5BA3BBEuL,
    0xB2BD0B28uL,
    0x2BB45A92uL,
    0x5CB36A04uL,
    0xC2D7FFA7uL,
    0xB5D0CF31uL,
    0x2CD99E8BuL,
    0x5BDEAE1DuL,
    0x9B64C2B0uL,
    0xEC63F226uL,
    0x756AA39CuL,
    0x026D930AuL,
    0x9C0906A9uL,
    0xEB0E363FuL,
    0x72076785uL,
    0x05005713uL,
    0x95BF4A82uL,
    0xE2B87A14uL,
    0x7BB12BAEuL,
    0x0CB61B38uL,
    0x92D28E9BuL,
    0xE5D5BE0DuL,
    0x7CDCEFB7uL,
    0x0BDBDF21uL,
    0x86D3D2D4uL,
    0xF1D4E242uL,
    0x68DDB3F8uL,
    0x1FDA836EuL,
    0x81BE16CDuL,
    0xF6B9265BuL,
    0x6FB077E1uL,
    0x18B74777uL,
    0x88085AE6uL,
    0xFF0F6A70uL,
    0x66063BCAuL,
    0x11010B5CuL,
    0x8F659EFFuL,
    0xF862AE69uL,
    0x616BFFD3uL,
    0x166CCF45uL,
    0xA00AE278uL,
    0xD70DD2EEuL,
    0x4E048354uL,
    0x3903B3C2uL,
    0xA7672661uL,
    0xD06016F7uL,
    0x4969474DuL,
    0x3E6E77DBuL,
    0xAED16A4AuL,
    0xD9D65ADCuL,
    0x40DF0B66uL,
    0x37D83BF0uL,
    0xA9BCAE53uL,
    0xDEBB9EC5uL,
    0x47B2CF7FuL,
    0x30B5FFE9uL,
    0xBDBDF21CuL,
    0xCABAC28AuL,
    0x53B39330uL,
    0x24B4A3A6uL,
    0xBAD03605uL,
    0xCDD70693uL,
    0x54DE5729uL,
    0x23D967BFuL,
    0xB3667A2EuL,
    0xC4614AB8uL,
    0x5D681B02uL,
    0x2A6F2B94uL,
    0xB40BBE37uL,
    0xC30C8EA1uL,
    0x5A05DF1BuL,
    0x2D02EF8DuL};

/*******************************************************************************
 * the function prototypes
 ******************************************************************************/

void Asw_SetBootloaderRequest(void)
{
    sAswBoot_Req = ASW_BOOT_REQ_ACTIVE;
}

/*! \brief The lin data send is or is not complete.
 * \param[in] None
 * \return true -- Lin data send complete
 *         false-- Lin data is sending or wait for send
 */
bool IsLinMsgSendComplete(void)
{
    return linSendIsComplete;
}

/*! \brief The lin data checksum function.
 * \param[in] CheckSumType:
 *              0: standard checksum
 *              1: enhanced checksum
 *            pData: pointer to the data of Lin_FrameType
 *            dataLen: data length
 * \return none
 */
uint8_t LinStack_u8CalculateChecksum(LinStack_CheckSumType CheckSumType, const Lin_FrameType *pFrame, uint8_t dataLen)
{
    uint16_t tCheckSum = 0;
    uint8_t  i         = 0;

    if(CheckSumType == LINSTACK_CHECKSUM_ENHANCED)
    {
        tCheckSum = pFrame->pid;
    }

    for(i = 0; i < dataLen; i++)
    {
        tCheckSum += pFrame->data[i];

        tCheckSum = tCheckSum > 0xFF ? ((tCheckSum + 1) & 0x00FF) : tCheckSum;
    }

    tCheckSum = ~tCheckSum;

    return (uint8_t)(tCheckSum & 0xFF);
}

/*! \brief The uart0 for lin receive interrupt handling function.
 * \param[in] none
 * \return none
 */
void LinSlaveRxIsrRoutine(void)
{
    uint8_t i = 0;
    uint8_t tRxCnt = 0;
    uint8_t tTxFreeCnt = 0;
    uint8_t tCheckSum = 0;
    static uint8_t linTxDataCnt = 0;

    if (UartDrv_GetStatus(&mcu.uartDrv1, UARTDRV_STATUS_LBDT_DONE))
    {
        UartDrv_ClearStatus(&mcu.uartDrv1, UARTDRV_STATUS_LBDT_DONE);

        linState = LIN_STATE_SYNC_HEDADER;
        linRxFrame.syncHeader = 0;
        linRxFrame.pid = 0;
        linRxFrame.dataLen = 0;
        linTxDataCnt = 0;

        linComTimeout = timer1ms + LIN_COM_TIMEOUT;
    }

    if (UartDrv_GetStatus(&mcu.uartDrv1, UARTDRV_STATUS_RDRF))
    {
        if (UartDrv_IsInterruptEnabled(&mcu.uartDrv1, UARTDRV_ISR_SRC_RX_FULL) == true)
        {
            linComTimeout = timer1ms + LIN_COM_TIMEOUT;
            switch(linState)
            {
            case LIN_STATE_SYNC_HEDADER:
                linRxFrame.syncHeader = (uint8_t)(UartDrv_RxData(&mcu.uartDrv1) & 0xFF);
                if(linRxFrame.syncHeader == LIN_SYNC_HEADER)
                {
                    linState = LIN_STATE_PID;
                }
                else
                {
                    linState = LIN_STATE_IDLE;
                    linComTimeout = 0;
                }
                break;
            case LIN_STATE_PID:
                linRxFrame.dataLen = 0;
                tRxCnt = UartDrv_GetRxCounter(&mcu.uartDrv1);
                if (tRxCnt > 0)
                {
                    for (i = 0; i < tRxCnt; i++)
                    {
                        if (i == 0)
                        {
                            linRxFrame.pid = (uint8_t)(UartDrv_RxData(&mcu.uartDrv1) & 0xFF);
                        }
                        else
                        {
                            linRxFrame.data[linRxFrame.dataLen] = (uint8_t)(UartDrv_RxData(&mcu.uartDrv1) & 0xFF);
                            linRxFrame.dataLen++;
                        }
                    }

                    /* Check the received data is the transmitted pid */
                    if ((linRxFrame.pid == SERVER_RESPONSE_PID) && (false == linSendIsComplete))
                    {
                        tTxFreeCnt = 4u - UartDrv_GetTxCounter(&mcu.uartDrv1);
                        linTxDataCnt = 0;

                        for (i = 0; i < tTxFreeCnt; i++)
                        {
                            UartDrv_TxData(&mcu.uartDrv1, linTxFrame.data[linTxDataCnt]);
                            linTxDataCnt++;
                            if(linTxDataCnt >= linTxFrame.dataLen)
                            {
                                break;
                            }
                        }

                        linState = LIN_STATE_DATA;
                    }
                    else if(linRxFrame.pid == CLIENT_REQUEST_PID)
                    {
                        linState = LIN_STATE_DATA;
                        linTxDataCnt = 0;
                    }
                    else
                    {
                        linState = LIN_STATE_IDLE;
                        linComTimeout = 0;
                    }
                }
                break;
            case LIN_STATE_DATA:
                tRxCnt = UartDrv_GetRxCounter(&mcu.uartDrv1);

                if (tRxCnt > 0)
                {
                    for (i = 0; i < tRxCnt; i++)
                    {
                        if(linRxFrame.dataLen < LIN_DATA_BUFFER_SIZE)
                        {
                            linRxFrame.data[linRxFrame.dataLen] = (uint8_t)(UartDrv_RxData(&mcu.uartDrv1) & 0xFF);
                            linRxFrame.dataLen++;
                        }
                        else
                        {
                            if (linRxFrame.pid == SERVER_RESPONSE_PID)
                            {
                                UartDrv_RxData(&mcu.uartDrv1);
                            }
                            else
                            {
                                linState = LIN_STATE_CHECKSUM;
                                break;
                            }
                        }
                    }
                }

                if (linRxFrame.pid == SERVER_RESPONSE_PID)
                {
                    if (linTxDataCnt < linTxFrame.dataLen)
                    {
                        tTxFreeCnt = 4u - UartDrv_GetTxCounter(&mcu.uartDrv1);

                        for (i = 0; i < tTxFreeCnt; i++)
                        {
                            UartDrv_TxData(&mcu.uartDrv1, linTxFrame.data[linTxDataCnt]);
                            linTxDataCnt++;
                            if(linTxDataCnt >= linTxFrame.dataLen)
                            {
                                break;
                            }
                        }
                    }
                    else
                    {
                        if(linRxFrame.dataLen == linTxDataCnt)
                        {
                            /* tx data finished */
                            UartDrv_TxData(&mcu.uartDrv1, linTxFrame.checkSum);
                            linState = LIN_STATE_CHECKSUM;
                        }
                    }
                }
                break;
            case LIN_STATE_CHECKSUM:
                tCheckSum = (uint8_t)(UartDrv_RxData(&mcu.uartDrv1) & 0xFF);

                linRxFrame.checkSum = LinStack_u8CalculateChecksum(LINSTACK_CHECKSUM_CLASSIC, &linRxFrame, linRxFrame.dataLen);
                if (linRxFrame.checkSum == tCheckSum)
                {
                    /* One frame lin message has been transmitted(send or receive) successfully */
                    linState = LIN_STATE_IDLE;
                    linComTimeout = 0;
                    if(CLIENT_REQUEST_PID == linRxFrame.pid)
                    {
                        IsoTp_HandleIncomingLinMsg(&udsObj.isotp, linRxFrame.data, linRxFrame.dataLen);
                    }
                    else if(SERVER_RESPONSE_PID == linRxFrame.pid)
                    {
                        linSendIsComplete = true;
                        linTxFrame.dataLen = 0;
                    }
                    linTxDataCnt = 0;
                }
                else
                {
                    linState = LIN_STATE_IDLE;
                    linComTimeout = 0;
                    linTxDataCnt = 0;
                    linRxFrame.dataLen = 0;
                }
                break;
            default:
                tRxCnt = UartDrv_GetRxCounter(&mcu.uartDrv1);
                if (tRxCnt > 0)
                {
                    for (i = 0; i < tRxCnt; i++)
                    {
                        UartDrv_RxData(&mcu.uartDrv1);
                    }
                }
                break;
            }
        }
    }

    if(linState == LIN_STATE_IDLE)
    {
        UartDrv_EnableLineBreakDetect(&mcu.uartDrv1, true);
    }
}

void Lin_ComTimeOutCheck(void)
{
    if((linComTimeout > 0) && (timer1ms > linComTimeout))
    {
        linState = LIN_STATE_IDLE;

        linComTimeout = 0;

        UartDrv_EnableLineBreakDetect(&mcu.uartDrv0, true);
    }
}

/*! \brief system tick interrupt handler
 * \param[in] none
 * return none
 */
void SysTick_Handler(void)
{
    timer1ms++;
    gSystick1msEvent++;
    Uds_Tick(&udsObj);
}

/*! \brief The uart0 interrupt handling function.
 * \param[in] none
 * \return none
 */
void UART1_RxTx_Handler(void)
{
     LinSlaveRxIsrRoutine();
}

/*! \brief get current time stamp
 * \param[in] none
 * return none
 */
int64_t GetCurTimeStamp(void)
{
    return timer1ms;
}

/*! \brief The clock config function.
 * \param[in] none
 * \return none
 */
static void Clock_Config(void)
{
    ClockDrv_ModuleClkConfigType clockConfig;
    uint32_t sysClockFreq = 0;

    #ifndef _USE_EXT_OSC_
    /* Setup the SOSC */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_SOSC, &clockConfig);
#endif

    /* Setup the SOSC_DIV clock */
    clockConfig.gating = true;
    clockConfig.source = CLOCKDRV_SOSC;
    clockConfig.div = 1;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_SOSC_DIV, &clockConfig);

    /* Enable the clock for all port peripheral */
    clockConfig.gating = true;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTA, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTB, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTC, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTD, &clockConfig);
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_PORTE, &clockConfig);

    /* SOSC_DIV For Uart1 module clock source */
    clockConfig.gating = true;
    clockConfig.source = CLOCKDRV_SOSC_DIV;
    ClockDrv_ConfigureClock(&mcu.clockDrv, CLOCKDRV_UART1, &clockConfig);

    ClockDrv_GetFreq(&mcu.clockDrv, CLOCKDRV_SYS, &sysClockFreq);
    SysTick_Config(sysClockFreq / 1000u);   /* 1ms timer */
    IrqDrv_EnableIrq(SysTick_IRQn);
}

/*! \brief The uart0 lin master init function.
 * \param[in] none
 * \return none
 */
static void Uart1_LinSlave_Init(void)
{
    UartDrv_InitCfgType uartInitCfg;

    /* PORT and pins as ALT4 (UART tx rx) */
    PinsDrv_SetMuxModeSel(&mcu.ptc, 8, PINSDRV_MUX_ALT2);       /* Uart rx */
    PinsDrv_SetMuxModeSel(&mcu.ptc, 9, PINSDRV_MUX_ALT2);       /* Uart tx */

    /* Lin transciver STB */

    /* Configure uart module */
    UartDrv_GetDefaultConfig(&uartInitCfg);
    uartInitCfg.basicParameters.baudRate = 19200;
    uartInitCfg.extendFeatures.cosplayer = UARTDRV_COSPLAY_LIN;
    ClockDrv_GetFreq(&mcu.clockDrv, CLOCKDRV_UART1, &uartInitCfg.basicParameters.busClockFreq);
    /* Set the configuration */
    UartDrv_SetConfig(&mcu.uartDrv1, &uartInitCfg);

    UartDrv_SetRxWater(&mcu.uartDrv1, 0);
    UartDrv_SetRxWater(&mcu.uartDrv1, 0);

    UartDrv_SetInterruptReq(&mcu.uartDrv1, UARTDRV_ISR_SRC_RX_SYNC_BREAK, true);
    UartDrv_SetInterruptReq(&mcu.uartDrv1, UARTDRV_ISR_SRC_RX_FULL, true);

    /* Enable all the uart0 interrupts in the NVIC interrupt controller */
    IrqDrv_EnableIrq(UART1_RxTx_IRQn);

    linTxFrame.pid = SERVER_RESPONSE_PID;

    linState = LIN_STATE_IDLE;
}

/*! \brief send Lin message
 * \param[in] pData:point to the can message data
 *            size:can message data length
 * return none
 */
int8_t SendLinMessage(const uint8_t *pData, const uint8_t size)
{
    if(false == linSendIsComplete)
    {
        //return ISOTP_RET_INPROGRESS;
    }

    if(size > LIN_DATA_BUFFER_SIZE)
    {
        return ISOTP_RET_OVERFLOW;
    }

    memset(linTxFrame.data, 0, LIN_DATA_BUFFER_SIZE);

    linTxFrame.pid = SERVER_RESPONSE_PID;
    memcpy(linTxFrame.data, pData, size);
    linTxFrame.dataLen = LIN_DATA_BUFFER_SIZE;
    linTxFrame.checkSum = LinStack_u8CalculateChecksum(LINSTACK_CHECKSUM_CLASSIC, &linTxFrame, linTxFrame.dataLen);

    linSendIsComplete = false;

    return ISOTP_RET_OK;
}

int main(void)
{
    IrqDrv_DisableGlobalInterrupt();

    /* Initialize all MCU drivers: flash drv included */
    Mcu_Init(&mcu);

    WdgDrv_Disable(&mcu.wdgDrv);

    Clock_Config();

    /*UART0 LIN Master init */
    Uart1_LinSlave_Init();

#if 1 /* LED */
    PinsDrv_SetMuxModeSel(&mcu.ptd, 3, PINSDRV_MUX_AS_GPIO);
    PinsDrv_SetPinDirection(&mcu.ptd, 3, 1);
    PinsDrv_SetPullSel(&mcu.ptd, 3, PINSDRV_INTERNAL_PULL_UP);
    PinsDrv_WritePin(&mcu.ptd, 3, 1);

    PinsDrv_SetMuxModeSel(&mcu.pta, 11, PINSDRV_MUX_AS_GPIO);
    PinsDrv_SetPinDirection(&mcu.pta, 11, 1);
    PinsDrv_SetPullSel(&mcu.pta, 11, PINSDRV_INTERNAL_PULL_UP);
    PinsDrv_WritePin(&mcu.pta, 11, 1);

    PinsDrv_SetMuxModeSel(&mcu.ptd, 5, PINSDRV_MUX_AS_GPIO);
    PinsDrv_SetPinDirection(&mcu.ptd, 5, 1);
    PinsDrv_SetPullSel(&mcu.ptd, 5, PINSDRV_INTERNAL_PULL_UP);
    PinsDrv_WritePin(&mcu.ptd, 5, 0);
#endif

    /* UDS init */
    Uds_UserInit(&udsObj, &udsParam);

    /* Set system tick clock, 1ms event */
    ClockDrv_GetFreq(&mcu.clockDrv, CLOCKDRV_SYS, &gCpuClockFrequency);
    SysTick_Config(gCpuClockFrequency / 1000u);

    IrqDrv_EnableIrq(SysTick_IRQn);

    IrqDrv_EnableGlobalInterrupt();

    while(1)
    {
        if(gSystick1msEvent > 0u)
        {
            if(udsObj.session == UDS_SESSION_PROGRAMMING)
            {
                Asw_SetBootloaderRequest();
                ResetDrv_SoftwareResetModule(&mcu.resetDrv, RESETDRV_SWRESET_SYS);
            }

            gSystick1msEvent--;
            gSystick1msCnt++;
            gSysTick1sCnt++;

            if(aswVersion == 0)
            {
                if(gSysTick1sCnt >= 1000)
                {
                    gSysTick1sCnt = 0;
                    if(gTestIoEn == 0)
                    {
                        gTestIoEn = 1;
                        PinsDrv_WritePin(&mcu.ptd, 5, 1);
                        PinsDrv_WritePin(&mcu.ptd, 3, 1);
                        PinsDrv_WritePin(&mcu.pta, 11, 1);
                    }
                    else
                    {
                        gTestIoEn = 0;
                        PinsDrv_WritePin(&mcu.ptd, 5, 0);
                        PinsDrv_WritePin(&mcu.ptd, 3, 1);
                        PinsDrv_WritePin(&mcu.pta, 11, 0);
                    }
                }
            }
            else if(aswVersion == 1)
            {
                if(gSysTick1sCnt >= 1000)
                {
                    static uint8_t blueLed = 0, redLed = 0, greenLed = 0;

                    gSysTick1sCnt = 0;
                    if(blueLed == 0 && redLed == 0 && greenLed == 0)
                    {
                        PinsDrv_WritePin(&mcu.ptd, 5, 0);
                        PinsDrv_WritePin(&mcu.ptd, 3, 1);
                        PinsDrv_WritePin(&mcu.pta, 11, 1);
                        blueLed  = 1;
                        redLed   = 0;
                        greenLed = 0;
                    }
                    else if(blueLed == 1 && redLed == 0 && greenLed == 0)
                    {
                        PinsDrv_WritePin(&mcu.ptd, 5, 0);
                        PinsDrv_WritePin(&mcu.ptd, 3, 0);
                        PinsDrv_WritePin(&mcu.pta, 11, 1);
                        blueLed  = 1;
                        redLed   = 1;
                        greenLed = 0;
                    }
                    else if(blueLed == 1 && redLed == 1 && greenLed == 0)
                    {
                        PinsDrv_WritePin(&mcu.ptd, 5, 0);
                        PinsDrv_WritePin(&mcu.ptd, 3, 0);
                        PinsDrv_WritePin(&mcu.pta, 11, 0);
                        blueLed  = 1;
                        redLed   = 1;
                        greenLed = 1;
                    }
                    else if(blueLed == 1 && redLed == 1 && greenLed == 1)
                    {
                        PinsDrv_WritePin(&mcu.ptd, 5, 1);
                        PinsDrv_WritePin(&mcu.ptd, 3, 1);
                        PinsDrv_WritePin(&mcu.pta, 11, 1);
                        blueLed  = 0;
                        redLed   = 0;
                        greenLed = 0;
                    }
                }
            }

            /* Handler user routine */
            Uds_Run(&udsObj);
        }
    }
}
