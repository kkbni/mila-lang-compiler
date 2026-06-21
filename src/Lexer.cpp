#include "Lexer.hpp"

/**
 * @brief Function to return the next token from standard input
 *
 * the variable 'm_IdentifierStr' is set there in case of an identifier,
 * the variable 'm_NumVal' is set there in case of a number.
 */
int Lexer::gettok()
{
    while( isspace(m_LastChar) ) // skip spaces
        m_LastChar = getchar();

    if( isalpha(m_LastChar) ) { // keywords / identifiers -> [a-zA-Z][a-zA-Z0-9]*
        m_IdentifierStr = m_LastChar;
        while( isalnum(m_LastChar = getchar()) )
            m_IdentifierStr += m_LastChar;

        // keywords
        if( m_IdentifierStr == "begin" ) return tok_begin;
        if( m_IdentifierStr == "end" ) return tok_end;
        if( m_IdentifierStr == "const" ) return tok_const;
        if( m_IdentifierStr == "procedure" ) return tok_procedure;
        if( m_IdentifierStr == "forward" ) return tok_forward;
        if( m_IdentifierStr == "function" ) return tok_function;
        if( m_IdentifierStr == "if" ) return tok_if;
        if( m_IdentifierStr == "then" ) return tok_then;
        if( m_IdentifierStr == "else" ) return tok_else;
        if( m_IdentifierStr == "program" ) return tok_program;
        if( m_IdentifierStr == "while" ) return tok_while;
        if( m_IdentifierStr == "exit" ) return tok_exit;
        if( m_IdentifierStr == "var" ) return tok_var;
        if( m_IdentifierStr == "integer" ) return tok_integer;
        if( m_IdentifierStr == "for" ) return tok_for;
        if( m_IdentifierStr == "do" ) return tok_do;

        // 2-character operators
        if( m_IdentifierStr == "or" ) return tok_or;

        // 3-character operators (keywords)
        if( m_IdentifierStr == "mod" ) return tok_mod;
        if( m_IdentifierStr == "div" ) return tok_div;
        if( m_IdentifierStr == "not" ) return tok_not;
        if( m_IdentifierStr == "and" ) return tok_and;
        if( m_IdentifierStr == "xor" ) return tok_xor;

        // keywords in for loop
        if( m_IdentifierStr == "to" ) return tok_to;
        if( m_IdentifierStr == "downto" ) return tok_downto;

        // keywords for array
        if( m_IdentifierStr == "array" ) return tok_array;

        /// added features:
        // types:
        if( m_IdentifierStr == "boolean" ) return tok_boolean;
        if( m_IdentifierStr == "real" ) return tok_real;

        // break & continue:
        if( m_IdentifierStr == "break" ) return tok_break;
        if( m_IdentifierStr == "continue" ) return tok_continue;

        return tok_identifier; // identifier
    }

    // Number -> decimal, octal, and hexadecimal
    if( isdigit(m_LastChar) || m_LastChar == '$' || m_LastChar == '&' ) {
        std::string numStr;
        int base = 10; // default

        if( m_LastChar == '$' ) { // hex
            base = 16;
            m_LastChar = getchar(); // eat $

            if( !isxdigit(m_LastChar) )
                return tok_eof;

            while( isxdigit(m_LastChar) ) {
                numStr += m_LastChar;
                m_LastChar = getchar();
            }
        }
        else if( m_LastChar == '&' ) { // octal
            base = 8;
            m_LastChar = getchar(); // eat &

            if( m_LastChar < '0' || m_LastChar > '7' )
                return tok_eof;

            while( m_LastChar >= '0' && m_LastChar <= '7' ) {
                numStr += m_LastChar;
                m_LastChar = getchar();
            }
        }
        else { // decimal / real
            while( isdigit(m_LastChar) ) {
                numStr += m_LastChar;
                m_LastChar = getchar();
            }
            if( m_LastChar == '.' ) { // real
                numStr += m_LastChar;
                m_LastChar = getchar(); // eat '.'

                while( isdigit(m_LastChar) ) {
                    numStr += m_LastChar;
                    m_LastChar = getchar();
                }
                m_RealVal = strtod(numStr.c_str(), nullptr);
                return tok_real_num;
            }
        }
        m_NumVal = strtol(numStr.c_str(), nullptr, base);
        return tok_number;
    }

    // 2-character operators (non alpha)
    if( m_LastChar == '<' ) {
        m_LastChar = getchar();
        if( m_LastChar == '>' ) {
            m_LastChar = getchar();
            return tok_notequal;
        }
        if( m_LastChar == '=' ) {
            m_LastChar = getchar();
            return tok_lessequal;
        }
        return '<';
    }
    if( m_LastChar == '>' ) {
        m_LastChar = getchar();
        if( m_LastChar == '=' ) {
            m_LastChar = getchar();
            return tok_greaterequal;
        }
        return '>';
    }
    if( m_LastChar == ':' ) {
        m_LastChar = getchar();
        if( m_LastChar == '=' ) {
            m_LastChar = getchar();
            return tok_assign;
        }
        return ':';
    }

    // Comment until end of line
    if( m_LastChar == '#' ) {
        do m_LastChar = getchar();
        while (m_LastChar != EOF && m_LastChar != '\n' && m_LastChar != '\r');

        if (m_LastChar != EOF) return gettok();
    }

    // EOF
    if( m_LastChar == EOF )
        return tok_eof;

    // otherwise return ascii of the char
    int thisChar = m_LastChar;
    m_LastChar = getchar();
    return thisChar;
}

