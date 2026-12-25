param([int]$DiskNum)
if ($DiskNum -le 0) { throw "Protected disk 0" }
Set-Disk -Number $DiskNum -IsReadOnly $false -ErrorAction SilentlyContinue
Set-Disk -Number $DiskNum -IsOffline $false -ErrorAction SilentlyContinue
Clear-Disk -Number $DiskNum -RemoveData -RemoveOEM -Confirm:$false
Initialize-Disk -Number $DiskNum -PartitionStyle GPT
New-Partition -DiskNumber $DiskNum -UseMaximumSize -AssignDriveLetter | Format-Volume -FileSystem NTFS -NewFileSystemLabel "GENIUS_SSD" -Confirm:$false
