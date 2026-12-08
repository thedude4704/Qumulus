#include <qumulus/Frontend.hpp>

#include "QumulusLexer.h"
#include "QumulusParser.h"

#include <antlr4-runtime.h>

#include <algorithm>
#include <deque>
#include <exception>
#include <limits>
#include <memory>
#include <string>
#include <utility>

namespace qumulus
{
namespace
{

class SourceMap final
{
public:
    explicit SourceMap(std::string_view source)
    {
        SourcePosition position;
        std::size_t offset = 0;
        positions_.push_back(position);

        while (offset < source.size())
        {
            const auto first = static_cast<unsigned char>(source[offset]);
            std::size_t width = 1;
            if ((first & 0xE0) == 0xC0)
                width = 2;
            else if ((first & 0xF0) == 0xE0)
                width = 3;
            else if ((first & 0xF8) == 0xF0)
                width = 4;
            width = std::min(width, source.size() - offset);

            if (first == '\n')
            {
                ++position.line;
                position.column = 1;
            }
            else
            {
                ++position.column;
            }
            offset += width;
            position.offset = offset;
            positions_.push_back(position);
        }
    }

    [[nodiscard]] SourcePosition At(std::size_t codepointOffset) const noexcept
    {
        return positions_[std::min(codepointOffset, positions_.size() - 1)];
    }

    [[nodiscard]] std::size_t IndexAtLineColumn(
        std::size_t line,
        std::size_t zeroBasedColumn) const noexcept
    {
        const auto found = std::find_if(
            positions_.begin(),
            positions_.end(),
            [line, zeroBasedColumn](const SourcePosition& position)
            {
                return position.line == line &&
                    position.column == zeroBasedColumn + 1;
            });
        if (found != positions_.end())
            return static_cast<std::size_t>(found - positions_.begin());

        const auto lineEnd = std::find_if(
            positions_.begin(),
            positions_.end(),
            [line](const SourcePosition& position)
            {
                return position.line > line;
            });
        if (lineEnd != positions_.begin())
            return static_cast<std::size_t>(lineEnd - positions_.begin() - 1);
        return positions_.size() - 1;
    }

    [[nodiscard]] SourceSpan Span(
        const std::string& file,
        std::size_t start,
        std::size_t end) const
    {
        return {file, At(start), At(std::max(start, end))};
    }

private:
    std::vector<SourcePosition> positions_;
};

SourceSpan TokenSpan(
    const std::string& file,
    const SourceMap& sourceMap,
    const antlr4::Token& token)
{
    const auto start = token.getStartIndex();
    const auto stop = token.getStopIndex();
    const auto end = stop < start || stop == std::numeric_limits<std::size_t>::max()
        ? start
        : stop + 1;
    return sourceMap.Span(file, start, end);
}

void AddDiagnostic(
    std::vector<Diagnostic>& diagnostics,
    std::string code,
    std::string message,
    SourceSpan span)
{
    diagnostics.push_back({
        std::move(code),
        DiagnosticSeverity::Error,
        std::move(message),
        std::move(span)});
}

bool IsHexDigit(char value)
{
    return (value >= '0' && value <= '9') ||
        (value >= 'a' && value <= 'f') ||
        (value >= 'A' && value <= 'F');
}

bool HasValidEscapes(const std::string& text, std::size_t quoteWidth)
{
    std::size_t contentEnd = text.size();
    if (text.size() >= quoteWidth * 2)
        contentEnd -= quoteWidth;

    for (std::size_t index = quoteWidth; index < contentEnd; ++index)
    {
        if (text[index] != '\\')
            continue;
        if (++index >= contentEnd)
            return false;

        const char escape = text[index];
        if (std::string_view("0abfnrtv\\'\"").find(escape) != std::string_view::npos)
            continue;

        std::size_t digits = 0;
        if (escape == 'x')
            digits = 2;
        else if (escape == 'u')
            digits = 4;
        else if (escape == 'U')
            digits = 8;
        else
            return false;

        if (contentEnd - index - 1 < digits)
            return false;
        for (std::size_t digit = 1; digit <= digits; ++digit)
        {
            if (!IsHexDigit(text[index + digit]))
                return false;
        }
        index += digits;
    }
    return true;
}

class AntlrErrorListener final : public antlr4::BaseErrorListener
{
public:
    AntlrErrorListener(
        std::string file,
        const SourceMap& sourceMap,
        std::vector<Diagnostic>& diagnostics,
        bool lexerErrors)
        : file_(std::move(file)),
          sourceMap_(sourceMap),
          diagnostics_(diagnostics),
          lexerErrors_(lexerErrors)
    {
    }

