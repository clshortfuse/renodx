#requires -Version 7.3
param([Parameter(Mandatory)][string]$Bridge)

$ErrorActionPreference = 'Stop'
$name = 'renodx-devkit-mcp-test-' + [guid]::NewGuid()
$pipe = [IO.Pipes.NamedPipeServerStream]::new($name, 'InOut', 1, 'Byte', 'Asynchronous')
$connected = $pipe.WaitForConnectionAsync()
$start = [Diagnostics.ProcessStartInfo]::new((Resolve-Path $Bridge).Path, "--pipe $name --wait-ms 1000")
$start.UseShellExecute = $false
$start.RedirectStandardInput = $true
$start.RedirectStandardOutput = $true
$app = [Diagnostics.Process]::Start($start)

function Send-Frame($frame) {
    $app.StandardInput.WriteLine(($frame | ConvertTo-Json -Compress -Depth 8))
    $app.StandardInput.Flush()
}

function Read-Reply {
    $line = $app.StandardOutput.ReadLineAsync()
    if (!$line.Wait(3000)) { throw 'Timed out waiting for a stdio reply' }
    $line.Result | ConvertFrom-Json
}

function Read-Bytes([int]$size) {
    $bytes = [byte[]]::new($size)
    $timeout = [Threading.CancellationTokenSource]::new(3000)
    try {
        $null = $pipe.ReadExactlyAsync($bytes, $timeout.Token).AsTask().GetAwaiter().GetResult()
    } finally {
        $timeout.Dispose()
    }
    return ,$bytes
}

function Read-Backend {
    $header = Read-Bytes 24
    if ([BitConverter]::ToUInt32($header, 0) -ne 0x49584452) { throw 'Invalid IPC header' }
    $tag = Read-Bytes ([BitConverter]::ToUInt32($header, 16))
    $body = Read-Bytes ([BitConverter]::ToUInt32($header, 20))
    @{ header = $header; tag = $tag; message = ([Text.Encoding]::UTF8.GetString($body) | ConvertFrom-Json) }
}

try {
    Send-Frame @{ jsonrpc='2.0'; id=1; method='initialize'; params=@{
        protocolVersion='2025-06-18'; capabilities=@{}; clientInfo=@{ name='serial-test'; version='1' }
    } }
    if (!(Read-Reply).result) { throw 'Frontend initialization failed' }
    Send-Frame @{ jsonrpc='2.0'; method='notifications/initialized' }
    Send-Frame @{ jsonrpc='2.0'; id=42; method='tools/call'; params=@{ name='devkit_snapshot_summary'; arguments=@{} } }
    if (!$connected.Wait(3000)) { throw 'No backend connection' }
    $hello = Read-Backend
    if ($hello.message.method -ne 'initialize') { throw 'Missing backend initialization' }
    $response = @{ jsonrpc='2.0'; id=$hello.message.id; result=@{
        protocolVersion=$hello.message.params.protocolVersion; capabilities=@{ tools=@{} }; serverInfo=@{ name='serial-test'; version='1' }
    } }
    $payload = [Text.Encoding]::UTF8.GetBytes(($response | ConvertTo-Json -Compress -Depth 8))
    $hello.header[6] = 1 # IPC response, retaining the transport request ID.
    [BitConverter]::GetBytes([uint32]$payload.Length).CopyTo($hello.header, 20)
    foreach ($bytes in $hello.header, $hello.tag, $payload) { $pipe.Write($bytes, 0, $bytes.Length) }
    if ((Read-Backend).message.method -ne 'notifications/initialized') { throw 'Unexpected handshake' }
    $call = (Read-Backend).message
    if ($call.method -ne 'tools/call') { throw 'Missing backend tool call' }

    # Withhold the backend reply. The second call must never reach this pipe.
    Send-Frame @{ jsonrpc='2.0'; id=43; method='tools/call'; params=@{ name='devkit_list_draws'; arguments=@{} } }
    $busy = Read-Reply
    if ($busy.id -ne 43 -or $busy.error.code -ne -32001) { throw 'Overlapping call was not rejected as busy' }
    Send-Frame @{ jsonrpc='2.0'; method='notifications/cancelled'; params=@{ requestId=43 } }
    Send-Frame @{ jsonrpc='2.0'; id=44; method='ping' }
    $pong = Read-Reply
    if ($pong.id -ne 44 -or !$pong.result) { throw 'Ping did not respond' }
    Send-Frame @{ jsonrpc='2.0'; method='notifications/cancelled'; params=@{ requestId=42 } }
    $cancel = (Read-Backend).message
    if ($cancel.method -ne 'notifications/cancelled' -or $cancel.params.requestId -ne $call.id) {
        throw 'Cancellation did not identify the active backend request'
    }

    # Observe backend disconnect before closing stdin, so EOF cannot satisfy the cancellation check.
    $timeout = [Threading.CancellationTokenSource]::new(3000)
    try {
        if ($pipe.ReadAsync([byte[]]::new(1), 0, 1, $timeout.Token).GetAwaiter().GetResult() -ne 0) {
            throw 'Unexpected data after cancellation'
        }
    } finally {
        $timeout.Dispose()
    }
    $app.StandardInput.Close()
    if (!$app.WaitForExit(3000) -or $app.ExitCode -ne 0) { throw 'Bridge did not exit cleanly' }
    if ($app.StandardOutput.ReadToEnd().Trim()) { throw 'Cancelled call returned a response' }
} finally {
    $pipe.Dispose()
    if (!$app.HasExited) { Stop-Process -Id $app.Id; $app.WaitForExit() }
    $app.Dispose()
}
