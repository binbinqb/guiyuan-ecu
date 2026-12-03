@echo off
set curdir=%~dp0
cd /d %curdir% 
convert_hex /S ..\Debug_FLASH\cva_bootloader_m0118.hex /CR:0x00000000,0x10000 /XI:32 -o cva_m0118_FlashDrv_keil.hex
convert_hex /S cva_m0118_FlashDrv_keil.hex /FA /FR:0x20005BF0-0x200063EB /FP:FF /CS9:@0x200063EC /XI:32 -o cva_m0118_FlashDrv_keil.hex
convert_hex /S cva_m0118_FlashDrv_keil.hex /XS:32 -o cva_m0118_FlashDrv_keil.srec