    void syntaxError(
        antlr4::Recognizer* recognizer,
        antlr4::Token* offendingSymbol,
        std::size_t line,
        std::size_t charPositionInLine,
        const std::string& message,
        std::exception_ptr) override
    {
        const auto span = offendingSymbol
            ? TokenSpan(file_, sourceMap_, *offendingSymbol)
            : sourceMap_.Span(
                  file_,
                  sourceMap_.IndexAtLineColumn(line, charPositionInLine),
                  sourceMap_.IndexAtLineColumn(line, charPositionInLine));
        if (lexerErrors_)
        {
            AddDiagnostic(
                diagnostics_,
                "QM1001",
                "Invalid or malformed source character.",
                span);
            return;
        }

        auto code = "QM2001";
        auto description = "Unexpected token.";
        auto* parser = dynamic_cast<antlr4::Parser*>(recognizer);
        bool expectsIndent = false;
        bool expectsColon = false;
        if (parser)
        {
            const auto expectedTokens = parser->getExpectedTokens();
            expectsIndent = expectedTokens.contains(
                static_cast<std::size_t>(QumulusParser::INDENT));
            expectsColon = expectedTokens.contains(
                static_cast<std::size_t>(QumulusParser::COLON));
        }
        if (message.find("INDENT") != std::string::npos ||
            expectsIndent)
        {
            code = "QM2003";
            description = "Expected an indented block.";
        }
        else if (message.find("COLON") != std::string::npos ||
                 expectsColon)
        {
            code = "QM2002";
            description = "Expected ':' before the block.";
        }
        AddDiagnostic(diagnostics_, code, description, span);
    }

private:
    std::string file_;
    const SourceMap& sourceMap_;
    std::vector<Diagnostic>& diagnostics_;
    bool lexerErrors_;
};

class IndentingTokenSource final : public antlr4::TokenSource
{
public:
    IndentingTokenSource(
        QumulusLexer& lexer,
        std::string file,
        const SourceMap& sourceMap,
        std::vector<Diagnostic>& diagnostics)
        : lexer_(lexer),
          file_(std::move(file)),
          sourceMap_(sourceMap),
          diagnostics_(diagnostics)
    {
    }

    std::unique_ptr<antlr4::Token> nextToken() override
    {
        while (pending_.empty())
        {
            auto token = lexer_.nextToken();
            const auto type = token->getType();
            if (type == antlr4::Token::EOF)
            {
                QueueEndOfInput(std::move(token));
                break;
            }
            if (type == QumulusLexer::INVALID_CHARACTER)
            {
                AddDiagnostic(
                    diagnostics_,
                    "QM1001",
                    "Invalid character in Qumulus source.",
                    TokenSpan(file_, sourceMap_, *token));
                MarkLineContent(*token);
                continue;
            }
            if (type == QumulusLexer::UNCLOSED_STRING ||
                type == QumulusLexer::UNCLOSED_TRIPLE_STRING ||
                type == QumulusLexer::UNCLOSED_CHARACTER)
            {
                AddDiagnostic(
                    diagnostics_,
                    "QM1004",
                    type == QumulusLexer::UNCLOSED_CHARACTER
                        ? "Unterminated character literal."
                        : "Unterminated string literal.",
                    TokenSpan(file_, sourceMap_, *token));
                MarkLineContent(*token);
                continue;
            }
            if ((type == QumulusLexer::STRING_LITERAL ||
                 type == QumulusLexer::TRIPLE_STRING_LITERAL ||
                 type == QumulusLexer::CHARACTER_LITERAL) &&
                !HasValidEscapes(
                    token->getText(),
                    type == QumulusLexer::TRIPLE_STRING_LITERAL ? 3 : 1))
            {
                AddDiagnostic(
                    diagnostics_,
                    "QM1001",
                    "Unrecognized or malformed escape sequence.",
                    TokenSpan(file_, sourceMap_, *token));
            }
            if (token->getChannel() != antlr4::Token::DEFAULT_CHANNEL)
            {
                if (type == QumulusLexer::WHITESPACE && atLineStart_ && !continuationLine_)
                    RecordIndentation(token->getText(), *token);
                else if (type == QumulusLexer::COMMENT)
                    pending_.push_back(std::move(token));
                continue;
            }
            if (type == QumulusLexer::NEWLINE)
            {
                ProcessNewline(std::move(token));
                continue;
            }

            if (atLineStart_)
            {
                if (!continuationLine_)
                    ApplyIndentation(*token);
                atLineStart_ = false;
                continuationLine_ = false;
                indentationWidth_ = 0;
            }
            UpdateDelimiterDepth(type);
            lineHasContent_ = true;
            pending_.push_back(std::move(token));
        }

        auto result = std::move(pending_.front());
        pending_.pop_front();
        return result;
    }

