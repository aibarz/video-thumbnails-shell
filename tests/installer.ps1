$ErrorActionPreference='Stop'
$script=Join-Path $PSScriptRoot '..\scripts\install.ps1'
$tokens=$null; $errors=$null
$ast=[Management.Automation.Language.Parser]::ParseFile($script,[ref]$tokens,[ref]$errors)
if ($errors.Count) { throw ($errors | Out-String) }
$fn=$ast.Find({param($n) $n -is [Management.Automation.Language.FunctionDefinitionAst] -and $n.Name -eq 'Test-XmVlc'},$true)
if (-not $fn) { throw 'Discovery function missing' }
Invoke-Expression $fn.Extent.Text
if (Test-XmVlc 'Q:\missing-xmthumb') { throw 'Missing drive accepted' }
$dir=Join-Path $env:TEMP ('xmthumb-test-'+[guid]::NewGuid())
try {
    New-Item -ItemType Directory -Force (Join-Path $dir 'plugins\demux') | Out-Null
    [IO.File]::WriteAllText((Join-Path $dir 'libvlc.dll'),'')
    if (Test-XmVlc $dir) { throw 'Missing plugin accepted' }
    [IO.File]::WriteAllText((Join-Path $dir 'plugins\demux\libxmeye_plugin.dll'),'')
    if (-not (Test-XmVlc $dir)) { throw 'Valid layout rejected' }
} finally {
    if (Test-Path $dir) { Remove-Item $dir -Recurse -Force }
}
Write-Output 'Installer discovery tests passed'
