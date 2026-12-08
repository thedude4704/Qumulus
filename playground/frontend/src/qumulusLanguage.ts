import type * as Monaco from "monaco-editor";

const configuredMonaco = new WeakSet<object>();

const keywords = [
  "unit",
  "import",
  "as",
  "type",
  "valt",
  "enum",
  "hasbase",
  "contract",
  "exception",
  "attr",
  "inherits",
  "implements",
  "where",
  "pub",
  "priv",
  "internal",
  "static",
  "abstract",
  "virtual",
  "override",
  "runtime",
  "extern",
  "unsafe",
  "action",
  "constructor",
  "destructor",
  "prop",
  "get",
  "set",
  "operator",
  "implicit",
  "explicit",
  "const",
  "return",
  "if",
  "elif",
  "else",
  "while",
  "for",
  "in",
  "break",
  "continue",
  "try",
  "catch",
  "finally",
  "raise",
  "pin",
  "stackalloc",
  "pass",
  "self",
  "base",
  "new",
  "typeof",
  "is",
];

const primitiveTypes = [
  "bool",
  "byte",
  "sbyte",
  "short",
  "ushort",
  "int",
  "uint",
  "long",
  "ulong",
  "float",
  "double",
  "char",
  "string",
  "object",
];

const semanticTokenTypes = ["variable", "parameter", "method"];

function maskCommentsAndStrings(source: string): string {
  const characters = source.split("");
  let state: "code" | "comment" | "string" | "character" | "tripleString" = "code";

  for (let index = 0; index < characters.length; index += 1) {
    const current = characters[index];
    const next = characters[index + 1];
    const afterNext = characters[index + 2];

    if (state === "comment") {
      if (current === "\n" || current === "\r") {
        state = "code";
      } else {
        characters[index] = " ";
      }
      continue;
    }

    if (state === "string" || state === "character") {
      const quote = state === "string" ? '"' : "'";
      if (current === "\\") {
        characters[index] = " ";
        if (next !== undefined && next !== "\n" && next !== "\r") {
          characters[index + 1] = " ";
          index += 1;
        }
      } else if (current === quote) {
        characters[index] = " ";
        state = "code";
      } else if (current !== "\n" && current !== "\r") {
        characters[index] = " ";
      }
      continue;
    }

    if (state === "tripleString") {
      if (current === '"' && next === '"' && afterNext === '"') {
        characters[index] = " ";
        characters[index + 1] = " ";
        characters[index + 2] = " ";
        index += 2;
        state = "code";
      } else if (current !== "\n" && current !== "\r") {
        characters[index] = " ";
      }
      continue;
    }

    if (current === "#") {
      characters[index] = " ";
      state = "comment";
    } else if (current === '"' && next === '"' && afterNext === '"') {
      characters[index] = " ";
      characters[index + 1] = " ";
      characters[index + 2] = " ";
      index += 2;
      state = "tripleString";
    } else if (current === '"') {
      characters[index] = " ";
      state = "string";
    } else if (current === "'") {
      characters[index] = " ";
      state = "character";
    }
  }

  return characters.join("");
}

function getParameterNames(parameterList: string): string[] {
  const parameters: string[] = [];
  let segmentStart = 0;
  let angleDepth = 0;
  let bracketDepth = 0;
  let parenthesisDepth = 0;

  const addParameter = (segment: string) => {
    const identifiers = segment.match(/[A-Za-z_]\w*/g);
    const name = identifiers?.at(-1);
    if (name) {
      parameters.push(name);
    }
  };

  for (let index = 0; index < parameterList.length; index += 1) {
    switch (parameterList[index]) {
      case "<":
        angleDepth += 1;
        break;
      case ">":
        angleDepth = Math.max(0, angleDepth - 1);
        break;
      case "[":
        bracketDepth += 1;
        break;
      case "]":
        bracketDepth = Math.max(0, bracketDepth - 1);
        break;
      case "(":
        parenthesisDepth += 1;
        break;
      case ")":
        parenthesisDepth = Math.max(0, parenthesisDepth - 1);
        break;
      case ",":
        if (angleDepth === 0 && bracketDepth === 0 && parenthesisDepth === 0) {
          addParameter(parameterList.slice(segmentStart, index));
          segmentStart = index + 1;
        }
        break;
    }
  }

  addParameter(parameterList.slice(segmentStart));
  return parameters;
}

