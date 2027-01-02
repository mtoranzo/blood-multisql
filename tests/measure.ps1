# Measures how long the application takes to open, to run scripts and to query, and the memory it uses.
# First: the containers of the integration tests, and
#   .\blood.cmd build bmsql.main -o ..\bin\BloodMultiSQL.exe
#   .\blood.cmd build bmsql.measure.main -o ..\bin\measure.exe
# It creates the databases measure_01 to measure_30, measure_large_1 and measure_large_2 in the containers, in Oracle the schemas BM_1 to BM_3, and three passwords in Credential Manager (9001 to 9003), and removes them at the end.
# The results are written to bin\measure.
$ErrorActionPreference = 'Stop'
[Threading.Thread]::CurrentThread.CurrentCulture = [Globalization.CultureInfo]::InvariantCulture
$bin = Join-Path (Split-Path $PSScriptRoot) 'bin'
$app = Join-Path $bin 'BloodMultiSQL.exe'
$out = Join-Path $bin 'measure'
$tmp = Join-Path ([IO.Path]::GetTempPath()) ('bmsql-measure-' + [Guid]::NewGuid().ToString('N').Substring(0, 8))
$starts = 20        # openings, after one that isn't counted
$copies = 10        # first openings of a new copy of the program
$sessions = 5       # times that the memory is measured from the beginning
$cycles = 5         # times that each thing is repeated in a session, to see whether the memory grows

Add-Type -AssemblyName UIAutomationClient, UIAutomationTypes
Add-Type @"
using System; using System.Diagnostics; using System.Runtime.InteropServices; using System.Threading;
public static class Bench {
    delegate bool Each(IntPtr h, IntPtr l);
    [StructLayout(LayoutKind.Sequential)] public struct Pt { public int x, y; }
    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)] struct Cred { public int flags, type; public string target, comment; public long written; public int size; public IntPtr blob; public int persist, count; public IntPtr attributes; public string alias, user; }
    [DllImport("user32.dll")] static extern bool EnumWindows(Each f, IntPtr l);
    [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, out uint p);
    [DllImport("user32.dll")] static extern IntPtr SendMessageTimeoutW(IntPtr h, uint m, IntPtr w, IntPtr l, uint f, uint ms, out IntPtr r);
    [DllImport("user32.dll")] public static extern bool PostMessageW(IntPtr h, uint m, IntPtr w, IntPtr l);
    [DllImport("user32.dll")] public static extern bool ScreenToClient(IntPtr h, ref Pt p);
    [DllImport("user32.dll")] public static extern IntPtr SetThreadDpiAwarenessContext(IntPtr c);
    [DllImport("kernel32.dll")] static extern bool GetSystemTimes(out long idle, out long kernel, out long user);
    [DllImport("advapi32.dll", CharSet = CharSet.Unicode, SetLastError = true)] static extern bool CredWriteW(ref Cred c, int f);
    [DllImport("advapi32.dll", CharSet = CharSet.Unicode)] static extern bool CredReadW(string t, int type, int f, out IntPtr c);
    [DllImport("advapi32.dll")] static extern void CredFree(IntPtr c);
    [DllImport("advapi32.dll", CharSet = CharSet.Unicode)] public static extern bool CredDeleteW(string t, int type, int f);

    static IntPtr Window(int pid) { IntPtr r = IntPtr.Zero; EnumWindows((h, l) => { uint p; GetWindowThreadProcessId(h, out p); if (p == pid && IsWindowVisible(h)) { r = h; return false; } return true; }, IntPtr.Zero); return r; }

    public static Process App; public static IntPtr Handle;
    // Milliseconds from starting the process until its window can be seen and answers a message.
    public static double Open(string exe) {
        var i = new ProcessStartInfo(exe) { UseShellExecute = false };
        var t = Stopwatch.StartNew();
        App = Process.Start(i); Handle = IntPtr.Zero;
        while (Handle == IntPtr.Zero) { if (App.HasExited || t.ElapsedMilliseconds > 30000) throw new Exception("the application didn't open"); Handle = Window(App.Id); if (Handle == IntPtr.Zero) Thread.Sleep(0); }
        IntPtr r; if (SendMessageTimeoutW(Handle, 0, IntPtr.Zero, IntPtr.Zero, 2, 30000, out r) == IntPtr.Zero) throw new Exception("the window doesn't answer");
        return t.Elapsed.TotalMilliseconds;
    }
    public static bool Close() { PostMessageW(Handle, 0x10, IntPtr.Zero, IntPtr.Zero); if (App.WaitForExit(20000)) return true; App.Kill(); return false; }

    static volatile bool on; static Thread sampler; public static long PeakPrivate, PeakSet;
    public static void Watch() { PeakPrivate = 0; PeakSet = 0; on = true; sampler = new Thread(() => { while (on) { App.Refresh(); PeakPrivate = Math.Max(PeakPrivate, App.PrivateMemorySize64); PeakSet = Math.Max(PeakSet, App.WorkingSet64); Thread.Sleep(10); } }); sampler.Start(); }
    public static void Unwatch() { on = false; if (sampler != null) sampler.Join(); }

    // Part of the processor in use, in percent.
    public static double Busy(int ms) { long i, k, u, i2, k2, u2; GetSystemTimes(out i, out k, out u); Thread.Sleep(ms); GetSystemTimes(out i2, out k2, out u2); return 100.0 * (1.0 - (double)(i2 - i) / ((k2 - k) + (u2 - u))); }

    public static bool Has(string t) { IntPtr c; if (!CredReadW(t, 1, 0, out c)) return false; CredFree(c); return true; }
    // The comment tells whose password it is, as the application writes it.
    public static void Save(string t, string user, string password, string login) {
        var mark = BitConverter.ToString(System.Security.Cryptography.SHA256.Create().ComputeHash(System.Text.Encoding.UTF8.GetBytes(login))).Replace("-", "").ToLower();
        var c = new Cred { type = 1, target = t, comment = mark, user = user, persist = 1, size = password.Length * 2, blob = Marshal.StringToCoTaskMemUni(password) };
        try { if (!CredWriteW(ref c, 0)) throw new Exception("Credential Manager: error " + Marshal.GetLastWin32Error()); } finally { Marshal.ZeroFreeCoTaskMemUnicode(c.blob); }
    }
}
"@
[void][Bench]::SetThreadDpiAwarenessContext([IntPtr](-4))

