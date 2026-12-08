import { randomUUID } from "node:crypto";
import { createReadStream } from "node:fs";
import {
  copyFile,
  mkdir,
  mkdtemp,
  rm,
  stat,
  writeFile,
} from "node:fs/promises";
import { createServer } from "node:http";
import { tmpdir } from "node:os";
import path from "node:path";
import { spawn } from "node:child_process";

const host = "127.0.0.1";
const port = Number.parseInt(process.env.PORT ?? "8787", 10);
const timeoutMs = Number.parseInt(process.env.COMPILER_TIMEOUT_MS ?? "300000", 10);
const maxRequestBytes = 1024 * 1024;
const maxProcessOutputBytes = 1024 * 1024;
const artifactLimit = 50;
const artifactDirectory =
  process.env.PLAYGROUND_ARTIFACT_DIR ??
  path.join(tmpdir(), "QumulusPlaygroundArtifacts");
const allowedOrigins = new Set(
  (process.env.CORS_ORIGIN ??
    "http://127.0.0.1:5173,http://localhost:5173")
    .split(",")
    .map((origin) => origin.trim())
    .filter(Boolean),
);
const artifacts = new Map();

const qucifEntryPoint = "QucifPlayground:::Program:::Run";

class RequestError extends Error {
  constructor(status, code, message) {
    super(message);
    this.status = status;
    this.code = code;
  }
}

function setCorsHeaders(request, response) {
  const origin = request.headers.origin;
  if (!origin) {
    return true;
  }
  if (!allowedOrigins.has(origin)) {
    return false;
  }
  response.setHeader("Access-Control-Allow-Origin", origin);
  response.setHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
  response.setHeader("Access-Control-Allow-Headers", "Content-Type");
  response.setHeader("Vary", "Origin");
  return true;
}

function sendJson(response, status, value) {
  const body = JSON.stringify(value);
  response.writeHead(status, {
    "Content-Type": "application/json; charset=utf-8",
    "Content-Length": Buffer.byteLength(body),
    "Cache-Control": "no-store",
  });
  response.end(body);
}

async function readJson(request) {
  const chunks = [];
  let length = 0;
  for await (const chunk of request) {
    length += chunk.length;
    if (length > maxRequestBytes) {
      throw new RequestError(
        413,
        "REQUEST_TOO_LARGE",
        "Source exceeds the 1 MiB playground request limit.",
      );
    }
    chunks.push(chunk);
  }

  try {
    return JSON.parse(Buffer.concat(chunks).toString("utf8"));
  } catch {
    throw new RequestError(400, "INVALID_JSON", "Request body must be valid JSON.");
  }
}

function requireEnvironmentPath(name) {
  const value = process.env[name]?.trim();
  if (!value) {
    throw new RequestError(
      503,
      "COMPILER_NOT_CONFIGURED",
      `The local playground requires ${name} to be configured.`,
    );
  }
  return path.resolve(value);
}

function appendLimited(current, chunk) {
  if (Buffer.byteLength(current) >= maxProcessOutputBytes) {
    return current;
  }
  const remaining = maxProcessOutputBytes - Buffer.byteLength(current);
  return current + chunk.toString("utf8", 0, remaining);
}

function runProcess(executable, args, cwd, environment) {
  return new Promise((resolve, reject) => {
    let stdout = "";
    let stderr = "";
    let timedOut = false;
    const child = spawn(executable, args, {
      cwd,
      env: environment,
      windowsHide: true,
      shell: false,
      stdio: ["ignore", "pipe", "pipe"],
    });

    const timer = setTimeout(() => {
      timedOut = true;
      child.kill();
    }, timeoutMs);

    child.stdout.on("data", (chunk) => {
      stdout = appendLimited(stdout, chunk);
    });
    child.stderr.on("data", (chunk) => {
      stderr = appendLimited(stderr, chunk);
    });
    child.once("error", (error) => {
      clearTimeout(timer);
      reject(error);
    });
    child.once("close", (code) => {
      clearTimeout(timer);
      resolve({
        code,
        stdout,
        stderr,
        timedOut,
      });
    });
  });
}

function processEnvironment(executable, interpreterExecutable) {
  const toolDirectories = [
    path.dirname(executable),
    interpreterExecutable ? path.dirname(interpreterExecutable) : "",
    process.env.RUNTIME_DLL_DIR ?? "",
  ].filter(Boolean);
  const pathValue = process.env.PATH ?? "";
  return {
    ...process.env,
    PATH: [...toolDirectories, pathValue].join(path.delimiter),
  };
}

