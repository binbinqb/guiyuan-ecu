# Changelog

Refer to License.txt for licensing information.<br>

This is the changelog of Software Development Kit for the M01xx series MCU of CVA chip.<br>

## 1.  NOTES<br>
### VERSION
CVA_MCU_SDK_M01xx_2.2.4_KEIL
#### RELEASE DATE
20251216<br>
#### CHANGES 
|-------------------------------CVM012x------------------------------|<br>
[OPTIMIZE] Add successor model.<br>
<br>

### VERSION
CVA_MCU_SDK_M01xx_2.2.3_KEIL
#### RELEASE DATE
20251015<br>
#### CHANGES 
|-------------------------------CVM012x------------------------------|<br>
[OPTIMIZE] Add successor model.<br>
[OPTIMIZE] Add the prefetching function in the startup file to reduce the startup time.<br>
<br>


### VERSION
CVA_MCU_SDK_M01xx_2.2.2_KEIL
#### RELEASE DATE
20250427<br>
#### CHANGES 
|-------------------------------GENERAL------------------------------|<br>
[AMEND] Fix the block indexing issue in Nvm_StateMachine_Immediate_Write_Entry.<br>
[OPTIMIZE] Software Pack update to CVA.M01.1.8.0.<br>
[OPTIMIZE] Pflash download update in utilities.<br>
[OPTIMIZE] Update CVM012x devices select config files in utilities<br>
[OPTIMIZE] Update code format base on CVA code standard, including, but not limited to variate rename, function implementation location, add annotation, file rename, project rename, remove unused code<br>
<br>

|-------------------------------CVM011x--------------------------------|<br>
[AMEND] Fix address detect mode in uart_drv.<br>
[OPTIMIZE] Add the processing method of using software to detect LIN break signals in uart_lin_slave_interrupt_transfer demo.<br>
[OPTIMIZE] Change the switching system clock condition from only PLL to all other clocks and modify the configuration sequence in SystemInit().<br>
[OPTIMIZE] Add ecc-error-warning return value for program/eeeupdate/phrasecheck procedure in flash_drv.<br>
[OPTIMIZE] Add protection-setting interface in flash_drv.<br>
[OPTIMIZE] Modify the access method of getting error status, use read 32-bit register instead of access it bitwise.<br>
[OPTIMIZE] Add setfloating interface for pin-initial in pin_drv.<br>
[OPTIMIZE] Added hardware detection enable configuration options for LIN break in uart_drv.<br>
<br>

|-------------------------------CVM012x--------------------------------|<br>
[NEW] Add link files for CVM0129 and CVM0127.<br>
[AMEND] Fix address detect mode in uart_drv.<br>
[OPTIMIZE] 12x production feature update.<br>
[OPTIMIZE] Delete useless fls read operation at ram address in cva_bootloader_m0128 demo<br>
[OPTIMIZE] Optimize the logic of the flash_verify_backdoor_key demo<br>
[OPTIMIZE] Add the processing method of using software to detect LIN break signals in uart_lin_slave_interrupt_transfer demo.<br>
[OPTIMIZE] Change the switching system clock condition from only PLL to all other clocks and modify the configuration sequence in SystemInit().<br>
[OPTIMIZE] Add ecc-error-warning return value for program/eeeupdate/phrasecheck procedure in flash_drv<br>
[OPTIMIZE] Call readinforegion at flash_init to sync with user manual' suggestion in flash_drv.<br>
[OPTIMIZE] Add protection-setting interface in flash_drv.<br>
[OPTIMIZE] Open 12-bit sampling accuracy based on specific models in adc_drv.<br>
[OPTIMIZE] Open differential mode based on specific models in adc_drv.<br>
[OPTIMIZE] Open software trigger function based on specific models in adc_drv.<br>
[OPTIMIZE] Modify the access method of getting error status, use read 32-bit register instead of access it bitwise.<br>
[OPTIMIZE] Add setfloating interface for pin-initial in pin_drv.<br>
[OPTIMIZE] Added hardware detection enable configuration options for LIN break in uart_drv.<br>
<br>

|-------------------------------CVM014x--------------------------------|<br>
[AMEND] Fix address detect mode in uart_drv.<br>
[OPTIMIZE] Add the processing method of using software to detect LIN break signals in lin_slave_interrupt_rx_tx demo.<br>
[OPTIMIZE] Change the switching system clock condition from only PLL to all other clocks and modify the configuration sequence in SystemInit().<br>
[OPTIMIZE] Add ecc-error-warning return value for program/eeeupdate/phrasecheck procedure in flash_drv.<br> 
[OPTIMIZE] Add protection-setting interface in flash_drv.<br>
[OPTIMIZE] Modify the access method of getting error status, use read 32-bit register instead of access it bitwise.<br>
[OPTIMIZE] Add setfloating interface for pin-initial in pin_drv.<br>
[OPTIMIZE] Add lpbg ovd/lvd detection feature in power_drv.<br>
[OPTIMIZE] Added hardware detection enable configuration options for LIN break in uart_drv.<br>
<br>


### VERSION
CVA_MCU_SDK_M01xx_2.2.1_KEIL
#### RELEASE DATE
20241120<br>
#### CHANGES 
|-------------------------------CVM011x--------------------------------|<br>
[AMEND] Set the flash cnt clock source to be the same as the system clock source.<br>
<br>


### VERSION
CVA_MCU_SDK_M01xx_2.2.0_KEIL
#### RELEASE DATE
20241011<br>
#### CHANGES 
|-------------------------------GENERAL------------------------------|<br>
[OPTIMIZE] Software Pack update to CVA.M01.1.7.1.<br>
[OPTIMIZE] Improve the CVA software license agreement<br>
[OPTIMIZE] Remove all demos from solution.<br>
[OPTIMIZE] Update code format base on CVA code standard, including, but not limited to variate rename, function implementation location, add annotation, file rename, project rename, remove unused code<br>
<br>

