import Editor from "@monaco-editor/react";

const PLACEHOLDER_TEXT = [
  "unit Main",
  "",
  "# Qumulus Playground — Phase 0 Empty Shell",
  "# Language syntax highlighting, parser, binder, and compilation",
  "# are intentionally not implemented yet.",
].join("\n");

export function App() {
  return (
    <div className="shell">
      <header className="shell-header">
        <strong>Qumulus Playground</strong>
        <span>Phase 0 — Empty Application Shell</span>
      </header>
      <main className="shell-main">
        <Editor
          height="100%"
          defaultLanguage="plaintext"
          defaultValue={PLACEHOLDER_TEXT}
          theme="vs-dark"
          options={{
            minimap: { enabled: false },
            fontSize: 14,
            automaticLayout: true,
          }}
        />
      </main>
    </div>
  );
}

export default App;
