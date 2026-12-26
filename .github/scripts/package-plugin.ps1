<#
.SYNOPSIS
Packages Scooter Utilities for one Unreal Engine version, and can install it to that engine.

.EXAMPLE
.github\scripts\package-plugin.ps1 -Engine 5.8

.EXAMPLE
.github\scripts\package-plugin.ps1 -Engine 5.8 -Install
#>
param(
    [Parameter(Mandatory)] [string] $Engine,
    [string] $EngineRoot = 'C:\bin\Epic Games',
    # Keep this short: long paths go over Windows' 260-character limit and the build fails.
    [string] $Output = "C:\ScooterUtils-UE$Engine",
    [string] $Platforms = 'Win64',
    # Replaces any copy of the plugin already installed in the engine.
    [switch] $Install
)
$ErrorActionPreference = 'Stop'
$Output = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Output)

$plugin = Join-Path (Resolve-Path "$PSScriptRoot\..\..") 'ScooterUtils.uplugin'
$engineDir = Join-Path $EngineRoot "UE_$Engine\Engine"
$uat = Join-Path $engineDir 'Build\BatchFiles\RunUAT.bat'
if (-not (Test-Path $uat)) {
    throw "Unreal Engine $Engine wasn't found in $EngineRoot. Use -EngineRoot to say where it is."
}

# BuildPlugin deletes everything in the output folder first.
if ((Test-Path "$Output\*") -and -not (Test-Path "$Output\ScooterUtils.uplugin")) {
    throw "$Output has other files in it. Choose an empty folder with -Output."
}

& $uat BuildPlugin "-Plugin=$plugin" "-Package=$Output" "-TargetPlatforms=$Platforms" -Rocket
if ($LASTEXITCODE -ne 0) { throw "The build failed with exit code $LASTEXITCODE." }

if (Test-Path "$Output\Intermediate") { Remove-Item "$Output\Intermediate" -Recurse -Force }
Write-Host "Packaged to $Output"

if ($Install) {
    $target = Join-Path $engineDir 'Plugins\Marketplace\ScooterUtils'
    if (Test-Path $target) { Remove-Item $target -Recurse -Force }
    New-Item -ItemType Directory -Force $target | Out-Null
    Copy-Item "$Output\*" $target -Recurse
    Write-Host "Installed to $target"
}