$raw = New-Object Collections.Generic.List[object]
function Add-Value($what, $unit, $value) { $raw.Add([pscustomobject]@{ what = $what; unit = $unit; value = [double]$value }) }

# Waits up to a minute for the PC to be calm, and says how busy it was.
function Wait-Calm($part) {
    for ($i = 0; $i -lt 12; $i++) { $b = [Bench]::Busy(5000); if ($b -lt 10) { break } }
    Add-Value "processor in use before: $part" '%' $b
    if ($b -ge 10) { Write-Warning ("The processor is at {0:n0}% before measuring {1}: the times may be longer." -f $b, $part) } else { "{0}: processor at {1:n0}%" -f $part, $b }
}

function Invoke-Measure($what) {
    $log = Join-Path $tmp "$what.txt"
    $p = Start-Process (Join-Path $bin 'measure.exe') $what -PassThru -WindowStyle Hidden -RedirectStandardError $log
    [void]$p.Handle; $p.WaitForExit()
    if ($p.ExitCode -ne 0) { throw "measure.exe $what`: $(Get-Content $log -Tail 1)" }
    Get-Content $log
}

# The window is driven with messages of its own: the mouse, the keyboard and the clipboard of the PC aren't used.
# Reading the window with UI Automation makes its memory grow. A first session, which isn't counted, does it and writes down
# where each thing was and how long it took to appear; the others repeat that without looking.
$trail = New-Object Collections.Generic.List[object]; $script:step = -1
function Get-All { $root.FindAll('Descendants', [Windows.Automation.Condition]::TrueCondition) }
function Press($name, $which = 0) {
    if ($step -ge 0) { $l = $trail[$step]; $script:step++ } else {
        $e = @(Get-All | Where-Object { $_.Current.Name -like $name -and $_.Current.ControlType.ProgrammaticName -ne 'ControlType.Text' })[$which]
        if (-not $e) { throw "'$name' isn't in the window" }
        $b = $e.Current.BoundingRectangle; $q = New-Object Bench+Pt; $q.x = $b.X + $b.Width / 2; $q.y = $b.Y + $b.Height / 2
        [void][Bench]::ScreenToClient([Bench]::Handle, [ref]$q); $l = [IntPtr](($q.y -shl 16) -bor ($q.x -band 0xffff)); $trail.Add($l)
    }
    foreach ($m in @(0x200, 0), @(0x201, 1), @(0x202, 0)) { [void][Bench]::PostMessageW([Bench]::Handle, $m[0], [IntPtr]$m[1], $l) }
    Start-Sleep -Milliseconds 400
}
function Send-Key($k) { [void][Bench]::PostMessageW([Bench]::Handle, 0x100, [IntPtr]$k, [IntPtr]1); [void][Bench]::PostMessageW([Bench]::Handle, 0x101, [IntPtr]$k, [IntPtr]0xC0000001L) }
function Wait-Text($pattern) {
    if ($step -ge 0) { Start-Sleep -Milliseconds $trail[$step]; $script:step++; return }
    $t = [Diagnostics.Stopwatch]::StartNew()
    while ($t.Elapsed.TotalSeconds -lt 60) {
        foreach ($e in Get-All) { if ($e.Current.Name -match $pattern) { $trail.Add(1000 + 2 * [int]$t.ElapsedMilliseconds); return } }
        Start-Sleep -Milliseconds 100
    }
    throw "'$pattern' never appeared"
}
function Add-Memory($what, $wait = 2) {
    if ($step -lt 0) { return }
    Start-Sleep $wait; [Bench]::App.Refresh()
    Add-Value $what 'MB private' ([Bench]::App.PrivateMemorySize64 / 1MB); Add-Value $what 'MB working set' ([Bench]::App.WorkingSet64 / 1MB)
}

