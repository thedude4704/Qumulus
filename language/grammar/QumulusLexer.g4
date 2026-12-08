lexer grammar QumulusLexer;

tokens { INDENT, DEDENT }

UNIT: 'unit';
IMPORT: 'import';
AS: 'as';
TYPE: 'type';
VALT: 'valt';
ENUM: 'enum';
HASBASE: 'hasbase';
CONTRACT: 'contract';
EXCEPTION: 'exception';
ATTR: 'attr';
INHERITS: 'inherits';
IMPLEMENTS: 'implements';
WHERE: 'where';
PUB: 'pub';
PRIV: 'priv';
INTERNAL: 'internal';
STATIC: 'static';
ABSTRACT: 'abstract';
VIRTUAL: 'virtual';
OVERRIDE: 'override';
RUNTIME: 'runtime';
EXTERN: 'extern';
UNSAFE: 'unsafe';
ACTION: 'action';
CONSTRUCTOR: 'constructor';
DESTRUCTOR: 'destructor';
PROP: 'prop';
GET: 'get';
SET: 'set';
OPERATOR: 'operator';
IMPLICIT: 'implicit';
EXPLICIT: 'explicit';
CONST: 'const';
RETURN: 'return';
IF: 'if';
ELIF: 'elif';
ELSE: 'else';
WHILE: 'while';
FOR: 'for';
IN: 'in';
BREAK: 'break';
CONTINUE: 'continue';
TRY: 'try';
CATCH: 'catch';
FINALLY: 'finally';
RAISE: 'raise';
PIN: 'pin';
STACKALLOC: 'stackalloc';
PASS: 'pass';
SELF: 'self';
BASE: 'base';
NULL: 'null';
TRUE: 'true';
FALSE: 'false';
IS: 'is';
NEW: 'new';
TYPEOF: 'typeof';
BOOL: 'bool';
BYTE: 'byte';
SBYTE: 'sbyte';
SHORT: 'short';
USHORT: 'ushort';
INT: 'int';
UINT: 'uint';
LONG: 'long';
ULONG: 'ulong';
FLOAT: 'float';
DOUBLE: 'double';
CHAR: 'char';
STRING: 'string';
OBJECT: 'object';

RANGE_INCLUSIVE: '..=';
COLON_ASSIGN: ':=';
EQUAL: '==';
NOT_EQUAL: '!=';
LESS_EQUAL: '<=';
GREATER_EQUAL: '>=';
AND_AND: '&&';
OR_OR: '||';
NULL_COALESCE: '??';
RANGE: '..';
PLUS_PLUS: '++';
MINUS_MINUS: '--';

COLON: ':';
COMMA: ',';
DOT: '.';
AT: '@';
LPAREN: '(';
RPAREN: ')';
LBRACK: '[';
RBRACK: ']';
LBRACE: '{';
RBRACE: '}';
PLUS: '+';
MINUS: '-';
STAR: '*';
SLASH: '/';
PERCENT: '%';
EQUALS: '=';
LESS: '<';
GREATER: '>';
AMPERSAND: '&';
PIPE: '|';
CARET: '^';
TILDE: '~';
QUESTION: '?';
EXCLAMATION: '!';

FLOAT_LITERAL
    : DIGITS '.' DIGITS EXPONENT? [fFdD]?
    | DIGITS EXPONENT [fFdD]?
    | DIGITS [fFdD]
    ;
INTEGER_LITERAL
    : '0' [xX] HEX_DIGITS [uUlL]*
    | '0' [bB] BINARY_DIGITS [uUlL]*
    | DIGITS [uUlL]*
    ;
TRIPLE_STRING_LITERAL: '"""' .*? '"""';
STRING_LITERAL: '"' ('\\' . | ~["\\\r\n])* '"';
CHARACTER_LITERAL: '\'' ('\\' . | ~['\\\r\n]) '\'';
UNCLOSED_TRIPLE_STRING: '"""' .*? EOF;
UNCLOSED_STRING: '"' ('\\' . | ~["\\\r\n])*;
UNCLOSED_CHARACTER: '\'' ('\\' . | ~['\\\r\n])*;
IDENTIFIER: [A-Za-z_] [A-Za-z_0-9]*;
NEWLINE: '\r'? '\n';
WHITESPACE: [ \t]+ -> channel(HIDDEN);
COMMENT: '#' ~[\r\n]* -> channel(HIDDEN);
INVALID_CHARACTER: .;

fragment DIGIT: [0-9];
fragment DIGITS: DIGIT ('_'? DIGIT)*;
fragment HEX_DIGITS: [0-9a-fA-F] ('_'? [0-9a-fA-F])*;
fragment BINARY_DIGITS: [01] ('_'? [01])*;
fragment EXPONENT: [eE] [+-]? DIGITS;
