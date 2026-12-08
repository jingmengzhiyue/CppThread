param(
    [Parameter(Mandatory)]
    [ValidateSet('probe', 'run')]
    [string]$Mode,
    [string]$Client = 'D:/Env/instantclient_11_2',
    [string]$UdlA = 'build/oracle-a.udl',
    [string]$UdlB = 'build/oracle-b.udl',
    [pscredential]$Credential
)

$ErrorActionPreference = 'Stop'
$root = (Resolve-Path -LiteralPath "$PSScriptRoot/../..").Path
Set-Location -LiteralPath $root
$exe = Join-Path $root 'build/08_oracle.exe'
if (!(Test-Path -LiteralPath $exe -PathType Leaf)) {
    throw 'Run make 08 to build the demo first.'
}

$hasA = Test-Path -LiteralPath $UdlA -PathType Leaf
$hasB = Test-Path -LiteralPath $UdlB -PathType Leaf
if ($hasA -xor $hasB) {
    throw "Provide both UDL files or leave both absent for the Instant Client setup. Expected: $UdlA and $UdlB."
}
if (!$hasA -and ($UdlA -ne 'build/oracle-a.udl' -or $UdlB -ne 'build/oracle-b.udl')) {
    throw "The specified UDL files do not exist: $UdlA and $UdlB."
}

if (Test-Path -LiteralPath $Client -PathType Container) {
    $Client = (Resolve-Path -LiteralPath $Client).Path
    $env:PATH = "$Client;$env:PATH"
}

if ($hasA -and $hasB) {
    & $exe $Mode (Resolve-Path -LiteralPath $UdlA).Path (Resolve-Path -LiteralPath $UdlB).Path
    exit $LASTEXITCODE
}

$driver = Join-Path $Client 'sqora32.dll'
if (!(Test-Path -LiteralPath $driver -PathType Leaf)) {
    throw "32-bit Oracle ODBC driver not found at $driver. Set ORACLE_CLIENT or provide two UDL files."
}

if (!$Credential) {
    $user = Read-Host 'NERCAR user [fce]'
    if (!$user) { $user = 'fce' }
    $password = Read-Host 'NERCAR password' -AsSecureString
    $Credential = [pscredential]::new($user, $password)
}

$id = [guid]::NewGuid().ToString('N')
$dsn = 'Slidev' + $id.Substring(0, 12)
$dsnKey = "HKCU:/Software/ODBC/ODBC.INI/$dsn"
$dsnList = 'HKCU:/Software/ODBC/ODBC.INI/ODBC Data Sources'
$dir = Join-Path $root "build/oracle-$id"
$a = Join-Path $dir 'a.udl'
$b = Join-Path $dir 'b.udl'
$tns = Join-Path $dir 'tnsnames.ora'

try {
    New-Item -ItemType Directory -Path $dir | Out-Null
    'NERCAR=(DESCRIPTION=(ADDRESS=(PROTOCOL=TCP)(HOST=192.168.1.228)(PORT=1521))(CONNECT_DATA=(SERVICE_NAME=NERCAR)))' |
        Set-Content -LiteralPath $tns -Encoding ASCII
    $env:TNS_ADMIN = $dir

    # A temporary user DSN can load the driver directly from Instant Client.
    New-Item -Path $dsnKey -Force | Out-Null
    New-ItemProperty -LiteralPath $dsnKey -Name Driver -Value $driver | Out-Null
    New-ItemProperty -LiteralPath $dsnKey -Name ServerName -Value 'NERCAR' | Out-Null
    if (Test-Path -LiteralPath $dsnList) {
        New-ItemProperty -LiteralPath $dsnList -Name $dsn -Value 'Oracle in instantclient_11_2' | Out-Null
    }

    $user = $Credential.UserName.Replace('"', '""')
    $password = $Credential.GetNetworkCredential().Password.Replace('"', '""')
    $init = 'Provider=MSDASQL.1;Data Source={0};User ID="{1}";Password="{2}";' -f $dsn, $user, $password
    $udl = '[oledb]', '; Everything after this line is an OLE DB initstring', $init -join "`r`n"
    Set-Content -LiteralPath $a -Value $udl -Encoding Unicode
    Set-Content -LiteralPath $b -Value $udl -Encoding Unicode
    & $exe $Mode $a $b
    $code = $LASTEXITCODE
} finally {
    Remove-ItemProperty -LiteralPath $dsnList -Name $dsn -ErrorAction SilentlyContinue
    Remove-Item -LiteralPath $dsnKey -ErrorAction SilentlyContinue
    foreach ($file in $a, $b, $tns, $dir) {
        if (Test-Path -LiteralPath $file) { Remove-Item -LiteralPath $file }
    }
}
exit $code
