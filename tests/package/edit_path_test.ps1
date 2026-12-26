# Tests packaging/windows/edit_path.ps1 on a scratch registry key, never on the
# real PATH. Run by ctest on Windows.
$ErrorActionPreference = 'Stop'
$script = Join-Path $PSScriptRoot '..\..\packaging\windows\edit_path.ps1'
$subKey = "Software\cnh-edit-path-test-$PID"
$dir = 'C:\Program Files\Code Now Here\bin'
$long = (1..200 | ForEach-Object { "C:\padding\directory $_" }) -join ';'
$failures = 0

function Check([string]$what, $expected, $actual) {
    if ($expected -cne $actual) {
        $script:failures++
        Write-Output "FAIL: $what`n  expected: $expected`n  actual:   $actual"
    }
}

function Edit([string]$action) {
    & powershell.exe -NoProfile -NonInteractive -ExecutionPolicy Bypass -File $script $action "HKCU\$subKey" $dir | Out-Null
    $LASTEXITCODE
}

$key = [Microsoft.Win32.Registry]::CurrentUser.CreateSubKey($subKey)
function Get-RawPath { $key.GetValue('Path', $null, 'DoNotExpandEnvironmentNames') }

try {
    # add, then remove, restores the value and its type.
    $cases = [ordered]@{
        'one entry'          = 'C:\a'
        'trailing semicolon' = 'C:\a;C:\b;'
        'empty entries'      = ';C:\a;;C:\b;;'
        'variables'          = '%SystemRoot%\system32;%USERPROFILE%\bin'
        'similar entry'      = "$dir-old;C:\a"
        'long'               = $long
    }
    foreach ($name in $cases.Keys) {
        foreach ($kind in 'String', 'ExpandString') {
            $before = $cases[$name]
            $key.SetValue('Path', $before, $kind)
            Check "$name/${kind}: add exit code" 0 (Edit add)
            Check "$name/${kind}: added" "$before;$dir" (Get-RawPath)
            Check "$name/${kind}: second add exit code" 2 (Edit add)
            Check "$name/${kind}: second add" "$before;$dir" (Get-RawPath)
            Check "$name/${kind}: remove exit code" 0 (Edit remove)
            Check "$name/${kind}: removed" $before (Get-RawPath)
            Check "$name/${kind}: type" $kind ([string]$key.GetValueKind('Path'))
            Check "$name/${kind}: second remove exit code" 2 (Edit remove)
            Check "$name/${kind}: second remove" $before (Get-RawPath)
        }
    }

    # Other programs may add entries after ours.
    $key.SetValue('Path', "C:\a;$dir;C:\b;", 'ExpandString')
    Check 'middle: exit code' 0 (Edit remove)
    Check 'middle: removed' 'C:\a;C:\b;' (Get-RawPath)

    # No Path value at all, as for a new user.
    $key.DeleteValue('Path')
    Check 'no value: add exit code' 0 (Edit add)
    Check 'no value: added' $dir (Get-RawPath)
    Check 'no value: remove exit code' 0 (Edit remove)
    Check 'no value: removed' $null (Get-RawPath)

    # A value that is not a string is left alone.
    $key.SetValue('Path', 7, 'DWord')
    Check 'wrong type: exit code' 1 (Edit add)
    Check 'wrong type: value' 7 (Get-RawPath)
} finally {
    $key.Close()
    [Microsoft.Win32.Registry]::CurrentUser.DeleteSubKeyTree($subKey)
}
if ($failures) { exit 1 }
Write-Output 'OK'
