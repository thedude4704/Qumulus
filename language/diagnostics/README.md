# Qumulus Diagnostics

The Phase 2 frontend reports lexical and indentation errors in `QM1000–QM1999` and parser errors in `QM2000–QM2999`. Diagnostics include a severity, message, source file, 1-based line/column positions, and UTF-8 byte-based offsets.

Current frontend mappings include invalid characters (`QM1001`), leading tabs (`QM1002`), inconsistent dedentation (`QM1003`), unterminated literals (`QM1004`), unexpected tokens (`QM2001`), missing colons (`QM2002`), missing indented blocks (`QM2003`), and missing unit declarations (`QM2004`).
