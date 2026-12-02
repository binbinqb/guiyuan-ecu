param(
    [string]$Keil = 'C:\app\Keil_v5'
)

$ErrorActionPreference = 'Stop'
$uv4 = Join-Path $Keil 'UV4\UV4.exe'
$segger = Join-Path $Keil 'ARM\Segger'
$project = Join-Path $PSScriptRoot '..\project\cvm0146_can_diag\cvm0146_can_diag.uvprojx'

foreach ($file in @($uv4, (Join-Path $segger 'JL2CM3.dll'), (Join-Path $segger 'JLinkARM.dll'))) {
    if (!(Test-Path -LiteralPath $file -PathType Leaf)) {
        throw "Required Keil file not found: $file"
    }
}
if (!(Test-Path -LiteralPath $project -PathType Leaf)) {
    throw 'Keil project not found. Run scripts/configure.py first.'
}

$project = (Resolve-Path -LiteralPath $project).ProviderPath
$projectDir = Split-Path -Parent $project
$originalPath = $env:PATH
try {
    $env:PATH = "$segger;$originalPath"
    Start-Process -FilePath $uv4 -ArgumentList ('"' + $project + '"') -WorkingDirectory $projectDir
} finally {
    $env:PATH = $originalPath
}
