param(
  [ValidateSet('x64','arm64')][string]$Arch='x64',
  [switch]$Msix,
  [switch]$Test
)
$ErrorActionPreference='Stop'
Set-Location (Split-Path -Parent $PSScriptRoot)
$base=$PWD.Path
$vs=& "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$vs) {throw 'Install Visual Studio Build Tools with Desktop development with C++.'}
$vc=Get-ChildItem "$vs\VC\Tools\MSVC" -Directory | Sort-Object Name -Descending | Select-Object -First 1
$sdk="${env:ProgramFiles(x86)}\Windows Kits\10"
$ver=(Get-ChildItem "$sdk\Include" -Directory | Where-Object {Test-Path "$($_.FullName)\cppwinrt"} | Sort-Object { [Version]$_.Name } -Descending | Select-Object -First 1).Name
$tools=$vc.FullName
if ($Arch -eq 'arm64' -and !(Test-Path "$tools\bin\Hostx64\arm64\cl.exe")) {
  $tools="$base\build\armtools\Contents\VC\Tools\MSVC\$($vc.Name)"
  if (!(Test-Path "$tools\bin\Hostx64\arm64\cl.exe")) { throw 'Add the MSVC ARM64 build tools component in Visual Studio Installer.' }
}
$env:PATH="$tools\bin\Hostx64\$Arch;$sdk\bin\$ver\x64;$env:PATH"
$env:INCLUDE="$($vc.FullName)\include;$sdk\Include\$ver\ucrt;$sdk\Include\$ver\shared;$sdk\Include\$ver\um;$sdk\Include\$ver\winrt;$sdk\Include\$ver\cppwinrt"
$env:LIB="$tools\lib\$Arch;$sdk\Lib\$ver\ucrt\$Arch;$sdk\Lib\$ver\um\$Arch"
New-Item -ItemType Directory -Force "build\$Arch","dist\$Arch" | Out-Null
& "$PSScriptRoot\resources.ps1"
rc.exe /nologo /fo "build\$Arch\assets.res" build\assets.rc
if ($LASTEXITCODE) {throw 'Resource compilation failed'}
$exe="build\$Arch\CozyWindows.exe"
cl.exe /nologo /std:c++20 /utf-8 /EHsc /O2 /MT /W3 /permissive- /bigobj /Zc:__cplusplus /DWIN32 /Fo"build\$Arch\app.obj" /Fe"$exe" src\Main.cpp "build\$Arch\assets.res" /link /SUBSYSTEM:WINDOWS /MANIFEST:EMBED /MANIFESTINPUT:package\app.manifest user32.lib gdi32.lib shell32.lib shlwapi.lib advapi32.lib ole32.lib oleaut32.lib uuid.lib shcore.lib dwmapi.lib dcomp.lib dxgi.lib d3d11.lib d2d1.lib dwrite.lib windowscodecs.lib xaudio2.lib winhttp.lib windowsapp.lib runtimeobject.lib comctl32.lib
if ($LASTEXITCODE) {throw 'C++ build failed'}
if ($Test) {
  $proc=Start-Process -FilePath "$base\$exe" -ArgumentList '--self-test' -Wait -PassThru -WindowStyle Hidden
  if ($proc.ExitCode) {throw "Test failed. See build\tests.txt"}
  Get-Content build\tests.txt
}
$dest=Join-Path $base "dist\$Arch\CozyWindows.exe"
if (Get-Process -Name CozyWindows -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq $dest }) {
  Write-Warning "The existing build is running. Tested output is staged in $exe. Quit CozyWindows before deploying."
  return
}
Copy-Item -LiteralPath $exe -Destination $dest -Force
if ($Msix) { & "$PSScriptRoot\package.ps1" -Arch $Arch }

