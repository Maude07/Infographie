$ErrorActionPreference = 'Stop'
$paths = @(
  'C:\1_Universite\Infographie\Installation\of_v0.12.1_vs_64_release\apps\myApps\TP_Infographie\TP_Infographie.vcxproj',
  'C:\1_Universite\Infographie\Installation\of_v0.12.1_vs_64_release\libs\openFrameworksCompiled\project\vs\openframeworksLib.vcxproj',
  'C:\1_Universite\Infographie\Installation\of_v0.12.1_vs_64_release\examples\templates\emptyExample\emptyExample.vcxproj'
)
try {
  $eng = New-Object -ComObject 'VisualStudio.VCProjectEngine.17.0'
  Write-Output 'COM engine created'
} catch {
  Write-Output ("COM fail: " + $_.Exception.Message)
  try {
    $eng = New-Object -ComObject 'VCProjectEngine.VCProjectEngine.17'
    Write-Output 'COM engine 2 created'
  } catch {
    Write-Output ("COM2 fail: " + $_.Exception.Message)
    exit 1
  }
}
foreach ($p in $paths) {
  Write-Output ("--- " + $p)
  try {
    $proj = $eng.LoadProject($p)
    Write-Output ("OK " + $proj.Name)
  } catch {
    Write-Output ("FAIL " + $_.Exception.GetType().FullName)
    Write-Output $_.Exception.Message
    if ($_.Exception.InnerException) { Write-Output $_.Exception.InnerException.Message }
  }
}
