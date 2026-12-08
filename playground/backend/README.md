# Local Playground API

The API binds only to `127.0.0.1`. It runs the configured local compiler tools
without a shell and accepts only Qumulus or Qucif source for Windows x64.

## Configure and start

Set the environment variables shown in `.env.example` in the same PowerShell
session, then start the server:

```powershell
$env:QUMULUS_CLI = "D:\path\to\Qumulus.CLI.exe"
$env:QUMULUS_QUCIF_CLI = "D:\path\to\Qucif.CLI.exe"
$env:QUMULUS_RUNTIME_PROJECT = "D:\path\to\Qucif.Runtime.sslang"
$env:QUMULUS_QIC_INTERPRETER = "D:\path\to\QICInterpreterBinaryTest.exe"
$env:QUCIF_CLI = $env:QUMULUS_QUCIF_CLI
$env:QUCIF_PLAYGROUND_TEMPLATE = "D:\path\to\Qucif.Playground.sslang"
$env:QIC_INTERPRETER = $env:QUMULUS_QIC_INTERPRETER
npm start
```

Set `RUNTIME_DLL_DIR` if the private runtime DLLs are not beside the compiler
executables. The Qucif project template is local-only; it is not included in
this repository because the `.sslang` project format is proprietary.

Configure the frontend with `VITE_PLAYGROUND_API_URL=http://127.0.0.1:8787`.
The Qucif editor uses a fixed `Run()` entry at
`QucifPlayground:::Program:::Run`. Qucif Run Interpreter requests compile to
QIC and execute through the configured interpreter; Qucif AOT requests compile
to a Windows x64 executable.

The API limits source requests to 1 MiB, enforces a compiler timeout, and
serves generated artifacts through short-lived in-memory download IDs.

## Public deployment

This service is intentionally local-only. It has no authentication, binds to
`127.0.0.1`, and launches configured native compiler tools. Do not expose it
to the public internet or deploy it as a Vercel Function. Vercel can host the
static frontend; public compilation requires a separate secured service with
isolated workers and an API URL configured in the frontend.
