# Qumulus Playground Deployment Architecture & Templates

> **Status:** Phase 0 (Preparation Only) — Documents planned hosting options and configuration templates. **No live compiler or fake compiler is deployed.**

## 1. Three-Tier Deployment Topology

Because Qumulus has a public frontend/API and a **proprietary** native compiler backend, deployment is split into three isolated tiers:

```text
[ Public Browser ]
       |
       v
[ 1. Public Frontend ]  (Static SPA: React + TypeScript + Vite + Monaco)
       |  HTTPS (REST / JSON)
       v
[ 2. Public Backend API ]  (Stateless API gateway, rate limiting, validation)
       |  mTLS / WireGuard / Private VPC + Auth Token
       v
[ 3. Private Compiler Service ]  (Closed-source host with QLR/QIC/LLVM/Runtime)
```

### Tier 1 — Public Frontend (`playground/frontend`)
- **Recommended Hosting:** Cloudflare Pages, Vercel, or Netlify (static CDN hosting).
- **Contents:** Public React + Vite bundle only. Zero compiler binaries or secrets.
- **Configuration:** `VITE_PLAYGROUND_API_URL` pointing to Tier 2.

### Tier 2 — Public Backend API (`playground/backend`)
- **Recommended Hosting:** Fly.io, Railway, Render, or Cloudflare Workers / Cloud Run.
- **Responsibilities:**
  - Request validation and payload size limits.
  - Rate limiting and abuse protection.
  - Optional public-frontend parsing/binding pre-check (Phase 5).
  - Authenticated forwarding to Tier 3 via `COMPILER_SERVICE_URL` and `COMPILER_SERVICE_TOKEN` (stored strictly in deployment secrets, never committed).
- **Security Rules:** Must never log or expose proprietary compiler paths, headers, or internal stack traces in HTTP responses.

### Tier 3 — Private Compiler Service (Closed Source, Outside This Repo)
- **Recommended Hosting:** Dedicated private VM / isolated container host (e.g., Windows Server or Linux container with verified private toolchain, Hetzner / AWS EC2 / Azure VM / self-hosted private runner) accessible **only** over a private network (WireGuard / Tailscale / VPC / mTLS) from Tier 2.
- **Sandboxing Requirements:**
  - Ephemeral per-request working directories cleaned up immediately after compilation/execution.
  - Strict CPU, memory, disk, and wall-clock timeouts (e.g., cgroups / job objects).
  - Network-isolated execution for compiled user programs.
- **Boundary Guarantee:** Private binaries (`Qucif.CLI`, LLVM, Quartzen runtime) remain strictly on Tier 3 and are never published to GitHub or served to clients.

## 2. Configuration Templates

Template files included in this repository (safe placeholders only, no real secrets):
- `playground/frontend/.env.example` — Frontend API URL variable.
- `playground/backend/.env.example` — Backend port, CORS origin, rate limit, and private compiler service endpoint placeholders.
- `.github/workflows/ci.yml` — Public CI verification template (placeholder checks for Phase 0; real frontend/language checks added in Phase 2+).

## 3. Open Deployment Prerequisites

1. Verify whether the private compiler toolchain will run on a Windows VM or be cross-built/validated on Linux for containerized hosting (see `docs/COMPILER-INTEGRATION.md`).
2. Define the exact HTTP/JSON compile request/response schema in Phase 4/5 before implementing Tier 2 and Tier 3 services.