function getSemanticTokens(source: string): Uint32Array {
  const code = maskCommentsAndStrings(source);
  const lines = code.split(/\r?\n/);
  const lineStarts = [0];
  for (let index = 0; index < code.length; index += 1) {
    if (code.charCodeAt(index) === 10) {
      lineStarts.push(index + 1);
    }
  }

  const methodModifiers =
    "(?:(?:pub|priv|internal|static|virtual|override|abstract|runtime|extern|unsafe)\\s+)*";
  const typeReference = "[A-Za-z_]\\w*(?:\\.[A-Za-z_]\\w*)*(?:<[^>\\r\\n]*>)?(?:\\[\\])*\\*?";
  const actionHeader = new RegExp(
    `^\\s*${methodModifiers}action\\s+([A-Za-z_]\\w*)(?:<[^>\\r\\n]*>)?\\s*\\(([^()]*)\\)\\s*(?::|$)`,
  );
  const typedMethodHeader = new RegExp(
    `^\\s*${methodModifiers}${typeReference}\\s+([A-Za-z_]\\w*)(?:<[^>\\r\\n]*>)?\\s*\\(([^()]*)\\)\\s*(?::|$)`,
  );
  const controlStatements = new Set([
    "if",
    "elif",
    "while",
    "for",
    "catch",
    "return",
    "raise",
    "new",
    "typeof",
  ]);
  const scopes: {
    startLine: number;
    endLine: number;
    indentation: number;
    parameters: Set<string>;
    variables: Set<string>;
  }[] = [];
  const methodDeclarations = new Set<number>();

  for (let lineIndex = 0; lineIndex < lines.length; lineIndex += 1) {
    const line = lines[lineIndex];
    const firstWord = /^\s*([A-Za-z_]\w*)/.exec(line)?.[1];
    if (firstWord && controlStatements.has(firstWord)) {
      continue;
    }

    const header = actionHeader.exec(line) ?? typedMethodHeader.exec(line);
    if (!header) {
      continue;
    }

    const scope = {
      startLine: lineIndex,
      endLine: lines.length,
      indentation: /^\s*/.exec(line)?.[0].length ?? 0,
      parameters: new Set<string>(),
      variables: new Set<string>(),
    };
    scopes.push(scope);
    const methodParenthesis = line.indexOf("(", header.index);
    methodDeclarations.add(
      lineStarts[lineIndex] + line.lastIndexOf(header[1], methodParenthesis),
    );

    for (const name of getParameterNames(header[2])) {
      scope.parameters.add(name);
    }
  }

  for (const scope of scopes) {
    for (
      let lineIndex = scope.startLine + 1;
      lineIndex < lines.length;
      lineIndex += 1
    ) {
      const line = lines[lineIndex];
      if (!line.trim()) {
        continue;
      }

      const indentation = /^\s*/.exec(line)?.[0].length ?? 0;
      if (indentation <= scope.indentation) {
        scope.endLine = lineIndex;
        break;
      }
    }
  }

  for (let lineIndex = 0; lineIndex < lines.length; lineIndex += 1) {
    const line = lines[lineIndex];
    const scope = scopes.find(
      (candidate) =>
        lineIndex > candidate.startLine && lineIndex < candidate.endLine,
    );
    if (!scope) {
      continue;
    }

    const localDeclaration =
      /^\s*(?:const\s+)?(?:(?:[A-Za-z_]\w*(?:\.[A-Za-z_]\w*)*(?:<[^>\r\n]*>)?(?:\[\])*\*?\s+))?([A-Za-z_]\w*)\s*:=/.exec(
        line,
      );
    if (localDeclaration) {
      scope.variables.add(localDeclaration[1]);
    }

    const loopVariable = /^\s*for\s+([A-Za-z_]\w*)\s+in\b/.exec(line);
    if (loopVariable) {
      scope.variables.add(loopVariable[1]);
    }

    const catchVariable = /\bcatch\s*\([^)]*\s+([A-Za-z_]\w*)\s*\)/.exec(line);
    if (catchVariable) {
      scope.variables.add(catchVariable[1]);
    }
  }

  const tokens: number[] = [];
  const identifierPattern = /[A-Za-z_]\w*/g;
  let lineIndex = 0;
  let previousLine = 0;
  let previousColumn = 0;
  let match: RegExpExecArray | null;

  while ((match = identifierPattern.exec(code)) !== null) {
    const name = match[0];
    while (
      lineIndex + 1 < lineStarts.length &&
      lineStarts[lineIndex + 1] <= match.index
    ) {
      lineIndex += 1;
    }

    const scope = scopes.find(
      (candidate) =>
        lineIndex >= candidate.startLine && lineIndex < candidate.endLine,
    );
    const isParameter = scope?.parameters.has(name) ?? false;
    const isLocal = scope?.variables.has(name) ?? false;
    const isMethodDeclaration = methodDeclarations.has(match.index);
    const isMethodCall = /^[ \t]*\(/.test(code.slice(identifierPattern.lastIndex));
    if (!isLocal && !isParameter && !isMethodDeclaration && !isMethodCall) {
      continue;
    }

    const column = match.index - lineStarts[lineIndex];
    const tokenType = isMethodDeclaration || (isMethodCall && !isLocal && !isParameter)
      ? 2
      : isParameter
        ? 1
        : 0;
    const deltaLine = lineIndex - previousLine;
    tokens.push(
      deltaLine,
      deltaLine === 0 ? column - previousColumn : column,
      name.length,
      tokenType,
      0,
    );
    previousLine = lineIndex;
    previousColumn = column;
  }

  return new Uint32Array(tokens);
}

