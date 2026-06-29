$proj = (Resolve-Path $PSScriptRoot).Path.Replace('\', '/')
$includes = @(
	"-std=c++14",
	"--target=i686-pc-windows-msvc",
	"-fms-compatibility-version=19.30",
	"-D_MSC_VER=1930",
	"-U_M_X64",
	"-D_M_IX86=600",
	"-I$proj/src",
	"-I$proj/src/ViewControllers",
	"-I$proj/src/Models",
	"-I$proj/sqlite-amalgamation-3420000",
	"-I$proj/wxWidgets-3.2.2.1/include/msvc",
	"-I$proj/wxWidgets-3.2.2.1/include",
	"-D__WXMSW__",
	"-DWIN32",
	"-D_UNICODE",
	"-DUNICODE",
	"-D_DEBUG",
	"-D_CRT_SECURE_NO_WARNINGS"
) -join ' '
$files = Get-ChildItem -Path (Join-Path $PSScriptRoot 'src') -Recurse -Include *.cpp,*.c |
	ForEach-Object { $_.FullName.Replace('\', '/') }
$entries = foreach ($file in $files) {
	[ordered]@{
		directory = $proj
		file      = $file
		command   = "clang++ $includes -c $file"
	}
}
$entries | ConvertTo-Json -Depth 3 | Set-Content (Join-Path $PSScriptRoot 'compile_commands.json') -Encoding UTF8
Write-Host "Wrote compile_commands.json ($($files.Count) entries) for $proj"
