@echo off
set curdir=%~dp0
cd /d %curdir% 
convert_hex /S ..\Debug_FLASH\cva_asw_m0118.hex /FA /FR:0x10000-0x37FFB /FP:FF /CS9:@0x37FFC /XI:32 -o cva_asw_m0118_keil.hex
convert_hex /S ..\Debug_FLASH\cva_asw_m0118.hex /FA /FR:0x10000-0x37FFB /FP:FF /CS9:@0x37FFC /XS:32 -o cva_asw_m0118_keil.s19