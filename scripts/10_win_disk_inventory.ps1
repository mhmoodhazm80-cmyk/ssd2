Get-Disk | Format-Table Number,FriendlyName,SerialNumber,@{L='GB';E={[math]::Round($_.Size/1GB,2)}},PartitionStyle,IsReadOnly,IsOffline,OperationalStatus -AutoSize
Get-PhysicalDisk | Select-Object DeviceId,FriendlyName,BusType,MediaType,HealthStatus,OperationalStatus | Format-Table -AutoSize