|-------------------------------CVM011x--------------------------------|<br>
[AMEND] Fix a bug of ERM status register clear in erm_drv.<br>
[AMEND] Fix the can ram remainder byte calculation in case 32 byte data length in flexcan_drv.<br>
[OPTIMIZE] <br>
<br>

|-------------------------------CVM012x--------------------------------|<br>
[NEW] Add crc_checksum and touch_low_power demos.<br>
[AMEND] Fix the can ram remainder byte calculation in case 32 byte data length in flexcan_drv.<br>
[OPTIMIZE] Update the sim register according to the sim reg file.<br>
<br>

|-------------------------------CVM014x--------------------------------|<br>
[AMEND] Fix the can ram remainder byte calculation in case 32 byte data length in flexcan_drv.<br>
<br>

### VERSION
CVA_MCU_SDK_M01xx_2.1.3_KEIL
#### RELEASE DATE
20240731<br>
#### CHANGES 
|-------------------------------GENERAL------------------------------|<br>
[NEW ]Add libimefe.a in lib folder<br>
[OPTIMIZE] Update package version 1.6.0<br>
[OPTIMIZE] Add an API to output the version information of TOUCHLIB<br>
[OPTIMIZE] Modify the definition of the nvm interface layer in middleware folder<br>
[OPTIMIZE] Update code format base on CVA code standard, including, but not limited to variate rename, function implementation location, add annotation, file rename, project rename, remove unused code<br>
<br>

|-------------------------------CVM011x--------------------------------|<br>
[AMEND] Enable SOSC_DIV clock as can working clk in can_dbc demo<br>
[AMEND] In PinsDrv_SetMuxModeSel, adjust the call order of ana_en_setting and mux_setting based on the selected digital function or analog function<br>
[OPTIMIZE] The systeminit function adds a determination of whether the system clock is on the pll before shutting it down<br>
[OPTIMIZE] Add ecc single-bit error as one error return value of FlashDrv_CheckEccState in flash_drv<br>
[OPTIMIZE] Refine flexcan register file<br>
[OPTIMIZE] Add logic to ensure module disable successfully at initialization in flexcan_drv<br>
<br>

|-------------------------------CVM012x-------------------------------|<br>
[AMEND] In PinsDrv_SetMuxModeSel, adjust the call order of ana_en_setting and mux_setting based on the selected digital function or analog function<br>
[OPTIMIZE] can!!!!!<br>
[OPTIMIZE] Update the pin usage of uart related demos according to EVK<br>
[OPTIMIZE] Optimize the simulation parameter configurations for the touch related demos<br>
[OPTIMIZE] The systeminit function adds a determination of whether the system clock is on the pll before shutting it down<br>
[OPTIMIZE] Optionally set the SR and DRV_STR values in pins_drv according to the macro definition<br>
[OPTIMIZE] Update mcu-type and feature-marco in CVM012x_features.h<br>
[OPTIMIZE] Synchronize the channel information with the user manual in adc_reg<br>
[OPTIMIZE] Open soft trigger interfaces based on specific mcu-type<br>
[OPTIMIZE] Remove unused 'DOZE' operation in flexcan_drv<br>
[OPTIMIZE] Refine flexcan register file<br>
[OPTIMIZE] Add logic to ensure module disable successfully at initialization in flexcan<br>
<br>

|-------------------------------CVM014x-------------------------------|<br>
[AMEND] Fixed the bug that the NvmConfigGenerator.exe generated configuration code has the wrong variable name<br>
[AMEND] In PinsDrv_SetMuxModeSel, adjust the call order of ana_en_setting and mux_setting based on the selected digital function or analog function<br>
[AMEND] Fixed a bug for fccu irq alarm shift mask in FccuReg_GetIrqStAlarm<br>
[OPTIMIZE] Added clearing interrupt handling to FCCU Handler in fccu_sram demo<br>
[OPTIMIZE] Add secure boot cfg default trim programming in flash_program_inforegion demo<br>
[OPTIMIZE] The systeminit function adds a determination of whether the system clock is on the pll before shutting it down<br>
[OPTIMIZE] Synchronize the channel information with the user manual in adc_reg<br>
[OPTIMIZE] Add a reg set function FtfcReg_SetFstatRspErrF<br>
[OPTIMIZE] Add ecc single-bit error as one error return value of FlashDrv_CheckEccState<br>
[OPTIMIZE] Reopen the phrase-progrom operation on Pflash in FlashDrv_ProgramPhrase for non-pressure、non-continuity use<br>
[OPTIMIZE] Added the TX_DATA_FLAG status determination in the SpiDrv_AsyncBitDataWriteIntoHwTxBuffer function<br>
[OPTIMIZE] EIM channel enable configuration only for select channel in EimDrv_EnableChannel<br>
[OPTIMIZE] SRM Channel status mask update for ST1 error position in erm_reg<br>
[OPTIMIZE] Remove unused 'DOZE' operation in flexcan_drv<br>
[OPTIMIZE] Refine flexcan register file<br>
[OPTIMIZE] Add logic to ensure module disable successfully at initialization in flexcan<br>
<br>


### VERSION
CVA_MCU_SDK_M01xx_2.1.2_KEIL
#### RELEASE DATE
20240531<br>
#### CHANGES 
|-------------------------------GENERAL------------------------------|<br>
[NEW] Added a function to getting touch capacitance load in middleware<br>
[AMEND] Fixed the issue of the logic to send flow control, added the condition for blocksize greater than zero<br>
[OPTIMIZE] Update code format base on CVA code standard, including, but not limited to variate rename, function implementation location, add annotation, file rename, project rename, remove unused code<br>
<br>