# `$large` is the engine whose two large databases are compared.
function Write-Settings($folder, $full, $large) {
    [void](New-Item -ItemType Directory $folder -Force)
    $servers = @(
        @{ id = 9001; name = 'sql-server-1'; engine = 'SqlServer'; host = '127.0.0.1'; port = '14333'; user = 'sa'; trust = $true; environment = 'Development' }
        @{ id = 9003; name = 'oracle-1'; engine = 'Oracle'; host = '127.0.0.1'; port = '15219'; user = 'SYSTEM'; service = 'FREEPDB1'; trust = $true; environment = 'Development' }
        @{ id = 9002; name = 'postgres-1'; engine = 'Postgres'; host = '127.0.0.1'; port = '54329'; user = 'postgres'; trust = $true; environment = 'Development' })
    $dbs = @(1..30 | ForEach-Object { @{ server = 9001; name = 'measure_{0:00}' -f $_; include = $true } })
    $server = 9001; $first = 'measure_01'
    if ($large) { $server = $large.id; $first = $large.first; $dbs = @($large.dbs | ForEach-Object { @{ server = $server; name = $_; include = $true } }) }
    $c = @{ version = 2; id = 'measure'; next_id = 9010; servers = $servers; lists = @(@{ name = 'Main list'; dbs = $dbs }); list = 0; files = @(); parallel = 6; row_limit = 0 }
    if ($full) {
        [IO.File]::WriteAllText("$folder\amounts.sql", "UPDATE orders SET amount = amount + 1 WHERE customer_id <= 50;`nINSERT INTO notes (order_id, note) SELECT id, 'checked' FROM orders WHERE customer_id = 1;`nDELETE FROM notes WHERE note = 'checked';`nSELECT status, COUNT(*) AS orders, SUM(amount) AS total FROM orders GROUP BY status;")
        $c.files = @(@{ path = "$folder\amounts.sql"; include = $true; only = 0 })
        $c.query = 0
        $c.queries = @(1..$cycles | ForEach-Object { [IO.File]::WriteAllText("$folder\rows $_.sql", 'SELECT * FROM all_orders'); @{ name = "rows $_"; server = $server; db = $first; path = "$folder\rows $_.sql" } })
    }
    [IO.File]::WriteAllText("$folder\config.json", (ConvertTo-Json $c -Depth 6 -Compress))
}

