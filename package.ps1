# Builds the mod and makes release\Loadout-Order-<version>.zip. Installs nothing.
$ErrorActionPreference = 'Stop'
$source = Get-Content "$PSScriptRoot\src\outfit_order.cpp" -Raw
if ($source -notmatch 'say\("Loadout Order (\d+\.\d+\.\d+) loaded"\)') { throw 'Version not found in the source' }
$name = "Loadout-Order-$($Matches[1])"
& "$PSScriptRoot\src\build.bat"
if ($LASTEXITCODE) { throw 'Build failed' }
$release = "$PSScriptRoot\release"; $dir = "$release\$name"
if (Test-Path $dir) { Remove-Item -Recurse -Force $dir }
New-Item -ItemType Directory -Force "$dir\plugins", "$dir\scripts" | Out-Null
Copy-Item "$PSScriptRoot\src\outfit_order.asi" "$dir\plugins"
Copy-Item "$PSScriptRoot\scripts\outfit_order.luau" "$dir\scripts"
Copy-Item "$PSScriptRoot\README.md", "$PSScriptRoot\README.fr.md", "$PSScriptRoot\LICENSE", "$PSScriptRoot\THIRD-PARTY.txt" $dir
# Written entry by entry: Compress-Archive of Windows PowerShell separates folders with "\", which some sites refuse.
Add-Type -AssemblyName System.IO.Compression, System.IO.Compression.FileSystem
if (Test-Path "$release\$name.zip") { Remove-Item "$release\$name.zip" }
$zip = [IO.Compression.ZipFile]::Open("$release\$name.zip", 'Create')
Get-ChildItem $dir -Recurse -File | ForEach-Object { [void][IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip, $_.FullName, $_.FullName.Substring($dir.Length + 1).Replace('\', '/')) }
$zip.Dispose()
Get-FileHash "$release\$name.zip" -Algorithm SHA256 | Select-Object Hash, Path | Format-List