export function registerQumulusLanguage(monaco: typeof Monaco) {
  if (configuredMonaco.has(monaco)) {
    return;
  }
  configuredMonaco.add(monaco);

  monaco.languages.register({
    id: "qumulus",
    extensions: [".qm"],
    aliases: ["Qumulus", "qumulus"],
    mimetypes: ["text/x-qumulus"],
  });

  monaco.languages.setLanguageConfiguration("qumulus", {
    comments: { lineComment: "#" },
    brackets: [
      ["{", "}"],
      ["[", "]"],
      ["(", ")"],
    ],
    autoClosingPairs: [
      { open: "{", close: "}" },
      { open: "[", close: "]" },
      { open: "(", close: ")" },
      { open: '"', close: '"' },
      { open: "'", close: "'" },
    ],
    surroundingPairs: [
      { open: "{", close: "}" },
      { open: "[", close: "]" },
      { open: "(", close: ")" },
      { open: '"', close: '"' },
      { open: "'", close: "'" },
    ],
    indentationRules: {
      increaseIndentPattern: /^.*:\s*(#.*)?$/,
      decreaseIndentPattern: /^\s*(elif|else|catch|finally)\b/,
    },
    wordPattern: /[A-Za-z_]\w*/,
  });

  monaco.languages.setMonarchTokensProvider("qumulus", {
    defaultToken: "",
    tokenPostfix: ".qm",
    keywords,
    typeKeywords: primitiveTypes,
    operators: [
      "==",
      "!=",
      "<=",
      ">=",
      "&&",
      "||",
      "??",
      "++",
      "--",
      ":=",
      "+",
      "-",
      "*",
      "/",
      "%",
      "=",
      "<",
      ">",
      "!",
      "&",
      "|",
      "^",
      "~",
    ],
    symbols: /[=><!~?:&|+\-*\/^%]+/,
    escapes: /\\(?:[abfnrtv\\"'0]|x[0-9A-Fa-f]{2}|u[0-9A-Fa-f]{4}|U[0-9A-Fa-f]{8})/,
    tokenizer: {
      root: [
        [/#.*$/, "comment"],
        [/"""/, "string", "@tripleString"],
        [/"([^"\\]|\\.)*$/, "string.invalid"],
        [/"/, "string", "@string"],
        [/'([^'\\]|\\.)*$/, "string.invalid"],
        [/'/, "string", "@character"],
        [/@[A-Za-z_]\w*/, "annotation"],
        [
          /[A-Za-z_]\w*/,
          {
            cases: {
              "@keywords": "keyword",
              "@typeKeywords": "type",
              "@default": "identifier",
            },
          },
        ],
        [/\d[\d_]*(\.[\d_]+)?([eE][+-]?[\d_]+)?[fFdDuUlL]*/, "number"],
        [/@symbols/, { cases: { "@operators": "operator", "@default": "" } }],
        [/[{}()[\]]/, "@brackets"],
        [/[;,.]/, "delimiter"],
        [/[ \t\r\n]+/, ""],
      ],
      string: [
        [/[^\\"]+/, "string"],
        [/@escapes/, "string.escape"],
        [/\\./, "string.escape.invalid"],
        [/"/, "string", "@pop"],
      ],
      character: [
        [/[^\\']+/, "string"],
        [/@escapes/, "string.escape"],
        [/\\./, "string.escape.invalid"],
        [/'/, "string", "@pop"],
      ],
      tripleString: [
        [/[^"]+/, "string"],
        [/"""/, "string", "@pop"],
        [/"/, "string"],
      ],
    },
  });

  monaco.languages.registerDocumentSemanticTokensProvider("qumulus", {
    getLegend: () => ({
      tokenTypes: semanticTokenTypes,
      tokenModifiers: [],
    }),
    provideDocumentSemanticTokens: (model) => ({
      data: getSemanticTokens(model.getValue()),
    }),
    releaseDocumentSemanticTokens: () => {},
  });

  monaco.editor.defineTheme("qumulus-vs2022", {
    base: "vs-dark",
    inherit: true,
    rules: [
      { token: "keyword", foreground: "569CD6" },
      { token: "type", foreground: "4EC9B0" },
      { token: "type.identifier", foreground: "4EC9B0" },
      { token: "identifier", foreground: "D4D4D4" },
      { token: "variable", foreground: "9CDCFE" },
      { token: "parameter", foreground: "9CDCFE" },
      { token: "method", foreground: "DCDCAA" },
      { token: "annotation", foreground: "C586C0" },
      { token: "string", foreground: "CE9178" },
      { token: "string.escape", foreground: "D7BA7D" },
      { token: "number", foreground: "B5CEA8" },
      { token: "comment", foreground: "6A9955", fontStyle: "italic" },
      { token: "operator", foreground: "D4D4D4" },
      { token: "delimiter", foreground: "D4D4D4" },
    ],
    colors: {
      "editor.background": "#1E1E1E",
      "editor.foreground": "#D4D4D4",
      "editorLineNumber.foreground": "#858585",
      "editorLineNumber.activeForeground": "#C6C6C6",
      "editorCursor.foreground": "#AEAFAD",
      "editor.lineHighlightBackground": "#2A2D2E",
      "editor.selectionBackground": "#264F78",
      "editor.inactiveSelectionBackground": "#3A3D41",
      "editorIndentGuide.background1": "#404040",
      "editorIndentGuide.activeBackground1": "#707070",
      "editorBracketHighlight.foreground1": "#FFD700",
      "editorBracketHighlight.foreground2": "#DA70D6",
      "editorBracketHighlight.foreground3": "#179FFF",
    },
  });
}
