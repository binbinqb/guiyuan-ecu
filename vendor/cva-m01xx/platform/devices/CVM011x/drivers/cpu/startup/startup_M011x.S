; 
;  Copyright (c) 2022, Shenzhen CVA Innovation CO.,LTD
;  All rights reserved.
; 
;  Shenzhen CVA Innovation CO.,LTD (CVA chip) is supplying this file for use
;  exclusively with CVA's microcontroller products. This file can be freely
;  distributed within development tools that are supporting such microcontroller
;  products.
;  
;  THIS SOFTWARE IS PROVIDED "AS IS".  NO WARRANTIES, WHETHER EXPRESS, IMPLIED
;  OR STATUTORY, INCLUDING, BUT NOT LIMITED TO, IMPLIED WARRANTIES OF
;  MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE APPLY TO THIS SOFTWARE.
;  CVA SHALL NOT, IN ANY CIRCUMSTANCES, BE LIABLE FOR SPECIAL, INCIDENTAL,
;  OR CONSEQUENTIAL DAMAGES, FOR ANY REASON WHATSOEVER.


;***************************************************************************
; Version: ARMC Compiler Collection
;***************************************************************************


                PRESERVE8
                THUMB

; Vector Table Mapped to Address 0 at Reset

                AREA    |.text|, CODE, READONLY
                EXPORT  __Vectors
                EXPORT  __RAM_VECTOR_TABLE_SIZE
                EXPORT  __VECTOR_RAM
                EXPORT  __VECTOR_ROM
                EXPORT  __BSS_START
                EXPORT  __BSS_END
                EXPORT  __CODE_ROM
                EXPORT  __CODE_END
                EXPORT  __CODE_RAM
                EXPORT  __DATA_ROM
                EXPORT  __DATA_END
                EXPORT  __DATA_RAM
                EXPORT  __VECTOR_ROM_START
                EXPORT  __VECTOR_ROM_END
                EXPORT  __DATA_RAM_START
                EXPORT  __DATA_RAM_END
                EXPORT  __CUSTOM_SECTION_START
                EXPORT  __CUSTOM_SECTION_END
                EXPORT  __CODE_RAM_START
                EXPORT  __CODE_RAM_END
                EXPORT  __RAM_START
                EXPORT  __RAM_END

                IMPORT  init_data_bss
                IMPORT  __main
                IMPORT  main
                IMPORT  |Image$$VECTOR_ROM$$Base|
                IMPORT  |Image$$VECTOR_ROM$$Limit|
                IMPORT  |Image$$VECTOR_ROM$$Length|
                IMPORT  |Image$$VECTOR_RAM$$Base|
                IMPORT  |Image$$ER_m_text$$Limit|
                IMPORT  |Image$$RW_m_data$$Base|
                IMPORT  |Image$$RW_m_data$$Limit|
                IMPORT  |Image$$RW_m_data$$Length|
                IMPORT  |Image$$RW_m_code$$Base|
                IMPORT  |Image$$RW_m_code$$Limit|
                IMPORT  |Image$$RW_m_code$$Length|
                IMPORT  |Image$$RW_m_custom_section$$Base|
                IMPORT  |Image$$RW_m_custom_section$$Limit|
                IMPORT  |Image$$RW_m_data_2$$ZI$$Base|
                IMPORT  |Image$$RW_m_data_2$$ZI$$Limit|
                IMPORT  |Image$$ARM_LIB_STACK$$ZI$$Limit|

__RAM_VECTOR_TABLE_SIZE DCD  |Image$$VECTOR_ROM$$Length|
__VECTOR_RAM            DCD  |Image$$VECTOR_RAM$$Base|
__VECTOR_ROM            DCD  |Image$$VECTOR_ROM$$Base|
__VECTOR_ROM_START      DCD  |Image$$VECTOR_ROM$$Base|
__VECTOR_ROM_END        DCD  |Image$$VECTOR_ROM$$Limit|
__CODE_RAM              DCD  |Image$$RW_m_code$$Base|
__CODE_RAM_START        DCD  |Image$$RW_m_code$$Base|
__CODE_RAM_END          DCD  |Image$$RW_m_code$$Limit|
__CODE_ROM              DCD  |Image$$RW_m_data$$Length|+|Image$$ER_m_text$$Limit|
__CODE_END              DCD  |Image$$RW_m_data$$Length|+|Image$$ER_m_text$$Limit|+|Image$$RW_m_code$$Length|
__DATA_RAM              DCD  |Image$$RW_m_data$$Base|
__DATA_RAM_START        DCD  |Image$$RW_m_data$$Base|
__DATA_RAM_END          DCD  |Image$$RW_m_data$$Limit|
__DATA_ROM              DCD  |Image$$ER_m_text$$Limit|
__DATA_END              DCD  |Image$$RW_m_data$$Length|+|Image$$ER_m_text$$Limit|
__CUSTOM_SECTION_START  DCD  |Image$$RW_m_custom_section$$Base|
__CUSTOM_SECTION_END    DCD  |Image$$RW_m_custom_section$$Limit|
__BSS_START             DCD  |Image$$RW_m_data_2$$ZI$$Base|
__BSS_END               DCD  |Image$$RW_m_data_2$$ZI$$Limit|
#ifndef __flash_vector_table__
__RAM_START             DCD   |Image$$VECTOR_RAM$$Base|
#else
__RAM_START             DCD   |Image$$RW_m_data$$Base|
#endif
__RAM_END               DCD   |Image$$ARM_LIB_STACK$$ZI$$Limit|

                AREA  RESET, DATA, READONLY
