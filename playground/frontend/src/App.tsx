import { useEffect, useState } from "react";
import Editor from "@monaco-editor/react";
import type { editor as MonacoEditor } from "monaco-editor";
import { registerQucifLanguage } from "./qucifLanguage";
import { registerQumulusLanguage } from "./qumulusLanguage";
import "./App.css";

const SOURCE_KEYS = {
  qumulus: "qumulus-playground-source",
  qucif: "qucif-playground-source",
} as const;
const LANGUAGE_KEY = "qumulus-playground-language";
const PLAYGROUND_API_BASE_URL = import.meta.env.VITE_PLAYGROUND_API_URL?.trim();
const DEFAULT_SOURCES = {
  qumulus: `unit Main

import Qumulus.Standard.IO

int Add(int left, int right):
    return left + right

action Main():
    result := Add(20, 22)
    PrintLine("The answer is " + result.ToString())
`,
  qucif: `unit QucifPlayground [
Require Quartzen:::Logging;

public invariant class Program [
  public invariant action Run() [
    Shell:::LogLine("Hello from Qucif!");
  ]
  ::
]
]
`,
};

type ActionMode = "interpreter" | "aot";
type SourceLanguage = keyof typeof DEFAULT_SOURCES;
type PanelTab = "output" | "diagnostics";

interface PlaygroundDiagnostic {
  code: string;
  message: string;
}

interface ApiResponse {
  success?: boolean;
  output?: string;
  message?: string;
  artifactUrl?: string;
  artifactName?: string;
  diagnostics?: unknown;
}

function isRecord(value: unknown): value is Record<string, unknown> {
  return typeof value === "object" && value !== null;
}

function getDiagnostics(value: unknown): PlaygroundDiagnostic[] {
  if (!Array.isArray(value)) {
    return [];
  }

  return value.map((item, index) => {
    if (isRecord(item)) {
      return {
        code: typeof item.code === "string" ? item.code : `DIAGNOSTIC_${index + 1}`,
        message:
          typeof item.message === "string"
            ? item.message
            : "The compiler returned a diagnostic without a message.",
      };
    }

    return {
      code: `DIAGNOSTIC_${index + 1}`,
      message: String(item),
    };
  });
}

