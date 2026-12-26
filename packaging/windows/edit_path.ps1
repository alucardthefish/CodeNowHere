# Adds a directory to, or removes it from, the Path value of a registry key.
# The installer and uninstaller run it (install_path.nsh, uninstall_path.nsh).
#
# NSIS itself cannot edit a long PATH: its strings hold 1024 characters. This
# script has no such limit, and it changes nothing but the one entry: variables
# such as %SystemRoot% stay unexpanded, and the value keeps its registry type,
# its empty entries and its trailing semicolon. "remove" undoes "add" exactly.
#
# Exit codes: 0 Path was changed, 1 error, 2 there was nothing to change.
param(
    [Parameter(Mandatory)][ValidateSet('add', 'remove')][string]$Action,
    [Parameter(Mandatory)][ValidatePattern('^HK(LM|CU)\\.')][string]$Key,
    [Parameter(Mandatory)][string]$Directory
)
$ErrorActionPreference = 'Stop'

try {
    $hive, $subKey = $Key -split '\\', 2
    $root = if ($hive -eq 'HKLM') { [Microsoft.Win32.Registry]::LocalMachine } else { [Microsoft.Win32.Registry]::CurrentUser }
    $regKey = $root.OpenSubKey($subKey, $true)
    if ($null -eq $regKey) { throw "cannot open $Key" }

    $path = $regKey.GetValue('Path', $null, 'DoNotExpandEnvironmentNames')
    $kind = [Microsoft.Win32.RegistryValueKind]::ExpandString
    if ($null -ne $path) {
        $kind = $regKey.GetValueKind('Path')
        if ($kind -notin 'String', 'ExpandString') { throw "Path in $Key is not a string" }
    }

    $entries = [System.Collections.Generic.List[string]]::new()
    if ($path) { $entries.AddRange([string[]]$path.Split(';')) }
    $index = $entries.FindLastIndex({ param($entry) $entry.TrimEnd('\') -eq $Directory.TrimEnd('\') })

    if ($Action -eq 'add') {
        if ($index -ge 0) { Write-Output "Already in PATH: $Directory"; exit 2 }
        $entries.Add($Directory)
    } else {
        if ($index -lt 0) { Write-Output "Not in PATH: $Directory"; exit 2 }
        $entries.RemoveAt($index)
    }

    if ($entries.Count -eq 0) {
        $regKey.DeleteValue('Path')
    } else {
        $regKey.SetValue('Path', ($entries -join ';'), $kind)
    }
    $regKey.Close()
    Write-Output "PATH updated ($Action): $Directory"
    exit 0
} catch {
    Write-Output "Cannot update PATH: $_"
    exit 1
}