__Vectors       DCD   |Image$$ARM_LIB_STACK$$ZI$$Limit|     ; -16, Top of Stack
                DCD   Reset_Handler                         ; -15, Reset Handler
                DCD   NMI_Handler                           ; -14, Non Maskable Interrupt
                DCD   HardFault_Handler                     ; -13, Cortex-M0 SV Hard Fault Interrupt
                DCD   Default_Handler                       ; -12, Reserved
                DCD   Default_Handler                       ; -11, Reserved
                DCD   Default_Handler                       ; -10, Reserved
                DCD   Default_Handler                       ; -9, Reserved
                DCD   Default_Handler                       ; -8, Reserved
                DCD   Default_Handler                       ; -7, Reserved
                DCD   Default_Handler                       ; -6, Reserved
                DCD   SVC_Handler                           ; -5, SV Call Interrupt
                DCD   Default_Handler                       ; -4, Reserved
                DCD   Default_Handler                       ; -3, Reserved
                DCD   PendSV_Handler                        ; -2, PendSV Interrupt
                DCD   SysTick_Handler                       ; -1, System Tick Interrupt

                                                            ; External Interrupts
                DCD   DMA01_Handler                         ; 0  (040H) DMA channel 0,1 transfer complete
                DCD   DMA23_Handler                         ; 1  (044H) DMA channel 2,3 transfer complete
                DCD   DMA_Error_Handler                     ; 2  (048H) DMA error interrupt channels 0-3
                DCD   FHU_Handler                           ; 3  (04CH) FHU Interrupt, ERM single bit error correction
                DCD   RTC_Alarm_Handler                     ; 4  (050H) RTC alarm interrupt
                DCD   RTC_Seconds_Handler                   ; 5  (054H) RTC seconds interrupt
                DCD   LPTMR_Handler                         ; 6  (058H) LPTIMER interrupt request
                DCD   PORT_Handler                          ; 7  (05CH) Port ABCDE pin detect interrupt 
                DCD   CAN_ORed_Handler                      ; 8  (060H) CAN OR'ed [BusOff\BusOffDone\TransWarning\ReceiveWarning\..... ] 
                DCD   CAN_ORed_0_31_MB_Handler              ; 9  (064H) CAN OR'ed Message buffer (0-31) 
                DCD   CAN_ORed_32_63_MB_Handler             ; 10 (068H) CAN OR'ed Message buffer (32-63) 
                DCD   MFT0_Ch0_Ch7_Handler                  ; 11 (06CH) MFT0 Channel 0 to 7 interrupt 
                DCD   MFT0_Fault_Handler                    ; 12 (070H) MFT0 Fault interrupt 
                DCD   MFT0_Ovf_Reload_Handler               ; 13 (074H) MFT0 Counter overflow and Reload interrupt 
                DCD   MFT1_Ch0_Ch7_Handler                  ; 14 (078H) MFT1 Channel 0 to 7 interrupt 
                DCD   MFT1_Fault_Handler                    ; 15 (07CH) MFT1 Fault interrupt 
                DCD   MFT1_Ovf_Reload_Handler               ; 16 (080H) MFT1 Counter overflow and Reload interrupt 
                DCD   FTFC_Handler                          ; 17 (084H) FTFC Command done,read collision,err response interrupt 
                DCD   PDB_Handler                           ; 18 (088H) PDB interrupt 
                DCD   LPIT_Handler                          ; 19 (08CH) LPIT interrupt 
                DCD   CMU_Handler                           ; 20 (090H) CMU PLL,SOSC interrupt 
                DCD   WDOG_Handler                          ; 21 (094H) Interrupt request out before wdg reset out 
                DCD   RCM_Handler                           ; 22 (098H) RCM Asynchronous Interrupt, Reset interrutpt 
                DCD   I2C_Handler                           ; 23 (09CH) I2C Interrupt 
                DCD   SPI0_Handler                          ; 24 (0A0H) SPI0 Interrupt 
                DCD   SPI1_Handler                          ; 25 (0A4H) SPI1 Interrupt 
                DCD   ADC_Handler                           ; 26 (0A8H) ADC interrupt request. 
                DCD   CMP_Handler                           ; 27 (0ACH) CMP interrupt request 
                DCD   I2S_SLV_MST_Handler                   ; 28 (0B0H) I2S Slave and Master interrupt 
                DCD   UART0_RxTx_Handler                    ; 29 (0B4H) UART0 Transmit / Receive Interrupt 
                DCD   UART1_RxTx_Handler                    ; 30 (0B8H) UART1 Transmit / Receive  Interrupt 
                DCD   UART2_RxTx_Handler                    ; 31 (0BCH) UART2 Transmit / Receive  Interrupt 
