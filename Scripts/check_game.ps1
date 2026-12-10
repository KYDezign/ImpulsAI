param(
    [string]$Executable = 'C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe',
    [switch]$Packaged
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
foreach ($phase in @('write', 'read')) {
    $log = Join-Path $root "Saved/Logs/Atlas-$phase.log"
    $arguments = @("-AtlasCheck=$phase", "-abslog=`"$log`"", '-unattended', '-nosound', '-RenderOffscreen', '-windowed', '-ResX=900', '-ResY=640')
    if (!$Packaged) { $arguments = @("`"$root/ImpulsAI.uproject`"", '-game') + $arguments }
    $process = Start-Process -FilePath $Executable -ArgumentList $arguments -WindowStyle Hidden -PassThru
    if (!$process.WaitForExit(180000)) {
        $process.Kill()
        throw "Unreal $phase timed out. See $log"
    }
    if (!(Select-String -LiteralPath $log -SimpleMatch 'LogTemp: Display: IMPULS_QA_PASS' -Quiet)) {
        throw "Unreal $phase failed. See $log"
    }
    Write-Output "Unreal $phase PASS"
}
