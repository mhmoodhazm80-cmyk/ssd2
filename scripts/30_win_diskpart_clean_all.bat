@echo off
set DISK=%1
(
  echo select disk %DISK%
  echo attributes disk clear readonly
  echo clean all
  echo exit
) | diskpart
