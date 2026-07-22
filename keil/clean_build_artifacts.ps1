[CmdletBinding()]
param(
    [switch]$Full
)

$ErrorActionPreference = 'Stop'
$keilRoot = [System.IO.Path]::GetFullPath($PSScriptRoot)
$objectsRoot = [System.IO.Path]::GetFullPath((Join-Path $keilRoot 'Objects'))
$expectedRoot = [System.IO.Path]::GetFullPath((Join-Path $PSScriptRoot 'Objects'))

if ($objectsRoot -ne $expectedRoot -or -not $objectsRoot.StartsWith($keilRoot + [System.IO.Path]::DirectorySeparatorChar)) {
    throw "Safety check failed: Objects path is outside the Keil directory: $objectsRoot"
}

if (-not (Test-Path -LiteralPath $objectsRoot -PathType Container)) {
    Write-Host "Objects directory does not exist: $objectsRoot"
    exit 0
}

if ($Full) {
    Write-Warning 'Full cleanup removes every file below keil/Objects, including HEX, AXF and build logs.'
    Get-ChildItem -LiteralPath $objectsRoot -Force | Remove-Item -Recurse -Force
    Write-Host 'Full Objects cleanup completed. Published files under keil/Releases are preserved.'
    exit 0
}

$intermediateExtensions = @('.o', '.d', '.crf', '.lnp', '.dep', '.iex')
$removed = 0
Get-ChildItem -LiteralPath $objectsRoot -Recurse -File | Where-Object {
    ($intermediateExtensions -contains $_.Extension.ToLowerInvariant()) -or
    ($_.Extension -eq '.log' -and $_.Name -notlike '*.build_log.htm')
} | ForEach-Object {
    Remove-Item -LiteralPath $_.FullName -Force
    $removed++
}

Write-Host "Removed $removed intermediate files. HEX, AXF and *.build_log.htm were preserved."
