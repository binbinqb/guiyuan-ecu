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

#ifndef _ISELED_H_
#define _ISELED_H_

/*! \brief Contains public interface to ISELED protocol
 */

/*******************************************************************************
 * the includes
 ******************************************************************************/

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

/*! \addtogroup iseled
 *  @{
 */

#ifdef __cplusplus
extern "C" {
#endif

/*******************************************************************************
 * the defines
 ******************************************************************************/

/*******************************************************************************
 * the typedefs
 ******************************************************************************/

/*! \brief Pins type
 * Implements : digLED_ConfigType_Class
 */
typedef enum
{
    ISELED_PIN_GPIO     = 0x00U,
    ISELED_PIN_SPI      = 0x01U,
    ISELED_PIN_RESERVED = 0x02U,
} digLED_PinsType;

/*! \brief Interface selection
 * Implements : digLED_InterfaceType_Class
 */
typedef enum
{
    DIGLED_INTERFACE_FLEXIO = 0x00U, /* no support yet*/
    DIGLED_INTERFACE_SPI    = 0x01U,
    DIGLED_INTERFACE_GPIO   = 0x02U /* no support yet*/
} digLED_InterfaceType;

/*! \brief Event type
 * Implements : digLED_CommEventType_Class
 */
typedef enum
{
    TRANSMISSION_COMPLETE = 0x01U,
    RECEPTION_COMPLETE    = 0x02U,
    RECEPTION_TIMEOUT     = 0x03U,
    CRC_ERROR             = 0x04U,
    CHAINLENGTH_ERROR     = 0x05U
} digLED_CommEventType;

/*! \brief Pin config for a LED strip
 * Implements : digLED_PinConfigType_Class
 */
typedef struct
{
    void (*dataPin)(digLED_PinsType pinType);             /*!< Data pin config function for the LED strip */
    void (*clockPin)(digLED_PinsType pinType);            /*!< Clock pin config function for the LED strip */
    void (*initMaster)(void);                             /*!< Initialize master driver function */
    void (*initSlave)(void);                              /*!< Initialize slave driver function */
    void (*txFcn)(const void* buffer, uint16_t nrOfByte); /*!< Transmit data function */
    bool (*rxFcn)(void* buffer, uint16_t nrOfByte);       /*!< Receive data function */
} digLED_PinConfigType;

/*! \brief Initialization parameters
 * Implements : digLED_InitType_Class
 */
typedef struct
{
    uint16_t firstLedAdr;   /*!< Address of the first LED in the chain */
    bool     crcEnable;     /*!< 0:disable, 1:enable CRC generation at frames */
    bool     tempCmpEnable; /*!< 0:disable, 1:enable temperature compensation for red LED */
    bool     voltSwing;     /*!< 0:250mV, 1:500mV differential voltage swing */
    bool     phaseShift;    /*!< 0:activate the 3 PWM channels phase shift
                             *   1:deactivate the 3 PWM channels phase shift */
} digLED_InitType;

/*! \brief Configuration structure
 * Implements : digLED_ConfigType_Class
 */
typedef struct
{
    uint8_t nrOfStrips;
    void (*callback)(digLED_CommEventType event, uint8_t strip);
    digLED_PinConfigType* pinConfig;
    digLED_InterfaceType  interfaceType;
    uint32_t              timeoutDuration;
} digLED_ConfigType;

/*! \brief Return type
 * Implements : digLED_ReturnType_Class
 */
typedef enum
{
    DIGLED_ERROR           = 0U, /*!< Function returns with failure */
    DIGLED_OK              = 1U, /*!< Function returns successful */
    DIGLED_BUSY            = 2U, /*!< Function is busy*/
    DIGLED_EVALUATION_OVER = 3U, /*!< Functions not available anymore - only on unauthorized MCUs*/
} digLED_ReturnType;

/*! \brief Return data
 * Implements : digLED_ReadDataResultType_Class
 */
typedef struct
{
    uint16_t  chainLength; /*!< 0:4095 Amount of Smart LED drivers of the chain. */
    uint32_t* retData;     /*!< Pointer to an array with status values of each Smart LED driver of the chain. */
} digLED_ReadDataResultType;

/*! \brief Block command member. These are used to create a list of commands to be sent
 * Implements : digLED_SendCmdBlockType_Class
 */
typedef struct
{
    uint8_t  red;
    uint8_t  green;
    uint8_t  blue;
    uint16_t addr;
    uint8_t  cmd;
    uint8_t  padding[10U];
} digLED_SendCmdBlockType;

/*******************************************************************************
 * the globals
 ******************************************************************************/

/*!
 * \brief As an ISELED timebase function
 *
 * The timing callback function is used as an ISELED timebase function
 *
 * \param freq_kHz                 The frequency of execution of this function
 *                                 This frequency needs to be between 100~1000kHz
 */
extern void digLED_TimerCallback(uint16_t freq_kHz);

/*******************************************************************************
 * the function prototypes
 ******************************************************************************/

/*!
 * \brief Initializes the ISELED interface or interfaces
 *
 * This function initializes the ISELED driver
 *
 * \param nrOfInterfaces          Number of hardware interfaces used for ISELED communication
 * \param ConfigPtr               Pointer to the configuration structure
 * \return
 *     - DIGLED_OK: Interface configured successfully.
 *     - DIGLED_ERROR: Error due to invalid parameters
 */
digLED_ReturnType digLED_Init_Interface(uint8_t nrOfInterfaces, const digLED_ConfigType* ConfigPtr);

/*!
 * \brief Initializes on LED strip
 *
 * This function initializes one LED strip for communication
 *
 * \param ChainInitPtr            Pointer to structure containing the initialization values of the LED chain.
 * \param ChainInitResultPtr      Pointer to structure containing the result values of the LED chain initialization process.
 * \param StripNr                 Number of the strip on which the commands will be sent
 * \return
 *     - DIGLED_OK: Function returned successfully.
 *     - DIGLED_ERROR: Error due to invalid parameters or
 *             Interface not initialized or
 *             Strip not initialized or
 *             StripNr bigger than maximum supported number of strips or
 *             chainLength is 0.
 *     - DIGLED_EVALUATION_OVER: The limit of commands in evaluation mode has been reached.
 *     - DIGLED_BUSY: The previous command has not finished transmitting or receiving. Bus is busy.
 *
 */
digLED_ReturnType digLED_Init_Strip(const digLED_InitType* ChainInitPtr, digLED_ReadDataResultType* ChainInitResultPtr, uint8_t StripNr);

/*!
 * \brief Define multicast groups
 *                u: lower/upper 8 groups, 0: define lower 8 groups, 1: define upper 8 groups
 *                g: group membership, 0: do not join group, 1: join group
 *
 * \param  Param                  0-511: Group membership
 * \param  Address:               0-4079: Address of the target LED. 0 addresses all LEDs of the chain.
 * \param  StripNr                Number of the strip on which the commands will be sent
 * \return
 *     - DIGLED_OK: Function returned successfully.
 *     - DIGLED_ERROR: Error due to invalid parameters or
 *             Interface not initialized or
 *             Strip not initialized or
 *             StripNr bigger than maximum supported number of strips.
 *     - DIGLED_EVALUATION_OVER: The limit of commands in evaluation mode has been reached.
 *     - DIGLED_BUSY: The previous command has not finished transmitting or receiving. Bus is busy.
 *
 */
digLED_ReturnType digLED_Define_Mcast(uint16_t Param, uint16_t Address, uint8_t StripNr);

/*!
 * \brief Triggers the software reset
 *
 * This function resets the internal state of the LEDs. digLED_Init_Strip can be called after this command. digLED_Reset can also be called before
 * digLED_Init_Strip to bring all the LEDs in the chain to a known state. When sent as a first command, digLED_Reset is always sent with CRC.
 *
 * \param StripNr                 Number of the strip on which the commands will be sent
 * \return
 *     - DIGLED_OK: Function returned successfully.
 *     - DIGLED_ERROR: Interface not initialized or
 *             StripNr bigger than maximum supported number of strips.
 *     - DIGLED_EVALUATION_OVER: The limit of commands in evaluation mode has been reached.
 *     - DIGLED_BUSY: The previous command has not finished transmitting or receiving. Bus is busy.
 *
 */
digLED_ReturnType digLED_Reset(uint8_t StripNr);

/*!
 * \brief Set a RGB value to the addressed LED
 *
 * This function sets the color of the addressed LED. Address = 0 is a broadcast address targeting all LEDs in parallel.
 *
 * \param Red                     0-255: Sets the intensity of the red LED
 * \param Green                   0-255: Sets the intensity of the green LED
 * \param Blue                    0-255: Sets the intensity of the blue LED
 * \param Address                 0-4079: Address of the target LED. 0 addresses all LEDs of the chain.
 * \param StripNr                 Number of the strip on which the commands will be sent
 * \return
 *     - DIGLED_OK: Function returned successfully.
 *     - DIGLED_ERROR: Error due to invalid parameters or
 *             Interface not initialized or
 *             Strip not initialized or
 *             StripNr bigger than maximum supported number of strips.
 *     - DIGLED_EVALUATION_OVER: The limit of commands in evaluation mode has been reached.
 *     - DIGLED_BUSY: The previous command has not finished transmitting or receiving. Bus is busy.
 */
digLED_ReturnType digLED_Set_RGB(uint8_t Red, uint8_t Green, uint8_t Blue, uint16_t Address, uint8_t StripNr);

/*!
 * \brief Dim, shift the final PWM values right by the given amount of bits
 *
 * \param Red:                    amount of bits to shift (0..3) the red LED PWM value
 * \param Green:                  amount of bits to shift (0..3) the green LED PWM value
 * \param Blue:                   amount of bits to shift (0..3) the blue LED PWM value
 * \param Address                 0-4079: Address of the target LED. 0 addresses all LEDs of the chain.
 * \param StripNr                 Number of the strip on which the commands will be sent
 * \return
 *     - DIGLED_OK: Function returned successfully.
 *     - DIGLED_ERROR: Error due to invalid parameters or
 *             Interface not initialized or
 *             Strip not initialized or
 *             StripNr bigger than maximum supported number of strips.
 *     - DIGLED_EVALUATION_OVER: The limit of commands in evaluation mode has been reached.
 *     - DIGLED_BUSY: The previous command has not finished transmitting or receiving. Bus is busy.
 *
 */
digLED_ReturnType digLED_Set_Dim(uint8_t Red, uint8_t Green, uint8_t Blue, uint16_t Address, uint8_t StripNr);

/*!
 * \brief Set max PWM value for red LED
 *
 * Set max PWM value for red LED of the addressed Smart LED driver.
 *
 * \param Param                   0-4079: 12 bit PWM value
 * \param Address                 0-4079: Address of the target LED. 0 addresses all LEDs of the chain.
 * \param StripNr                 Number of the strip on which the commands will be sent
 * \return
 *     - DIGLED_OK: Function returned successfully.
 *     - DIGLED_ERROR: Error due to invalid parameters or
 *             Interface not initialized or
 *             Strip not initialized or
 *             StripNr bigger than maximum supported number of strips.
 *     - DIGLED_EVALUATION_OVER: The limit of commands in evaluation mode has been reached.
 *     - DIGLED_BUSY: The previous command has not finished transmitting or receiving. Bus is busy.
 *
 */
digLED_ReturnType digLED_Set_PWM_Red(uint16_t Param, uint16_t Address, uint8_t StripNr);

/*!
 * \brief Set max PWM value for green LED
 *
 * Set max PWM value for green LED of the addressed Smart LED driver.
 *
 * \param Param                0-4079: 12 bit PWM value
 * \param Address              0-4079: Address of the target LED. 0 addresses all LEDs of the chain.
 * \param StripNr              Number of the strip on which the commands will be sent
 * \return
 *     - DIGLED_OK: Function returned successfully.
 *     - DIGLED_ERROR: Error due to invalid parameters or
 *             Interface not initialized or
 *             Strip not initialized or
 *             StripNr bigger than maximum supported number of strips.
 *     - DIGLED_EVALUATION_OVER: The limit of commands in evaluation mode has been reached.
 *     - DIGLED_BUSY: The previous command has not finished transmitting or receiving. Bus is busy.
 *
 */
digLED_ReturnType digLED_Set_PWM_Green(uint16_t Param, uint16_t Address, uint8_t StripNr);

/*!
 * \brief Set max PWM value for blue LED
 *
 * Set max PWM value for blue LED of the addressed Smart LED driver.
 *
 * \param Param                   0-4079: 12 bit PWM value
 * \param Address                 0-4079: Address of the target LED. 0 addresses all LEDs of the chain.
 * \param StripNr                 Number of the strip on which the commands will be sent
 * \return
 *     - DIGLED_OK: Function returned successfully.
 *     - DIGLED_ERROR: Error due to invalid parameters or
 *             Interface not initialized or
 *             Strip not initialized or
 *             StripNr bigger than maximum supported number of strips.
 *     - DIGLED_EVALUATION_OVER: The limit of commands in evaluation mode has been reached.
 *     - DIGLED_BUSY: The previous command has not finished transmitting or receiving. Bus is busy.
 *
 */
digLED_ReturnType digLED_Set_PWM_Blue(uint16_t Param, uint16_t Address, uint8_t StripNr);

/*!
 * \brief Set the peak current value for green LED
 *
 * Set peak current value for green LED of the addressed Smart LED driver and drives the peak current for 25ms
 *
 * \param Param                   0-15: 4 bit current value
 * \param Address                 0-4079: Address of the target LED. 0 addresses all LEDs of the chain.
 * \param StripNr                 Number of the strip on which the commands will be sent
 * \return
 *     - DIGLED_OK: Function returned successfully.
 *     - DIGLED_ERROR: Error due to invalid parameters or
 *             Interface not initialized or
 *             Strip not initialized or
 *             StripNr bigger than maximum supported number of strips.
 *     - DIGLED_EVALUATION_OVER: The limit of commands in evaluation mode has been reached.
 *     - DIGLED_BUSY: The previous command has not finished transmitting or receiving. Bus is busy.
 *
 */
digLED_ReturnType digLED_Set_Cur_Green(uint16_t Param, uint16_t Address, uint8_t StripNr);

/*!
 * \brief Set the peak current value for blue LED
 *
 * Set peak current value for blue LED of the addressed Smart LED driver and drives the peak current for 25ms
 *
 * \param Param                0-15: 4 bit current value#ifdef DIGLED_TEST
 * \param Address              0-4079: Address of the target LED. 0 addresses all LEDs of the chain.
 * \param StripNr              Number of the strip on which the commands will be sent
 * \return
 *     - DIGLED_OK: Function returned successfully.
 *     - DIGLED_ERROR: Error due to invalid parameters or
 *             Interface not initialized or
 *             Strip not initialized or
 *             StripNr bigger than maximum supported number of strips.
 *     - DIGLED_EVALUATION_OVER: The limit of commands in evaluation mode has been reached.
 *     - DIGLED_BUSY: The previous command has not finished transmitting or receiving. Bus is busy.
 *
 */
digLED_ReturnType digLED_Set_Cur_Blue(uint16_t Param, uint16_t Address, uint8_t StripNr);

/*!
 * \brief Set BIAS value
 *
 * Set BIAS value of the addressed Smart LED driver.
 *
 * \param Param                   0-15: 4 bit BIAS value
 * \param Address                 0-4079: Address of the target LED. 0 addresses all LEDs of the chain.
 * \param StripNr                 Number of the strip on which the commands will be sent
 * \return
 *     - DIGLED_OK: Function returned successfully.
 *     - DIGLED_ERROR: Error due to invalid parameters or
 *             Interface not initialized or
 *             Strip not initialized or
 *             StripNr bigger than maximum supported number of strips.
 *     - DIGLED_EVALUATION_OVER: The limit of commands in evaluation mode has been reached.
 *     - DIGLED_BUSY: The previous command has not finished transmitting or receiving. Bus is busy.
 *
 */
digLED_ReturnType digLED_Set_Bias(uint8_t Param, uint16_t Address, uint8_t StripNr);

/*!
 * \brief Configure the addressed Smart LED driver.
 *
 * Sets the 12 bit configuration value of the addressed Smart LED driver.
 *
 * \param Param                   0-4079: 12 bit configuration value
 * \param Address                 0-4079: Address of the target LED. 0 addresses all LEDs of the chain.
 * \param StripNr                 Number of the strip on which the commands will be sent
 * \return
 *     - DIGLED_OK: Function returned successfully.
 *     - DIGLED_ERROR: Error due to invalid parameters or
 *             Interface not initialized or
 *             Strip not initialized or
 *             StripNr bigger than maximum supported number of strips.
 *     - DIGLED_EVALUATION_OVER: The limit of commands in evaluation mode has been reached.
 *     - DIGLED_BUSY: The previous command has not finished transmitting or receiving. Bus is busy.
 *
 */
digLED_ReturnType digLED_Set_Config(uint16_t Param, uint16_t Address, uint8_t StripNr);

/*!
 * \brief Trigger ADC self calibration
 *
 * Trigger ADC self calibration of the addressed Smart LED driver
 *
 * \param Mode                    0: Trigger ADC offset self calibration only
 *                                1: Trigger ADC offset + Vref self calibration
 * \param Address                 0-4079: Address of the target LED. 0 addresses all LEDs of the chain.
 * \param StripNr                 Number of the strip on which the commands will be sent
 * \return
 *     - DIGLED_OK: Function returned successfully.
 *     - DIGLED_ERROR: Error due to invalid parameters or
 *             Interface not initialized or
 *             Strip not initialized or
 *             StripNr bigger than maximum supported number of strips.
 *     - DIGLED_EVALUATION_OVER: The limit of commands in evaluation mode has been reached.
 *     - DIGLED_BUSY: The previous command has not finished transmitting or receiving. Bus is busy.
 *
 */
digLED_ReturnType digLED_Set_Trg_Adc_Cal(uint8_t Mode, uint16_t Address, uint8_t StripNr);

/*!
 * \brief Set A/D converter R2R D/A value
 *
 * Set DAC value (9 bit) for the addressed Smart LED driver
 *
 * \param Param                   0-511: 9 bit DAC Value
 * \param Address                 0-4079: Address of the target LED. 0 addresses all LEDs of the chain.
 * \param StripNr                 Number of the strip on which the commands will be sent
 * \return
 *     - DIGLED_OK: Function returned successfully.
 *     - DIGLED_ERROR: Error due to invalid parameters or
 *             Interface not initialized or
 *             Strip not initialized or
 *             StripNr bigger than maximum supported number of strips.
 *     - DIGLED_EVALUATION_OVER: The limit of commands in evaluation mode has been reached.
 *     - DIGLED_BUSY: The previous command has not finished transmitting or receiving. Bus is busy.
 *
 */
digLED_ReturnType digLED_Set_Adc_Dac(uint16_t Param, uint16_t Address, uint8_t StripNr);

/*!
 * \brief Set temperature offset value
 *
 * Set temperature offset value of the addressed Smart LED driver.
 *
 * \param Param                   0-511: 9 bit offset value
 * \param Address                 0-4079: Address of the target LED. 0 addresses all LEDs of the chain.
 * \param StripNr                 Number of the strip on which the commands will be sent
 * \return
 *     - DIGLED_OK: Function returned successfully.
 *     - DIGLED_ERROR: Error due to invalid parameters or
 *             Interface not initialized or
 *             Strip not initialized or
 *             StripNr bigger than maximum supported number of strips.
 *     - DIGLED_EVALUATION_OVER: The limit of commands in evaluation mode has been reached.
 *     - DIGLED_BUSY: The previous command has not finished transmitting or receiving. Bus is busy.
 *
 */
digLED_ReturnType digLED_Set_Temp_Offset(uint16_t Param, uint16_t Address, uint8_t StripNr);

/*!
 * \brief Set temperature compensation look-up table initialization base value
 *
 * Set temperature compensation look-up table initialization base value of the addressed Smart LED driver.
 *
 * \param Param                   0-511: 9 bit TC base value
 * \param Address                 0-4079: Address of the target LED. 0 addresses all LEDs of the chain.
 * \param StripNr                 Number of the strip on which the commands will be sent
 * \return
 *     - DIGLED_OK: Function returned successfully.
 *     - DIGLED_ERROR: Error due to invalid parameters or
 *             Interface not initialized or
 *             Strip not initialized or
 *             StripNr bigger than maximum supported number of strips.
 *     - DIGLED_EVALUATION_OVER: The limit of commands in evaluation mode has been reached.
 *     - DIGLED_BUSY: The previous command has not finished transmitting or receiving. Bus is busy.
 *
 */
digLED_ReturnType digLED_Set_TC_Base(uint16_t Param, uint16_t Address, uint8_t StripNr);

/*!
 * \brief Set temperature compensation look-up table initialization offset value
 *
 * Set temperature compensation look-up table initialization offset value of the addressed Smart LED driver.
 *
 * \param Param                   0-511: 9 bit TC offset value
 * \param Address                 0-4079: Address of the target LED. 0 addresses all LEDs of the chain.
 * \param StripNr                 Number of the strip on which the commands will be sent
 * \return
 *     - DIGLED_OK: Function returned successfully.
 *     - DIGLED_ERROR: Error due to invalid parameters or
 *             Interface not initialized or
 *             Strip not initialized or
 *             StripNr bigger than maximum supported number of strips.
 *     - DIGLED_EVALUATION_OVER: The limit of commands in evaluation mode has been reached.
 *     - DIGLED_BUSY: The previous command has not finished transmitting or receiving. Bus is busy.
 *
 */
digLED_ReturnType digLED_Set_TC_Offset(uint16_t Param, uint16_t Address, uint8_t StripNr);

/*!
 * \brief Set temperature compensation look-up table entry for red LED
 *
 * Set temperature compensation look-up table entry for red LED of the addressed Smart LED driver.
 * LUT is automatically initialized with linearly increasing values (see: _TC_Base and _TC_Offset).
 * These setting can be manually overwritten with any values.
 *
 * \param LUT_Adr                 0-10: 4 bit look-up table entry (address)
 * \param LUT_Value               0-511: 9 bit look-up table value
 * \param Address                 0-4079: Address of the target LED. 0 addresses all LEDs of the chain.
 * \param StripNr                 Number of the strip on which the commands will be sent
 * \return
 *     - DIGLED_OK: Function returned successfully.
 *     - DIGLED_ERROR: Error due to invalid parameters or
 *             Interface not initialized or
 *             Strip not initialized or
 *             StripNr bigger than maximum supported number of strips.
 *     - DIGLED_EVALUATION_OVER: The limit of commands in evaluation mode has been reached.
 *     - DIGLED_BUSY: The previous command has not finished transmitting or receiving. Bus is busy.
 *
 */
digLED_ReturnType digLED_Set_TC_Lookup(uint16_t LUT_Adr, uint16_t LUT_Value, uint16_t Address, uint8_t StripNr);

/*!
 * \brief Triggers a measurement specified by TestNr.
 *
 * This function triggers the measurement of an chip internal parameter specified by TestNr. The result of the measurement is temporarily
 * stored and can be accessed by a read command.
 *
 * \param TestNr                  1: Measure reference voltage 1 (5V)
 *                                2: Measure reference voltage 2 (1.5V)
 *                                3: Measure Vf red LED
 *                                4: Measure Vf green LED
 *                                5: Measure Vf blue LED
 *                                6: Measure bias voltage
 * \param Address                 0-4079: Address of the target LED. 0 addresses all LEDs of the chain.
 * \param StripNr                 Number of the strip on which the commands will be sent
 * \return
 *     - DIGLED_OK: Function returned successfully.
 *     - DIGLED_ERROR: Error due to invalid parameters or
 *             Interface not initialized or
 *             Strip not initialized or
 *             StripNr bigger than maximum supported number of strips.
 *     - DIGLED_EVALUATION_OVER: The limit of commands in evaluation mode has been reached.
 *     - DIGLED_BUSY: The previous command has not finished transmitting or receiving. Bus is busy.
 *
 */
digLED_ReturnType digLED_Test(uint8_t TestNr, uint16_t Address, uint8_t StripNr);

/*!
 * \brief Get diagnostic value of all LEDs
 *
 * Reads the diagnostic values of all LEDs in chain and stores the data in a structure of type digLED_ReadDataResultType.
 * The diagnostic value is the value which is obtained by a call of the digLED_Test function.
 *
 * \param ChainDiagPtr            Pointer to structure containing the diagnostic values of all LEDs in the chain.
 * \param StripNr                 Number of the strip on which the commands will be sent
 * \return
 *     - DIGLED_OK: Function returned successfully.
 *     - DIGLED_ERROR: Error due to invalid parameters or
 *             Interface not initialized or
 *             Strip not initialized or
 *             StripNr bigger than maximum supported number of strips or
 *             chainLength is 0.
 *     - DIGLED_EVALUATION_OVER: The limit of commands in evaluation mode has been reached.
 *     - DIGLED_BUSY: The previous command has not finished transmitting or receiving. Bus is busy.
 *
 */
digLED_ReturnType digLED_Read_Diagnostic(digLED_ReadDataResultType* ChainDiagPtr, uint8_t StripNr);

/*!
 * \brief Get temperature of all LEDs
 *
 * Reads the temperature of all LEDs in chain and stores the data in a structure of type digLED_ReadDataResultType.
 *
 * \param ChainTempPtr            Pointer to structure containing the temperature values of all LEDs in the chain.
 * \param StripNr                 Number of the strip on which the commands will be sent
 * \return
 *     - DIGLED_OK: Function returned successfully.
 *     - DIGLED_ERROR: Error due to invalid parameters or
 *             Interface not initialized or
 *             Strip not initialized or
 *             StripNr bigger than maximum supported number of strips or
 *             chainLength is 0.
 *     - DIGLED_EVALUATION_OVER: The limit of commands in evaluation mode has been reached.
 *     - DIGLED_BUSY: The previous command has not finished transmitting or receiving. Bus is busy.
 *
 */
digLED_ReturnType digLED_Read_Temp(digLED_ReadDataResultType* ChainTempPtr, uint8_t StripNr);

/*!
 * \brief Get diagnostic value of all LEDs
 *
 * Reads the parameter specified by ParamNumber of all LEDs in chain and stores the data in a structure of type digLED_ReadDataResultType.
 *
 * \param ParamNumber              1: configuration
 *                                 2: max PWM value for red LED
 *                                 3: max PWM value for green LED
 *                                 4: max PWM value for blue LED
 *                                 5: peak current for green LED
 *                                 6: peak current for blue LED
 *                                 7: temperature sensor offset value
 *                                 8: ADC offset and Vref cal. values
 *                                 9: bias reference
 *                                 10: temp. comp. LUT init. base value
 *                                 11: temp. comp. LUT init. offset value
 *                                 15: last fuse
 * \param ChainParamPtr,           Pointer to structure containing the status values of all LEDs in the chain.
 * \param StripNr                  Number of the strip on which the commands will be sent
 * \return
 *     - DIGLED_OK: Function returned successfully.
 *     - DIGLED_ERROR: Error due to invalid parameters or
 *             Interface not initialized or
 *             Strip not initialized or
 *             StripNr bigger than maximum supported number of strips or
 *             chainLength is 0.
 *     - DIGLED_EVALUATION_OVER: The limit of commands in evaluation mode has been reached.
 *     - DIGLED_BUSY: The previous command has not finished transmitting or receiving. Bus is busy.
 *
 */
digLED_ReturnType digLED_Read_Param(uint16_t ParamNumber, digLED_ReadDataResultType* ChainParamPtr, uint8_t StripNr);

/*!
 * \brief Get status of all LEDs
 *
 * Reads the status of all LEDs in chain and stores the data in a structure of type digLED_ReadDataResultType.
 *
 * \param ChainStatusPtr          Pointer to structure containing the status values of all LEDs in the chain.
 * \param StripNr                 Number of the strip on which the commands will be sent
 * \return
 *     - DIGLED_OK: Function returned successfully.
 *     - DIGLED_ERROR: Error due to invalid parameters or
 *             Interface not initialized or
 *             Strip not initialized or
 *             StripNr bigger than maximum supported number of strips or
 *             chainLength is 0.
 *     - DIGLED_EVALUATION_OVER: The limit of commands in evaluation mode has been reached.
 *     - DIGLED_BUSY: The previous command has not finished transmitting or receiving. Bus is busy.
 *
 */
digLED_ReturnType digLED_Read_Status(digLED_ReadDataResultType* ChainStatusPtr, uint8_t StripNr);

/*!
 * \brief Ping the last node in the chain
 *
 * \param ChainPingPtr            Pointer to structure containing the response of the last LED in the chain.
 * \param StripNr                 Number of the strip on which the commands will be sent
 * \return
 *     - DIGLED_OK: Function returned successfully.
 *     - DIGLED_ERROR: Error due to invalid parameters or
 *             Interface not initialized or
 *             Strip not initialized or
 *             StripNr bigger than maximum supported number of strips or
 *             chainLength is 0.
 *     - DIGLED_EVALUATION_OVER: The limit of commands in evaluation mode has been reached.
 *     - DIGLED_BUSY: The previous command has not finished transmitting or receiving. Bus is busy.
 *
 */
digLED_ReturnType digLED_Ping(digLED_ReadDataResultType* ChainPingPtr, uint8_t StripNr);

/*!
 * \brief Read current PWM value for the red LED
 *
 * \param ChainPWMredPtr           Pointer to structure containing the red PWM values of all LEDs in the chain.
 * \param StripNr                  Number of the strip on which the commands will be sent
 * \return
 *     - DIGLED_OK: Function returned successfully.
 *     - DIGLED_ERROR: Error due to invalid parameters or
 *             Interface not initialized or
 *             Strip not initialized or
 *             StripNr bigger than maximum supported number of strips or
 *             chainLength is 0.
 *     - DIGLED_EVALUATION_OVER: The limit of commands in evaluation mode has been reached.
 *     - DIGLED_BUSY: The previous command has not finished transmitting or receiving. Bus is busy.
 *
 */
digLED_ReturnType digLED_Read_PWM_Red(digLED_ReadDataResultType* ChainPWMredPtr, uint8_t StripNr);

/*!
 * \brief Read current PWM value for the green LED
 *
 * \param ChainPWMgreenPtr         Pointer to structure containing the green PWM values of all LEDs in the chain.
 * \param StripNr                  Number of the strip on which the commands will be sent
 * \return
 *     - DIGLED_OK: Function returned successfully.
 *     - DIGLED_ERROR: Error due to invalid parameters or
 *             Interface not initialized or
 *             Strip not initialized or
 *             StripNr bigger than maximum supported number of strips or
 *             chainLength is 0.
 *     - DIGLED_EVALUATION_OVER: The limit of commands in evaluation mode has been reached.
 *     - DIGLED_BUSY: The previous command has not finished transmitting or receiving. Bus is busy.
 *
 */
digLED_ReturnType digLED_Read_PWM_Green(digLED_ReadDataResultType* ChainPWMgreenPtr, uint8_t StripNr);

/*!
 * \brief Read current PWM value for the blue LED
 *
 * \param ChainPWMbluePtr          Pointer to structure containing the blue PWM values of all LEDs in the chain.
 * \param StripNr                  Number of the strip on which the commands will be sent
 * \return
 *     - DIGLED_OK: Function returned successfully.
 *     - DIGLED_ERROR: Error due to invalid parameters or
 *             Interface not initialized or
 *             Strip not initialized or
 *             StripNr bigger than maximum supported number of strips or
 *             chainLength is 0.
 *     - DIGLED_EVALUATION_OVER: The limit of commands in evaluation mode has been reached.
 *     - DIGLED_BUSY: The previous command has not finished transmitting or receiving. Bus is busy.
 *
 */
digLED_ReturnType digLED_Read_PWM_Blue(digLED_ReadDataResultType* ChainPWMbluePtr, uint8_t StripNr);

/*!
 * \brief Initiates a block transfer of multiple commands
 *
 * This function sends a block transfer of multiple commands over DMA or Interrupts
 *
 * \param Data                    Pointer to the user's buffer of commands
 * \param NrOfCmds                Number of commands in the buffer
 * \param StripNr                 Number of the strip on which the commands will be sent
 * \return
 *     - DIGLED_OK: Function returned successfully.
 *     - DIGLED_ERROR: Unsupported command.
 *     - DIGLED_EVALUATION_OVER: The limit of commands in evaluation mode has been reached.
 *     - DIGLED_BUSY: The previous command has not finished transmitting or receiving. Bus is busy.
 *
 */
digLED_ReturnType digLED_Send_Cmd_Block(digLED_SendCmdBlockType* Data, uint32_t NrOfCmds, uint8_t StripNr);

/*!
 * \brief Sets the timeout duration for a strip
 *
 * This function sets the timeout duration for a given strip
 *
 * \param duration                Timeout duration in microseconds
 * \param StripNr                 Number of the strip on which the timeout will be set
 * \return
 *     - DIGLED_OK: Timeout set successfully.
 *     - DIGLED_ERROR: Error due to invalid parameters
 */
digLED_ReturnType digLED_Set_Timeout(uint32_t Duration, uint8_t StripNr);

#ifdef __cplusplus
}
#endif /* extern "C" */

/*! @}*/

#endif /* _ISELED_H_ */
