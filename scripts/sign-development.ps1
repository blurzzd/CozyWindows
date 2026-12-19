# Run in PowerShell 7 from a development checkout after building both MSIX packages.
# Generates an ephemeral key in memory. Does not modify any certificate store.
$ErrorActionPreference='Stop'
Set-Location (Split-Path -Parent $PSScriptRoot)
$signer=Get-ChildItem "${env:ProgramFiles(x86)}\Windows Kits\10\bin\*\x64\signtool.exe" | Sort-Object FullName -Descending | Select-Object -First 1
if(!$signer){throw 'Windows SDK SignTool required'}
$rsa=[System.Security.Cryptography.RSA]::Create(3072)
$req=[System.Security.Cryptography.X509Certificates.CertificateRequest]::new(
  'CN=CozyWindows Development',$rsa,[System.Security.Cryptography.HashAlgorithmName]::SHA256,[System.Security.Cryptography.RSASignaturePadding]::Pkcs1)
$uses=[System.Security.Cryptography.OidCollection]::new()
$null=$uses.Add([System.Security.Cryptography.Oid]::new('1.3.6.1.5.5.7.3.3'))
$req.CertificateExtensions.Add([System.Security.Cryptography.X509Certificates.X509EnhancedKeyUsageExtension]::new($uses,$true))
$req.CertificateExtensions.Add([System.Security.Cryptography.X509Certificates.X509BasicConstraintsExtension]::new($false,$false,0,$true))
$req.CertificateExtensions.Add([System.Security.Cryptography.X509Certificates.X509KeyUsageExtension]::new([System.Security.Cryptography.X509Certificates.X509KeyUsageFlags]::DigitalSignature,$true))
$now=[DateTimeOffset]::UtcNow
$cert=$req.CreateSelfSigned($now.AddMinutes(-5),$now.AddMonths(6))
$temp=Join-Path $PWD "build\$([guid]::NewGuid()).pfx"
$pw=[Convert]::ToHexString([System.Security.Cryptography.RandomNumberGenerator]::GetBytes(28))
try {
  [IO.File]::WriteAllBytes($temp,$cert.Export([System.Security.Cryptography.X509Certificates.X509ContentType]::Pfx,$pw))
  [IO.File]::WriteAllBytes("$PWD\dist\CozyWindows-Development.cer",$cert.Export([System.Security.Cryptography.X509Certificates.X509ContentType]::Cert))
  foreach ($arch in 'x64','arm64') {
    $package="dist\CozyWindows-$arch.msix"
    & $signer.FullName sign /fd SHA256 /f $temp /p $pw $package
    if($LASTEXITCODE){throw "Signing $arch package failed."}
  }
} finally {
  $cert.Dispose()
  $rsa.Dispose()
  if(Test-Path -LiteralPath $temp){Remove-Item -LiteralPath $temp -Force}
}

