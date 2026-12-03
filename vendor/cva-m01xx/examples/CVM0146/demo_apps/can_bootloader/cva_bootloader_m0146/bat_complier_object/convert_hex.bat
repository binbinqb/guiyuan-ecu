@echo off
set curdir=%~dp0
cd /d %curdir% 
convert_hex /S ..\Debug_FLASH\cva_bootloader_m014x.hex /CR:0x00000000,0x10000 /XI:32 -o cva_m014x_FlashDrv_keil.hex
convert_hex /S cva_m014x_FlashDrv_keil.hex /FA /FR:0x1FFFF000-0x1FFFFFFB /FP:FF /CS9:@0x1FFFFFFC /XI:32 -o cva_m014x_FlashDrv_keil.hex
convert_hex /S cva_m014x_FlashDrv_keil.hex /XS:32 -o cva_m014x_FlashDrv_keil.srec
convert_hex /S ..\Debug_FLASH\cva_bootloader_m014x.srec /CR:0x1FFF0000,0x20000000 /XS:32 -o cva_bootloader_m014x.srec
convert_hex /S cva_bootloader_m014x.srec  /XI:32 -o cva_bootloader_m014x.hex