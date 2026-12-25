Update-HostStorageCache
"rescan" | diskpart
Get-Disk | Where-Object { $_.IsOffline -eq $true -and $_.Number -gt 0 } | Set-Disk -IsOffline $false
