# Instalador generico de plugins VST3 para Windows.
# Instala todos los archivos .vst3 que haya junto a este script en
#   C:\Program Files\Common Files\VST3
# Con -Uninstall los quita. Sirve para cualquier plugin: no hay que cambiar nada.
param([switch]$Uninstall)

$ErrorActionPreference = 'Stop'
$scriptPath = $MyInvocation.MyCommand.Path
$here = Split-Path -Parent $scriptPath
$vst3Dir = Join-Path $env:CommonProgramFiles 'VST3'
$backupRoot = Join-Path $env:ProgramData 'VST3-Backups'

function Wait-Close {
    param([int]$Code = 0)
    Write-Host ''
    Read-Host 'Presiona Enter para cerrar'
    exit $Code
}

# --- permisos de administrador
$identity = [Security.Principal.WindowsIdentity]::GetCurrent()
$principal = New-Object Security.Principal.WindowsPrincipal($identity)
if (-not $principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) {
    Write-Host 'Se necesitan permisos de administrador. Acepta la ventana que aparece...'
    $argList = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', ('"{0}"' -f $scriptPath))
    if ($Uninstall) { $argList += '-Uninstall' }
    try {
        Start-Process -FilePath 'powershell.exe' -ArgumentList $argList -Verb RunAs
    } catch {
        Write-Host 'No se pudo pedir permisos de administrador.' -ForegroundColor Red
        Wait-Close 1
    }
    exit 0
}

try {
    $plugins = @(Get-ChildItem -LiteralPath $here -Filter '*.vst3')
    if ($plugins.Count -eq 0) { throw 'No encontre ningun archivo .vst3 junto al instalador.' }

    # Con el plugin cargado en un DAW, Windows no deja reemplazarlo: se avisa antes.
    $dawNames = @('reaper', 'Ableton Live*', 'Cubase*', 'Nuendo*', 'FL64', 'FL', 'StudioOne*', 'Bitwig Studio',
                  'Reason*', 'Cakewalk*', 'Live', 'ProTools*', 'Samplitude*', 'Mixcraft*')
    while ($true) {
        $running = @()
        foreach ($proc in (Get-Process -ErrorAction SilentlyContinue)) {
            foreach ($pattern in $dawNames) {
                if ($proc.ProcessName -like $pattern) { $running += $proc.ProcessName; break }
            }
        }
        $running = @($running | Select-Object -Unique)
        if ($running.Count -eq 0) { break }
        Write-Host ('Cierra primero: ' + ($running -join ', ')) -ForegroundColor Yellow
        $answer = Read-Host 'Presiona Enter cuando lo hayas cerrado (o escribe S para continuar igual)'
        if ($answer -match '^[sS]') { break }
    }

    if (-not (Test-Path -LiteralPath $vst3Dir)) { New-Item -ItemType Directory -Path $vst3Dir -Force | Out-Null }

    foreach ($plugin in $plugins) {
        $dest = Join-Path $vst3Dir $plugin.Name

        if ($Uninstall) {
            if (Test-Path -LiteralPath $dest) {
                Remove-Item -LiteralPath $dest -Recurse -Force
                Write-Host ('Desinstalado: ' + $plugin.Name) -ForegroundColor Green
            } else {
                Write-Host ('No estaba instalado: ' + $plugin.Name)
            }
            continue
        }

        # Si ya habia una version, se guarda aparte (fuera de la carpeta VST3 para que el DAW no la escanee).
        $backup = $null
        $backupDir = Join-Path $backupRoot $plugin.BaseName
        if (Test-Path -LiteralPath $dest) {
            New-Item -ItemType Directory -Path $backupDir -Force | Out-Null
            $backup = Join-Path $backupDir ('{0}.{1}' -f $plugin.Name, (Get-Date -Format 'yyyyMMdd-HHmmss'))
            Move-Item -LiteralPath $dest -Destination $backup
        }

        try {
            Copy-Item -LiteralPath $plugin.FullName -Destination $vst3Dir -Recurse -Force
            if (-not (Test-Path -LiteralPath $dest)) { throw 'La copia no quedo en la carpeta VST3.' }
        } catch {
            # si algo falla, se deja todo como estaba
            if (Test-Path -LiteralPath $dest) { Remove-Item -LiteralPath $dest -Recurse -Force -ErrorAction SilentlyContinue }
            if ($backup -and (Test-Path -LiteralPath $backup)) { Move-Item -LiteralPath $backup -Destination $dest }
            throw
        }
        Write-Host ('Instalado: ' + $dest) -ForegroundColor Green

        # se conservan solo las 2 copias de respaldo mas recientes
        $old = @(Get-ChildItem -LiteralPath $backupDir -ErrorAction SilentlyContinue | Sort-Object LastWriteTime -Descending | Select-Object -Skip 2)
        foreach ($item in $old) { Remove-Item -LiteralPath $item.FullName -Recurse -Force -ErrorAction SilentlyContinue }
    }

    Write-Host ''
    if ($Uninstall) { Write-Host 'Listo.' -ForegroundColor Green }
    else { Write-Host 'Listo. En tu DAW, vuelve a escanear los plugins VST3.' -ForegroundColor Green }
    Wait-Close 0
} catch {
    Write-Host ''
    Write-Host ('ERROR: ' + $_.Exception.Message) -ForegroundColor Red
    Wait-Close 1
}