|-------------------------------CVM011x--------------------------------|<br>
[NEW] add debug ram ini file in linker folder<br>
[NEW] Add gpio_button_scan, gpio_interrupt demos in examples<br>
[AMEND] Bug fix for SpiDrv_MasterSyncTransfer() len=16 in spi_drv<br>
[OPTIMIZE] Add a read back operation to avoid interrupted clearing failure in uart/port/lptmr/i2c/edma/cmu reg<br>
[OPTIMIZE] Optimized 0% and 100% duty cycle configurations<br>
[OPTIMIZE] Modify the specification of uds and add eol bootloader tool in can_bootloader<br>
<br>


|-------------------------------CVM012x-------------------------------|<br>
[NEW] Add touch_hod, can_bootloader, gpio_button_scan, gpio_interrupt demos in examples<br>
[NEW] add debug ram ini file in linker folder<br>
[AMEND] Bug fix for SpiDrv_MasterSyncTransfer() len=16 in spi_drv<br>
[AMEND] Fix the flash size in the CVM0126 linker<br>
[OPTIMIZE] Enable or disable EEE using the value of flashCfgEeeInfo[0] in flash_program_inforegion demo<br>
[OPTIMIZE] Add a read back operation to avoid interrupted clearing failure in uart/port/i2c/lptmr/edma/cmu reg<br>
[OPTIMIZE] Optimized 0% and 100% duty cycle configurations<br>
[OPTIMIZE] The return value of the FlashDrv_CheckEccState function adds the ECC single-bit error judgment<br>
<br>


|-------------------------------CVM014x-------------------------------|<br>
[NEW] Add gpio_button_scan, gpio_interrupt demos in examples<br>
[NEW] add debug ram ini file in linker folder<br>
[AMEND] Bug fix for SpiDrv_MasterSyncTransfer() len=16 in spi_drv<br>
[OPTIMIZE] Add a read back operation to avoid interrupted clearing failure in uart/port/i2c/fccu/edma reg<br>
[OPTIMIZE] Optimized 0% and 100% duty cycle configurations in pwmlite_drv<br>
[OPTIMIZE] Modify the specification of uds and add eol bootloader tool in can_bootloader<br>
<br>



#### VERSION
CVA_MCU_SDK_M01xx_2.1.1_KEIL
#### RELEASE DATE
20240314<br>
#### CHANGES 
|-------------------------------GENERAL------------------------------|<br>
[NEW] Add touch lib files for CVM012x in middleware<br>
[OPTIMIZE] Update code format base on CVA code standard, including, but not limited to variate rename, function implementation location, add annotation, file rename, project rename, remove unused code<br>
<br>

|-------------------------------CVM011x--------------------------------|<br>
[NEW] Add edma_transfer_scatter_gather demo and flash_program_eepromtrim demo in examples<br>
[OPTIMIZE] Adc_hwtrigger and adc_swtrigger demos are merged into adc_pdb_trigger demo<br>
[OPTIMIZE] Optimize the code related LIN demos<br>
<br>

|-------------------------------CVM012x-------------------------------|<br>
[NEW] Add touch_button_slider demo and touch_buttons demo in examples<br>
[NEW] Add more device type for nemo in CVM012x_feature.h<br>
[AMEND] Modify the secure trim data in flash_program_inforegion demo<br>
[OPTIMIZE] Adc_hwtrigger and adc_swtrigger demos are merged into adc_pdb_trigger demo<br>
[OPTIMIZE] Optimize the code related LIN demos<br>
[OPTIMIZE] Update the length of programmed data from 256-aligned to 512-aligned<br>
<br>

|-------------------------------CVM014x-------------------------------|<br>
[NEW] Add edma_transfer_scatter_gather demo in examples<br>
[OPTIMIZE] Adc_hwtrigger and adc_swtrigger demos are merged into adc_pdb_trigger demo<br>
[OPTIMIZE] Optimize the code related LIN demos<br>
[OPTIMIZE] <br>
<br>

#### VERSION
CVA_MCU_SDK_M01xx_2.1.0_KEIL
#### RELEASE DATE
20240131<br>
#### CHANGES 
|-------------------------------GENERAL------------------------------|<br>
[OPTIMIZE] update CVA_DeviceSelectConfig files<br>
[OPTIMIZE] added operations to clear sequence number counter and receive data counter at download start in uds_service36 from middleware<br>
[OPTIMIZE] update code format base on CVA code standard, including, but not limited to variate rename, function implementation location, add annotation, file rename, project rename, remove unused code.<br>
<br>

|-------------------------------CVM012x-------------------------------|<br>
[NEW] add the CVM012x drivers and demos<br>
<br>

|-------------------------------CVM014x-------------------------------|<br>
[AMEND] fixed the bug about the enhance rx fifo filter parameter of NFE and NFXIF when used extended id with standard id in flexcan driver<br>
[OPTIMIZE] update for EIM CHK/DATA/ADDR error injection data swap in eim driver <br>
[OPTIMIZE] pwm driver reconstruction for configure flow<br>
[OPTIMIZE] add flush fifo driver interface function in uart driver files<br>
[OPTIMIZE] modify the LIN-related routine code to improve readability and portability<br>
[OPTIMIZE] add the operation of set FlexCan to disable before configure Can clock source<br>
[OPTIMIZE] added the function to configure A4911 and optimize sensorless startup and angle switchin function in motor_control<br>
<br>

