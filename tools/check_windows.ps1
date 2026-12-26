# Runs both programs from the zip file on a system without MSYS2, Qt or Boost.
#
# check_windows.ps1 <zip file> <zip file with the MNIST images> <screenshot>
param(
    [Parameter(Mandatory)] [string] $Package,
    [Parameter(Mandatory)] [string] $Images,
    [Parameter(Mandatory)] [string] $Screenshot
)
$ErrorActionPreference = 'Stop'

# The folder has letters that are not in the code page of the system
$folder = Join-Path ([IO.Path]::GetTempPath()) ("numrec " + [char]0x0426 + [char]0x0438 + [char]0x0444 + [char]0x0440 + [char]0x0438)
Expand-Archive $Package $folder
Expand-Archive $Images $folder
$program = (Get-ChildItem $folder -Directory).FullName
$version = (Split-Path $program -Leaf).Split('-')[1]

# Only what every Windows has
$env:PATH = "$env:SystemRoot\System32;$env:SystemRoot"
Set-Location $folder

$output = & "$program\numrec.exe" --version
if ($LASTEXITCODE -ne 0 -or -not "$output".StartsWith("$version+")) {
    throw "Wrong version: '$output', exit code $LASTEXITCODE"
}
Write-Output $output

$output = & "$program\numrec.exe" --mode recognition `
    --data "$folder\mnist_test.csv" --model "$program\model.json" `
    --result "$folder\result.txt"
Write-Output $output
if ($LASTEXITCODE -ne 0 -or -not ($output -match 'Recognition accuracy: (98|99)\.')) {
    throw "Recognition failed, exit code $LASTEXITCODE"
}

$window = Start-Process "$program\numrecognition.exe" -PassThru
$title = 'model.json - Number recognition'
for ($i = 0; $i -lt 60 -and $window.MainWindowTitle -ne $title; ++$i) {
    Start-Sleep -Milliseconds 500
    $window.Refresh()
    if ($window.HasExited) {
        throw "The window closed with exit code $($window.ExitCode)"
    }
}
Start-Sleep 2

Add-Type -AssemblyName System.Drawing, System.Windows.Forms
$screen = [Windows.Forms.Screen]::PrimaryScreen.Bounds
$picture = [Drawing.Bitmap]::new($screen.Width, $screen.Height)
$graphics = [Drawing.Graphics]::FromImage($picture)
$graphics.CopyFromScreen($screen.Location, [Drawing.Point]::Empty, $screen.Size)
$picture.Save($Screenshot)

# The title has the name of the model if the window could open it
if ($window.MainWindowTitle -ne $title) {
    throw "Wrong title of the window: '$($window.MainWindowTitle)'"
}
if (-not $window.CloseMainWindow() -or -not $window.WaitForExit(10000)) {
    throw 'The window does not close'
}
Write-Output 'The package works'
