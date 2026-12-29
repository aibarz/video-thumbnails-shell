[CmdletBinding()]
param([string]$VlcDirectory)
$ErrorActionPreference='Stop'
if (-not [Environment]::Is64BitProcess) { throw 'Ejecuta PowerShell de 64 bits.' }
if (-not $VlcDirectory) {
    $candidates=@('D:\Program Files\VideoLAN.VLC','C:\Program Files\VideoLAN\VLC','C:\Program Files\VideoLAN.VLC')
    $running=Get-Process vlc -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($running -and $running.Path) { $candidates=@((Split-Path $running.Path))+ $candidates }
    $VlcDirectory=$candidates | Where-Object { (Test-Path (Join-Path $_ 'libvlc.dll')) -and (Test-Path (Join-Path $_ 'plugins\demux\libxmeye_plugin.dll')) } | Select-Object -First 1
}
if (-not $VlcDirectory -or -not (Test-Path (Join-Path $VlcDirectory 'libvlc.dll')) -or
    -not (Test-Path (Join-Path $VlcDirectory 'plugins\demux\libxmeye_plugin.dll'))) {
    throw 'Se necesita VLC 3 x64 con libxmeye_plugin.dll. Indica -VlcDirectory si está en otra ruta.'
}
$root=Join-Path $env:LOCALAPPDATA 'XmEyeThumbnails'
$cls='{710E302F-0DD1-4B5B-9620-9A914FE7824E}'
$handler='{E357FCCD-A995-4576-B01F-234630154E96}'
$assoc="HKCU:\Software\Classes\.h264\ShellEx\$handler"
$com="HKCU:\Software\Classes\CLSID\$cls"
$backup=Join-Path $root 'association.json'
if (Test-Path $backup) { throw 'Ya está instalado o existe una copia anterior. Ejecuta uninstall.ps1 primero.' }
foreach ($name in @('xmthumb.dll','thumb-worker.exe','uninstall.ps1')) {
    if (-not (Test-Path (Join-Path $PSScriptRoot $name))) { throw "Falta $name en el paquete." }
}
if (Test-Path $com) { throw 'El identificador COM ya existe. No se modificará.' }
$had=$false; $old=$null
if (Test-Path $assoc) {
    $key=Get-Item $assoc
    $had=$key.GetValueNames() -contains ''
    if ($had) { $old=$key.GetValue('') }
}
New-Item -ItemType Directory -Force $root | Out-Null
@{had=$had;value=$old} | ConvertTo-Json | Set-Content -Encoding UTF8 $backup
try {
    foreach ($name in @('xmthumb.dll','thumb-worker.exe','uninstall.ps1')) {
        Copy-Item (Join-Path $PSScriptRoot $name) (Join-Path $root $name) -Force
    }
    [IO.File]::WriteAllText((Join-Path $root 'vlc-path.txt'),$VlcDirectory.TrimEnd('\'),(New-Object Text.UTF8Encoding($false)))
    New-Item "$com\InprocServer32" -Force | Out-Null
    Set-Item "$com\InprocServer32" -Value (Join-Path $root 'xmthumb.dll')
    New-ItemProperty "$com\InprocServer32" -Name ThreadingModel -Value Apartment -PropertyType String -Force | Out-Null
    New-Item $assoc -Force | Out-Null
    Set-Item $assoc -Value $cls
} catch {
    if (Test-Path $com) { Remove-Item $com -Recurse -Force }
    if (Test-Path $assoc) {
        if ($had) { Set-Item $assoc -Value ([string]$old) }
        else { Remove-Item $assoc -Recurse -Force }
    }
    Remove-Item $backup -Force -ErrorAction SilentlyContinue
    throw
}
Add-Type 'using System; using System.Runtime.InteropServices; public class ShellNotify { [DllImport("shell32.dll")] public static extern void SHChangeNotify(int e, uint f, IntPtr a, IntPtr b); }'
[ShellNotify]::SHChangeNotify(0x08000000,0,[IntPtr]::Zero,[IntPtr]::Zero)
Write-Output "Instalado para este usuario en $root"
Write-Output 'Abre una carpeta con .h264 y selecciona iconos grandes. VLC se ejecuta solo al generar miniaturas.'
Write-Output "Para quitarlo: powershell -ExecutionPolicy Bypass -File `"$root\uninstall.ps1`""