|-------------------------------CVM011x--------------------------------|<br>
[NEW] add can_bootloader demo in demo_apps<br>
[AMEND] update the Dflash address of fee demo<br>
[OPTIMIZE] update for EIM error injection data swap in eim driver<br>
[OPTIMIZE] add the operation of set FlexCan to disable before configure Can clock source<br> 
[OPTIMIZE] pwm driver reconstruction for configure flow<br>
[OPTIMIZE] add flush fifo driver interface function in uart driver files<br>
[OPTIMIZE] modify the LIN-related routine code to improve readability and portability<br>
[OPTIMIZE] added the function to configure A4911 and optimize sensorless startup and angle switchin function in motor_control<br>
<br>
<br>

#### VERSION
CVA_MCU_SDK_M01xx_2.0.3_KEIL
#### RELEASE DATE
20231211<br>
#### CHANGES 
|-------------------------------GENERAL------------------------------|

[NEW] add lin_staclk，isotp_lin in  middleware.<br>
[NEW] add the halllib.a file in the cortex_m0plus and cortex_m4_fpu folders of the lib library.<br>
[NEW] add hall.h in md_lib folder of lib lbrary.<br>
[AMEND] fixed the issue where Fee_GetStatus would display incorrect status feedback under FEE_MAIN_FUN_FSM_INITIALIZATION and FEE_MAIN_FUN_FSM_RETRIEVAL.<br>
[OPTIMIZE] optimize some demos directory structure.<br>
[OPTIMIZE] update code format base on CVA code standard, including, but not limited to variate rename, function implementation location, add annotation, file rename, project rename, remove unused code.<br>

|-------------------------------CVM014x-------------------------------|

[NEW] add uds_service_lin, lin_bootloader, lin stack demo in demo_apps<br>
[OPTIMIZE] delete write operations to RO bits in the MPU CESR register.<br>
[OPTIMIZE] change the configuration logic for pwm_lite_output demo.<br>
[OPTIMIZE] add related operations before entering standby mod in power_drv.<br> 
[OPTIMIZE] the main frequency of motor control demo is adjusted to 160M.<br>

|-------------------------------CVM011x--------------------------------|

[NEW] add uds_service_lin demo, lin_bootloader demo in demo_apps.<br>
[AMEND] increase iic delay to reduce communication frequency due to faster system operation speed in touch.<br>
[OPTIMIZE] delete write operations to RO bits in the MPU CESR register.<br>
[OPTIMIZE] power_standby_mode demo is optimized for compatibility with multiple compilation types.<br>
[OPTIMIZE] change the configuration logic for pwm_lite_output demo.<br>
[OPTIMIZE] add related operations before entering standby mod in power_drv.<br> 

#### VERSION
CVA_MCU_SDK_M01xx_2.0.2_KEIL
#### RELEASE DATE
20231013<br>
#### CHANGES 
|-------------------------------GENERAL------------------------------|

[NEW] add stimer implementation in uds of middleware.<br>
[OPTIMIZE] the maximum payload size of the Uds is updated from 2048 to 4096.<br> 
[OPTIMIZE] dynamically modify registers and add button sw algo in touch source code
[OPTIMIZE] update code format base on CVA code standard, including, but not limited to variate rename, function implementation location, add annotation, file rename, project rename, remove unused code.<br>

|-------------------------------CVM014x-------------------------------|

[NEW] add flash_verify_backdoor_key demo, spi_master_transfer_software_chip_selection demo, spi_multiple_slave_transfer demo in driver_example.<br>
[NEW] add eeprom demo and blinky demo in demo_apps.<br>
[AMEND] fix reg operation errors in cse_reg.<br>
[AMEND] fix the irq installation handler interface to accommodate different compilers.<br>
[OPTIMIZE] solve the adaptation of wdg configuration timing to different chips<br>
[OPTIMIZE] edma_transfer demo is subdivided into edma_transfer_single_channel demo and edma_transfer_multi_channel demo.<br>
[OPTIMIZE] add measures to prevent the process receiving messages from being interrupted by unexpected interruptions in the uds_service demo.<br>
[OPTIMIZE] add function for power-on read in the nvm_demo.<br>
[OPTIMIZE] modify the bootloader file with the new structure<br>
[OPTIMIZE] modify the bootloader state flow for testing flash driver when in debug flash driver<br>
[OPTIMIZE] add the action of enable FPU in cva_mcu_asw_m0146_system.c

|-------------------------------CVM011x--------------------------------|

[NEW] add flash_verify_backdoor_key demo/ spi_master_transfer_software_chip_selection demo/ spi_multiple_slave_transfer demoin driver_example.<br>
[NEW] add generated_config demo, fee_demo, eeprom demo and blinky demo in demo_apps.<br>
[NEW] add low_power demo/cap_data demo/button_slider demo in solution<br>
[AMEND] Fix the issue of mis-configuring the flash pre-fetch which will lower the performance of running codes in flash.<br>
[AMEND] clock_drv include CVM011x_features.h to obtain the values defined by macros for different chip selections.<br>
[AMEND] fix the irq installation handler interface to accommodate different compilers.<br>
[OPTIMIZE] solve the adaptation of wdg configuration timing to different chips<br>
[OPTIMIZE] edma_transfer demo is subdivided into edma_transfer_single_channel demo and edma_transfer_multi_channel demo.<br>
[OPTIMIZE] update the led flashing frequency to 1hz in lptmr_periodic_interrupt of driver_examples<br>
[OPTIMIZE] add measures to prevent the process receiving messages from being interrupted by unexpected interruptions in the uds_service demo<br>

#### VERSION
CVA_MCU_SDK_M01xx_2.0.1_KEIL
#### RELEASE DATE
20230811<br>
#### CHANGES 
|-------------------------------GENERAL------------------------------|

