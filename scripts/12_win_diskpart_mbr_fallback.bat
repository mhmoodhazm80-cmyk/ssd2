@echo off
set DISK=%1
(
  echo select disk %DISK%
  echo attributes disk clear readonly
  echo clean
  echo convert mbr
  echo create partition primary align=1024
  echo format fs=exfat quick label="GENIUS_SSD"
  echo assign
  echo exit
) | diskpart