__Vectors_End
__Vectors_Size  EQU     __Vectors_End - __Vectors


; Flash Configuration
#ifndef RAM_TARGET
                AREA    FlashConfig, DATA, READONLY
__FlashConfig
                DCB     0x27, 0xC0, 0x8F, 0xD2
                DCB     0xA0, 0xD3, 0x4D, 0xDC
                DCB     0x00, 0x00, 0x00, 0x00
                DCB     0x00, 0x00, 0xFF, 0xFF
                DCB     0xBF, 0xFF, 0xFF, 0xFF
                DCB     0xFF, 0xFF, 0xFF, 0xFF
                DCB     0xFE, 0xFF, 0xFF, 0xFF
                DCB     0xFF, 0xFF, 0xFF, 0xFF
#endif

                AREA    |.text|, CODE, READONLY

Reset_Handler   PROC
                ALIGN   4
                EXPORT  Reset_Handler                      [WEAK]
                IMPORT  SystemInit

#ifndef RAM_TARGET
                REQUIRE FlashConfig
#endif


                CPSID   I               ; Mask interrupts

#ifdef START_FROM_FLASH
                ; Init ECC RAM
                LDR     R1, =__RAM_START
                LDR     R1, [R1]
                LDR     R2, =__RAM_END
                LDR     R2, [R2]
                SUBS    R2, R1
                SUBS    R2, #1
                BLE LC5

                MOVS    R0, #0
                MOVS    R3, #4
LC4
                STR     R0, [R1]
                ADD     R1, R1, R3
                SUBS    R2, #4
                BGE LC4
LC5
                NOP
#endif

                LDR     R0, =0xE000ED08
                LDR     R1, =__Vectors
                STR     R1, [R0]
                LDR     R2, [R1]
                MSR     MSP, R2
#ifndef __NO_SYSTEM_INIT
                LDR     R0, =SystemInit
                BLX     R0
#endif
                LDR     R0, =init_data_bss
                BLX     R0
                CPSIE   i               ; Unmask interrupts
                LDR     R0, =__main
                BLX     R0
                ENDP

; Dummy Exception Handlers (infinite loops which can be modified)
NMI_Handler\
                PROC
                EXPORT  NMI_Handler                        [WEAK]
                B       .
                ENDP
HardFault_Handler\
                PROC
                EXPORT  HardFault_Handler                  [WEAK]
                B       .
                ENDP
SVC_Handler\
                PROC
                EXPORT  SVC_Handler                        [WEAK]
                B       .
                ENDP
PendSV_Handler\
                PROC
                EXPORT  PendSV_Handler                     [WEAK]
                B       .
                ENDP
SysTick_Handler\
                PROC
                EXPORT  SysTick_Handler                    [WEAK]
                B       .
                ENDP

; Macro to define default exception/interrupt handlers.
; Default handler are weak symbols with an endless loop.
; They can be overwritten by real handlers.
                MACRO
                Set_Default_Handler  $Handler_Name
$Handler_Name   PROC
                EXPORT  $Handler_Name                      [WEAK]
                B        .
                ENDP
                MEND

; Exception Handlers
                Set_Default_Handler     Default_Handler
                Set_Default_Handler     DMA01_Handler
                Set_Default_Handler     DMA23_Handler
                Set_Default_Handler     DMA_Error_Handler
                Set_Default_Handler     FHU_Handler
                Set_Default_Handler     RTC_Alarm_Handler
                Set_Default_Handler     RTC_Seconds_Handler
                Set_Default_Handler     LPTMR_Handler
                Set_Default_Handler     PORT_Handler
                Set_Default_Handler     CAN_ORed_Handler
                Set_Default_Handler     CAN_ORed_0_31_MB_Handler
                Set_Default_Handler     CAN_ORed_32_63_MB_Handler
                Set_Default_Handler     MFT0_Ch0_Ch7_Handler
                Set_Default_Handler     MFT0_Fault_Handler
                Set_Default_Handler     MFT0_Ovf_Reload_Handler
                Set_Default_Handler     MFT1_Ch0_Ch7_Handler
                Set_Default_Handler     MFT1_Fault_Handler
                Set_Default_Handler     MFT1_Ovf_Reload_Handler
                Set_Default_Handler     FTFC_Handler
                Set_Default_Handler     PDB_Handler
                Set_Default_Handler     LPIT_Handler
                Set_Default_Handler     CMU_Handler
                Set_Default_Handler     WDOG_Handler
                Set_Default_Handler     RCM_Handler
                Set_Default_Handler     I2C_Handler
                Set_Default_Handler     SPI0_Handler
                Set_Default_Handler     SPI1_Handler
                Set_Default_Handler     ADC_Handler
                Set_Default_Handler     CMP_Handler
                Set_Default_Handler     I2S_SLV_MST_Handler
                Set_Default_Handler     UART0_RxTx_Handler
                Set_Default_Handler     UART1_RxTx_Handler
                Set_Default_Handler     UART2_RxTx_Handler

                ALIGN
                END