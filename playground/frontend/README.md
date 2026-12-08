# Qumulus Playground Frontend

The React, TypeScript, Vite, and Monaco interface provides a Qumulus 1.0
editor with a Visual Studio-inspired dark theme, browser-local source saving,
an output/diagnostics panel, and separate interpreter and AOT actions.
The editor also colors methods, parameters, and local variables using
source-level syntax analysis; this highlighting does not depend on the binder.

The two actions POST to the companion API with `{ "source", "language",
"languageVersion", "target" }`:

- `POST /api/run`
- `POST /api/compile`

Set `VITE_PLAYGROUND_API_URL` to the API base URL. If it is unset or the API is
unavailable, the UI reports a diagnostic instead of presenting a simulated
run or build result.

## Deploy the editor to Vercel

Create a Vercel project with the root directory set to `playground/frontend`.
The included `vercel.json` builds the Vite app to `dist` and routes SPA paths
to `index.html`. The editor and syntax highlighting work without an API.

The current compiler API is a local Windows service that uses private Qucif
compiler/runtime files and binds to `127.0.0.1`. It is not a Vercel Function
and must not be exposed publicly as-is. Do not set the Vercel API URL to
`http://127.0.0.1:8787`: from a deployed page that address refers to each
visitor's computer. Public Run and AOT support requires a separately deployed,
secured compiler service and a Vercel `VITE_PLAYGROUND_API_URL` pointing to it.
Until then, the Vercel deployment hosts the editor only.

## Scripts

```bash
npm install
npm run dev
npm run build
```
