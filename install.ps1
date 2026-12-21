<#
.SYNOPSIS
  Installs Dialog Surfer into Archicad 30 (Windows): copies DialogSurfer.apx into Archicad's own Add-Ons folder,
  which Archicad loads at start. No Add-On Manager steps needed.

.EXAMPLE
  .\install.ps1                         # downloads the newest release and installs it
  .\install.ps1 -Apx .\DialogSurfer.apx # installs a file you already have
  .\install.ps1 -Uninstall              # removes it again

  Quit Archicad first. Needs administrator rights (Archicad's folder is under Program Files): the script asks for them.
#>
param(
    [string]$Apx = "",
    [string]$ArchicadFolder = "",
    [switch]$Uninstall
)
$ErrorActionPreference = "Stop"
$repo = "zidaneasyad/Archicad-Dialog-Surfer"

# Re-run elevated when needed.
$admin = ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
if (-not $admin) {
    $argList = @("-NoProfile", "-ExecutionPolicy", "Bypass", "-File", "`"$PSCommandPath`"")
    if ($Apx) { $argList += @("-Apx", "`"$((Resolve-Path $Apx).Path)`"") }
    if ($ArchicadFolder) { $argList += @("-ArchicadFolder", "`"$ArchicadFolder`"") }
    if ($Uninstall) { $argList += "-Uninstall" }
    Start-Process powershell -Verb RunAs -ArgumentList $argList -Wait
    exit
}

if (Get-Process Archicad -ErrorAction SilentlyContinue) {
    Write-Host "Quit Archicad first: it locks loaded add-ons." -ForegroundColor Yellow
    Read-Host "Press Enter to close"; exit 1
}

# Find Archicad 30.
if (-not $ArchicadFolder) {
    $found = Get-ChildItem "$env:ProgramFiles\Graphisoft" -Directory -Filter "Archicad 30*" -ErrorAction SilentlyContinue |
             Where-Object { Test-Path (Join-Path $_.FullName "Add-Ons") }
    if (-not $found) { Write-Host "Archicad 30 not found under $env:ProgramFiles\Graphisoft. Pass -ArchicadFolder." -ForegroundColor Red; Read-Host "Press Enter"; exit 1 }
    if (@($found).Count -gt 1) {
        $i = 0; $found | ForEach-Object { Write-Host "[$i] $($_.FullName)"; $i++ }
        $ArchicadFolder = @($found)[[int](Read-Host "Which one")].FullName
    } else { $ArchicadFolder = @($found)[0].FullName }
}
$target = Join-Path $ArchicadFolder "Add-Ons\Dialog Surfer"

if ($Uninstall) {
    if (Test-Path $target) { Remove-Item $target -Recurse -Force; Write-Host "Removed $target" -ForegroundColor Green }
    else { Write-Host "Not installed in $ArchicadFolder" }
    Read-Host "Press Enter to close"; exit 0
}

# Get the add-on file.
if (-not $Apx) {
    $rel = (Invoke-RestMethod "https://api.github.com/repos/$repo/releases")[0]
    $asset = $rel.assets | Where-Object { $_.name -like "*AC30-Win.apx" } | Select-Object -First 1
    if (-not $asset) { Write-Host "No Archicad 30 Windows build in release $($rel.tag_name)." -ForegroundColor Red; Read-Host "Press Enter"; exit 1 }
    $Apx = Join-Path $env:TEMP $asset.name
    Write-Host "Downloading $($asset.name) ($($rel.tag_name)$(if ($rel.prerelease) {', pre-release'}))"
    Invoke-WebRequest $asset.browser_download_url -OutFile $Apx
}

New-Item $target -ItemType Directory -Force | Out-Null
Copy-Item $Apx (Join-Path $target "DialogSurfer.apx") -Force
Write-Host "Installed: $target\DialogSurfer.apx" -ForegroundColor Green
Write-Host "Start Archicad. Check: $env:TEMP\DialogSurfer.log starts with 'Dialog Surfer ... loaded'."
Write-Host "If you also added it through the Add-On Manager before, remove that entry so it is not loaded twice."
Read-Host "Press Enter to close"
