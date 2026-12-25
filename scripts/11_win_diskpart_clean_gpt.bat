@echo off
set DISK=%1
(
  echo select disk %DISK%
  echo attributes disk clear readonly
  echo online disk
  echo clean
  echo convert gpt
  echo create partition primary
  echo format fs=ntfs quick label="GENIUS_SSD"
  echo assign
  echo exit
) | diskpart