[NEW] add touch in middleware<br>
[OPTIMIZE] update CVA_DeviceSecectConfig to CVA.M01.1.4.1 for support CVM0114<br>
[OPTIMIZE] the function of multi-interface is optimized in iseled from middleware<br>
[OPTIMIZE] add null pointer checking in uds_service31 from middleware<br>
[OPTIMIZE] update code format base on CVA code standard, including, but not limited to variate rename, function implementation location, add annotation, file rename, project rename, remove unused compile options, remove unused code<br>
[AMEND] fix accessing member variables when pointer is null in (IsoTp_SendWithId)isotp from middleware<br><br>

|-------------------------------CVM014x-------------------------------|

[OPTIMIZE] remove unused channel in adc_drv<br>
[OPTIMIZE] explicit data conversion and fix element type declaration in wdg_drv<br>
[OPTIMIZE] update startup in rtthread_nano from demo_apps<br>
[AMEND] modify a bug of writeback flash configure run stuck that writeback last phrase error due to used erase all block unsecure in secureboot_info_generation<br><br>

|-------------------------------CVM011x--------------------------------|

[NEW] add CVM0118TVLF support in CVM011x_features<br>
[NEW] add tailgate_kick demo in solutions<br>
[OPTIMIZE] support debug in ram in hello_world<br>
[OPTIMIZE] remove unused channel in adc_drv<br>
[OPTIMIZE] explicit data conversion and fix element type declaration in wdg_drv<br>
[OPTIMIZE] update startup in mpu_sram_protect from demo_apps<br><br>

#### VERSION
CVA_MCU_SDK_M01xx_2.0.0_KEIL
#### RELEASE DATE
20230724<br>
#### CHANGES
|-------------------------------GENERAL------------------------------|

[OPTIMIZE] update doxyfile<br>
[OPTIMIZE] update code format base on CVA code standard, including, but not limited to folder name, Program coding specification, variate name, improve annotation, remove unused code, explicit cast type<br>
[OPTIMIZE] remove get clock frequency function and add ISELED timebase function in iseled of middleware<br>
[OPTIMIZE] add member.databuff initialization in nvm of middleware<br>
[OPTIMIZE] update code base on polySpace, including, but not limited to add comment<br>
[OPTIMIZE] update project chip type<br>
[OPTIMIZE] add chip features file for distinguish chip type, and realize ip features<br><br>

|-------------------------------CVM014x-------------------------------|

[NEW] add spi_master_transfer_dma, spi_slave_transfer, uart_dma_rx, uart_dma_tx, secureboot_info_generation, rtthread_nano, uds_service in examples<br>
[OPTIMIZE] update CVMISELEDEVK144 including, but not limited to add use LPIT for be ISELED time base, remove Iseled_GetSysFreq, remove Hal_IdleTask, add wait in APP_CTRLMODE_INIT for hardware circuit initialization is complete<br>
[OPTIMIZE] add mpu_startup in mpu_sram_protect<br>
[OPTIMIZE] add acro definition for swtich SOSC in uart demo of examples<br>
[OPTIMIZE] disable default running wdg in wdg demo of examples<br>
[OPTIMIZE] M0142.h, M0144.h, M0146.h file be merged into CVM014x.h<br>
[OPTIMIZE] additional CPU in user mode condition for change to privilege mode<br>
[OPTIMIZE] irq_drv remove in cpu<br>
[OPTIMIZE] remove CPU mode change in setting part which may call in irq_handler in fccu_drv.c<br>
[OPTIMIZE] Only callback function is configurable. Other paramaters shoud NOT be changed in flash_drv<br>
[OPTIMIZE] remove isrAccess, add Transmit Command config and Get Transmit Command config function, fix function call error in SpiDrv_SetTxFifoWaterMask of spi_drv<br>
[OPTIMIZE] add enable or disable the Line break detect in uart_drv<br>
[OPTIMIZE] optimize the wdg platform for reduce demand optimization level in wdg_drv<br>
[OPTIMIZE] add set TX FIFO data and get Tx FIFO water mark function in spi_reg<br>
[AMEND] enable AUTO_GC when update emualted-eeprom in flash_drv<br>
[AMEND] add acro definition for swtich SOSC in lin demo and fix instance number of examples<br>
[AMEND] fix baudRate in spi_master_transfer<br>
[AMEND] add fault enable in mft_pwm_ch<br
[AMEND] set Lock for target module after set trig source for target module in trgmux_drv<br><br>

|-------------------------------CVM011x--------------------------------|

[OPTIMIZE] update CVMISELEDEVK118 including, but not limited to add use LPIT for be ISELED time base, remove Iseled_GetSysFreq, remove Hal_IdleTask, add wait in APP_CTRLMODE_INIT for hardware circuit initialization is complete<br>
[OPTIMIZE] change port and add release pad keep in power_standby_mode of examples<br>
[OPTIMIZE] add acro definition for swtich SOSC in uart demo of examples<br>
[OPTIMIZE] disable default running wdg in wdg demo of examples<br>
[OPTIMIZE] irq_drv remove in cpu<br>
[OPTIMIZE] M0116.h and M0118.h file be merged into CVM011x.h<br>
[OPTIMIZE] additional CPU in user mode condition for change to privilege mode<br>
[OPTIMIZE] remove isrAccess, add Transmit Command config and Get Transmit Command config function, fix function call error in SpiDrv_SetTxFifoWaterMask of spi_drv<br>
[OPTIMIZE] add enable or disable the Line break detect in uart_drv<br>
[OPTIMIZE] optimize the wdg platform for reduce demand optimization level in wdg_drv<br>
[OPTIMIZE] add set TX FIFO data and get Tx FIFO water mark function in spi_reg<br>
[AMEND] remove clock configuration in flexcan_drv<br>
[AMEND] add fault enable in mft_pwm_ch<br>
[AMEND] set Lock for target module after set trig source for target module in trgmux_drv<br><br>

