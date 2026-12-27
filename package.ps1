# Builds the mod and makes release\Outfit-Order-<version>.zip. Installs nothing.
$ErrorActionPreference = 'Stop'
$source = Get-Content "$PSScriptRoot\src\outfit_order.cpp" -Raw
if ($source -notmatch 'say\("Outfit Order (\d+\.\d+\.\d+) loaded"\)') { throw 'Version not found in the source' }
$name = "Outfit-Order-$($Matches[1])"
& "$PSScriptRoot\src\build.bat"
if ($LASTEXITCODE) { throw 'Build failed' }
$release = "$PSScriptRoot\release"; $dir = "$release\$name"
if (Test-Path $dir) { Remove-Item -Recurse -Force $dir }
New-Item -ItemType Directory -Force "$dir\plugins", "$dir\scripts" | Out-Null
Copy-Item "$PSScriptRoot\src\outfit_order.asi" "$dir\plugins"
Copy-Item "$PSScriptRoot\scripts\outfit_order.luau" "$dir\scripts"
Copy-Item "$PSScriptRoot\README.md", "$PSScriptRoot\README.fr.md", "$PSScriptRoot\LICENSE", "$PSScriptRoot\THIRD-PARTY.txt" $dir
Compress-Archive -Path "$dir\*" -DestinationPath "$release\$name.zip" -Force
Get-FileHash "$release\$name.zip" -Algorithm SHA256 | Select-Object Hash, Path | Format-List
