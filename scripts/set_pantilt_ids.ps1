# Give the camera pan-tilt its own Feetech IDs so the SO-101 can share the bus.
# Run this with only the pan-tilt plugged in. The arm uses IDs 1-6.
#
#   powershell -File scripts/set_pantilt_ids.ps1
#   powershell -File scripts/set_pantilt_ids.ps1 -Port COM3
#
# Mapping, same as docs/serial-commands.md:
#   old 1 -> 7  camera tilt
#   old 2 -> 8  camera pan

param(
  [string]$Port = "COM3",
  [int]$Baud = 115200
)

$ErrorActionPreference = "Stop"

function Open-RoverPort {
  param([string]$Name, [int]$Speed)
  $serial = New-Object System.IO.Ports.SerialPort $Name, $Speed
  $serial.DtrEnable = $false
  $serial.RtsEnable = $true
  $serial.NewLine = "`n"
  $serial.ReadTimeout = 200
  $serial.Open()
  Start-Sleep -Milliseconds 80
  $serial.RtsEnable = $false
  return $serial
}

function Read-PortText {
  param($Serial, [int]$Milliseconds)
  $buf = New-Object System.Text.StringBuilder
  $sw = [Diagnostics.Stopwatch]::StartNew()
  while ($sw.ElapsedMilliseconds -lt $Milliseconds) {
    try {
      $chunk = $Serial.ReadExisting()
      if ($chunk) { [void]$buf.Append($chunk) }
    } catch {}
    Start-Sleep -Milliseconds 40
  }
  return ($buf.ToString() -replace '[^\x09\x0A\x0D\x20-\x7E]', '')
}

function Wait-Boot {
  param($Serial)
  $text = ""
  $sw = [Diagnostics.Stopwatch]::StartNew()
  while ($sw.ElapsedMilliseconds -lt 20000) {
    $text += Read-PortText $Serial 400
    if ($text -match 'UGV started') { return }
  }
  Write-Host "Boot message not seen. Sending the scan anyway."
}

function Get-ServoIds {
  param($Serial)
  Read-PortText $Serial 100 | Out-Null
  $Serial.WriteLine('{"T":131,"cmd":0}')
  Start-Sleep -Milliseconds 200
  $Serial.WriteLine('{"T":504}')
  $text = Read-PortText $Serial 2000
  $matches = [regex]::Matches($text, '\{"T":504,[^}]*\}')
  if ($matches.Count -eq 0) {
    throw "No T:504 reply. Is the ESP32 on $Port at $Baud baud?"
  }
  $reply = $matches[$matches.Count - 1].Value
  Write-Host $reply
  $doc = $reply | ConvertFrom-Json
  $ids = @()
  if ($doc.id) { $ids = @($doc.id) }
  return $ids
}

function Set-ServoId {
  param($Serial, [int]$OldId, [int]$NewId)
  Write-Host "Changing ID $OldId to $NewId"
  Read-PortText $Serial 50 | Out-Null
  $Serial.WriteLine("{`"T`":501,`"raw`":$OldId,`"new`":$NewId}")
  $text = Read-PortText $Serial 1500
  if ($text -notmatch "change: $OldId succeed") {
    $line = ($text -split "`n" | Where-Object { $_ -match 'change:' } | Select-Object -Last 1)
    if (-not $line) { $line = "no reply" }
    throw "ID change $OldId -> $NewId failed ($line)"
  }
  Write-Host "change: $OldId succeed"
}

$serial = Open-RoverPort $Port $Baud
try {
  Wait-Boot $serial
  $ids = @(Get-ServoIds $serial | Sort-Object)
  $idList = ($ids -join ",")
  Write-Host "Found IDs: $idList"

  $allowed = @(1, 2, 7, 8)
  foreach ($id in $ids) {
    if ($allowed -notcontains [int]$id) {
      throw "ID $id is not a pan-tilt servo. Unplug the arm and run this again."
    }
  }
  if ($ids.Count -eq 0) {
    throw "No servo answered. Check pan-tilt power and the bus connector."
  }
  if ($ids.Count -gt 2) {
    throw "More than two pan-tilt IDs answered ($idList). Unplug everything except the camera servos."
  }
  if ($ids.Count -eq 1) {
    throw "Only ID $($ids[0]) answered. Two servos may still share one ID. Plug in one servo, set it, then the other."
  }

  $present = @{}
  foreach ($id in $ids) { $present[[int]$id] = $true }

  if ($present[7] -and $present[8] -and -not $present[1] -and -not $present[2]) {
    Write-Host "Pan-tilt IDs are already 7 (tilt) and 8 (pan). The arm can be connected."
    exit 0
  }
  if ($present[1] -and $present[7]) {
    throw "ID 1 and ID 7 are both present. Tilt's target ID is already taken."
  }
  if ($present[2] -and $present[8]) {
    throw "ID 2 and ID 8 are both present. Pan's target ID is already taken."
  }

  if ($present[1]) { Set-ServoId $serial 1 7 }
  if ($present[2]) { Set-ServoId $serial 2 8 }

  Write-Host "Scan after the change:"
  $after = @(Get-ServoIds $serial | Sort-Object)
  $afterList = ($after -join ",")
  if (($after -join ",") -ne "7,8") {
    throw "Expected IDs 7 and 8, got $afterList. Leave the arm unplugged and read the IDs before trying again."
  }
  Write-Host "Pan-tilt is tilt=7 and pan=8. The SO-101 (IDs 1-6) can be connected."
}
finally {
  if ($serial -and $serial.IsOpen) { $serial.Close() }
}
