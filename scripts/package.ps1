param([ValidateSet("x64","arm64")][string]$Arch="x64")
$ErrorActionPreference='Stop'
Set-Location (Split-Path -Parent $PSScriptRoot)
$stage="build\$Arch\package"
New-Item -ItemType Directory -Force "$stage\Images" | Out-Null
Copy-Item "dist\$Arch\CozyWindows.exe" $stage -Force
$xml=(Get-Content -Raw package\AppxManifest.xml).Replace('@ARCH@',$Arch)
$xml | Set-Content "$stage\AppxManifest.xml" -Encoding utf8
Add-Type -AssemblyName System.Drawing
$logo=[System.Drawing.Bitmap]::new((Resolve-Path assets\folders\cabin.png).Path)
foreach ($size in 44,50,150) {
  $name=if($size -eq 50) {'StoreLogo'} else {"Square$($size)x$($size)Logo"}
  $img=[System.Drawing.Bitmap]::new($logo,[int]$size,[int]$size)
  $img.Save("$PWD\$stage\Images\$name.png",[System.Drawing.Imaging.ImageFormat]::Png)
  $img.Dispose()
}
$logo.Dispose()
$bin=Get-ChildItem "${env:ProgramFiles(x86)}\Windows Kits\10\bin\*\x64\makeappx.exe" | Sort-Object FullName -Descending | Select-Object -First 1
if(!$bin){throw 'Windows SDK MakeAppx.exe required'}
$package="dist\CozyWindows-$Arch.msix"
& $bin.FullName pack /o /d $stage /p $package
if($LASTEXITCODE){throw 'MakeAppx rejected the package.'}
if ($env:COZY_SIGN_THUMBPRINT) {
  & "$($bin.DirectoryName)\signtool.exe" sign /fd SHA256 /sha1 $env:COZY_SIGN_THUMBPRINT $package
  if ($LASTEXITCODE){throw 'MSIX signing failed. Check the publisher and signing certificate.'}
} else {Write-Host 'Unsigned MSIX built. Supply COZY_SIGN_THUMBPRINT for a signed package.'}