#### VERSION
CVA_MCU_SDK_M01xx_1.3.2_KEIL
#### RELEASE DATE
20230618<br>
#### CHANGES
|-------------------------------GENERAL------------------------------|

[AMEND] update project configuration, including, but not limited to change optimization level, fix chip selection, path information correction, increase or decrease compilation options<br>
[OPTIMIZE] update code format base on CVA code standard, including, but not limited to code indent, perfect annotation, function naming notations, remove unuse code<br><br>

|-------------------------------CVM014x-------------------------------|

[NEW] add flash_program_inforegion in driver_examples<br>
[OPTIMIZE] enable SOSC DIV2 clock for CAN in can_dbc of demo_apps<br>
[OPTIMIZE] change observed pin in cmp_dac_round_robin of driver_examples<br>
[OPTIMIZE] change testflsaddr in flash_erase_program of driver_examples<br>
[OPTIMIZE] add macro definition for change different option in i2c demo of driver_examples<br>
[OPTIMIZE] code optimization and period request send LIN data in lin_master_interrupt_rx_tx of driver_examples<br>
[OPTIMIZE] code optimization and period request send LIN data in lin_slave_interrupt_rx_tx of driver_examples<br>
[OPTIMIZE] optimize spi demo to spi_master_transfer and spi_slave_transfer in driver_examples<br>
[OPTIMIZE] update wdg demo of driver_examples<br>
[OPTIMIZE] more golden section information and remove sample point sequence in spi_drv<br>
[OPTIMIZE] add default configuration item in uart_drv<br>
[OPTIMIZE] remove unuse field in spi_reg<br>
[AMEND] fix types of variables and macro definition in ucos_ii_demo of demo_apps<br>
[AMEND] fix srcDestTransferSize config error in adc_hwtrgger of driver_examples<br>
[AMEND] change way to delay before check PLL locked flag and cache initialization in SystemInit<br>
[AMEND] fix falsh size in falsh_drv <br><br>

|-------------------------------CVM011x--------------------------------|

[AMEND] fix srcDestTransferSize config error in adc_hwtrgger of driver_examples<br>
[OPTIMIZE] update code base on uart driver update and change adc chnSel in adc_swtrgger of driver_examples<br>
[OPTIMIZE] update iic demo(iic_master_transfer_interrupt, iic_master_transfer_polling, iic_slave_transfer_interrupt, iic_slave_transfer_polling) in driver_examples<br>
[OPTIMIZE] update mpu configuration in mpu_sram_protect of driver_examples<br>
[OPTIMIZE] update uart configuration in power_standby_mode of driver_examples<br>
[OPTIMIZE] streamline spi demo to spi_master_transfer and spi_slave_transfer<br>
[OPTIMIZE] update uart demo of driver_examples<br>
[OPTIMIZE] update wdg demo of driver_examples<br>
[OPTIMIZE] call FlashDrv_ClearCommandState in FlashDrv_Init and FlashDrv_GetDefaultConfig in flash_drv<br>
[OPTIMIZE] add isr access information, interrupt source and that function in i2c_drv<br>
[OPTIMIZE] remove masterSerialNum and MpuDrv_SlvPortEMNtoMaster in mpu_drv<br>
[OPTIMIZE] more golden section information and remove sample point sequence in spi_drv<br>
[OPTIMIZE] remove isrAccess, add some function about enables or disables the uart module and so on in uart_drv<br>
[OPTIMIZE] add UartReg_GetEnable in uart_reg<br>
[OPTIMIZE] remove unuse field in spi_reg<br><br>

#### VERSION
CVA_MCU_SDK_M01xx_1.3.1_KEIL
#### RELEASE DATE
20230608<br>
#### CHANGES
|-------------------------------GENERAL------------------------------|

[OPTIMIZE] update CVA_DeviceSecectConfig to 1.1.4.0<br>
[AMEND] fix chip selection of project configuration in all demo<br><br>

|-------------------------------CVM014x-------------------------------|

[NEW] add can_bootloader demo for M0146<br><br>

|-------------------------------CVM011x--------------------------------|

[NONE]<br><br>

#### VERSION
CVA_MCU_SDK_M01xx_1.3.0_KEIL
#### RELEASE DATE
20230531<br>
#### CHANGES
|-------------------------------GENERAL------------------------------|

[NEW] add NVM in middleware<br>
[NEW] add rtthread_nano in rtos<br>
[OPTIMIZE] update code base on polySpace, including, but not limited to add comment, remove unuse code, initializes variable, variable embellish, explicit type conversion<br>
[OPTIMIZE] update code format base on CVA code standard, including, but not limited to function naming notations, variable naming convention<br>
[OPTIMIZE] the MCUs authorized evaluation status in lib<br>
[OPTIMIZE] update iseled in middleware<br><br>

|-------------------------------CVM014x-------------------------------|