    std::size_t getLine() const override
    {
        return lexer_.getLine();
    }

    std::size_t getCharPositionInLine() override
    {
        return lexer_.getCharPositionInLine();
    }

    antlr4::CharStream* getInputStream() override
    {
        return lexer_.getInputStream();
    }

    std::string getSourceName() override
    {
        return file_;
    }

    antlr4::TokenFactory<antlr4::CommonToken>* getTokenFactory() override
    {
        return lexer_.getTokenFactory();
    }

private:
    std::unique_ptr<antlr4::Token> MakeVirtualToken(
        std::size_t type,
        const antlr4::Token& anchor,
        std::string text = {})
    {
        auto token = std::make_unique<antlr4::CommonToken>(type, text);
        token->setLine(anchor.getLine());
        token->setCharPositionInLine(anchor.getCharPositionInLine());
        token->setStartIndex(anchor.getStartIndex());
        token->setStopIndex(anchor.getStartIndex());
        return token;
    }

    void RecordIndentation(const std::string& whitespace, const antlr4::Token& token)
    {
        for (const char character : whitespace)
        {
            if (character == '\t')
            {
                AddDiagnostic(
                    diagnostics_,
                    "QM1002",
                    "Tabs are not allowed in leading indentation; use spaces.",
                    TokenSpan(file_, sourceMap_, token));
                indentationWidth_ += 4 - (indentationWidth_ % 4);
            }
            else
            {
                ++indentationWidth_;
            }
        }
    }

    void ApplyIndentation(const antlr4::Token& anchor)
    {
        if (indentationWidth_ > indentation_.back())
        {
            indentation_.push_back(indentationWidth_);
            pending_.push_back(MakeVirtualToken(QumulusLexer::INDENT, anchor));
            return;
        }

        if (indentationWidth_ < indentation_.back())
        {
            while (indentation_.size() > 1 &&
                   indentationWidth_ < indentation_.back())
            {
                indentation_.pop_back();
                pending_.push_back(MakeVirtualToken(QumulusLexer::DEDENT, anchor));
            }
            if (indentationWidth_ != indentation_.back())
            {
                AddDiagnostic(
                    diagnostics_,
                    "QM1003",
                    "Dedentation does not match an earlier indentation level.",
                    TokenSpan(file_, sourceMap_, anchor));
                indentation_.push_back(indentationWidth_);
                pending_.push_back(MakeVirtualToken(QumulusLexer::INDENT, anchor));
            }
        }
    }

    void ProcessNewline(std::unique_ptr<antlr4::Token> token)
    {
        atLineStart_ = true;
        indentationWidth_ = 0;
        if (delimiterDepth_ > 0)
        {
            continuationLine_ = true;
            return;
        }

        continuationLine_ = false;
        if (lineHasContent_)
        {
            lineHasContent_ = false;
            pending_.push_back(std::move(token));
        }
    }

