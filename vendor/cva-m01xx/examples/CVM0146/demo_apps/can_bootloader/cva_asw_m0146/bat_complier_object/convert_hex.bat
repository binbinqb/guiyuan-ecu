@echo off
set curdir=%~dp0
cd /d %curdir% 
convert_hex /S ..\Debug_FLASH\cva_asw_m014x.hex /FA /FR:0x10000-0xFFFFB /FP:FF /CS9:@0xFFFFC /XI:32 -o cva_asw_m014x_keil.hex
convert_hex /S ..\Debug_FLASH\cva_asw_m014x.hex /FA /FR:0x10000-0xFFFFB /FP:FF /CS9:@0xFFFFC /XS:32 -o cva_asw_m014x_keil.s19