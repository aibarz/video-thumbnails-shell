$ErrorActionPreference='Stop'
$dir=Join-Path $env:TEMP ('xmheader-test-'+[guid]::NewGuid())
New-Item -ItemType Directory $dir | Out-Null
try {
    $inputFile=Join-Path $dir 'fixture.h264'
    $outputFile=Join-Path $dir 'report.txt'
    [byte[]]$data=0,0,1,0xFC,0,0,0,0,0,0,0,0,10,0,0,0,0,0,1,0x40,1,0,0,1,0x42,1
    [IO.File]::WriteAllBytes($inputFile,$data)
    $p=Start-Process '.\inspector\header-inspector.exe' -ArgumentList @('--report',('"{0}"' -f $inputFile),('"{0}"' -f $outputFile)) -Wait -PassThru
    if ($p.ExitCode -ne 0) { throw "Inspector failed: $($p.ExitCode)" }
    $report=Get-Content $outputFile -Raw
    if ($report -notmatch 'tipo FC' -or $report -notmatch 'HEVC/H.265' -or $report.Contains($dir)) {
        throw 'Unexpected report'
    }
    $p=Start-Process '.\inspector\header-inspector.exe' -ArgumentList @('--report',('"{0}"' -f $inputFile),('"{0}"' -f $outputFile)) -Wait -PassThru
    if ($p.ExitCode -ne 3) { throw 'Existing output should not be overwritten' }
} finally { Remove-Item $dir -Recurse -Force }
Write-Output 'Header inspector tests passed'