    void QueueEndOfInput(std::unique_ptr<antlr4::Token> eof)
    {
        if (lineHasContent_)
        {
            pending_.push_back(MakeVirtualToken(QumulusLexer::NEWLINE, *eof, "\n"));
            lineHasContent_ = false;
        }
        while (indentation_.size() > 1)
        {
            indentation_.pop_back();
            pending_.push_back(MakeVirtualToken(QumulusLexer::DEDENT, *eof));
        }
        pending_.push_back(std::move(eof));
    }

    void MarkLineContent(const antlr4::Token& token)
    {
        if (atLineStart_)
        {
            if (!continuationLine_)
                ApplyIndentation(token);
            atLineStart_ = false;
            continuationLine_ = false;
            indentationWidth_ = 0;
        }
        lineHasContent_ = true;
    }

    void UpdateDelimiterDepth(std::size_t type)
    {
        if (type == QumulusLexer::LPAREN ||
            type == QumulusLexer::LBRACK ||
            type == QumulusLexer::LBRACE)
        {
            ++delimiterDepth_;
        }
        else if (type == QumulusLexer::RPAREN ||
                 type == QumulusLexer::RBRACK ||
                 type == QumulusLexer::RBRACE)
        {
            if (delimiterDepth_ > 0)
                --delimiterDepth_;
        }
    }

    QumulusLexer& lexer_;
    std::string file_;
    const SourceMap& sourceMap_;
    std::vector<Diagnostic>& diagnostics_;
    std::deque<std::unique_ptr<antlr4::Token>> pending_;
    std::vector<std::size_t> indentation_{0};
    std::size_t indentationWidth_ = 0;
    std::size_t delimiterDepth_ = 0;
    bool atLineStart_ = true;
    bool continuationLine_ = false;
    bool lineHasContent_ = false;
};

TokenKind ConvertTokenKind(std::size_t type)
{
    if (type == QumulusLexer::IDENTIFIER)
        return TokenKind::Identifier;
    if (type == QumulusLexer::INTEGER_LITERAL)
        return TokenKind::IntegerLiteral;
    if (type == QumulusLexer::FLOAT_LITERAL)
        return TokenKind::FloatLiteral;
    if (type == QumulusLexer::STRING_LITERAL ||
        type == QumulusLexer::TRIPLE_STRING_LITERAL)
        return TokenKind::StringLiteral;
    if (type == QumulusLexer::CHARACTER_LITERAL)
        return TokenKind::CharacterLiteral;
    if (type == QumulusLexer::COMMENT)
        return TokenKind::Comment;
    if (type == QumulusLexer::NEWLINE)
        return TokenKind::Newline;
    if (type == QumulusLexer::INDENT)
        return TokenKind::Indent;
    if (type == QumulusLexer::DEDENT)
        return TokenKind::Dedent;
    if (type == antlr4::Token::EOF)
        return TokenKind::EndOfFile;
    if (type >= QumulusLexer::UNIT && type <= QumulusLexer::OBJECT)
        return TokenKind::Keyword;
    return TokenKind::Symbol;
}

Token ConvertToken(
    const std::string& file,
    const SourceMap& sourceMap,
    const antlr4::Token& token)
{
    auto span = TokenSpan(file, sourceMap, token);
    const auto kind = ConvertTokenKind(token.getType());
    if (kind == TokenKind::Indent || kind == TokenKind::Dedent)
        span.end = span.start;
    return {kind, token.getText(), std::move(span)};
}

SyntaxNode BuildSyntaxNode(
    antlr4::tree::ParseTree* tree,
    const std::string& file,
    const SourceMap& sourceMap,
    const QumulusParser& parser)
{
    SyntaxNode node;
    if (auto* context = dynamic_cast<antlr4::ParserRuleContext*>(tree))
    {
        const auto& names = parser.getRuleNames();
        node.kind = context->getRuleIndex() < names.size()
            ? names[context->getRuleIndex()]
            : "syntax";
        auto* start = context->getStart();
        auto* stop = context->getStop();
        if (start)
        {
            const auto first = start->getStartIndex();
            const auto last = stop
                ? stop->getStopIndex()
                : first;
            node.span = sourceMap.Span(
                file,
                first,
                last < first || last == std::numeric_limits<std::size_t>::max()
                    ? first
                    : last + 1);
        }
        for (auto* child : context->children)
        {
            if (dynamic_cast<antlr4::tree::TerminalNode*>(child) &&
                dynamic_cast<antlr4::tree::TerminalNode*>(child)->getSymbol()->getType() ==
                    antlr4::Token::EOF)
                continue;
            node.children.push_back(BuildSyntaxNode(child, file, sourceMap, parser));
        }
        return node;
    }

    if (auto* terminal = dynamic_cast<antlr4::tree::TerminalNode*>(tree))
    {
        auto* symbol = terminal->getSymbol();
        node.kind = parser.getVocabulary().getSymbolicName(symbol->getType());
        node.value = symbol->getText();
        node.span = TokenSpan(file, sourceMap, *symbol);
    }
    return node;
}

void SortDiagnostics(std::vector<Diagnostic>& diagnostics)
{
    std::stable_sort(
        diagnostics.begin(),
        diagnostics.end(),
        [](const Diagnostic& left, const Diagnostic& right)
        {
            return left.span.start.offset < right.span.start.offset;
        });
}

struct FrontendState
{
    FrontendState(std::string file, std::string_view source)
        : input(std::string(source)),
          sourceMap(source),
          lexer(&input),
          indentingSource(lexer, std::move(file), sourceMap, diagnostics),
          tokens(&indentingSource)
    {
    }