function Measure-Openings {
    Wait-Calm 'opening'
    $env:BMSQL_CONFIG = Join-Path $tmp 'opening'; Write-Settings $env:BMSQL_CONFIG $false
    for ($i = 0; $i -lt $copies; $i++) {
        $copy = Join-Path $tmp "BloodMultiSQL-$i.exe"; Copy-Item $app $copy
        Start-Sleep 1; Add-Value 'opening, a new copy' 'ms' ([Bench]::Open($copy)); Start-Sleep 1; [void][Bench]::Close(); Remove-Item $copy
    }
    for ($i = 0; $i -le $starts; $i++) {
        Start-Sleep 1; $ms = [Bench]::Open($app); if ($i -gt 0) { Add-Value 'opening, the following times' 'ms' $ms }
        Start-Sleep 1; [void][Bench]::Close()
    }
}

function Add-Peak($what) {
    [Bench]::Unwatch(); if ($step -lt 0) { return }
    Add-Value $what 'MB private' ([Bench]::PeakPrivate / 1MB); Add-Value $what 'MB working set' ([Bench]::PeakSet / 1MB)
}

# Session 0 is the one that looks at the window.
function Measure-Memory($n) {
    $env:BMSQL_CONFIG = Join-Path $tmp "session-$n"; Write-Settings $env:BMSQL_CONFIG $true
    [void][Bench]::Open($app)
    if ($n -gt 0) { $script:step = 0 } else { Start-Sleep 2; $script:root = [Windows.Automation.AutomationElement]::FromHandle([Bench]::Handle) }
    Add-Memory 'just opened' 5
    Press 'Server sql-server-1*'; Wait-Text '^Database measure_01'; Press 'Database measure_01,*'; Wait-Text '^Tables,'
    Add-Memory 'with the explorer loaded'
    Press 'Run on many databases'
    for ($i = 1; $i -le $cycles; $i++) {
        [Bench]::Watch(); Press 'Validate'; Wait-Text '^Ready to run$'; Add-Peak 'peak validating 30 databases, 6 at once'
        Add-Memory "after validation $i"
    }
    [Bench]::Watch(); Press 'Run'; Wait-Text '^Run and apply changes$'; Press 'Run' -1; Wait-Text '^30 databases committed'; Add-Peak 'peak running on 30 databases, 6 at once'
    Add-Memory 'after the run'
    Press 'Explore'
    for ($i = 1; $i -le $cycles; $i++) {
        Press 'SQL editor'; Send-Key 0x74; Wait-Text '50,000 rows'
        Add-Memory "with 50,000 rows, time $i"
        Press "Close rows $i*"
        Add-Memory "after closing them, time $i"
    }
    Add-Memory '30 seconds later' 30
    if (-not [Bench]::Close()) { Write-Warning 'The application had to be ended.' }
    # What was done is confirmed by the histories that the application saves.
    $rows = [regex]::Matches((Get-Content "$env:BMSQL_CONFIG\queries.json" -Raw), '"rows":\s*50000\b').Count
    $runs = @(Get-ChildItem "$env:BMSQL_CONFIG\runs" -Filter *.details.json).Count
    if ($rows -ne $cycles -or $runs -ne 1) { throw "session $n`: $rows queries of 50,000 rows instead of $cycles, and $runs runs instead of 1" }
}

# The two large databases of an engine, and its 50,000 rows. Session 0 is the one that looks at the window, as in Measure-Memory.
$larges = @(
    @{ name = 'SQL Server'; id = 9001; server = 'sql-server-1'; first = 'measure_01'; dbs = @('measure_large_1', 'measure_large_2') }
    @{ name = 'Oracle'; id = 9003; server = 'oracle-1'; first = 'BM_1'; dbs = @('BM_2', 'BM_3') })
