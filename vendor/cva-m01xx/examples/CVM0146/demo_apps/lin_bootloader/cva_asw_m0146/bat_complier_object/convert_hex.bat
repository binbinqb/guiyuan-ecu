@echo off
set curdir=%~dp0
cd /d %curdir% 
convert_hex ..\Objects\cva_asw_m0146.hex /FA /FR:0x10000-0xFFFFB /FP:FF /CSR9:@0xFFFFC /XI:32 -o cva_asw_m0146_keil.hex
convert_hex ..\Objects\cva_asw_m0146.hex /FA /FR:0x10000-0xFFFFB /FP:FF /CSR9:@0xFFFFC /XS:32 -o cva_asw_m0146_keil.s19