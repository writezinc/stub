# Builds Stub on Windows into build/package and build/stub-windows-x64.zip.
#   powershell -File build.ps1          build
#   powershell -File build.ps1 -Test    build, then run the tests
# It needs Zinc, and these from MSYS2 (CLANG64), with its bin folder on PATH:
#   clang lld llvm-tools sdl3 pango cairo fontconfig glib2
# Set $env:ZINC to use a Zinc that is not on PATH.
param([switch]$Test)
$ErrorActionPreference = 'Stop'
$here = $PSScriptRoot
$zinc = if ($env:ZINC) { $env:ZINC } else { 'zinc' }
$compat = Join-Path $here 'windows\compat.c'

function Invoke-Zinc {
    & $zinc @args
    if ($LASTEXITCODE) { throw "zinc $args failed" }
}

# A copy of the sources with the Windows files in place of the Linux ones.
$stage = Join-Path $here 'build\win'
$package = Join-Path $here 'build\package'
Remove-Item -Recurse -Force $stage, $package -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force $stage, "$package\bin" | Out-Null
Copy-Item -Recurse (Join-Path $here 'src'), (Join-Path $here 'tests') $stage
Copy-Item (Join-Path $here 'zinc.toml') $stage
Copy-Item (Join-Path $here 'windows\*.zn') (Join-Path $stage 'src') -Force
Get-ChildItem $stage -Recurse -Directory -Filter build | Remove-Item -Recurse -Force
# The copy lies two folders further down than the original.
Get-ChildItem $stage -Recurse -Filter zinc.toml | ForEach-Object {
    $text = (Get-Content -Raw $_.FullName) -replace 'path = "', 'path = "../../'
    [IO.File]::WriteAllText($_.FullName, $text)
}
Get-ChildItem $stage -Recurse -Filter zinc.lock | Remove-Item

Invoke-Zinc install --offline $stage
Invoke-Zinc build --offline $stage -O2 --link-arg $compat --link-arg -mwindows -o "$package\bin\stub.exe"

# The libraries that the program needs, and those that they need.
$libraries = Split-Path (Get-Command clang).Source
$seen = @{}
$queue = New-Object System.Collections.Queue
$queue.Enqueue("$package\bin\stub.exe")
while ($queue.Count) {
    foreach ($line in (& llvm-objdump -p $queue.Dequeue())) {
        if ($line -notmatch 'DLL Name: (\S+)') { continue }
        $name = $Matches[1]
        $from = Join-Path $libraries $name
        if ($seen[$name] -or !(Test-Path $from)) { continue }
        $seen[$name] = $true
        Copy-Item $from "$package\bin"
        $queue.Enqueue($from)
    }
}
# Their licences go with them. MSYS2 knows which package a library came from.
$msys = Split-Path (Split-Path $libraries)
$prefix = (Split-Path $libraries | Split-Path -Leaf)
foreach ($list in Get-ChildItem "$msys\var\lib\pacman\local\*\files") {
    $files = Get-Content $list
    if (!($files | Where-Object { $_ -like "$prefix/bin/*.dll" -and $seen[(Split-Path $_ -Leaf)] })) { continue }
    foreach ($file in $files | Where-Object { $_ -like "$prefix/share/licenses/*" -and !$_.EndsWith('/') }) {
        $to = Join-Path "$package\licenses" $file.Substring("$prefix/share/licenses/".Length)
        New-Item -ItemType Directory -Force (Split-Path $to) | Out-Null
        Copy-Item (Join-Path $msys $file) $to
    }
}
if (!(Test-Path "$package\licenses\*")) { throw 'no licences found for the bundled libraries' }
Copy-Item -Recurse (Join-Path $here 'fonts') $package
Copy-Item (Join-Path $here 'LICENSE'), (Join-Path $here 'THIRD_PARTY_NOTICES.md') $package
# Fontconfig looks for its settings beside the folder of its library.
New-Item -ItemType Directory -Force "$package\etc" | Out-Null
Copy-Item -Recurse (Join-Path $libraries '..\etc\fonts') "$package\etc\fonts"
$zip = Join-Path $here 'build\stub-windows-x64.zip'
Remove-Item $zip -ErrorAction SilentlyContinue
Compress-Archive -Path "$package\*" -DestinationPath $zip
Write-Host "Built $zip"

if (!$Test) { return }
$out = Join-Path ([IO.Path]::GetTempPath()) ('stub-test-' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory $out | Out-Null
foreach ($name in 'logic', 'fuzz') {
    Invoke-Zinc install --offline "$stage\tests\$name"
    Invoke-Zinc build --offline "$stage\tests\$name" -O1 --link-arg $compat -o "$out\$name.exe"
}
function Invoke-Test($exe) {
    & $exe
    if ($LASTEXITCODE) { throw "$exe failed with $LASTEXITCODE" }
}
$env:STUB_TEST = "$out\notes"
$env:STUB_PART = 'write'; Invoke-Test "$out\logic.exe"
$env:STUB_PART = 'read'; Invoke-Test "$out\logic.exe"
$env:SDL_VIDEO_DRIVER = 'dummy'
$env:STUB_TEST = "$out\random"; Invoke-Test "$out\fuzz.exe"

# The real program opens, stays open and writes its notes.
$env:STUB_HOME = "$out\home"
$env:STUB_STILL = '1'
$stub = Start-Process "$package\bin\stub.exe" -PassThru
Start-Sleep -Seconds 8
if ($stub.HasExited) { throw "Stub ended by itself with $($stub.ExitCode)" }
Stop-Process -Id $stub.Id -Force
if (!(Select-String -Quiet -Pattern 'Start here' -Path "$out\home\*.note")) { throw 'no first note' }
if (!(Select-String -Quiet -Pattern '^stub 1' -Path "$out\home\stub.conf")) { throw 'no settings' }
Write-Host 'opens and keeps its notes'
Remove-Item -Recurse -Force $out -ErrorAction SilentlyContinue