function sanitizeOutput(output, workspace) {
  let sanitized = output.replaceAll(workspace, "<temporary workspace>");
  for (const name of [
    "QUMULUS_CLI",
    "QUMULUS_QUCIF_CLI",
    "QUMULUS_RUNTIME_PROJECT",
    "QUCIF_CLI",
    "QIC_INTERPRETER",
    "QUCIF_PLAYGROUND_TEMPLATE",
  ]) {
    const value = process.env[name];
    if (value) {
      sanitized = sanitized.replaceAll(value, "<private tool path>");
    }
  }
  return sanitized.trim().slice(0, 12000);
}

function processFailure(result, workspace, language) {
  if (result.timedOut) {
    return new RequestError(
      504,
      "COMPILER_TIMEOUT",
      "Compilation exceeded the configured playground timeout.",
    );
  }
  const details = sanitizeOutput(
    `${result.stdout}\n${result.stderr}`,
    workspace,
  );
  return new RequestError(
    422,
    language === "qucif" ? "QUCIF_COMPILATION_FAILED" : "QUMULUS_COMPILATION_FAILED",
    details || `The ${language} compiler exited with code ${result.code ?? "unknown"}.`,
  );
}

async function createArtifact(sourcePath, name) {
  await mkdir(artifactDirectory, { recursive: true });
  const id = randomUUID();
  const destination = path.join(artifactDirectory, `${id}-${name}`);
  await copyFile(sourcePath, destination);
  artifacts.set(id, { path: destination, name });

  while (artifacts.size > artifactLimit) {
    const [oldestId, oldest] = artifacts.entries().next().value;
    artifacts.delete(oldestId);
    await rm(oldest.path, { force: true });
  }
  return { id, name };
}

async function compileQumulus(source, mode, workspace, outputDirectory) {
  const cli = requireEnvironmentPath("QUMULUS_CLI");
  const sourcePath = path.join(workspace, "Program.qm");
  await writeFile(sourcePath, source, "utf8");

  const result = await runProcess(
    cli,
    [mode, sourcePath, "--out", outputDirectory],
    workspace,
    processEnvironment(cli, process.env.QUMULUS_QIC_INTERPRETER),
  );
  if (result.code !== 0) {
    throw processFailure(result, workspace, "qumulus");
  }
  if (mode === "run") {
    return { output: result.stdout };
  }

  const executable = path.join(
    outputDirectory,
    "windows",
    "x64",
    "Program.exe",
  );
  if (!(await stat(executable).catch(() => null))) {
    throw new RequestError(
      500,
      "NATIVE_ARTIFACT_MISSING",
      "Qumulus compilation completed without producing the Windows x64 executable.",
    );
  }
  return { artifactPath: executable, artifactName: "Program.exe" };
}

async function compileQucif(source, mode, workspace, outputDirectory) {
  const cli = requireEnvironmentPath("QUCIF_CLI");
  const template = requireEnvironmentPath("QUCIF_PLAYGROUND_TEMPLATE");
  const interpreter =
    mode === "run" ? requireEnvironmentPath("QIC_INTERPRETER") : "";
  const projectPath = path.join(workspace, "QucifPlayground.sslang");
  await copyFile(template, projectPath);
  await writeFile(path.join(workspace, "Program.ss"), source, "utf8");

  const args = ["compile"];
  if (mode === "run") {
    args.push("--bytec");
  }
  args.push(
    projectPath,
    "--out",
    outputDirectory,
    "--configuration",
    "Release",
    "--mode",
    "dynamic",
    "--target-os",
    "Windows",
    "--target-architecture",
    "x64",
    "--output-type",
    "Executable",
    "--entry",
    qucifEntryPoint,
    "--name",
    "QucifPlayground",
  );

  const environment = processEnvironment(cli, interpreter);
  const compileResult = await runProcess(
    cli,
    args,
    workspace,
    environment,
  );
  if (compileResult.code !== 0) {
    throw processFailure(compileResult, workspace, "qucif");
  }

  if (mode === "run") {
    const libraryPath = path.join(
      outputDirectory,
      "QIC",
      "QucifPlayground.library",
    );
    if (!(await stat(libraryPath).catch(() => null))) {
      throw new RequestError(
        500,
        "QIC_ARTIFACT_MISSING",
        "Qucif compilation did not produce the QIC interpreter library.",
      );
    }
    const interpreterResult = await runProcess(
      interpreter,
      [libraryPath, qucifEntryPoint],
      path.dirname(interpreter),
      processEnvironment(interpreter, interpreter),
    );
    if (interpreterResult.code !== 0) {
      throw processFailure(interpreterResult, workspace, "qucif");
    }
    return {
      output: interpreterResult.stdout.replace(
        /QIC interpreter completed:[^\r\n]*(?:\r?\n)?/g,
        "",
      ),
    };
  }

  const executable = path.join(
    outputDirectory,
    "windows",
    "x64",
    "QucifPlayground.exe",
  );
  if (!(await stat(executable).catch(() => null))) {
    throw new RequestError(
      500,
      "NATIVE_ARTIFACT_MISSING",
      "Qucif compilation completed without producing the Windows x64 executable.",
    );
  }
  return { artifactPath: executable, artifactName: "QucifPlayground.exe" };
}