function Measure-Large($e, $n) {
    $env:BMSQL_CONFIG = Join-Path $tmp "large-$($e.id)-$n"; Write-Settings $env:BMSQL_CONFIG $true $e
    [void][Bench]::Open($app)
    if ($n -gt 0) { $script:step = 0 } else { $script:step = -1; $trail.Clear(); Start-Sleep 2; $script:root = [Windows.Automation.AutomationElement]::FromHandle([Bench]::Handle) }
    Add-Memory "$($e.name): just opened" 5
    # The tree only has the databases that fit in the window: with the list of the project, the large ones do.
    Press "Server $($e.server)*"; Wait-Text '^Databases shown'; Press 'Databases shown*'; Press 'Only those of Main list*'; Wait-Text "^Database $($e.dbs[0])"; Press "Database $($e.dbs[0]),*"; Wait-Text '^Tables,'
    Add-Memory "$($e.name): with a large database open in Explore"
    for ($i = 1; $i -le $cycles; $i++) {
        Press 'SQL editor'; Send-Key 0x74; Wait-Text '50,000 rows'
        if ($i -in 1, $cycles) { Add-Memory "$($e.name): with 50,000 rows, time $i" }
        Press "Close rows $i*"
    }
    Add-Memory "$($e.name): after closing them"
    Press 'Run on many databases'
    [Bench]::Watch(); Press 'Compare structures' -1; Wait-Text '^Difference 1 of'; Add-Peak "$($e.name): peak comparing two large databases"
    Add-Memory "$($e.name): with the comparison on screen"
    if (-not [Bench]::Close()) { Write-Warning 'The application had to be ended.' }
    $rows = [regex]::Matches((Get-Content "$env:BMSQL_CONFIG\queries.json" -Raw), '"rows":\s*50000\b').Count
    if ($rows -ne $cycles) { throw "large $($e.name) $n`: $rows queries of 50,000 rows instead of $cycles" }
}

if (Get-Process blood, clang, lld-link -ErrorAction SilentlyContinue) { throw 'Something is compiling: wait until it ends.' }
$password = (@(Get-Content (Join-Path $PSScriptRoot '.env')) -match '^BMSQL_PWD=')[0].Substring(10)
$creds = @('BloodMultiSQL/measure/9001', 'BloodMultiSQL/measure/9002', 'BloodMultiSQL/measure/9003')
foreach ($c in $creds) { if ([Bench]::Has($c)) { throw "There is already a password named $c in Credential Manager. Delete it to measure." } }
"The window of the application is going to open and close about $($starts + $copies + $sessions * 3 + 4) times, for about half an hour. It doesn't use your mouse or your keyboard, but it may come to the front. For good numbers, don't use the PC meanwhile."
$before = @{}; foreach ($k in 'BMSQL_CONFIG', 'BMSQL_LANG', 'BMSQL_THEME', 'BMSQL_PWD') { $before[$k] = [Environment]::GetEnvironmentVariable($k) }
[void](New-Item -ItemType Directory $tmp); [void](New-Item -ItemType Directory $out -Force)
try {
    $env:BMSQL_LANG = 'en'; $env:BMSQL_THEME = 'light'
    $env:BMSQL_PWD = $password
    [Bench]::Save($creds[0], 'sa', $password, 'SQL Server|127.0.0.1|14333|false|sa|true'); [Bench]::Save($creds[1], 'postgres', $password, 'PostgreSQL|127.0.0.1|54329|false|postgres|true'); [Bench]::Save($creds[2], 'SYSTEM', $password, 'Oracle|127.0.0.1|15219/freepdb1|false|SYSTEM|true')
    'Creating the databases'; [void](Invoke-Measure 'prepare')
    Measure-Openings
    Wait-Calm 'running and querying'
    $versions = @()
    foreach ($l in Invoke-Measure 'run') {
        $f = $l -split "`t"
        if ($f[0] -eq 'version') { $versions += "$($f[1]) $($f[2])" }
        elseif ($f.Count -eq 5) { Add-Value ("{0}: {1}{2}" -f $f[0], $f[1], $(if ($f[1] -in 'validate', 'run') { $(if ($f[2] -eq '1') { ', 1 database' } elseif ($f[3] -eq '1') { ", $($f[2]) databases, one by one" } else { ", $($f[2]) databases, $($f[3]) at once" }) })) 'ms' $f[4] }
    }
    Wait-Calm 'memory'
    for ($i = 0; $i -le $sessions; $i++) { if ($i) { "Memory, session $i of $sessions" } else { 'Memory, looking for where each thing is' }; Measure-Memory $i }
    foreach ($e in $larges) { for ($i = 0; $i -le $sessions; $i++) { "Large databases, $($e.name), $i of $sessions"; Measure-Large $e $i } }
} finally {
    [Bench]::Unwatch(); if ([Bench]::App -and -not [Bench]::App.HasExited) { [Bench]::App.Kill(); [void][Bench]::App.WaitForExit(5000) }
    foreach ($c in $creds) { [void][Bench]::CredDeleteW($c, 1, 0) }
    try { [void](Invoke-Measure 'drop') } catch { Write-Warning $_ }
    foreach ($k in $before.Keys) { [Environment]::SetEnvironmentVariable($k, $before[$k]) }
    Remove-Item $tmp -Recurse -Force -ErrorAction SilentlyContinue
}