[NEW] add nvm_demo and rtthread_nano in demo_apps<br>
[NEW] add Get the Mft module channel counter value function in mft_drv<br>
[NEW] add TrgMuxDrv_Configure in trgmux_drv<br>
[OPTIMIZE] add msgBufSize judge in FlexCanDrv_Configure from flexcan_drv<br>
[OPTIMIZE] add acquisition EDMA channel error status funciton in edma_drv and edma_reg<br>
[OPTIMIZE] update trgmux method of calling<br>
[OPTIMIZE] add LPIT awake in power_standby_mode form driver_examples<br>
[OPTIMIZE] add color control and temperature acquisition in CVAISELEDEVK144<br>
[OPTIMIZE] disable LPTMR before configure in lptmr_drv<br>
[OPTIMIZE] add POWERDRV_NO_WU in power_drv<br>
[OPTIMIZE] add synchronous state wait, add PwmLiteDrv_GetDefaultConfig and Set the pwm channels to target pad channel through SIM in pwmlite_drv<br>
[AMEND] add eternal cycle in ucos_ii_demo form demo_apps<br>
[AMEND] fix ChannelNumberType error in pwmlite_drv<br>
[AMEND] fix judgment term error in FlashDrv_EraseCseSector from flash_drv<br>
[AMEND] remove unuse configuration item and update WdgDrv_GetTestMode in wdg_drv<br>
[AMEND] remove unuse register field in adc_reg<br>
[AMEND] fix MpuReg_GetSlvPortEACD function type in mpu_reg<br><br>

|-------------------------------CVM011x--------------------------------|

[NEW] add Get the Mft module channel counter value function in mft_drv<br>
[NEW] add configure pin passive filter, slew rate, drive strength, output mode, high-speed mode, register lock or unlock function in pins_drv<br>
[NEW] add TrgMuxDrv_Configure in trgmux_drv<br>
[OPTIMIZE] add POWERDRV_NO_WU in power_drv<br>
[OPTIMIZE] remove unuse code in wdg_interrupt_delay form driver_examples<br>
[OPTIMIZE] remove freertos and ucos_ii_demo in demo_apps because resource limited in ARM M0+<br>
[OPTIMIZE] update trgmux method of calling <br>
[OPTIMIZE] fix flash clock div can't set 16 bug in clock_drv <br>
[OPTIMIZE] update flash Configuration in startup_M011x.s<br>
[OPTIMIZE] add delay before check PLL_lock flag in system_M011x.c<br>
[OPTIMIZE] add acquisition EDMA channel error status funciton in edma_drv and edma_reg<br>
[OPTIMIZE] add TX_PENDING_ABORT_FAILED and add rxFifoGlobalMask default configuration in flexcan_drv<br>
[OPTIMIZE] disable LPTMR before configure in lptmr_drv<br>
[OPTIMIZE] add synchronous state wait in pwmlite_drv<br>
[OPTIMIZE] add color control and temperature acquisition in CVAISELEDEVK118<br>
[AMEND] fix boundary threshold in mpu_drv<br>
[AMEND] remove unuse configuration item and update WdgDrv_GetTestMode in wdg_drv<br>
[AMEND] remove unuse trigger source in trgmux_drv<br>
[AMEND] remove ResetDrv_IsResetInterrupt in reset_drv<br>
[AMEND] remove unuse register field in adc_reg, i2c_reg<br>
[AMEND] add exception handling situation in FlexCanReg_GetRegionDataSizeSel from flexcan_reg<br><br>

#### VERSION
CVA_MCU_SDK_M01xx_1.2.1_KEIL
#### RELEASE DATE
20230331<br>
#### CHANGES
|-------------------------------GENERAL------------------------------|

[NEW] add ucos_ii support M011x in rtos<br>
[NEW] add support cortex_m4 and update some interfaces in middleware_iseled<br>
[OPTIMIZE] cancel the task queue for fee in middleware_nvm<br>
[AMEND] modify the problem with incorrect understanding of S3Service and optimize the service(2F,27,31,34,36) processing code in middleware_uds<br>
[AMEND] modify a data size bug in middleware_isotp<br><br>

|-------------------------------CVM014x-------------------------------|

[NEW] add flexcan_edge_wakeup<br>
[OPTIMIZE] add CAN instance number in mcu<br>
[OPTIMIZE] modify the spi bit transfer and received with aligned word in spi_drv<br>
[OPTIMIZE] add complementary mode to CPWM counting mode for mft_pwm_ch<br>
[OPTIMIZE] add judgement after set system clock in clock_drv<br>
[OPTIMIZE] add CAN error, busoff interrupt handling in flexcan_comm_interrupt<br>
[OPTIMIZE] cancel the task queue for fee and enhanced security check for reading and writing flash in fee_demo<br>
[OPTIMIZE] update frequency step value in CVMOTOREVK144_sensorless & CVMOTOREVK144_sensored<br>
[OPTIMIZE] add flash ecc check and programs a section interface in flash_drv<br>
[OPTIMIZE] add message buffer interrupt disable interface, fix the error report enum naming issue and bus off state value resolve issue in flexcan_drv and flexcan_reg<br>
[OPTIMIZE] use max SOSC frequency range when SOSC as the clock source of the PLL and configure PLL intrinsic parameter in SystemInit()<br>
[AMEND] fix shadow registerin Read-write problem in fccu_drv<br>
[AMEND] remove reserve field in sim_reg, adc_reg, i2c_reg<br>
[AMEND] fix tSpkLen gain value in i2c_drv<br><br>

|-------------------------------M011x--------------------------------|

[NEW] add ucos_ii_demo in M0118<br>
[NEW] add flexcan_edge_wakeup<br>
[OPTIMIZE] add judgement after set system clock in clock_drv<br>
[OPTIMIZE] modify Pmc public key to key in pmc_reg<br>
[OPTIMIZE] add flash ecc check and programs a section interface in flash_drv<br>
[OPTIMIZE] modify the spi bit transfer and received with aligned word in spi_drv<br>
[OPTIMIZE] add message buffer interrupt disable interface, fix the error report enum naming issue and bus off state value resolve issue in flexcan_drv and flexcan_reg<br>
[OPTIMIZE] use max SOSC frequency range when SOSC as the clock source of the PLL in SystemInit()<br>
[OPTIMIZE] remove auto-gc setting in flash_erase_program_eeupdate<br>
[OPTIMIZE] add CAN error, busoff interrupt handling in flexcan_comm_interrupt<br>
[OPTIMIZE] optimize code in CVAISELEDEVK118<br>
[OPTIMIZE] update frequency step value in CVMOTOREVK118_sensorless<br>
[OPTIMIZE] update code format base on CVA code standard, including, but not limited to removing unuse code, code alignment, naming convention, providing the explicit cast, annotation style<br>
[AMEND] remove reserve field in sim_reg and adc_reg<br>
[AMEND] fix tSpkLen gain value in i2c_drv<br><br>

