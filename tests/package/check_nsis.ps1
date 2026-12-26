# Silently installs the given cnh NSIS installer in a folder that is not the
# default, runs cnh as a new shell would, uninstalls it and checks that PATH is
# as before. It changes the system and needs administrator rights: run it on a
# throwaway machine, as the windows-package job in .github/workflows/ci.yml does.
param([Parameter(Mandatory)][string]$Installer)
$ErrorActionPreference = 'Stop'

$installDir = 'C:\cnh package test\Code Now Here'
$machineKey = [Microsoft.Win32.Registry]::LocalMachine.OpenSubKey('SYSTEM\CurrentControlSet\Control\Session Manager\Environment', $true)
$userKey = [Microsoft.Win32.Registry]::CurrentUser.OpenSubKey('Environment', $true)

function Assert([bool]$condition, [string]$message) {
    if (-not $condition) { throw "FAIL: $message" }
}

function Get-RawPath($key) { $key.GetValue('Path', '', 'DoNotExpandEnvironmentNames') }

# Makes Path longer than an NSIS string (1024 characters). It ends with a
# semicolon, which a careless edit would drop.
function Add-Padding($key) {
    $padding = (1..60 | ForEach-Object { "C:\cnh-padding\directory-$_" }) -join ';'
    $key.SetValue('Path', "$(Get-RawPath $key);$padding;", 'ExpandString')
}

function Assert-NoTemplatesVariable([string]$when) {
    foreach ($key in $machineKey, $userKey) {
        Assert ($null -eq $key.GetValue('CNH_TEMPLATES')) "CNH_TEMPLATES is set $when"
    }
}

function Invoke-Silently([string]$file, [string]$arguments) {
    # -Wait also waits for child processes: the uninstaller runs from a copy.
    $process = Start-Process -FilePath $file -ArgumentList $arguments -Wait -PassThru
    Assert ($process.ExitCode -eq 0) "$file exited with $($process.ExitCode)"
}

Add-Padding $machineKey
Add-Padding $userKey
$machineBefore = Get-RawPath $machineKey
$userBefore = Get-RawPath $userKey
Assert ($machineBefore.Length -gt 1024) 'the test PATH is too short'
Assert-NoTemplatesVariable 'before the install'

# /D must be last, and is not quoted even with spaces.
Invoke-Silently (Resolve-Path $Installer).Path "/S /D=$installDir"
Assert (Test-Path "$installDir\bin\cnh.exe") 'cnh.exe is not in the chosen folder'
Assert ((Get-RawPath $machineKey) -ceq "$machineBefore;$installDir\bin") 'PATH is not the old one plus cnh'
Assert ((Get-RawPath $userKey) -ceq $userBefore) 'the user PATH changed'
Assert-NoTemplatesVariable 'after the install'

# The environment of a new shell: PATH as the registry has it now.
$env:Path = [Environment]::GetEnvironmentVariable('Path', 'Machine') + ';' + [Environment]::GetEnvironmentVariable('Path', 'User')
Remove-Item Env:CNH_TEMPLATES, Env:CNH_EXTDATA -ErrorAction SilentlyContinue
$workDir = Join-Path ([IO.Path]::GetTempPath()) "cnh-package-test-$PID"
New-Item -ItemType Directory $workDir | Out-Null
Push-Location $workDir
& "$env:SystemRoot\System32\cmd.exe" /d /c 'cnh this a.py < NUL'
Assert ($LASTEXITCODE -eq 0) "cnh exited with $LASTEXITCODE"
Assert ((Get-Content a.py -Raw) -match 'a\.py') 'a.py has no header comment'
Pop-Location

Invoke-Silently "$installDir\Uninstall.exe" '/S'
Assert ((Get-RawPath $machineKey) -ceq $machineBefore) 'the uninstaller did not restore PATH'
Assert ($machineKey.GetValueKind('Path') -eq 'ExpandString') 'the type of PATH changed'
Assert ((Get-RawPath $userKey) -ceq $userBefore) 'the uninstaller changed the user PATH'
Assert (-not (Test-Path $installDir)) "$installDir still exists"
Assert-NoTemplatesVariable 'after the uninstall'

Write-Output 'OK: the installer installs, runs and is removed cleanly'
