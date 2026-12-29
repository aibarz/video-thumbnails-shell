[CmdletBinding()]
param()
$ErrorActionPreference='Stop'
$root=Join-Path $env:LOCALAPPDATA 'XmEyeThumbnails'
$cls='{710E302F-0DD1-4B5B-9620-9A914FE7824E}'
$handler='{E357FCCD-A995-4576-B01F-234630154E96}'
$assoc="HKCU:\Software\Classes\.h264\ShellEx\$handler"
$com="HKCU:\Software\Classes\CLSID\$cls"
$backup=Join-Path $root 'association.json'
if (-not (Test-Path $backup)) { throw 'No se encontró la copia de la asociación anterior.' }
$state=Get-Content $backup -Raw | ConvertFrom-Json
if ((Test-Path $assoc) -and (Get-Item $assoc).GetValue('') -eq $cls) {
    if ($state.had) { Set-Item $assoc -Value ([string]$state.value) }
    else { Remove-Item $assoc -Recurse -Force }
}
if (Test-Path $com) { Remove-Item $com -Recurse -Force }
Add-Type 'using System; using System.Runtime.InteropServices; public class ShellNotify { [DllImport("shell32.dll")] public static extern void SHChangeNotify(int e, uint f, IntPtr a, IntPtr b); }'
[ShellNotify]::SHChangeNotify(0x08000000,0,[IntPtr]::Zero,[IntPtr]::Zero)
Remove-Item $backup -Force
foreach ($name in @('thumb-worker.exe','vlc-path.txt','xmthumb.dll')) {
    $file=Join-Path $root $name
    if (Test-Path $file) {
        try { Remove-Item $file -Force } catch { Write-Warning "Archivo en uso: $file. Se puede borrar tras cerrar Explorer." }
    }
}
Write-Output 'Asociación anterior restaurada. Si quedan archivos en uso, reinicia Explorer o cierra sesión para borrarlos.'
