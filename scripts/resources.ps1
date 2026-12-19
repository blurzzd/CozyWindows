$rc=@('1 ICON "build/app.ico"')
function Add-CozyArt([int]$First,[string[]]$Files) {
  foreach ($file in $Files) {
    if (!(Test-Path $file)) {throw "Missing $file"}
    $script:rc+= "$First RCDATA ""$file"""
    $First++
  }
}
function ConvertTo-CozyIcon($Source,$Output) {
  # A single PNG image is valid in a Windows Vista or newer icon container.
  $png=[IO.File]::ReadAllBytes((Resolve-Path $Source))
  $bytes=[IO.MemoryStream]::new()
  $writer=[IO.BinaryWriter]::new($bytes)
  $writer.Write([byte[]](0,0,1,0,1,0,$png[19],$png[23],0,0,1,0,32,0))
  $writer.Write([int]$png.Length)
  $writer.Write([int]22)
  $writer.Write($png)
  [IO.File]::WriteAllBytes((Join-Path $PWD $Output),$bytes.ToArray())
  $writer.Dispose()
}
$folders='snowy','gift','gingerbread','ice','knit','cabin'
foreach ($name in $folders) {ConvertTo-CozyIcon "assets/folders/$name.png" "build/$name.ico"}
Copy-Item build/cabin.ico build/app.ico -Force
Add-CozyArt 100 ('snow','snow','rain','storm','leaves','petals','fireflies','meteors','mist','cloud','clear' | ForEach-Object {"assets/effects/$_.jpg"})
Add-CozyArt 120 ('cabinlight','lanternpath','auroralake' | ForEach-Object {"assets/wallpapers/$_-large.jpg"})
Add-CozyArt 123 ('christmas-eve','bookshop','cabin','village','glasshouse','seaside','listeningroom' | ForEach-Object {"assets/gallery/$_.jpg"})
Add-CozyArt 140 ($folders | ForEach-Object {"assets/folders/$_.png"})
Add-CozyArt 150 'assets/snowcat.png'
Add-CozyArt 160 ($folders | ForEach-Object {"build/$_.ico"})
$rc | Set-Content build/assets.rc -Encoding ascii
