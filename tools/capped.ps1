<#
.SYNOPSIS
  Runs a command, and everything it starts, under one hard memory limit and a time limit.
  Windows enforces the limit (job object): an allocation past it fails inside the command, the PC is not affected.

.EXAMPLE
  pwsh tools/capped.ps1 -LimitMB 2000 -TimeoutS 60 python tools/progress.py . build/export.txt
  pwsh tools/capped.ps1 -LimitMB 6000 -TimeoutS 1200 pwsh tools/build.ps1

  Exit code: the command's own, or 124 when the time limit was hit.
#>
param(
    [int]$LimitMB = 2000,
    [int]$TimeoutS = 60,
    [Parameter(Mandatory, Position = 0)][string]$Exe,
    [Parameter(ValueFromRemainingArguments)][string[]]$Rest
)
$ErrorActionPreference = "Stop"
Add-Type -TypeDefinition @'
using System;
using System.ComponentModel;
using System.Runtime.InteropServices;
public static class CappedJob {
    [StructLayout(LayoutKind.Sequential)] struct Basic {
        public long PerProcessTime, PerJobTime; public uint Flags; public UIntPtr MinWs, MaxWs;
        public uint ActiveProcesses; public UIntPtr Affinity; public uint Priority, Scheduling; }
    [StructLayout(LayoutKind.Sequential)] struct Io { public ulong A, B, C, D, E, F; }
    [StructLayout(LayoutKind.Sequential)] struct Extended {
        public Basic Basic; public Io Io; public UIntPtr ProcessMemory, JobMemory, PeakProcess, PeakJob; }
    [DllImport("kernel32.dll", SetLastError = true, CharSet = CharSet.Unicode)] static extern IntPtr CreateJobObject(IntPtr a, string n);
    [DllImport("kernel32.dll", SetLastError = true)] static extern bool SetInformationJobObject(IntPtr j, int c, ref Extended i, int n);
    [DllImport("kernel32.dll", SetLastError = true)] static extern bool AssignProcessToJobObject(IntPtr j, IntPtr p);
    [DllImport("kernel32.dll", SetLastError = true)] static extern bool TerminateJobObject(IntPtr j, uint code);
    [DllImport("kernel32.dll")] static extern IntPtr GetCurrentProcess();
    static IntPtr job;
    public static void Enter(long bytes) {
        job = CreateJobObject(IntPtr.Zero, null);
        if (job == IntPtr.Zero) throw new Win32Exception();
        var e = new Extended();
        e.Basic.Flags = 0x200 | 0x2000;   // JOB_MEMORY | KILL_ON_JOB_CLOSE
        e.JobMemory = (UIntPtr)(ulong)bytes;
        if (!SetInformationJobObject(job, 9, ref e, Marshal.SizeOf(typeof(Extended)))) throw new Win32Exception();
        if (!AssignProcessToJobObject(job, GetCurrentProcess())) throw new Win32Exception();
    }
    public static void KillAll(uint code) { TerminateJobObject(job, code); }
}
'@
# This shell joins the job first, so the command and all its children are inside the limit from their first byte.
[CappedJob]::Enter([long]$LimitMB * 1MB)
$info = [Diagnostics.ProcessStartInfo]::new((Get-Command $Exe -CommandType Application, ExternalScript | Select-Object -First 1).Source)
$info.UseShellExecute = $false
$info.WorkingDirectory = (Get-Location).ProviderPath
foreach ($a in $Rest) { $info.ArgumentList.Add($a) }
$p = [Diagnostics.Process]::Start($info)
if (-not $p.WaitForExit($TimeoutS * 1000)) {
    [Console]::Error.WriteLine("capped: stopped after $TimeoutS s")
    [CappedJob]::KillAll(124)
}
exit $p.ExitCode