async function handleBuild(request, response, mode) {
  if (request.method !== "POST") {
    sendJson(response, 405, {
      success: false,
      message: "Only POST is supported for compiler requests.",
    });
    return;
  }

  let workspace;
  try {
    const body = await readJson(request);
    if (typeof body !== "object" || body === null || Array.isArray(body)) {
      throw new RequestError(
        400,
        "INVALID_REQUEST",
        "Request body must be a JSON object.",
      );
    }
    if (
      typeof body.source !== "string" ||
      body.source.trim().length === 0
    ) {
      throw new RequestError(
        400,
        "SOURCE_REQUIRED",
        "Request must include non-empty source text.",
      );
    }
    const language = body.language ?? "qumulus";
    if (language !== "qumulus" && language !== "qucif") {
      throw new RequestError(
        400,
        "UNSUPPORTED_LANGUAGE",
        "Language must be either 'qumulus' or 'qucif'.",
      );
    }
    if (body.target && body.target !== "windows-x64") {
      throw new RequestError(
        400,
        "UNSUPPORTED_TARGET",
        "The local playground currently supports Windows x64 only.",
      );
    }

    workspace = await mkdtemp(path.join(tmpdir(), "QumulusPlayground-"));
    const outputDirectory = path.join(workspace, "output");
    const result =
      language === "qucif"
        ? await compileQucif(body.source, mode, workspace, outputDirectory)
        : await compileQumulus(body.source, mode, workspace, outputDirectory);

    if (mode === "run") {
      sendJson(response, 200, {
        success: true,
        output: result.output,
      });
      return;
    }

    const artifact = await createArtifact(
      result.artifactPath,
      result.artifactName,
    );
    const address = server.address();
    const artifactUrl =
      `http://${host}:${typeof address === "object" ? address.port : port}` +
      `/api/artifacts/${artifact.id}`;
    sendJson(response, 200, {
      success: true,
      message: `AOT compilation completed for ${language} on Windows x64.`,
      artifactName: artifact.name,
      artifactUrl,
    });
  } catch (error) {
    const failure =
      error instanceof RequestError
        ? error
        : new RequestError(
            500,
            "PLAYGROUND_SERVICE_ERROR",
            "The local compiler service could not complete the request.",
          );
    sendJson(response, failure.status, {
      success: false,
      message: failure.message,
      diagnostics: [{ code: failure.code, message: failure.message }],
    });
  } finally {
    if (workspace && process.env.PLAYGROUND_KEEP_TEMP !== "1") {
      await rm(workspace, { recursive: true, force: true }).catch(() => {});
    }
  }
}

async function handleArtifact(request, response, id) {
  if (request.method !== "GET") {
    sendJson(response, 405, { success: false, message: "Only GET is supported." });
    return;
  }
  const artifact = artifacts.get(id);
  if (!artifact) {
    sendJson(response, 404, {
      success: false,
      message: "The requested artifact is not available in this server session.",
    });
    return;
  }

  response.writeHead(200, {
    "Content-Type": "application/octet-stream",
    "Content-Disposition": `attachment; filename="${artifact.name}"`,
    "Cache-Control": "no-store",
  });
  createReadStream(artifact.path).pipe(response);
}

const server = createServer((request, response) => {
  if (!setCorsHeaders(request, response)) {
    sendJson(response, 403, {
      success: false,
      message: "This origin is not allowed to use the local compiler service.",
    });
    return;
  }

  const url = new URL(request.url ?? "/", `http://${host}:${port}`);
  if (request.method === "OPTIONS") {
    response.writeHead(204);
    response.end();
    return;
  }
  if (url.pathname === "/api/run") {
    void handleBuild(request, response, "run");
    return;
  }
  if (url.pathname === "/api/compile") {
    void handleBuild(request, response, "compile");
    return;
  }
  const artifactMatch = /^\/api\/artifacts\/([0-9a-f-]{36})$/i.exec(
    url.pathname,
  );
  if (artifactMatch) {
    void handleArtifact(request, response, artifactMatch[1]);
    return;
  }
  if (url.pathname === "/health") {
    sendJson(response, 200, { success: true, host, port });
    return;
  }
  sendJson(response, 404, { success: false, message: "Route not found." });
});

server.listen(port, host, () => {
  console.log(`Qumulus local playground API listening on http://${host}:${port}`);
});