export function App() {
  const [language, setLanguage] = useState<SourceLanguage>(() =>
    localStorage.getItem(LANGUAGE_KEY) === "qucif" ? "qucif" : "qumulus",
  );
  const [sources, setSources] = useState<Record<SourceLanguage, string>>(() => ({
    qumulus:
      localStorage.getItem(SOURCE_KEYS.qumulus) ?? DEFAULT_SOURCES.qumulus,
    qucif: localStorage.getItem(SOURCE_KEYS.qucif) ?? DEFAULT_SOURCES.qucif,
  }));
  const source = sources[language];
  const [busyMode, setBusyMode] = useState<ActionMode | null>(null);
  const [activeTab, setActiveTab] = useState<PanelTab>("output");
  const [outputLines, setOutputLines] = useState<string[]>([
    "Ready. Choose Run Interpreter or AOT Compile to send this program to the playground service.",
  ]);
  const [diagnostics, setDiagnostics] = useState<PlaygroundDiagnostic[]>([]);
  const [target, setTarget] = useState("windows-x64");
  const [artifact, setArtifact] = useState<{
    url: string;
    name: string;
  } | null>(null);
  const [cursorPosition, setCursorPosition] = useState({ line: 1, column: 1 });
  const [lastAction, setLastAction] = useState("No build started");

  useEffect(() => {
    localStorage.setItem(SOURCE_KEYS.qumulus, sources.qumulus);
    localStorage.setItem(SOURCE_KEYS.qucif, sources.qucif);
  }, [sources]);

  useEffect(() => {
    localStorage.setItem(LANGUAGE_KEY, language);
  }, [language]);

  const runAction = async (mode: ActionMode) => {
    const apiBase = PLAYGROUND_API_BASE_URL;
    if (!apiBase) {
      setActiveTab("diagnostics");
      setDiagnostics([
        {
          code: "PLAYGROUND_API_NOT_CONFIGURED",
          message:
            "Set VITE_PLAYGROUND_API_URL to the playground API before running or compiling.",
        },
      ]);
      setLastAction("Service not configured");
      return;
    }

    setBusyMode(mode);
    setActiveTab("output");
    setDiagnostics([]);
    setArtifact(null);
    setOutputLines([
      mode === "aot"
        ? `Submitting ${language} source for Windows x64 compilation...`
        : `Submitting ${language} source to the interpreter...`,
    ]);

    try {
      const base = apiBase.replace(/\/+$/, "");
      const endpoint = mode === "aot" ? "/api/compile" : "/api/run";
      const response = await fetch(`${base}${endpoint}`, {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({
          source,
          language,
          languageVersion: language === "qumulus" ? "1.0" : "2.0",
          target,
        }),
      });

      let payload: unknown;
      try {
        payload = await response.json();
      } catch {
        throw new Error(
          `The playground service returned an invalid response (HTTP ${response.status}).`,
        );
      }

      const result = isRecord(payload) ? (payload as ApiResponse) : null;
      const returnedDiagnostics = getDiagnostics(result?.diagnostics);
      if (!response.ok || result?.success === false) {
        setDiagnostics(
          returnedDiagnostics.length > 0
            ? returnedDiagnostics
            : [
                {
                  code: `HTTP_${response.status}`,
                  message:
                    typeof result?.message === "string"
                      ? result.message
                      : `The playground service returned HTTP ${response.status}.`,
                },
              ],
        );
        setActiveTab("diagnostics");
        setLastAction(mode === "aot" ? "AOT compilation failed" : "Run failed");
        return;
      }

      if (!result || result.success !== true) {
        throw new Error(
          "The playground service response did not confirm a successful operation.",
        );
      }

      setDiagnostics(returnedDiagnostics);
      if (mode === "interpreter") {
        if (typeof result.output !== "string") {
          throw new Error(
            "The interpreter response did not include an output string.",
          );
        }
        setOutputLines(result.output.split(/\r?\n/));
        setLastAction("Interpreter run completed");
      } else {
        if (!result.artifactName && !result.artifactUrl) {
          throw new Error(
            "The AOT response did not include a native artifact name or download URL.",
          );
        }
        const lines = [
          typeof result.message === "string"
            ? result.message
            : "AOT compilation completed.",
        ];
        if (typeof result.artifactName === "string") {
          lines.push(`Artifact: ${result.artifactName}`);
        }
        if (typeof result.artifactUrl === "string") {
          setArtifact({
            url: result.artifactUrl,
            name: result.artifactName ?? "Download native artifact",
          });
        }
        setOutputLines(lines);
        setLastAction("AOT compilation completed");
      }
      setActiveTab(returnedDiagnostics.length > 0 ? "diagnostics" : "output");
    } catch (error) {
      const message =
        error instanceof TypeError
          ? `Could not connect to the playground service at ${apiBase}. Check that the API is running and accessible.`
          : error instanceof Error
            ? error.message
            : "The playground request failed unexpectedly.";
      setDiagnostics([
        {
          code: "PLAYGROUND_SERVICE_ERROR",
          message,
        },
      ]);
      setActiveTab("diagnostics");
      setLastAction(mode === "aot" ? "AOT compilation failed" : "Run failed");
    } finally {
      setBusyMode(null);
    }
  };

  const updateCursorPosition = (editorInstance: MonacoEditor.IStandaloneCodeEditor) => {
    const position = editorInstance.getPosition();
    if (position) {
      setCursorPosition({ line: position.lineNumber, column: position.column });
    }
  };

  return (
    <div className="playground-shell">
      <header className="topbar">
        <div className="brand-group">
          <div className="brand-mark" aria-hidden="true">
            Q
          </div>
          <div className="brand-copy">
            <strong>Qumulus</strong>
            <span>Playground</span>
          </div>
          <span className="topbar-divider" />
          <span className="version-pill">
            {language === "qumulus" ? "Qumulus 1.0" : "Qucif · sslang"}
          </span>
        </div>

        <div className="topbar-actions">
          <span className="service-indicator">
            <span className="service-dot" />
            {PLAYGROUND_API_BASE_URL ? "API URL set" : "API URL needed"}
          </span>
          <button
            className="action-button run-button"
            type="button"
            onClick={() => void runAction("interpreter")}
            disabled={busyMode !== null}
          >
            <span className="play-icon" aria-hidden="true">
              {busyMode === "interpreter" ? "…" : "▶"}
            </span>
            {busyMode === "interpreter" ? "Running..." : "Run Interpreter"}
            <kbd>F5</kbd>
          </button>
          <button
            className="action-button compile-button"
            type="button"
            onClick={() => void runAction("aot")}
            disabled={busyMode !== null}
          >
            <span aria-hidden="true">⚙</span>
            {busyMode === "aot" ? "Compiling..." : "AOT Compile"}
          </button>
        </div>
      </header>

      <main className="workspace">
        <nav className="activity-rail" aria-label="Workspace tools">
          <button className="rail-button rail-button-active" type="button" aria-label="Explorer" title="Explorer">
            <svg viewBox="0 0 24 24" aria-hidden="true">
              <path d="M4 5.5h6l2 2h8v11H4z" />
            </svg>
          </button>
          <button className="rail-button" type="button" aria-label="Search" title="Search">
            <svg viewBox="0 0 24 24" aria-hidden="true">
              <circle cx="10.8" cy="10.8" r="6.3" />
              <path d="m15.4 15.4 4.1 4.1" />
            </svg>
          </button>
          <div className="rail-spacer" />
          <button className="rail-button" type="button" aria-label="Settings" title="Settings">
            <svg viewBox="0 0 24 24" aria-hidden="true">
              <circle cx="12" cy="12" r="3" />
              <path d="M19.2 13.8a7.5 7.5 0 0 0 0-3.6l1.5-1.1-1.5-2.6-1.8.7a7.7 7.7 0 0 0-3.1-1.8L14 3.5h-3l-.3 1.9a7.7 7.7 0 0 0-3.1 1.8l-1.8-.7-1.5 2.6 1.5 1.1a7.5 7.5 0 0 0 0 3.6l-1.5 1.1 1.5 2.6 1.8-.7a7.7 7.7 0 0 0 3.1 1.8l.3 1.9h3l.3-1.9a7.7 7.7 0 0 0 3.1-1.8l1.8.7 1.5-2.6z" />
            </svg>
          </button>
        </nav>

        <aside className="explorer-pane">
          <div className="pane-heading">
            <span>EXPLORER</span>
            <button type="button" aria-label="More explorer actions" title="More actions">
              ···
            </button>
          </div>
          <div className="project-heading">
            <span className="chevron">⌄</span>
            <strong>QUMULUS PROJECT</strong>
          </div>
          <button className="file-entry file-entry-active" type="button">
            <span className="file-icon">{language === "qumulus" ? "Q" : "S"}</span>
            <span>{language === "qumulus" ? "main.qm" : "Program.ss"}</span>
          </button>
          <div className="explorer-note">
            <span className="note-icon">i</span>
            <p>Your source is saved in this browser.</p>
          </div>
          <div className="explorer-bottom">
            <span className="chevron">⌄</span>
            <strong>OUTLINE</strong>
          </div>
        </aside>

        <section className="editor-pane" aria-label="Qumulus editor">
          <div className="editor-tabbar">
            <div className="editor-tab">
              <span className="file-icon">{language === "qumulus" ? "Q" : "S"}</span>
              <span>{language === "qumulus" ? "main.qm" : "Program.ss"}</span>
            </div>
            <span className="editor-tab-spacer" />
            <button className="small-icon-button" type="button" aria-label="Split editor" title="Split editor">
              ◫
            </button>
            <button className="small-icon-button" type="button" aria-label="More editor actions" title="More actions">
              ···
            </button>
          </div>

          <div className="editor-toolbar">
            <div className="breadcrumbs">
              <span>{language === "qumulus" ? "main.qm" : "Program.ss"}</span>
              <span className="breadcrumb-separator">›</span>
              <span className="breadcrumb-muted">
                {language === "qumulus" ? "Main" : "QucifPlayground"}
              </span>
            </div>
            <div className="toolbar-right">
              <label className="language-select">
                <span className="visually-hidden">Source language</span>
                <select
                  aria-label="Source language"
                  value={language}
                  onChange={(event) =>
                    setLanguage(event.target.value as SourceLanguage)
                  }
                >
                  <option value="qumulus">Qumulus</option>
                  <option value="qucif">Qucif · sslang</option>
                </select>
              </label>
              <span className="target-label">Target</span>
              <select
                aria-label="AOT target"
                value={target}
                onChange={(event) => setTarget(event.target.value)}
              >
                <option value="windows-x64">Windows · x64</option>
              </select>
            </div>
          </div>

          <div className="editor-container">
            <Editor
              height="100%"
              language={language}
              theme={language === "qumulus" ? "qumulus-vs2022" : "qucif-vs2022"}
              value={source}
              beforeMount={(monaco) => {
                registerQumulusLanguage(monaco);
                registerQucifLanguage(monaco);
              }}
              onChange={(value) =>
                setSources((current) => ({
                  ...current,
                  [language]: value ?? "",
                }))
              }
              onMount={(editorInstance) => {
                updateCursorPosition(editorInstance);
                editorInstance.onDidChangeCursorPosition(() =>
                  updateCursorPosition(editorInstance),
                );
              }}
              options={{
                automaticLayout: true,
                minimap: { enabled: false },
                fontFamily: '"Cascadia Code", "Consolas", monospace',
                fontSize: 14,
                lineHeight: 22,
                tabSize: 4,
                insertSpaces: true,
                detectIndentation: false,
                scrollBeyondLastLine: false,
                renderLineHighlight: "all",
                roundedSelection: false,
                cursorBlinking: "smooth",
                cursorSmoothCaretAnimation: "on",
                bracketPairColorization: { enabled: true },
                guides: { indentation: true, bracketPairs: true },
                folding: true,
                wordWrap: "off",
                padding: { top: 14, bottom: 14 },
                suggestOnTriggerCharacters: true,
                quickSuggestions: { other: true, comments: false, strings: false },
                accessibilitySupport: "auto",
              }}
            />
          </div>

          <section className="output-panel" aria-label="Build output">
            <div className="output-header">
              <div className="output-tabs" role="tablist" aria-label="Build results">
                <button
                  className={activeTab === "output" ? "output-tab output-tab-active" : "output-tab"}
                  type="button"
                  role="tab"
                  aria-selected={activeTab === "output"}
                  onClick={() => setActiveTab("output")}
                >
                  OUTPUT
                </button>
                <button
                  className={activeTab === "diagnostics" ? "output-tab output-tab-active" : "output-tab"}
                  type="button"
                  role="tab"
                  aria-selected={activeTab === "diagnostics"}
                  onClick={() => setActiveTab("diagnostics")}
                >
                  DIAGNOSTICS
                  {diagnostics.length > 0 && (
                    <span className="diagnostic-count">{diagnostics.length}</span>
                  )}
                </button>
              </div>
              <span className="output-status">{lastAction}</span>
            </div>
            <div className="output-content">
              {activeTab === "output" ? (
                <>
                  <pre className="console-output">
                    {outputLines.map((line, index) => (
                      <span className="console-line" key={`${index}-${line}`}>
                        <span className="console-prompt">{index === 0 ? "›" : " "}</span>
                        {line || " "}
                      </span>
                    ))}
                  </pre>
                  {artifact && (
                    <a className="artifact-download" href={artifact.url} download>
                      Download {artifact.name}
                    </a>
                  )}
                </>
              ) : diagnostics.length > 0 ? (
                <ul className="diagnostics-list">
                  {diagnostics.map((diagnostic, index) => (
                    <li key={`${diagnostic.code}-${index}`}>
                      <span className="diagnostic-error-icon">!</span>
                      <code>{diagnostic.code}</code>
                      <span>{diagnostic.message}</span>
                    </li>
                  ))}
                </ul>
              ) : (
                <div className="empty-diagnostics">No diagnostics.</div>
              )}
            </div>
          </section>

          <footer className="statusbar">
            <div className="status-left">
              <span className="status-branch">⎇ main</span>
              <span>{language === "qumulus" ? "Qumulus 1.0" : "Qucif · sslang"}</span>
              <span className="status-ready">
                <span className="status-ready-dot" />
                Editor ready
              </span>
            </div>
            <div className="status-right">
              <span>Ln {cursorPosition.line}, Col {cursorPosition.column}</span>
              <span>Spaces: 4</span>
              <span>UTF-8</span>
              <span>LF</span>
            </div>
          </footer>
        </section>

        <aside className="help-pane">
          <div className="help-pane-heading">QUICK START</div>
          <div className="help-card">
            <div className="help-card-title">
              <span className="help-card-icon">⌘</span>
              <strong>Run your program</strong>
            </div>
            <p>Use the interpreter for a quick run, or AOT Compile to build a native artifact.</p>
            <div className="shortcut-row">
              <span>Run Interpreter</span>
              <kbd>F5</kbd>
            </div>
            <div className="shortcut-row">
              <span>AOT Compile</span>
              <kbd>Ctrl</kbd>
              <kbd>Shift</kbd>
              <kbd>B</kbd>
            </div>
          </div>

          <div className="help-pane-heading help-section-heading">LANGUAGE NOTES</div>
          <div className="language-note">
            <span className="note-bullet note-blue" />
            <div>
              <strong>Indentation defines blocks</strong>
              <p>Use four spaces and end compound declarations with a colon.</p>
            </div>
          </div>
          <div className="language-note">
            <span className="note-bullet note-purple" />
            <div>
              <strong>{language === "qumulus" ? "Actions and functions" : "Methods and types"}</strong>
              <p>
                {language === "qumulus" ? (
                  <><code>action</code> declares a void function; return types come first.</>
                ) : (
                  <>Qucif source uses bracketed units, types, and method bodies.</>
                )}
              </p>
            </div>
          </div>
          <div className="language-note">
            <span className="note-bullet note-green" />
            <div>
              <strong>Instance context</strong>
              <p>Use <code>self</code> in instance members. Global functions are static.</p>
            </div>
          </div>

          <div className="service-card">
            <span className="service-card-dot" />
            <div>
              <strong>Compiler service</strong>
              <p>
                {PLAYGROUND_API_BASE_URL
                  ? "API URL set; connectivity is checked per request."
                  : "Set VITE_PLAYGROUND_API_URL to enable runs."}
              </p>
            </div>
          </div>
        </aside>
      </main>
    </div>
  );
}

export default App;