# Only what matters for the numbers: nothing that identifies the PC or its user.
$cpu = Get-CimInstance Win32_Processor | Select-Object -First 1; $os = Get-CimInstance Win32_OperatingSystem
$drivers = foreach ($d in 'ODBC Driver 18 for SQL Server', 'PostgreSQL Unicode(x64)') { $f = (Get-ItemProperty "HKLM:\SOFTWARE\ODBC\ODBCINST.INI\$d").Driver; "$d $((Get-Item $f).VersionInfo.FileVersion)" }
$oracle = Get-ItemProperty 'HKLM:\SOFTWARE\ODBC\ODBCINST.INI\Oracle in *' | Select-Object -First 1
$drivers = @($drivers) + "$($oracle.PSChildName) $((Get-Item ($oracle.Driver -split "`0")[0]).VersionInfo.FileVersion)"
$disk = Get-PhysicalDisk | ForEach-Object { "$($_.MediaType) $($_.BusType)" } | Select-Object -Unique
$summary = @(
    "- Date: $(Get-Date -Format 'yyyy-MM-dd')"
    "- Processor: $($cpu.Name.Trim()), $($cpu.NumberOfCores) cores and $($cpu.NumberOfLogicalProcessors) threads"
    "- Memory: $([math]::Round((Get-CimInstance Win32_PhysicalMemory | Measure-Object Capacity -Sum).Sum / 1GB)) GB. Disk: $($disk -join ', ')"
    "- Windows: $($os.Caption -replace '^Microsoft ', '') $($os.Version)"
    "- Servers: $($versions -join ', '), in containers on this PC"
    "- Drivers: $($drivers -join ', ')"
    "- BloodMultiSQL.exe: $('{0:n1}' -f ((Get-Item $app).Length / 1MB)) MB"
    ''
    '| What | Unit | Median | Minimum | Maximum | Times |'
    '| --- | --- | ---: | ---: | ---: | ---: |')
$groups = [ordered]@{}
foreach ($x in $raw) { $k = "$($x.what)|$($x.unit)"; if (-not $groups.Contains($k)) { $groups[$k] = @() }; $groups[$k] += $x }
foreach ($g in $groups.Values) {
    $v = @($g.value | Sort-Object); $n = $v.Count; $m = ($v[[math]::Floor(($n - 1) / 2)] + $v[[math]::Floor($n / 2)]) / 2
    $summary += '| {0} | {1} | {2:n1} | {3:n1} | {4:n1} | {5} |' -f $g[0].what, $g[0].unit, $m, $v[0], $v[-1], $n
}
$raw | ForEach-Object { "$($_.what)`t$($_.unit)`t$([math]::Round($_.value, 3))" } | Set-Content (Join-Path $out 'raw.tsv') -Encoding UTF8
$summary | Set-Content (Join-Path $out 'results.md') -Encoding UTF8
$summary
