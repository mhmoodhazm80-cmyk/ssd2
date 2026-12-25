param([int]$DiskNum)
if ($DiskNum -le 0) { throw "Protected disk 0" }
Get-Partition -DiskNumber $DiskNum | Remove-Partition -Confirm:$false -ErrorAction SilentlyContinue
New-Partition -DiskNumber $DiskNum -UseMaximumSize -AssignDriveLetter | Format-Volume -FileSystem exFAT -NewFileSystemLabel "GENIUS_SSD" -Confirm:$false
