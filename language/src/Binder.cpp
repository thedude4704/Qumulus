#include <qumulus/Binder.hpp>

#include <algorithm>
#include <functional>
#include <initializer_list>
#include <optional>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace qumulus
{
namespace
{

using Node = SyntaxNode;

const Node* DirectNode(const Node& node, std::string_view kind)
{
    const auto found = std::find_if(
        node.children.begin(),
        node.children.end(),
        [kind](const Node& child)
        {
            return child.kind == kind;
        });
    return found == node.children.end() ? nullptr : &*found;
}

std::vector<const Node*> DirectNodes(const Node& node, std::string_view kind)
{
    std::vector<const Node*> result;
    for (const auto& child : node.children)
    {
        if (child.kind == kind)
            result.push_back(&child);
    }
    return result;
}

const Node* FirstNodeOfKinds(
    const Node& node,
    std::initializer_list<std::string_view> kinds)
{
    for (const auto& child : node.children)
    {
        if (std::find(kinds.begin(), kinds.end(), child.kind) != kinds.end())
            return &child;
    }
    return nullptr;
}

const Node* FindDescendant(const Node& node, std::string_view kind)
{
    if (node.kind == kind)
        return &node;
    for (const auto& child : node.children)
    {
        if (const auto* found = FindDescendant(child, kind))
            return found;
    }
    return nullptr;
}

void FindDescendants(
    const Node& node,
    std::string_view kind,
    std::vector<const Node*>& result)
{
    if (node.kind == kind)
        result.push_back(&node);
    for (const auto& child : node.children)
        FindDescendants(child, kind, result);
}

void AppendTokenText(const Node& node, std::string& text)
{
    if (node.children.empty())
    {
        if (node.kind != "NEWLINE" && node.kind != "INDENT" &&
            node.kind != "DEDENT")
            text += node.value;
        return;
    }
    for (const auto& child : node.children)
        AppendTokenText(child, text);
}

std::string TokenText(const Node& node)
{
    std::string text;
    AppendTokenText(node, text);
    return text;
}

const Node* DirectToken(const Node& node, std::string_view kind)
{
    return DirectNode(node, kind);
}

std::string DirectTokenValue(const Node& node, std::string_view kind)
{
    const auto* token = DirectToken(node, kind);
    return token ? token->value : std::string{};
}

bool ContainsHeaderToken(const Node& node, std::string_view kind)
{
    if (node.kind == kind)
        return true;
    static const std::unordered_set<std::string_view> bodyKinds = {
        "typeBody", "valueTypeBody", "block", "contractMember",
        "enumMember", "propertyAccessor", "nestedTypeDeclaration"};
    for (const auto& child : node.children)
    {
        if (bodyKinds.find(child.kind) != bodyKinds.end())
            continue;
        if (ContainsHeaderToken(child, kind))
            return true;
    }
    return false;
}

bool HasDirectToken(const Node& node, std::string_view kind)
{
    return DirectToken(node, kind) != nullptr;
}

std::string QualifiedName(const Node& node)
{
    const auto* name = DirectNode(node, "qualifiedName");
    return name ? TokenText(*name) : std::string{};
}

std::string TypeName(const Node& node)
{
    const auto* type = node.kind == "typeReference"
        ? &node
        : DirectNode(node, "typeReference");
    return type ? TokenText(*type) : std::string{};
}

std::string UnwrapTypeName(std::string_view name)
{
    const auto genericStart = name.find('<');
    auto base = std::string(name.substr(0, genericStart));
    while (!base.empty() && (base.back() == '*' || base.back() == ']'))
    {
        if (base.back() == ']')
        {
            base.pop_back();
            if (!base.empty() && base.back() == '[')
                base.pop_back();
        }
        else
            base.pop_back();
    }
    return base;
}

std::string DecodeStringLiteral(std::string text)
{
    if (text.size() < 2 || text.front() != '"' || text.back() != '"')
        return {};

    std::string decoded;
    decoded.reserve(text.size() - 2);
    for (std::size_t index = 1; index + 1 < text.size(); ++index)
    {
        const char current = text[index];
        if (current != '\\' || index + 2 >= text.size())
        {
            decoded.push_back(current);
            continue;
        }
        const char escaped = text[++index];
        switch (escaped)
        {
        case 'n': decoded.push_back('\n'); break;
        case 'r': decoded.push_back('\r'); break;
        case 't': decoded.push_back('\t'); break;
        case '\\': decoded.push_back('\\'); break;
        case '"': decoded.push_back('"'); break;
        case '0': decoded.push_back('\0'); break;
        default: decoded.push_back(escaped); break;
        }
    }
    return decoded;
}

bool IsDeclarationKind(std::string_view kind)
{
    return kind == "nestedUnitDeclaration" ||
           kind == "typeDeclaration" ||
           kind == "valueTypeDeclaration" ||
           kind == "enumDeclaration" ||
           kind == "contractDeclaration" ||
           kind == "exceptionDeclaration" ||
           kind == "attributeDeclaration" ||
           kind == "globalFunctionDeclaration" ||
           kind == "fieldDeclaration" ||
           kind == "propertyDeclaration" ||
           kind == "constructorDeclaration" ||
           kind == "destructorDeclaration" ||
           kind == "methodDeclaration" ||
           kind == "operatorDeclaration" ||
           kind == "conversionDeclaration" ||
           kind == "nestedTypeDeclaration";
}

bool IsPrimitiveType(std::string_view name)
{
    static const std::unordered_set<std::string_view> types = {
        "bool", "byte", "sbyte", "short", "ushort", "int", "uint",
        "long", "ulong", "float", "double", "char", "string", "object"};
    return types.find(name) != types.end();
}

bool IsStandardType(std::string_view name)
{
    static const std::unordered_set<std::string_view> types = {
        "Object", "ValueType", "Attribute", "Exception", "SystemException",
        "NullReferenceException", "SymbolKind", "Modifier",
        "CanBeUsedOnAttribute", "RequiresModifierAttribute",
        "ImplementedAttribute", "Console", "Type", "MethodInfo",
        "ConstructorInfo", "FieldInfo", "PropertyInfo", "NativeMemory",
        "LibraryKind", "CallingConvention", "SymbolImportAttribute"};
    return types.find(name) != types.end();
}

struct PendingSymbol
{
    const Node* declaration = nullptr;
    std::size_t symbolIndex = 0;
    bool globalFunction = false;
};

struct State
{
    explicit State(BoundCompilation& result)
        : result(result)
    {
    }

    BoundCompilation& result;
    std::vector<PendingSymbol> pending;
    std::unordered_set<std::string> unitNames;
    std::unordered_map<std::string, std::size_t> typeSymbols;
    std::unordered_map<std::string, std::vector<std::size_t>> symbolsByName;
    std::unordered_map<std::string, std::string> bindingIdOwners;

    void AddDiagnostic(
        std::string code,
        std::string message,
        const SourceSpan& span)
    {
        result.diagnostics.push_back(
            {std::move(code), DiagnosticSeverity::Error, std::move(message), span});
    }

    std::vector<BoundAttribute> ReadAttributes(const Node& wrapper)
    {
        std::vector<BoundAttribute> attributes;
        for (const auto* application : DirectNodes(wrapper, "attributeApplication"))
        {
            const auto* nameNode = DirectNode(*application, "qualifiedName");
            if (!nameNode)
                continue;
            BoundAttribute attribute;
            attribute.name = TokenText(*nameNode);
            attribute.span = application->span;
            if (const auto* arguments = DirectNode(*application, "argumentList"))
            {
                for (const auto* expression : DirectNodes(*arguments, "expression"))
                    attribute.arguments.push_back(TokenText(*expression));
            }
            attributes.push_back(std::move(attribute));
        }
        return attributes;
    }

    std::vector<std::string> ReadGenericParameters(const Node& declaration)
    {
        std::vector<std::string> parameters;
        const auto* generic = DirectNode(declaration, "genericParameters");
        if (!generic)
            return parameters;
        for (const auto* identifier : DirectNodes(*generic, "IDENTIFIER"))
            parameters.push_back(identifier->value);
        return parameters;
    }

    std::vector<BoundParameter> ReadParameters(const Node& declaration)
    {
        std::vector<BoundParameter> parameters;
        const auto* parameterList = DirectNode(declaration, "parameterList");
        if (!parameterList)
            return parameters;

        for (const auto* parameter : DirectNodes(*parameterList, "parameter"))
        {
            const auto name = DirectTokenValue(*parameter, "IDENTIFIER");
            const auto type = TypeName(*parameter);
            parameters.push_back({name, type, parameter->span});
        }
        return parameters;
    }

    Accessibility ReadAccessibility(
        const Node& declaration,
        Accessibility defaultValue)
    {
        const Node* visibility = DirectNode(declaration, "visibility");
        if (!visibility)
        {
            for (const auto& child : declaration.children)
            {
                if (child.kind == "typeModifier" ||
                    child.kind == "methodModifier")
                {
                    visibility = DirectNode(child, "visibility");
                    if (visibility)
                        break;
                }
            }
        }
        if (!visibility)
            return defaultValue;
        if (HasDirectToken(*visibility, "PUB"))
            return Accessibility::Public;
        if (HasDirectToken(*visibility, "PRIV"))
            return Accessibility::Private;
        return Accessibility::Internal;
    }

    void CheckVisibilityModifiers(const Node& declaration)
    {
        std::size_t count = DirectNodes(declaration, "visibility").size();
        for (const auto& child : declaration.children)
        {
            if (child.kind == "typeModifier" ||
                child.kind == "methodModifier")
            {
                count += DirectNodes(child, "visibility").size();
            }
        }
        if (count > 1)
        {
            AddDiagnostic(
                "QM3004",
                "A declaration can have only one visibility modifier.",
                declaration.span);
        }
    }

    std::string MakeQualifiedName(
        std::string_view unitName,
        std::string_view containingType,
        std::string_view name) const
    {
        const std::string_view parent =
            containingType.empty() ? unitName : containingType;
        return parent.empty()
            ? std::string(name)
            : std::string(parent) + "." + std::string(name);
    }

    BoundSymbol MakeSymbol(
        const Node& declaration,
        const Node& wrapper,
        std::string unitName,
        std::string sourceFile,
        std::string containingType,
        BoundSymbolKind kind,
        std::string name,
        bool globalFunction = false)
    {
        BoundSymbol symbol;
        symbol.kind = kind;
        symbol.name = std::move(name);
        symbol.unitName = std::move(unitName);
        symbol.sourceFile = std::move(sourceFile);
        symbol.containingType = std::move(containingType);
        symbol.qualifiedName = MakeQualifiedName(
            symbol.unitName,
            symbol.containingType,
            symbol.name);
        symbol.span = declaration.span;
        symbol.attributes = ReadAttributes(wrapper);
        symbol.accessibility = ReadAccessibility(
            declaration,
            globalFunction
                ? Accessibility::Public
                : (symbol.containingType.empty()
                       ? Accessibility::Internal
                       : Accessibility::Private));
        symbol.genericParameters = ReadGenericParameters(declaration);
        symbol.parameters = ReadParameters(declaration);
        symbol.isStatic = ContainsHeaderToken(declaration, "STATIC") ||
                          globalFunction;
        symbol.isAbstract = ContainsHeaderToken(declaration, "ABSTRACT");
        symbol.isVirtual = ContainsHeaderToken(declaration, "VIRTUAL");
        symbol.isOverride = ContainsHeaderToken(declaration, "OVERRIDE");
        symbol.isRuntime = ContainsHeaderToken(declaration, "RUNTIME");
        symbol.isExtern = ContainsHeaderToken(declaration, "EXTERN");
        symbol.isConst = ContainsHeaderToken(declaration, "CONST");
        symbol.isUnsafe = ContainsHeaderToken(declaration, "UNSAFE");
        symbol.hasBody = DirectNode(declaration, "block") != nullptr ||
            (declaration.kind == "propertyDeclaration" &&
             FindDescendant(declaration, "block") != nullptr);
        return symbol;
    }

    void AddSymbol(
        const Node& declaration,
        const Node& wrapper,
        std::string_view unitName,
        std::string_view sourceFile,
        std::string_view containingType,
        BoundSymbolKind kind,
        std::string name,
        bool globalFunction = false)
    {
        CheckVisibilityModifiers(declaration);
        auto symbol = MakeSymbol(
            declaration,
            wrapper,
            std::string(unitName),
            std::string(sourceFile),
            std::string(containingType),
            kind,
            std::move(name),
            globalFunction);
        const auto index = result.symbols.size();
        result.symbols.push_back(std::move(symbol));
        pending.push_back({&declaration, index, globalFunction});
        symbolsByName[result.symbols[index].name].push_back(index);
        if (kind == BoundSymbolKind::Type ||
            kind == BoundSymbolKind::ValueType ||
            kind == BoundSymbolKind::Enumeration ||
            kind == BoundSymbolKind::Contract ||
            kind == BoundSymbolKind::Exception ||
            kind == BoundSymbolKind::Attribute)
        {
            typeSymbols.emplace(result.symbols[index].qualifiedName, index);
        }
    }

    void ProcessTopLevel(
        const Node& wrapper,
        std::string_view unitName,
        std::string_view sourceFile,
        std::string_view containingType = {})
    {
        if (wrapper.kind == "nestedUnitDeclaration")
        {
            ProcessNestedUnit(wrapper, unitName, sourceFile);
            return;
        }
        const auto* declaration = FirstNodeOfKinds(
            wrapper,
            {"typeDeclaration", "valueTypeDeclaration", "enumDeclaration",
             "contractDeclaration", "exceptionDeclaration",
             "attributeDeclaration", "globalFunctionDeclaration",
             "nestedTypeDeclaration", "fieldDeclaration",
             "propertyDeclaration", "constructorDeclaration",
             "destructorDeclaration", "methodDeclaration",
             "operatorDeclaration", "conversionDeclaration"});
        if (!declaration)
            return;
        ProcessDeclaration(
            *declaration,
            wrapper,
            unitName,
            sourceFile,
            containingType);
    }

    void ProcessNestedUnit(
        const Node& declaration,
        std::string_view parentUnit,
        std::string_view sourceFile)
    {
        const auto name = DirectTokenValue(declaration, "IDENTIFIER");
        if (name.empty())
            return;
        const auto unitName = std::string(parentUnit) + "." + name;
        BoundUnit unit{unitName, std::string(sourceFile), {}, declaration.span};
        for (const auto* import : DirectNodes(declaration, "importDeclaration"))
            unit.imports.push_back(ReadImport(*import));
        result.units.push_back(std::move(unit));
        unitNames.insert(unitName);

        for (const auto* topLevel :
             DirectNodes(declaration, "topLevelDeclaration"))
            ProcessTopLevel(*topLevel, unitName, sourceFile);
    }

    BoundImport ReadImport(const Node& declaration)
    {
        BoundImport import;
        import.unitName = QualifiedName(declaration);
        import.alias = DirectTokenValue(declaration, "IDENTIFIER");
        if (const auto* alias = DirectNode(declaration, "IDENTIFIER"))
            import.alias = alias->value;
        import.span = declaration.span;
        const auto asIndex = std::find_if(
            declaration.children.begin(),
            declaration.children.end(),
            [](const Node& child) { return child.kind == "AS"; });
        if (asIndex == declaration.children.end())
            import.alias.clear();
        return import;
    }

    void ProcessDeclaration(
        const Node& declaration,
        const Node& wrapper,
        std::string_view unitName,
        std::string_view sourceFile,
        std::string_view containingType)
    {
        if (declaration.kind == "nestedTypeDeclaration")
        {
            ProcessTopLevel(declaration, unitName, sourceFile, containingType);
            return;
        }

        if (declaration.kind == "typeDeclaration" ||
            declaration.kind == "valueTypeDeclaration" ||
            declaration.kind == "exceptionDeclaration")
        {
            const auto name = DirectTokenValue(declaration, "IDENTIFIER");
            const auto kind = declaration.kind == "typeDeclaration"
                ? BoundSymbolKind::Type
                : declaration.kind == "valueTypeDeclaration"
                    ? BoundSymbolKind::ValueType
                    : BoundSymbolKind::Exception;
            AddSymbol(
                declaration, wrapper, unitName, sourceFile, containingType,
                kind, name);
            auto& symbol = result.symbols.back();
            if (const auto* base = DirectNode(declaration, "typeReference"))
                symbol.baseTypeName = TypeName(*base);
            if (const auto* implementations =
                    DirectNode(declaration, "typeReferenceList"))
            {
                for (const auto* type :
                     DirectNodes(*implementations, "typeReference"))
                    symbol.implementedTypes.push_back(TypeName(*type));
            }
                const auto* body = DirectNode(declaration, "typeBody");
            if (!body)
                body = DirectNode(declaration, "valueTypeBody");
            if (!body)
                return;
            const auto owner = symbol.qualifiedName;
            for (const auto& child : body->children)
            {
                if (child.kind == "typeMember" ||
                    child.kind == "valueTypeMember")
                    ProcessTopLevel(child, unitName, sourceFile, owner);
            }
            return;
        }

        if (declaration.kind == "enumDeclaration")
        {
            const auto name = DirectTokenValue(declaration, "IDENTIFIER");
            AddSymbol(
                declaration, wrapper, unitName, sourceFile, containingType,
                BoundSymbolKind::Enumeration, name);
            auto& enumeration = result.symbols.back();
            if (const auto* base = DirectNode(declaration, "typeReference"))
                enumeration.baseTypeName = TypeName(*base);
            const auto owner = enumeration.qualifiedName;
            for (const auto* member : DirectNodes(declaration, "enumMember"))
            {
                const auto memberName =
                    DirectTokenValue(*member, "IDENTIFIER");
                AddSymbol(
                    *member, *member, unitName, sourceFile, owner,
                    BoundSymbolKind::EnumMember, memberName);
                result.symbols.back().typeName = owner;
            }
            return;
        }

        if (declaration.kind == "contractDeclaration")
        {
            const auto name = DirectTokenValue(declaration, "IDENTIFIER");
            AddSymbol(
                declaration, wrapper, unitName, sourceFile, containingType,
                BoundSymbolKind::Contract, name);
            const auto owner = result.symbols.back().qualifiedName;
            const auto* body = DirectNode(declaration, "contractMember");
            (void)body;
            for (const auto* member :
                 DirectNodes(declaration, "contractMember"))
                ProcessContractMember(*member, unitName, sourceFile, owner);
            return;
        }

        if (declaration.kind == "attributeDeclaration")
        {
            AddSymbol(
                declaration, wrapper, unitName, sourceFile, containingType,
                BoundSymbolKind::Attribute,
                DirectTokenValue(declaration, "IDENTIFIER"));
            return;
        }

        if (declaration.kind == "globalFunctionDeclaration")
        {
            AddSymbol(
                declaration, wrapper, unitName, sourceFile, {},
                BoundSymbolKind::GlobalFunction,
                DirectTokenValue(declaration, "IDENTIFIER"),
                true);
            auto& symbol = result.symbols.back();
            symbol.returnTypeName = HasDirectToken(declaration, "ACTION")
                ? "void"
                : TypeName(declaration);
            return;
        }

        AddMember(
            declaration,
            wrapper,
            unitName,
            sourceFile,
            containingType);
    }

    void ProcessContractMember(
        const Node& declaration,
        std::string_view unitName,
        std::string_view sourceFile,
        std::string_view containingType)
    {
        const auto name = DirectTokenValue(declaration, "IDENTIFIER");
        const bool action = HasDirectToken(declaration, "ACTION");
        const bool property = HasDirectToken(declaration, "PROP");
        AddSymbol(
            declaration, declaration, unitName, sourceFile, containingType,
            property ? BoundSymbolKind::Property : BoundSymbolKind::Method,
            name);
        auto& symbol = result.symbols.back();
        symbol.returnTypeName = action ? "void" : TypeName(declaration);
        symbol.hasBody = false;
    }

    void AddMember(
        const Node& declaration,
        const Node& wrapper,
        std::string_view unitName,
        std::string_view sourceFile,
        std::string_view containingType)
    {
        const auto name = [&]()
        {
            if (declaration.kind == "operatorDeclaration")
            {
                if (const auto* op =
                        FindDescendant(declaration, "overloadableOperator"))
                    return TokenText(*op);
            }
            if (declaration.kind == "conversionDeclaration")
            {
                return std::string(HasDirectToken(declaration, "IMPLICIT")
                                       ? "implicit operator "
                                       : "explicit operator ") +
                       TypeName(declaration);
            }
            if (declaration.kind == "constructorDeclaration")
                return std::string("constructor");
            if (declaration.kind == "destructorDeclaration")
                return std::string("destructor");
            return DirectTokenValue(declaration, "IDENTIFIER");
        }();

        BoundSymbolKind kind = BoundSymbolKind::Method;
        if (declaration.kind == "fieldDeclaration")
            kind = BoundSymbolKind::Field;
        else if (declaration.kind == "propertyDeclaration")
            kind = BoundSymbolKind::Property;
        else if (declaration.kind == "constructorDeclaration")
            kind = BoundSymbolKind::Constructor;
        else if (declaration.kind == "destructorDeclaration")
            kind = BoundSymbolKind::Destructor;
        else if (declaration.kind == "operatorDeclaration")
            kind = BoundSymbolKind::Operator;
        else if (declaration.kind == "conversionDeclaration")
            kind = BoundSymbolKind::Conversion;

        if (declaration.kind == "nestedTypeDeclaration")
        {
            ProcessTopLevel(declaration, unitName, sourceFile, containingType);
            return;
        }

        AddSymbol(
            declaration, wrapper, unitName, sourceFile, containingType,
            kind, name);
        auto& symbol = result.symbols.back();
        if (declaration.kind == "fieldDeclaration" ||
            declaration.kind == "propertyDeclaration")
        {
            symbol.typeName = TypeName(declaration);
        }
        else if (declaration.kind == "methodDeclaration" ||
                 declaration.kind == "operatorDeclaration" ||
                 declaration.kind == "conversionDeclaration")
        {
            symbol.returnTypeName = TypeName(declaration);
            if (HasDirectToken(declaration, "ACTION"))
                symbol.returnTypeName = "void";
        }
    }

    void ProcessTopLevelDeclaration(
        const Node& wrapper,
        std::string_view unitName,
        std::string_view sourceFile)
    {
        for (const auto& child : wrapper.children)
        {
            if (!IsDeclarationKind(child.kind))
                continue;
            ProcessDeclaration(child, wrapper, unitName, sourceFile, {});
        }
    }

    void CollectRoot(
        const SyntaxResult& syntax,
        std::string_view sourceFile)
    {
        const auto& root = syntax.unit.root;
        const auto* header = DirectNode(root, "unitHeader");
        const auto unitName = header ? QualifiedName(*header) : std::string{};
        if (unitName.empty())
            return;

        BoundUnit unit{unitName, std::string(sourceFile), {}, root.span};
        for (const auto* import : DirectNodes(root, "importDeclaration"))
            unit.imports.push_back(ReadImport(*import));
        result.units.push_back(std::move(unit));
        unitNames.insert(unitName);

        for (const auto* topLevel :
             DirectNodes(root, "topLevelDeclaration"))
            ProcessTopLevelDeclaration(*topLevel, unitName, sourceFile);
    }

    bool IsKnownUnit(std::string_view name) const
    {
        static const std::unordered_set<std::string_view> standardUnits = {
            "Qumulus.Standard.Core", "Qumulus.Standard.IO",
            "Qumulus.Standard.Reflection", "Qumulus.Standard.Memory",
            "Qumulus.Standard.Interop"};
        return unitNames.find(std::string(name)) != unitNames.end() ||
               standardUnits.find(name) != standardUnits.end();
    }

    void CheckImports()
    {
        for (const auto& unit : result.units)
        {
            std::unordered_set<std::string> targets;
            std::unordered_set<std::string> aliases;
            for (const auto& import : unit.imports)
            {
                if (!targets.insert(import.unitName).second)
                {
                    AddDiagnostic(
                        "QM3006",
                        "Unit '" + import.unitName +
                            "' is imported more than once.",
                        import.span);
                }
                if (!import.alias.empty() &&
                    !aliases.insert(import.alias).second)
                {
                    AddDiagnostic(
                        "QM3006",
                        "The import alias '" + import.alias +
                            "' is declared more than once in this unit.",
                        import.span);
                }
                if (!IsKnownUnit(import.unitName))
                {
                    AddDiagnostic(
                        "QM3007",
                        "The imported unit '" + import.unitName +
                            "' is not part of this compilation or the standard library.",
                        import.span);
                }
            }
        }
    }

    const BoundUnit* FindUnit(
        std::string_view name,
        std::string_view sourceFile) const
    {
        const auto found = std::find_if(
            result.units.begin(),
            result.units.end(),
            [name, sourceFile](const BoundUnit& unit)
            {
                return unit.name == name && unit.sourceFile == sourceFile;
            });
        return found == result.units.end() ? nullptr : &*found;
    }

    bool HasType(std::string_view name) const
    {
        if (name.empty() || name == "void" || IsPrimitiveType(name) ||
            IsStandardType(name))
            return true;
        const auto standardPrefix = std::string_view("Qumulus.Standard.");
        if (name.substr(0, standardPrefix.size()) == standardPrefix)
        {
            const auto separator = name.rfind('.');
            return separator != std::string_view::npos &&
                   IsStandardType(name.substr(separator + 1));
        }
        return false;
    }

    bool ResolveType(
        std::string_view name,
        const BoundSymbol& context) const
    {
        const auto base = UnwrapTypeName(name);
        if (HasType(base) || FindTypeSymbol(base, context))
            return true;

        const auto* unit = FindUnit(context.unitName, context.sourceFile);
        if (unit)
        {
            for (const auto& import : unit->imports)
            {
                if (!import.alias.empty() &&
                    base.size() > import.alias.size() &&
                    base.substr(0, import.alias.size()) == import.alias &&
                    base[import.alias.size()] == '.')
                {
                    const auto candidate = import.unitName +
                        std::string(base.substr(import.alias.size()));
                    if (typeSymbols.find(candidate) != typeSymbols.end() ||
                        IsStandardType(base.substr(import.alias.size() + 1)))
                        return true;
                }
                const auto candidate = import.unitName + "." + base;
                if (typeSymbols.find(candidate) != typeSymbols.end())
                    return true;
                if (base.find('.') == std::string::npos &&
                    IsStandardType(base))
                    return true;
            }
        }
        if (base.find('.') != std::string::npos &&
            typeSymbols.find(std::string(base)) != typeSymbols.end())
            return true;
        return false;
    }

    void CheckTypeReferences()
    {
        for (const auto& symbol : result.symbols)
        {
            const auto check = [this, &symbol](const std::string& typeName)
            {
                if (typeName.empty() || typeName == "void")
                    return;
                for (const auto& parameter : symbol.genericParameters)
                {
                    if (UnwrapTypeName(typeName) == parameter)
                        return;
                }
                if (!symbol.containingType.empty())
                {
                    const auto* owner = FindSymbol(symbol.containingType);
                    if (owner &&
                        std::find(
                            owner->genericParameters.begin(),
                            owner->genericParameters.end(),
                            UnwrapTypeName(typeName)) !=
                            owner->genericParameters.end())
                        return;
                }
                if (!ResolveType(typeName, symbol))
                {
                    AddDiagnostic(
                        "QM3002",
                        "The type '" + typeName + "' used by '" +
                            symbol.qualifiedName +
                            "' could not be resolved.",
                        symbol.span);
                }
                if (symbol.kind == BoundSymbolKind::Operator)
                {
                    const auto* owner = FindSymbol(symbol.containingType);
                    const bool containsOwner = owner && std::any_of(
                        symbol.parameters.begin(),
                        symbol.parameters.end(),
                        [&owner](const BoundParameter& parameter)
                        {
                            const auto parameterType =
                                UnwrapTypeName(parameter.typeName);
                            return parameterType == owner->name ||
                                   parameterType == owner->qualifiedName;
                        });
                    if (!containsOwner)
                    {
                        AddDiagnostic(
                            "QM3019",
                            "At least one operator parameter must have the containing type.",
                            symbol.span);
                    }
                }
            };
            check(symbol.typeName);
            check(symbol.returnTypeName);
            check(symbol.baseTypeName);
            for (const auto& implemented : symbol.implementedTypes)
                check(implemented);
            for (const auto& parameter : symbol.parameters)
                check(parameter.typeName);
        }
    }

    const BoundSymbol* FindSymbol(std::string_view qualifiedName) const
    {
        const auto found = std::find_if(
            result.symbols.begin(),
            result.symbols.end(),
            [qualifiedName](const BoundSymbol& symbol)
            {
                return symbol.qualifiedName == qualifiedName;
            });
        return found == result.symbols.end() ? nullptr : &*found;
    }

    const BoundSymbol* FindTypeSymbol(
        std::string_view name,
        const BoundSymbol& context) const
    {
        const auto find = [this](const std::string& qualifiedName)
        {
            const auto found = typeSymbols.find(qualifiedName);
            return found == typeSymbols.end()
                ? static_cast<const BoundSymbol*>(nullptr)
                : &result.symbols[found->second];
        };
        if (const auto* exact = find(std::string(name)))
            return exact;
        if (name.find('.') != std::string_view::npos)
        {
            const auto* unit = FindUnit(context.unitName, context.sourceFile);
            if (unit)
            {
                for (const auto& import : unit->imports)
                {
                    if (!import.alias.empty() &&
                        name.size() > import.alias.size() &&
                        name.substr(0, import.alias.size()) == import.alias &&
                        name[import.alias.size()] == '.')
                    {
                        if (const auto* aliased = find(
                                import.unitName +
                                std::string(name.substr(import.alias.size()))))
                            return aliased;
                    }
                }
            }
            return nullptr;
        }

        const auto sameUnit = context.unitName + "." + std::string(name);
        if (const auto* local = find(sameUnit))
            return local;
        if (!context.containingType.empty())
        {
            const auto nested =
                context.containingType + "." + std::string(name);
            if (const auto* local = find(nested))
                return local;
        }
        const auto* unit = FindUnit(context.unitName, context.sourceFile);
        if (unit)
        {
            for (const auto& import : unit->imports)
            {
                if (const auto* imported =
                        find(import.unitName + "." + std::string(name)))
                    return imported;
            }
        }
        const BoundSymbol* match = nullptr;
        for (const auto& symbol : result.symbols)
        {
            if (symbol.name != name ||
                typeSymbols.find(symbol.qualifiedName) == typeSymbols.end())
                continue;
            if (match)
                return nullptr;
            match = &symbol;
        }
        return match;
    }

    std::string SignatureKey(const BoundSymbol& symbol) const
    {
        std::string key = symbol.qualifiedName + "(";
        for (const auto& parameter : symbol.parameters)
        {
            key += parameter.typeName;
            key.push_back(';');
        }
        key.push_back(')');
        return key;
    }

    void CheckDuplicates()
    {
        std::unordered_map<std::string, std::size_t> declarations;
        for (std::size_t index = 0; index < result.symbols.size(); ++index)
        {
            const auto& symbol = result.symbols[index];
            const bool overloadable =
                symbol.kind == BoundSymbolKind::Method ||
                symbol.kind == BoundSymbolKind::Operator ||
                symbol.kind == BoundSymbolKind::Conversion ||
                symbol.kind == BoundSymbolKind::Constructor ||
                symbol.kind == BoundSymbolKind::GlobalFunction;
            const auto key = overloadable
                ? SignatureKey(symbol)
                : symbol.qualifiedName;
            const auto [it, inserted] = declarations.emplace(key, index);
            if (!inserted)
            {
                AddDiagnostic(
                    "QM3001",
                    "The declaration '" + symbol.name +
                        "' duplicates an existing declaration with the same signature.",
                    symbol.span);
            }

            std::unordered_set<std::string> parameterNames;
            for (const auto& parameter : symbol.parameters)
            {
                if (!parameterNames.insert(parameter.name).second)
                {
                    AddDiagnostic(
                        "QM3001",
                        "The parameter '" + parameter.name +
                            "' is declared more than once in this signature.",
                        parameter.span);
                }
            }
        }
    }

    std::optional<std::string> ImplementedId(const BoundSymbol& symbol)
    {
        std::optional<std::string> value;
        for (const auto& attribute : symbol.attributes)
        {
            if (attribute.name != "Implemented" &&
                attribute.name != "ImplementedAttribute")
                continue;
            if (attribute.arguments.size() != 1)
            {
                AddDiagnostic(
                    "QM3012",
                    "ImplementedAttribute requires exactly one non-empty string argument.",
                    attribute.span);
                continue;
            }
            auto decoded = DecodeStringLiteral(attribute.arguments.front());
            if (decoded.empty())
            {
                AddDiagnostic(
                    "QM3012",
                    "ImplementedAttribute requires exactly one non-empty string argument.",
                    attribute.span);
                continue;
            }
            if (value)
            {
                AddDiagnostic(
                    "QM3012",
                    "A runtime declaration can have only one ImplementedAttribute.",
                    attribute.span);
                continue;
            }
            value = std::move(decoded);
        }
        return value;
    }

    bool HasImplementedAttribute(const BoundSymbol& symbol) const
    {
        return std::any_of(
            symbol.attributes.begin(),
            symbol.attributes.end(),
            [](const BoundAttribute& attribute)
            {
                return attribute.name == "Implemented" ||
                       attribute.name == "ImplementedAttribute";
            });
    }

    bool HasLocalOrParameter(
        std::string_view name,
        const BoundSymbol& symbol,
        const Node& body) const
    {
        for (const auto& parameter : symbol.parameters)
        {
            if (parameter.name == name)
                return true;
        }
        std::vector<const Node*> declarations;
        FindDescendants(body, "variableDeclaration", declarations);
        for (const auto* declaration : declarations)
        {
            if (DirectTokenValue(*declaration, "IDENTIFIER") == name)
                return true;
        }
        return false;
    }

    const BoundSymbol* FindMember(
        std::string_view owner,
        std::string_view name) const
    {
        const auto found = std::find_if(
            result.symbols.begin(),
            result.symbols.end(),
            [owner, name](const BoundSymbol& symbol)
            {
                return symbol.containingType == owner &&
                       symbol.name == name;
            });
        return found == result.symbols.end() ? nullptr : &*found;
    }

    const BoundSymbol* FindMemberInHierarchy(
        std::string_view owner,
        std::string_view name,
        const BoundSymbol& context) const
    {
        std::unordered_set<std::string> visited;
        auto current = std::string(owner);
        while (!current.empty() && visited.insert(current).second)
        {
            if (const auto* member = FindMember(current, name))
                return member;
            const auto* type = FindSymbol(current);
            if (!type || type->baseTypeName.empty())
                break;
            const auto* base = FindTypeSymbol(type->baseTypeName, context);
            if (!base)
                break;
            current = base->qualifiedName;
        }
        return nullptr;
    }

    std::vector<const BoundSymbol*> FindMembersInHierarchy(
        std::string_view owner,
        std::string_view name,
        const BoundSymbol& context) const
    {
        std::vector<const BoundSymbol*> members;
        std::unordered_set<std::string> visited;
        auto current = std::string(owner);
        while (!current.empty() && visited.insert(current).second)
        {
            for (const auto& symbol : result.symbols)
            {
                if (symbol.containingType == current && symbol.name == name)
                    members.push_back(&symbol);
            }
            const auto* type = FindSymbol(current);
            if (!type || type->baseTypeName.empty())
                break;
            const auto* base = FindTypeSymbol(type->baseTypeName, context);
            if (!base)
                break;
            current = base->qualifiedName;
        }
        return members;
    }

    std::string InferExpressionType(
        const Node& expression,
        const BoundSymbol& context,
        const Node& body) const
    {
        std::unordered_set<const Node*> visiting;
        return InferExpressionType(expression, context, body, visiting);
    }

    std::string InferExpressionType(
        const Node& expression,
        const BoundSymbol& context,
        const Node& body,
        std::unordered_set<const Node*>& visiting) const
    {
        if (!visiting.insert(&expression).second)
            return {};
        const auto* literal = FindDescendant(expression, "literal");
        if (literal)
        {
            if (const auto* integer = FindDescendant(*literal, "INTEGER_LITERAL"))
                return "int";
            if (const auto* floating = FindDescendant(*literal, "FLOAT_LITERAL"))
                return !floating->value.empty() &&
                        (floating->value.back() == 'f' ||
                         floating->value.back() == 'F')
                    ? "float"
                    : "double";
            if (FindDescendant(*literal, "STRING_LITERAL") ||
                FindDescendant(*literal, "TRIPLE_STRING_LITERAL"))
                return "string";
            if (FindDescendant(*literal, "CHARACTER_LITERAL"))
                return "char";
            if (FindDescendant(*literal, "TRUE") ||
                FindDescendant(*literal, "FALSE"))
                return "bool";
        }
        if (const auto* primary = FindDescendant(expression, "primaryExpression"))
        {
            if (HasDirectToken(*primary, "SELF"))
                return context.containingType;
            if (const auto* construction =
                    FindDescendant(*primary, "newExpression"))
            {
                if (const auto* type = DirectNode(*construction, "baseTypeName"))
                    return TokenText(*type);
            }
            const auto name = DirectTokenValue(*primary, "IDENTIFIER");
            if (!name.empty())
            {
                for (const auto& parameter : context.parameters)
                {
                    if (parameter.name == name)
                        return parameter.typeName;
                }
                std::vector<const Node*> locals;
                FindDescendants(body, "variableDeclaration", locals);
                for (const auto* local : locals)
                {
                    if (DirectTokenValue(*local, "IDENTIFIER") != name)
                        continue;
                    const auto declared = TypeName(*local);
                    if (!declared.empty())
                        return declared;
                    if (const auto* initializer =
                            DirectNode(*local, "expression"))
                    {
                        const auto inferred =
                            InferExpressionType(
                                *initializer, context, body, visiting);
                        if (!inferred.empty())
                        {
                            visiting.erase(&expression);
                            return inferred;
                        }
                    }
                }
                if (const auto* member =
                        FindMemberInHierarchy(
                            context.containingType, name, context))
                {
                    if (!member->typeName.empty())
                    {
                        visiting.erase(&expression);
                        return member->typeName;
                    }
                    visiting.erase(&expression);
                    return member->returnTypeName;
                }
                if (const auto* type = FindTypeSymbol(name, context))
                {
                    visiting.erase(&expression);
                    return type->qualifiedName;
                }
            }
        }
        visiting.erase(&expression);
        return {};
    }

    std::string ReceiverType(
        const Node& primary,
        const BoundSymbol& symbol,
        const Node& body,
        bool& isType) const
    {
        isType = false;
        if (HasDirectToken(primary, "SELF"))
            return symbol.containingType;
        if (HasDirectToken(primary, "BASE"))
        {
            const auto* owner = FindSymbol(symbol.containingType);
            const auto* base = owner && !owner->baseTypeName.empty()
                ? FindTypeSymbol(owner->baseTypeName, *owner)
                : nullptr;
            return base ? base->qualifiedName : std::string{};
        }

        const auto name = DirectTokenValue(primary, "IDENTIFIER");
        if (!name.empty())
        {
            const bool isVariable =
                HasLocalOrParameter(name, symbol, body) ||
                FindMemberInHierarchy(
                    symbol.containingType, name, symbol) != nullptr;
            if (!isVariable)
            {
                if (const auto* type = FindTypeSymbol(name, symbol))
                {
                    isType = true;
                    return type->qualifiedName;
                }
            }
        }

        auto type = InferExpressionType(primary, symbol, body);
        if (const auto* resolved = FindTypeSymbol(type, symbol))
            type = resolved->qualifiedName;
        return type;
    }

    void CheckCallArities(const Node& body, const BoundSymbol& symbol)
    {
        std::vector<const Node*> expressions;
        FindDescendants(body, "postfixExpression", expressions);
        for (const auto* expression : expressions)
        {
            const auto* primary =
                DirectNode(*expression, "primaryExpression");
            if (!primary)
                continue;
            const auto parts = DirectNodes(*expression, "postfixPart");
            const Node* callPart = nullptr;
            const Node* memberPart = nullptr;
            for (const auto* part : parts)
            {
                if (HasDirectToken(*part, "DOT"))
                    memberPart = part;
                if (HasDirectToken(*part, "LPAREN"))
                {
                    callPart = part;
                    break;
                }
            }
            if (!callPart)
                continue;

            const auto argumentList =
                DirectNode(*callPart, "argumentList");
            const auto argumentCount = argumentList
                ? DirectNodes(*argumentList, "expression").size()
                : 0;
            const auto callName = memberPart
                ? DirectTokenValue(*memberPart, "IDENTIFIER")
                : DirectTokenValue(*primary, "IDENTIFIER");
            if (callName.empty())
                continue;

            std::vector<const BoundSymbol*> candidates;
            if (memberPart)
            {
                bool receiverIsType = false;
                const auto receiverType =
                    ReceiverType(*primary, symbol, body, receiverIsType);
                if (!receiverType.empty())
                {
                    candidates = FindMembersInHierarchy(
                        receiverType, callName, symbol);
                }
            }
            else
            {
                const auto found = symbolsByName.find(callName);
                if (found != symbolsByName.end())
                {
                    for (const auto index : found->second)
                    {
                        const auto& candidate = result.symbols[index];
                        if (candidate.kind == BoundSymbolKind::GlobalFunction &&
                            (candidate.unitName == symbol.unitName ||
                             candidate.unitName == "Qumulus.Standard.IO"))
                            candidates.push_back(&candidate);
                        else if ((candidate.kind == BoundSymbolKind::Method ||
                                  candidate.kind == BoundSymbolKind::Operator) &&
                                 candidate.containingType ==
                                     symbol.containingType)
                            candidates.push_back(&candidate);
                    }
                }
                if (candidates.empty())
                {
                    if (const auto* type = FindTypeSymbol(callName, symbol))
                    {
                        for (const auto& candidate : result.symbols)
                        {
                            if (candidate.kind == BoundSymbolKind::Constructor &&
                                candidate.containingType == type->qualifiedName)
                                candidates.push_back(&candidate);
                        }
                    }
                }
            }

            if (candidates.empty())
                continue;
            const auto matching = std::find_if(
                candidates.begin(),
                candidates.end(),
                [argumentCount](const BoundSymbol* candidate)
                {
                    return candidate->parameters.size() == argumentCount;
                });
            if (matching == candidates.end())
            {
                AddDiagnostic(
                    "QM3020",
                    "No overload of '" + callName + "' accepts " +
                        std::to_string(argumentCount) + " argument(s).",
                    callPart->span);
            }
        }
    }

    bool CanAssign(std::string_view target, std::string_view source) const
    {
        if (target == source || target == "object")
            return true;
        const auto isInteger = [](std::string_view type)
        {
            return type == "byte" || type == "sbyte" || type == "short" ||
                   type == "ushort" || type == "int" || type == "uint" ||
                   type == "long" || type == "ulong";
        };
        if (target == "double" && (source == "float" || isInteger(source)))
            return true;
        if (target == "float" && isInteger(source))
            return true;
        return false;
    }

    void CheckInitializerTypes(
        const Node& body,
        const BoundSymbol& symbol)
    {
        std::vector<const Node*> declarations;
        FindDescendants(body, "variableDeclaration", declarations);
        for (const auto* declaration : declarations)
        {
            const auto declared = TypeName(*declaration);
            const auto* initializer = DirectNode(*declaration, "expression");
            if (declared.empty() || !initializer)
                continue;
            const auto inferred =
                InferExpressionType(*initializer, symbol, body);
            if (!inferred.empty() && !CanAssign(declared, inferred))
            {
                AddDiagnostic(
                    "QM4001",
                    "A value of type '" + inferred +
                        "' cannot be assigned to a variable of type '" +
                        declared + "'.",
                    initializer->span);
            }
        }
    }

    void CheckReturnTypes(const Node& body, const BoundSymbol& symbol)
    {
        std::vector<const Node*> statements;
        FindDescendants(body, "statement", statements);
        for (const auto* statement : statements)
        {
            if (!HasDirectToken(*statement, "RETURN"))
                continue;
            const auto* expression = DirectNode(*statement, "expression");
            if (!expression)
                continue;
            const auto inferred =
                InferExpressionType(*expression, symbol, body);
            if (!inferred.empty() &&
                !CanAssign(symbol.returnTypeName, inferred))
            {
                AddDiagnostic(
                    "QM4001",
                    "A value of type '" + inferred +
                        "' cannot be returned from a function that returns '" +
                        symbol.returnTypeName + "'.",
                    expression->span);
            }
        }
    }

    void CheckConstAssignments(const Node& body, const BoundSymbol& symbol)
    {
        std::vector<const Node*> assignments;
        FindDescendants(body, "assignmentExpression", assignments);
        std::vector<const Node*> locals;
        FindDescendants(body, "variableDeclaration", locals);
        for (const auto* assignment : assignments)
        {
            if (!DirectNode(*assignment, "assignmentOperator"))
                continue;
            const auto* left = DirectNode(*assignment, "conditionalExpression");
            if (!left)
                continue;
            std::string targetName;
            if (const auto* primary = FindDescendant(*left, "primaryExpression"))
                targetName = DirectTokenValue(*primary, "IDENTIFIER");
            if (targetName.empty())
                continue;

            const bool constantLocal = std::any_of(
                locals.begin(),
                locals.end(),
                [targetName](const Node* local)
                {
                    return HasDirectToken(*local, "CONST") &&
                           DirectTokenValue(*local, "IDENTIFIER") == targetName;
                });
            const auto* member =
                FindMemberInHierarchy(symbol.containingType, targetName, symbol);
            if (constantLocal || (member && member->isConst))
            {
                AddDiagnostic(
                    "QM4012",
                    "The constant '" + targetName + "' cannot be reassigned.",
                    assignment->span);
            }
        }
    }

    void CheckMemberAccess(
        const Node& body,
        const BoundSymbol& symbol,
        bool globalFunction)
    {
        std::vector<const Node*> postfixExpressions;
        FindDescendants(body, "postfixExpression", postfixExpressions);
        for (const auto* expression : postfixExpressions)
        {
            const auto* primary =
                DirectNode(*expression, "primaryExpression");
            if (!primary)
                continue;

            std::string receiverType;
            bool receiverIsType = false;
            if (HasDirectToken(*primary, "SELF"))
                receiverType = symbol.containingType;
            else if (HasDirectToken(*primary, "BASE"))
            {
                const auto* owner = FindSymbol(symbol.containingType);
                const auto* base = owner && !owner->baseTypeName.empty()
                    ? FindTypeSymbol(owner->baseTypeName, *owner)
                    : nullptr;
                if (base)
                    receiverType = base->qualifiedName;
            }
            else
            {
                const auto name = DirectTokenValue(*primary, "IDENTIFIER");
                if (!name.empty())
                {
                    const bool isVariable =
                        HasLocalOrParameter(name, symbol, body) ||
                        FindMemberInHierarchy(
                            symbol.containingType, name, symbol) != nullptr;
                    if (!isVariable)
                    {
                        if (const auto* type = FindTypeSymbol(name, symbol))
                        {
                            receiverType = type->qualifiedName;
                            receiverIsType = true;
                        }
                    }
                    if (receiverType.empty())
                        receiverType =
                            InferExpressionType(*primary, symbol, body);
                }
                else
                    receiverType = InferExpressionType(*primary, symbol, body);
            }
                if (!receiverType.empty())
                {
                    if (const auto* resolved =
                            FindTypeSymbol(receiverType, symbol))
                    {
                        receiverType = resolved->qualifiedName;
                    }
                }

            for (const auto* part : DirectNodes(*expression, "postfixPart"))
            {
                if (!HasDirectToken(*part, "DOT"))
                    continue;
                const auto memberName =
                    DirectTokenValue(*part, "IDENTIFIER");
                if (memberName.empty() || receiverType.empty())
                    continue;
                const auto* receiver = FindSymbol(receiverType);
                if (!receiver)
                    continue;
                const auto* member =
                    FindMemberInHierarchy(receiverType, memberName, symbol);
                if (!member)
                {
                    AddDiagnostic(
                        "QM3002",
                        "Type '" + receiverType + "' has no member named '" +
                            memberName + "'.",
                        part->span);
                    receiverType.clear();
                    continue;
                }

                const bool accessible =
                    member->accessibility == Accessibility::Public ||
                    (member->accessibility == Accessibility::Internal &&
                     member->unitName == symbol.unitName) ||
                    (member->accessibility == Accessibility::Private &&
                     member->containingType == symbol.containingType);
                if (!accessible)
                {
                    AddDiagnostic(
                        "QM3005",
                        "The member '" + memberName +
                            "' is not accessible from this declaration.",
                        part->span);
                }
                if ((globalFunction || symbol.isStatic) && !member->isStatic)
                {
                    AddDiagnostic(
                        "QM3011",
                        "An instance member cannot be accessed from a static or global function.",
                        part->span);
                }
                if (receiverIsType && !member->isStatic)
                {
                    AddDiagnostic(
                        "QM3010",
                        "An instance member must be accessed through an instance.",
                        part->span);
                }
                if (!receiverIsType && member->isStatic)
                {
                    AddDiagnostic(
                        "QM3010",
                        "A static member must be accessed through its type.",
                        part->span);
                }
                receiverIsType = false;
                receiverType = !member->typeName.empty()
                    ? member->typeName
                    : member->returnTypeName;
                if (receiverType == "void")
                    receiverType.clear();
            }
        }
    }

    bool IsKnownExpressionName(
        std::string_view name,
        const BoundSymbol& symbol,
        const Node& body) const
    {
        if (HasLocalOrParameter(name, symbol, body) ||
            FindMemberInHierarchy(symbol.containingType, name, symbol) ||
            symbolsByName.find(std::string(name)) != symbolsByName.end())
            return true;
        static const std::unordered_set<std::string_view> preludeNames = {
            "Print", "PrintLine", "GetType"};
        return preludeNames.find(name) != preludeNames.end();
    }

    void CheckExpressionNames(
        const Node& body,
        const BoundSymbol& symbol,
        bool globalFunction)
    {
        std::vector<const Node*> expressions;
        FindDescendants(body, "primaryExpression", expressions);
        for (const auto* expression : expressions)
        {
            if (HasDirectToken(*expression, "SELF") &&
                (globalFunction || symbol.isStatic))
            {
                AddDiagnostic(
                    "QM3011",
                    "'self' is available only in an instance member.",
                    expression->span);
            }
            if (HasDirectToken(*expression, "BASE"))
            {
                const auto* owner = FindSymbol(symbol.containingType);
                if (globalFunction || symbol.isStatic || !owner ||
                    owner->baseTypeName.empty())
                {
                    AddDiagnostic(
                        "QM3011",
                        "'base' is available only in an instance member of a derived type.",
                        expression->span);
                }
            }
            const auto name = DirectTokenValue(*expression, "IDENTIFIER");
            if (name.empty())
                continue;
            if (!IsKnownExpressionName(name, symbol, body))
            {
                AddDiagnostic(
                    "QM3002",
                    "The name '" + name +
                        "' could not be resolved in this scope.",
                    expression->span);
                continue;
            }
            const auto* member = FindMember(symbol.containingType, name);
            if (member && !member->isStatic &&
                (globalFunction || symbol.isStatic))
            {
                AddDiagnostic(
                    "QM3011",
                    "An instance member cannot be referenced from a static or global function.",
                    expression->span);
            }
        }
    }

    void CheckControlFlow(
        const Node& node,
        const BoundSymbol& symbol,
        unsigned loopDepth)
    {
        const bool isStatement = node.kind == "statement";
        const bool isLoop = isStatement &&
            (HasDirectToken(node, "WHILE") || HasDirectToken(node, "FOR"));
        if (isStatement &&
            (HasDirectToken(node, "BREAK") ||
             HasDirectToken(node, "CONTINUE")) &&
            loopDepth == 0)
        {
            AddDiagnostic(
                "QM4003",
                "A break or continue statement must appear inside a loop.",
                node.span);
        }
        if (isStatement && HasDirectToken(node, "RETURN"))
        {
            const bool hasExpression = DirectNode(node, "expression") != nullptr;
            if (symbol.returnTypeName == "void" && hasExpression)
            {
                AddDiagnostic(
                    "QM4008",
                    "An action or void function cannot return a value.",
                    node.span);
            }
            else if (symbol.returnTypeName != "void" && !hasExpression)
            {
                AddDiagnostic(
                    "QM4002",
                    "This function must return a value of type '" +
                        symbol.returnTypeName + "'.",
                    node.span);
            }
        }
        for (const auto& child : node.children)
            CheckControlFlow(child, symbol, loopDepth + (isLoop ? 1u : 0u));
    }

    void CheckRuntimeBinding(BoundSymbol& symbol)
    {
        const auto implementedId = ImplementedId(symbol);
        if (symbol.isRuntime)
        {
            if (!implementedId)
            {
                AddDiagnostic(
                    "QM3013",
                    "A runtime declaration must have an ImplementedAttribute with a stable method identifier.",
                    symbol.span);
            }
            else
            {
                const auto [owner, inserted] =
                    bindingIdOwners.emplace(*implementedId, symbol.qualifiedName);
                if (!inserted)
                {
                    AddDiagnostic(
                        "QM3014",
                        "The runtime method identifier '" + *implementedId +
                            "' is already assigned to '" + owner->second + "'.",
                        symbol.span);
                }
                symbol.fullMethodName = *implementedId;
            }
        }
        else if (HasImplementedAttribute(symbol))
        {
            AddDiagnostic(
                "QM3013",
                "ImplementedAttribute can be used only on a runtime declaration.",
                symbol.span);
        }
        if (symbol.isRuntime && symbol.isExtern)
        {
            AddDiagnostic(
                "QM3015",
                "A declaration cannot be both runtime-backed and externally linked.",
                symbol.span);
        }
        if ((symbol.isRuntime || symbol.isExtern) && symbol.hasBody)
        {
            AddDiagnostic(
                "QM4019",
                "A runtime or external declaration must not include a source body.",
                symbol.span);
        }
        if (symbol.isAbstract && symbol.hasBody)
        {
            AddDiagnostic(
                "QM3016",
                "An abstract member must not include a body.",
                symbol.span);
        }
    }

    void CheckMethod(BoundSymbol& symbol, const PendingSymbol& item)
    {
        CheckRuntimeBinding(symbol);
        const auto* body = DirectNode(*item.declaration, "block");
        if (!body)
            return;
        CheckExpressionNames(*body, symbol, item.globalFunction);
        CheckMemberAccess(*body, symbol, item.globalFunction);
        CheckCallArities(*body, symbol);
        CheckInitializerTypes(*body, symbol);
        CheckReturnTypes(*body, symbol);
        CheckConstAssignments(*body, symbol);
        CheckControlFlow(*body, symbol, 0);

        if ((symbol.kind == BoundSymbolKind::Operator ||
             symbol.kind == BoundSymbolKind::Conversion) &&
            !symbol.isStatic)
        {
            AddDiagnostic(
                "QM3017",
                "An operator declaration must be static.",
                symbol.span);
        }
        if (symbol.kind == BoundSymbolKind::Operator &&
            symbol.parameters.size() != 1 &&
            symbol.parameters.size() != 2)
        {
            AddDiagnostic(
                "QM3018",
                "An operator must declare one operand for a unary operator or two operands for a binary operator.",
                symbol.span);
        }
        if (symbol.kind == BoundSymbolKind::Conversion &&
            symbol.parameters.size() != 1)
        {
            AddDiagnostic(
                "QM3018",
                "A conversion operator must declare exactly one source parameter.",
                symbol.span);
        }
    }

    void CheckOverrideAndTypeRules()
    {
        for (const auto& symbol : result.symbols)
        {
            if (symbol.kind == BoundSymbolKind::ValueType &&
                !symbol.baseTypeName.empty())
            {
                AddDiagnostic(
                    "QM4005",
                    "A value type cannot inherit from another type.",
                    symbol.span);
            }
            if (!symbol.isOverride)
                continue;
            const auto* owner = FindSymbol(symbol.containingType);
            const auto* base = owner && !owner->baseTypeName.empty()
                ? FindTypeSymbol(owner->baseTypeName, *owner)
                : nullptr;
            if (!base)
            {
                AddDiagnostic(
                    "QM4016",
                    "An override must belong to a type that inherits from a resolvable base type.",
                    symbol.span);
                continue;
            }
            const auto expected = SignatureKey(symbol);
            const auto candidate = std::find_if(
                result.symbols.begin(),
                result.symbols.end(),
                [&base, &symbol, &expected, this](const BoundSymbol& other)
                {
                    return other.containingType == base->qualifiedName &&
                           SignatureKey(other) == expected &&
                           (other.kind == BoundSymbolKind::Method ||
                            other.kind == BoundSymbolKind::Operator);
                });
            if (candidate == result.symbols.end() || !candidate->isVirtual)
            {
                AddDiagnostic(
                    "QM4016",
                    "No matching virtual base member exists for this override.",
                    symbol.span);
            }
        }
    }

    void CheckInheritanceCycles()
    {
        std::unordered_map<std::string, unsigned char> states;
        std::function<void(const BoundSymbol&)> visit;
        visit = [&](const BoundSymbol& symbol)
        {
            if (symbol.baseTypeName.empty())
                return;
            auto& state = states[symbol.qualifiedName];
            if (state == 2)
                return;
            if (state == 1)
            {
                AddDiagnostic(
                    "QM3003",
                    "The inheritance chain for '" + symbol.qualifiedName +
                        "' contains a cycle.",
                    symbol.span);
                return;
            }
            state = 1;
            const auto* base = FindTypeSymbol(symbol.baseTypeName, symbol);
            if (base)
                visit(*base);
            state = 2;
        };
        for (const auto& symbol : result.symbols)
        {
            if (symbol.kind == BoundSymbolKind::Type ||
                symbol.kind == BoundSymbolKind::Exception)
                visit(symbol);
        }
    }

    void CheckBodies()
    {
        for (const auto& item : pending)
        {
            auto& symbol = result.symbols[item.symbolIndex];
            if (symbol.kind == BoundSymbolKind::GlobalFunction ||
                symbol.kind == BoundSymbolKind::Method ||
                symbol.kind == BoundSymbolKind::Operator ||
                symbol.kind == BoundSymbolKind::Conversion ||
                symbol.kind == BoundSymbolKind::Constructor ||
                symbol.kind == BoundSymbolKind::Destructor)
                CheckMethod(symbol, item);
            else
                CheckRuntimeBinding(symbol);
        }
    }

    void CheckStaticTypes()
    {
        for (const auto& type : result.symbols)
        {
            if (type.kind != BoundSymbolKind::Type ||
                !type.isStatic)
                continue;
            for (const auto& member : result.symbols)
            {
                if (member.containingType == type.qualifiedName &&
                    !member.isStatic)
                {
                    AddDiagnostic(
                        "QM4018",
                        "Every member of a static type must also be static.",
                        member.span);
                }
            }
        }
    }

    void SortDiagnostics()
    {
        std::stable_sort(
            result.diagnostics.begin(),
            result.diagnostics.end(),
            [](const Diagnostic& left, const Diagnostic& right)
            {
                if (left.span.file != right.span.file)
                    return left.span.file < right.span.file;
                return left.span.start.offset < right.span.start.offset;
            });
    }
};

} // namespace

bool BoundCompilation::HasErrors() const noexcept
{
    return std::any_of(
        diagnostics.begin(),
        diagnostics.end(),
        [](const Diagnostic& diagnostic)
        {
            return diagnostic.severity == DiagnosticSeverity::Error;
        });
}

const BoundSymbol* BoundCompilation::FindSymbol(
    std::string_view qualifiedName) const noexcept
{
    const auto found = std::find_if(
        symbols.begin(),
        symbols.end(),
        [qualifiedName](const BoundSymbol& symbol)
        {
            return symbol.qualifiedName == qualifiedName;
        });
    return found == symbols.end() ? nullptr : &*found;
}

BoundCompilation Bind(
    const std::vector<SyntaxResult>& syntaxTrees,
    const BinderOptions& options)
{
    BoundCompilation result;
    result.languageVersion = options.languageVersion;
    result.syntaxTrees = syntaxTrees;

    LanguageVersion version;
    if (!TryParseLanguageVersion(options.languageVersion, version) ||
        !IsSupportedLanguageVersion(version))
    {
        const auto span = syntaxTrees.empty()
            ? SourceSpan{}
            : syntaxTrees.front().unit.root.span;
        result.diagnostics.push_back(
            {"QM3000",
             DiagnosticSeverity::Error,
             "Qumulus language version '" + options.languageVersion +
                 "' is not supported. The supported version is 1.0.",
             span});
        return result;
    }

    State state(result);
    for (std::size_t index = 0; index < syntaxTrees.size(); ++index)
    {
        const auto& syntax = syntaxTrees[index];
        result.diagnostics.insert(
            result.diagnostics.end(),
            syntax.diagnostics.begin(),
            syntax.diagnostics.end());
        if (syntax.HasErrors())
            continue;
        const auto* header = DirectNode(syntax.unit.root, "unitHeader");
        const auto unitName = header ? QualifiedName(*header) : std::string{};
        if (unitName.empty())
        {
            state.AddDiagnostic(
                "QM2004",
                "Every source file must begin with a unit declaration.",
                syntax.unit.root.span);
            continue;
        }
        state.CollectRoot(syntax, syntax.unit.root.span.file);
    }

    state.CheckImports();
    state.CheckDuplicates();
    state.CheckTypeReferences();
    state.CheckInheritanceCycles();
    state.CheckStaticTypes();
    state.CheckBodies();
    state.CheckOverrideAndTypeRules();
    state.SortDiagnostics();
    return result;
}

} // namespace qumulus