#### VERSION
CVA_MCU_SDK_M01xx_1.2.0_KEIL
#### RELEASE DATE
20230228<br>
#### CHANGES
|-------------------------------GENERAL------------------------------|

[NEW] add middleware(dbc, iseled, isotp, uds, nvm)<br>
[NEW] add rtos(freertos, ucos_ii)<br>
[NEW] add Doxyfile_M011x<br>
[NEW] add cortex_m0plus in lib<br>

|-------------------------------CVM014x-------------------------------|

[NEW] add demo_apps(can_dbc, freertos, ucos_ii_demo, uds_service, fee_demo)<br>
[OPTIMIZE] update driver_examples code because API variation<br>
[OPTIMIZE] update code format base on CVA code standard, including, but not limited to removing unuse code, providing the explicit cast, code alignment<br>
[OPTIMIZE] add prng init in mcu.c<br>
[OPTIMIZE] update reg,including, but not limited to read back interrupt flag bit, fix API name, fix annotation, add const for some formal parameter<br>
[OPTIMIZE] add mask operation in flexcan_reg.h<br>
[OPTIMIZE] update prng_reg API<br>
[OPTIMIZE] add UartReg_GetAutoBaudrateMode() in uart_reg.h<br>
[OPTIMIZE] update CVMOTOREVK144A_sensorless, CVMOTOREVK144A_sensored<br>
[AMEND] configure CLOCKDRV_PLL in cmu_pll_monitor of driver_examples<br>
[AMEND] PDB_SC_LDOK write 0 when software trigger PDB<br><br>

|-------------------------------M011x--------------------------------|

[NEW] add demo_apps of M0118(can_dbc, freertos, hello_world, uds_service)<br>
[NEW] add driver_examples of M0118<br>
[NEW] add soltions(CVM0118EVK_ISELED, CVMOTOREVK118_sensorless, CVMOTOREVK118_sensored)<br><br>

#### VERSION
CVA_MCU_SDK_M01xx_1.1.0_KEIL
#### RELEASE DATE
20221130<br>
#### CHANGES

|-------------------------------CVM014x-------------------------------|

[NEW] add M0144A doxyfile<br>
[NEW] add lib of cortex_m4_fpu and shared<br>
[NEW] add CVMOTOREVK144_sensored and CVMOTOREVK144_sensorless<br>
[NEW] add FccuDrv_InitialToNormal function<br>
[OPTIMIZE] update code format base on CVA code standard, including, but not limited to removing unuse code, providing the explicit cast, code alignment<br>
[OPTIMIZE] change name of flexcanDrv0 module to flexCanDrv0<br>
[OPTIMIZE] update display mode for this example in power_standby_mode<br>
[OPTIMIZE] all drivers add doxyfile code<br>
[OPTIMIZE] enable PFLASH prefetch, update parameters of PLL(when PLL input clock source is SOSC), APB clock source divider by 2 in startup<br>
[OPTIMIZE] disable i2c module before configure it<br>
[OPTIMIZE] remove waitting in PwmLiteDrv_UpdatePwmThresholdAtSync<br>
[AMEND] remove ADC self test & calibration<br>
[AMEND] reopen the masked code for driver example in spi_master_sync_transfer<br>
[AMEND] fix a bug of clear status operation in i2c_reg<br>
[AMEND] fix bug of SetFrameDoneIsr & SetPcsPolarity in spi_reg<br>
[AMEND] fix bug of TrgMuxDrv_TrigSourceType<br>
[AMEND] fix bug of RX & TX function in spi_drv<br><br>

|-------------------------------M011x-------------------------------|

[NONE]
<br>

#### VERSION<br>
CVA_MCU_SDK_M01xx_1.0.1_KEIL
#### RELEASE DATE<br>
20221021
#### CHANGES<br>
*[AMEND] Fixed some known issues<br><br>

#### VERSION<br>
CVA_MCU_SDK_M01xx_1.0.0_KEIL
#### RELEASE DATE<br>
20221014
#### CHANGES<br>
*[NEW] enrich the driver_examples<br><br>

#### VERSION<br>
CVA_MCU_SDK_M01xx_0.5.0_KEIL
#### RELEASE DATE<br>
20220921
#### CHANGES<br>
*[NEW] first versions<br><br>

## 2.  DEFINITIONS<br>
### 2.1 "SDK" means, Software Development Kit.<br>
### 2.2 "VERSION" means, version of Software Development Kit.<br>
#### For example, CVA_MCU_SDK_M01xx_0.5.0_KEIL<br>
#### "CVA" means, company code.<br>
#### "MCU" means, hardware product code.<br>
#### "SDK" means, software product code.<br>
#### "M01xx" means, product model.<br>
#### "0.5.0" means, version.<br>
#### "KEIL" means, support IDE code(If empty means support CDS).<br>
### 2.3 "RELEASE DATE" means, release SDK date.<br>
### 2.4 "CHANGES" means, this version update information.<br>
### 2.5 "[NEW]" means, new features of this version<br>
### 2.6 "[OPTIMIZE]" means, optimization of existing functions<br>
### 2.7 "[AMEND]" means, fix a bug of existing functions<br>
