@echo off
set curdir=%~dp0
cd /d %curdir% 
convert_hex ..\Objects\cva_bootloader_m0146.hex /CR:0x00000000,0x10000 /XI:32 -o cva_m0146_FlashDrv_keil.hex
convert_hex cva_m0146_FlashDrv_keil.hex /FA /FR:0x1FFFF000-0x1FFFFFFB /FP:FF /CSR9:@0x1FFFFFFC /XI:32 -o cva_m0146_FlashDrv_keil.hex
convert_hex cva_m0146_FlashDrv_keil.hex /XS:32 -o cva_m0146_FlashDrv_keil.srec