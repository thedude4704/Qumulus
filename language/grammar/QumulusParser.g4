parser grammar QumulusParser;

options { tokenVocab=QumulusLexer; }

compilationUnit
    : NEWLINE* unitHeader importDeclaration* topLevelDeclaration* EOF
    ;

unitHeader: UNIT qualifiedName NEWLINE;
importDeclaration: IMPORT qualifiedName (AS IDENTIFIER)? NEWLINE;
qualifiedName: IDENTIFIER (DOT IDENTIFIER)*;

topLevelDeclaration
    : attributeApplication* (
        nestedUnitDeclaration
        | typeDeclaration
        | valueTypeDeclaration
        | enumDeclaration
        | contractDeclaration
        | exceptionDeclaration
        | attributeDeclaration
        | globalFunctionDeclaration
      )
    ;

nestedUnitDeclaration
    : UNIT IDENTIFIER COLON NEWLINE INDENT importDeclaration* topLevelDeclaration* DEDENT
    ;
attributeApplication: AT qualifiedName (LPAREN argumentList? RPAREN)? NEWLINE;
attributeUse: AT qualifiedName (LPAREN argumentList? RPAREN);
attributeDeclaration
    : visibility? ATTR IDENTIFIER (LPAREN parameterList? RPAREN)?
      (INHERITS typeReference)? NEWLINE
    ;

visibility: PUB | PRIV | INTERNAL;
typeModifier: visibility | STATIC | ABSTRACT;
methodModifier: visibility | STATIC | VIRTUAL | OVERRIDE | ABSTRACT | RUNTIME | EXTERN | UNSAFE;
implementationModifier: RUNTIME | EXTERN | UNSAFE;
genericParameters: LESS IDENTIFIER (COMMA IDENTIFIER)* GREATER;
genericArguments: LESS typeReference (COMMA typeReference)* GREATER;
whereClause: WHERE IDENTIFIER COLON constraintExpression NEWLINE;
constraintExpression: constraintAnd (PIPE constraintAnd)*;
constraintAnd: constraintAtom (AMPERSAND constraintAtom)*;
constraintAtom: typeReference | LPAREN constraintExpression RPAREN;
typeReferenceList: typeReference (COMMA typeReference)*;

typeDeclaration
    : typeModifier* TYPE IDENTIFIER genericParameters?
      (INHERITS typeReference)? (IMPLEMENTS typeReferenceList)?
      COLON typeBody
    ;
valueTypeDeclaration
    : visibility? VALT IDENTIFIER genericParameters?
      (IMPLEMENTS typeReferenceList)? COLON valueTypeBody
    ;
enumDeclaration
    : visibility? ENUM IDENTIFIER (HASBASE typeReference)? COLON NEWLINE INDENT enumMember+ DEDENT
    ;
enumMember: attributeApplication* IDENTIFIER (EQUALS expression)? NEWLINE;
contractDeclaration
    : visibility? CONTRACT IDENTIFIER genericParameters? COLON NEWLINE INDENT
      whereClause* contractMember+ DEDENT
    ;
contractMember
    : ACTION IDENTIFIER genericParameters? LPAREN parameterList? RPAREN NEWLINE
    | typeReference IDENTIFIER genericParameters? LPAREN parameterList? RPAREN NEWLINE
    | PROP typeReference IDENTIFIER COLON NEWLINE INDENT (GET | SET) NEWLINE+ DEDENT
    ;
exceptionDeclaration
    : visibility? EXCEPTION IDENTIFIER (INHERITS typeReference)? COLON typeBody
    ;

globalFunctionDeclaration
    : UNSAFE? (
        ACTION IDENTIFIER genericParameters? LPAREN parameterList? RPAREN COLON block
        | typeReference IDENTIFIER genericParameters? LPAREN parameterList? RPAREN COLON block
      )
    ;

typeMember
    : PASS NEWLINE
    | attributeApplication* (
        nestedTypeDeclaration
        | fieldDeclaration
        | propertyDeclaration
        | constructorDeclaration
        | destructorDeclaration
        | operatorDeclaration
        | conversionDeclaration
        | methodDeclaration
      )
    ;
valueTypeMember
    : PASS NEWLINE
    | attributeApplication* (
        fieldDeclaration
        | propertyDeclaration
        | constructorDeclaration
        | operatorDeclaration
        | conversionDeclaration
        | methodDeclaration
      )
    ;
typeBody: NEWLINE INDENT whereClause* typeMember+ DEDENT;
valueTypeBody: NEWLINE INDENT whereClause* valueTypeMember+ DEDENT;
nestedTypeDeclaration
    : typeDeclaration
    | valueTypeDeclaration
    | enumDeclaration
    | contractDeclaration
    | exceptionDeclaration
    | attributeDeclaration
    ;
fieldDeclaration
    : visibility? STATIC? CONST? typeReference IDENTIFIER (EQUALS expression)? NEWLINE
    ;
propertyDeclaration
    : visibility? STATIC? RUNTIME? PROP typeReference IDENTIFIER COLON NEWLINE
      INDENT propertyAccessor+ DEDENT
    ;
propertyAccessor
    : visibility? GET (NEWLINE | COLON block)
    | visibility? SET (
        NEWLINE
        | LPAREN typeReference IDENTIFIER RPAREN COLON block
        | COLON block
      )
    ;
constructorDeclaration
    : visibility? implementationModifier* CONSTRUCTOR LPAREN parameterList? RPAREN (COLON block | NEWLINE)
    ;
destructorDeclaration
    : implementationModifier* DESTRUCTOR LPAREN RPAREN (COLON block | NEWLINE)
    ;
