# Puts a shortcut to the window in the Programs folder of the user's Start Menu, which is where
# Start looks for what it lists and what it finds by name. The install runs it with the path of
# the installed timelog.exe.
param([Parameter(Mandatory)] [string] $Target)

$shortcut = (New-Object -ComObject WScript.Shell).CreateShortcut(
   (Join-Path ([Environment]::GetFolderPath('Programs')) 'timelog.lnk'))
$shortcut.TargetPath = $Target
$shortcut.WorkingDirectory = Split-Path $Target
$shortcut.Save()