    antlr4::ANTLRInputStream input;
    SourceMap sourceMap;
    std::vector<Diagnostic> diagnostics;
    QumulusLexer lexer;
    IndentingTokenSource indentingSource;
    antlr4::CommonTokenStream tokens;
};

} // namespace

LexResult Lex(std::string file, std::string_view source)
{
    FrontendState state(file, source);
    AntlrErrorListener lexerErrors(file, state.sourceMap, state.diagnostics, true);
    state.lexer.removeErrorListeners();
    state.lexer.addErrorListener(&lexerErrors);
    state.tokens.fill();

    LexResult result;
    result.diagnostics = std::move(state.diagnostics);
    for (auto* token : state.tokens.getTokens())
        result.tokens.push_back(ConvertToken(file, state.sourceMap, *token));
    SortDiagnostics(result.diagnostics);
    return result;
}

SyntaxResult ParseSource(std::string file, std::string_view source)
{
    FrontendState state(file, source);
    AntlrErrorListener lexerErrors(file, state.sourceMap, state.diagnostics, true);
    AntlrErrorListener parserErrors(file, state.sourceMap, state.diagnostics, false);
    state.lexer.removeErrorListeners();
    state.lexer.addErrorListener(&lexerErrors);

    QumulusParser parser(&state.tokens);
    parser.removeErrorListeners();
    parser.addErrorListener(&parserErrors);

    auto* firstToken = state.tokens.LT(1);
    if (firstToken->getType() != QumulusLexer::UNIT)
    {
        AddDiagnostic(
            state.diagnostics,
            "QM2004",
            "Every source file must begin with a unit declaration.",
            TokenSpan(file, state.sourceMap, *firstToken));
    }

    auto* parseTree = parser.compilationUnit();

    SyntaxResult result;
    result.unit.root = BuildSyntaxNode(
        parseTree,
        file,
        state.sourceMap,
        parser);
    for (auto* token : state.tokens.getTokens())
        result.tokens.push_back(ConvertToken(file, state.sourceMap, *token));
    result.diagnostics = std::move(state.diagnostics);
    SortDiagnostics(result.diagnostics);
    return result;
}

bool SyntaxResult::HasErrors() const noexcept
{
    return std::any_of(
        diagnostics.begin(),
        diagnostics.end(),
        [](const Diagnostic& diagnostic)
        {
            return diagnostic.severity == DiagnosticSeverity::Error;
        });
}

} // namespace qumulus
