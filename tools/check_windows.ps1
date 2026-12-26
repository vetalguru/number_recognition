# Runs both programs from the zip file on a system without MSYS2, Qt or Boost,
# draws a digit in the window and checks the answer.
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

# Draw "1" with the mouse, press the button and read the answer, the way a
# screen reader does it
Add-Type -AssemblyName UIAutomationClient, UIAutomationTypes
Add-Type -Namespace Native -Name Mouse -MemberDefinition @'
[DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
[DllImport("user32.dll")] public static extern void mouse_event(uint flags, int x, int y, uint data, UIntPtr info);
[DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
'@
[void] [Native.Mouse]::SetProcessDPIAware()
$automation = [Windows.Automation.AutomationElement]

function Get-Element([string] $Name) {
    $root = $automation::FromHandle($window.MainWindowHandle)
    $all = $root.FindAll([Windows.Automation.TreeScope]::Descendants,
        [Windows.Automation.Condition]::TrueCondition)
    $all | Where-Object { $_.Current.Name -match $Name } | Select-Object -First 1
}

function Move-Mouse([double] $X, [double] $Y) {
    [void] [Native.Mouse]::SetCursorPos([int] $X, [int] $Y)
    Start-Sleep -Milliseconds 30
}

$down = 2
$up = 4
$answer = $null
if ($window.MainWindowTitle -eq $title) {
    $canvas = (Get-Element '^Input:$').Current.BoundingRectangle
    $x = $canvas.X + $canvas.Width / 2
    $top = $canvas.Y + $canvas.Height * 0.25
    Move-Mouse $x $top
    [Native.Mouse]::mouse_event($down, 0, 0, 0, [UIntPtr]::Zero)
    for ($i = 1; $i -le 20; ++$i) {
        Move-Mouse $x ($top + $canvas.Height * 0.45 * $i / 20)
    }
    [Native.Mouse]::mouse_event($up, 0, 0, 0, [UIntPtr]::Zero)

    $button = (Get-Element '^Recognize$').Current.BoundingRectangle
    Move-Mouse ($button.X + $button.Width / 2) ($button.Y + $button.Height / 2)
    [Native.Mouse]::mouse_event($down, 0, 0, 0, [UIntPtr]::Zero)
    [Native.Mouse]::mouse_event($up, 0, 0, 0, [UIntPtr]::Zero)
    Start-Sleep 1
    $answer = (Get-Element '^Result:').Current.Name
}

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
Write-Output "The window says: $answer"
if ($answer -ne 'Result: 1') {
    throw 'The window did not recognize the drawing'
}
if (-not $window.CloseMainWindow() -or -not $window.WaitForExit(10000)) {
    throw 'The window does not close'
}
Write-Output 'The package works'