methodDeclaration
    : methodModifier* ACTION IDENTIFIER genericParameters? LPAREN parameterList? RPAREN (COLON block | NEWLINE)
    | methodModifier* typeReference IDENTIFIER genericParameters? LPAREN parameterList? RPAREN (COLON block | NEWLINE)
    ;
operatorDeclaration
    : methodModifier* typeReference OPERATOR overloadableOperator LPAREN parameterList RPAREN (COLON block | NEWLINE)
    ;
conversionDeclaration
    : methodModifier* (IMPLICIT | EXPLICIT) OPERATOR typeReference LPAREN parameter RPAREN (COLON block | NEWLINE)
    ;
overloadableOperator
    : PLUS | MINUS | STAR | SLASH | PERCENT | EQUAL | NOT_EQUAL
    | LESS_EQUAL | GREATER_EQUAL | LESS | GREATER
    | AMPERSAND | PIPE | CARET | EXCLAMATION | TILDE
    | LESS LESS | GREATER GREATER | GREATER GREATER GREATER
    | PLUS_PLUS | MINUS_MINUS | TRUE | FALSE
    ;

parameterList: parameter (COMMA parameter)*;
parameter: attributeUse* typeReference IDENTIFIER;

typeReference: baseTypeName genericArguments? (LBRACK RBRACK)* STAR*;
baseTypeName: primitiveType | qualifiedName;
primitiveType: BOOL | BYTE | SBYTE | SHORT | USHORT | INT | UINT | LONG | ULONG
    | FLOAT | DOUBLE | CHAR | STRING | OBJECT;

block: NEWLINE INDENT statement+ DEDENT;
statement
    : PASS NEWLINE
    | variableDeclaration NEWLINE
    | RETURN expression? NEWLINE
    | IF expression COLON block (ELIF expression COLON block)* (ELSE COLON block)?
    | WHILE expression COLON block
    | FOR IDENTIFIER IN expression COLON block
    | BREAK NEWLINE
    | CONTINUE NEWLINE
    | TRY COLON block (CATCH LPAREN typeReference IDENTIFIER RPAREN COLON block)+ (FINALLY COLON block)?
    | TRY COLON block FINALLY COLON block
    | RAISE expression NEWLINE
    | UNSAFE COLON block
    | PIN LPAREN variableDeclaration RPAREN COLON block
    | expression NEWLINE
    ;
variableDeclaration
    : CONST? (typeReference IDENTIFIER | IDENTIFIER) COLON_ASSIGN expression
    ;

expression: assignmentExpression;
assignmentExpression: conditionalExpression (assignmentOperator assignmentExpression)?;
assignmentOperator
    : EQUALS | PLUS EQUALS | MINUS EQUALS | STAR EQUALS | SLASH EQUALS
    | PERCENT EQUALS | AMPERSAND EQUALS | PIPE EQUALS | CARET EQUALS
    | LESS LESS EQUALS | GREATER GREATER EQUALS
    ;
conditionalExpression
    : nullCoalescingExpression (QUESTION expression COLON conditionalExpression)?
    ;
nullCoalescingExpression: logicalOrExpression (NULL_COALESCE logicalOrExpression)*;
logicalOrExpression: logicalAndExpression (OR_OR logicalAndExpression)*;
logicalAndExpression: bitwiseOrExpression (AND_AND bitwiseOrExpression)*;
bitwiseOrExpression: bitwiseXorExpression (PIPE bitwiseXorExpression)*;
bitwiseXorExpression: bitwiseAndExpression (CARET bitwiseAndExpression)*;
bitwiseAndExpression: equalityExpression (AMPERSAND equalityExpression)*;
equalityExpression: relationalExpression ((EQUAL | NOT_EQUAL) relationalExpression)*;
relationalExpression: rangeExpression ((LESS | LESS_EQUAL | GREATER | GREATER_EQUAL) rangeExpression)*;
rangeExpression: shiftExpression ((RANGE | RANGE_INCLUSIVE) shiftExpression)?;
shiftExpression: additiveExpression ((LESS LESS | GREATER GREATER | GREATER GREATER GREATER) additiveExpression)*;
additiveExpression: multiplicativeExpression ((PLUS | MINUS) multiplicativeExpression)*;
multiplicativeExpression: unaryExpression ((STAR | SLASH | PERCENT) unaryExpression)*;
unaryExpression
    : (PLUS | MINUS | EXCLAMATION | TILDE | AMPERSAND | STAR | PLUS_PLUS | MINUS_MINUS) unaryExpression
    | typeOperationExpression
    ;
typeOperationExpression: postfixExpression ((AS | IS) typeReference)*;
postfixExpression: primaryExpression postfixPart*;
postfixPart
    : DOT IDENTIFIER
    | LPAREN argumentList? RPAREN
    | LBRACK expression RBRACK
    | PLUS_PLUS
    | MINUS_MINUS
    ;
primaryExpression
    : literal
    | SELF
    | BASE
    | typeofExpression
    | newExpression
    | stackAllocationExpression
    | arrayLiteral
    | IDENTIFIER genericArguments?
    | LPAREN expression RPAREN
    ;
typeofExpression: TYPEOF LPAREN typeReference RPAREN;
newExpression: NEW baseTypeName genericArguments? (LPAREN argumentList? RPAREN | LBRACK expression RBRACK);
stackAllocationExpression: STACKALLOC baseTypeName genericArguments? LBRACK expression RBRACK;
arrayLiteral: LBRACK argumentList? RBRACK;
argumentList: expression (COMMA expression)*;
literal
    : INTEGER_LITERAL
    | FLOAT_LITERAL
    | STRING_LITERAL
    | TRIPLE_STRING_LITERAL
    | CHARACTER_LITERAL
    | TRUE
    | FALSE
    | NULL
    ;
