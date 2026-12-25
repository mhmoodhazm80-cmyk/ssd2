param([int]$DiskNum, [int]$MB=64)
if ($DiskNum -le 0) { throw "Protected disk 0" }
$fs = New-Object System.IO.FileStream("\\.\PhysicalDrive$DiskNum", 'Open', 'ReadWrite', 'ReadWrite')
$buf = New-Object byte[] (1MB)
try {
  $fs.Position = 0
  for ($i=0; $i -lt $MB; $i++) { $fs.Write($buf, 0, $buf.Length) }
  $fs.Flush()
} finally { $fs.Close() }
