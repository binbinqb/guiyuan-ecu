@echo off
set curdir=%~dp0
cd /d %curdir% 
convert_hex /S ..\Debug_FLASH\cva_bootloader_m012x.hex /CR:0x00000000,0x10000 /XI:32 -o cva_m012x_FlashDrv_keil.hex
convert_hex /S cva_m012x_FlashDrv_keil.hex /FA /FR:0x200033F0-0x20003FEB /FP:FF /CSR9:@0x20003FEC /XI:32 -o cva_m012x_FlashDrv_keil.hex
convert_hex /S cva_m012x_FlashDrv_keil.hex /XS:32 -o cva_m012x_FlashDrv_keil.srec
convert_hex /S ..\Debug_FLASH\cva_bootloader_m012x.srec /CR:0x1FFF0000,0x20000000 /XS:32 -o cva_bootloader_m012x.srec
convert_hex /S cva_bootloader_m012x.srec  /XI:32 -o cva_bootloader_m012x.hex