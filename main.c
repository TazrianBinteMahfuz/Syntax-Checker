#include <stdio.h>
#include <string.h>
#include <ctype.h>

#define MAX_LINE_LEN 1000
#define MAX_VARIABLES 100

void check_syntax(FILE *file);
void check_variable_declarations_and_usage(const char *line, int line_num);
int is_valid_variable_char(char c);
int is_standard_function_or_keyword(const char *token);
void check_parentheses(const char *line, int line_num);
void check_braces(const char *line, int line_num);
void check_semicolon(const char *line, int line_num);
void check_keywords(const char *line, int line_num);
void check_invalid_expressions(const char *line, int line_num);

char declared_variables[MAX_VARIABLES][MAX_LINE_LEN];
int declared_variable_count = 0;
int brace_balance = 0;
int if_found = 0;
int error_found = 0;

int main() {
    char file_name[100];
    FILE *file;

    // Get the source file name from the user
    printf("Enter the path to the source code file: ");
    scanf("%s", file_name);

    // Open the file in read mode
    file = fopen(file_name, "r");

    if (file == NULL) {
        printf("Error: Could not open file %s\n", file_name);
        return 1;
    }


    check_syntax(file);


    if (!error_found) {
        printf("No syntax errors found in the source code.\n");
    }

    // Close the file
    fclose(file);

    return 0;
}

// Function to check syntax line by line
void check_syntax(FILE *file) {
    char line[MAX_LINE_LEN];
    int line_num = 0;

    // Read each line from the file
    while (fgets(line, sizeof(line), file)) {
        line_num++;

        // Check for parentheses balance
        check_parentheses(line, line_num);

        // Check for braces balance
        check_braces(line, line_num);

        // Check for missing semicolon
        check_semicolon(line, line_num);

        // Check for proper keyword usage (if, else, while, for)
        check_keywords(line, line_num);

        // Check for invalid arithmetic expressions
        check_invalid_expressions(line, line_num);  // Added call to check invalid expressions

        // Check for variable declarations and undeclared variable usage
        check_variable_declarations_and_usage(line, line_num);
    }

    // Check final brace balance at the end of the file
    if (brace_balance > 0) {
        printf("Error: Unmatched opening brace(s) in the file.\n");
        error_found = 1;
    } else if (brace_balance < 0) {
        printf("Error: Unmatched closing brace(s) in the file.\n");
        error_found = 1;
    }
}

// Function to check for unmatched parentheses
void check_parentheses(const char *line, int line_num) {
    int open_parens = 0;
    for (int i = 0; line[i] != '\0'; i++) {
        if (line[i] == '(') {
            open_parens++;
        } else if (line[i] == ')') {
            open_parens--;
        }

        // If we close more parentheses than we've opened
        if (open_parens < 0) {
            printf("Error: Missiing opening parenthesis on line %d\n", line_num);
            open_parens = 0;  // Reset to avoid cascading errors
            error_found = 1;  // Mark an error was found
        }
    }

    // If there are unmatched opening parentheses (error will be checked across lines)
    if (open_parens > 0) {
        printf("Error: Missing closing parenthesis on line %d\n", line_num);
        error_found = 1;  // Mark an error was found
    }
}

// Function to check for unmatched braces
void check_braces(const char *line, int line_num) {
    for (int i = 0; line[i] != '\0'; i++) {
        if (line[i] == '{') {
            brace_balance++;
        } else if (line[i] == '}') {
            brace_balance--;
            if (brace_balance < 0) {
                printf("Error: Unmatched closing brace on line %d\n", line_num);
                brace_balance = 0;  // Reset to avoid cascading errors
                error_found = 1;  // Mark an error was found
            }
        }
    }
}

// Function to check for missing semicolon at the end of a line
void check_semicolon(const char *line, int line_num) {
    int len = strlen(line);

    // Skip empty lines and lines that contain only braces or comments
    if (len > 0 && line[0] != '/' && line[0] != '\n') {
        // Trim trailing spaces and tabs
        int i = len - 1;
        while (i >= 0 && (isspace(line[i]) || line[i] == '\n')) {
            i--;
        }

        // Skip lines that end with '}' or '{' as they do not require a semicolon
        if (i >= 0 && line[i] != ';' && line[i] != '{' && line[i] != '}') {
            printf("Error: Missing semicolon on line %d\n", line_num);
            error_found = 1;  // Mark an error was found
        }
    }
}

// Function to check for proper keyword usage (if, else, while, for)
void check_keywords(const char *line, int line_num) {
    // Check for 'if'
    if (strstr(line, "if")) {
        if (strchr(line, '(')) {
            if_found = 1;  // Correct 'if' statement found
        } else {
            printf("Error: 'if' statement missing parentheses on line %d\n", line_num);
            error_found = 1;  // Mark an error was found
        }
    }

    // Check for 'else'
    if (strstr(line, "else")) {
        if (if_found) {
            if_found = 0;  // Reset as 'else' matched the previous 'if'
        } else {
            printf("Error: 'else' without matching 'if' on line %d\n", line_num);
            error_found = 1;  // Mark an error was found
        }
    }

    // Check for 'while' and 'for' (ensure they have parentheses)
    if (strstr(line, "while") && !strchr(line, '(')) {
        printf("Error: 'while' statement missing parentheses on line %d\n", line_num);
        error_found = 1;  // Mark an error was found
    }
    if (strstr(line, "for") && !strchr(line, '(')) {
        printf("Error: 'for' statement missing parentheses on line %d\n", line_num);
        error_found = 1;  // Mark an error was found
    }
}


void check_invalid_expressions(const char *line, int line_num) {
    int i = 0;
    int inside_assignment = 0; // Flag to track if we're in the right-hand side of an assignment
    int operand_found = 0;     // Tracks if an operand has been found
    int operator_found = 0;    // Tracks if an operator has been found

    // Iterate through the line
    while (line[i] != '\0') {
        // Skip whitespace
        while (isspace(line[i])) {
            i++;
        }

        // Detect assignment operator '=' to start checking the right-hand side
        if (line[i] == '=') {
            inside_assignment = 1;
            i++;
            continue;
        }

        // If we are on the right-hand side of an assignment
        if (inside_assignment) {
            // Check for valid operands (variables or numbers)
            if (isalnum(line[i]) || line[i] == '_') {
                // If there was already an operand without an operator in between, it's invalid
                if (operand_found && !operator_found) {
                    printf("Error: Invalid expression (missing operator between operands) on line %d\n", line_num);
                    error_found = 1;
                    return;
                }
                operand_found = 1;
                operator_found = 0; // Reset operator_found since an operand is found
                // Skip over the current operand
                while (isalnum(line[i]) || line[i] == '_') {
                    i++;
                }
            }
            // Check for operators
            else if (strchr("+-*/%", line[i])) {
                // Check for consecutive operators (e.g., ++ or --)
                if (line[i] == '+' || line[i] == '-') {
                    if (line[i] == line[i + 1]) {
                        i += 2; // Skip the `++` or `--`
                        operator_found = 1; // Allow consecutive operators
                        continue;
                    }
                }

                // If an operator is found without a preceding operand, it's valid only if it's the first operator
                if (!operand_found && !operator_found) {
                    operator_found = 1;   // Mark that an operator has been found
                    i++; // Move past the operator
                    continue;
                }

                // If the operator is valid and follows an operand
                if (operand_found) {
                    operator_found = 1;   // Mark that an operator has been found
                    operand_found = 0;    // Reset operand_found since we now expect another operand
                    i++; // Move past the operator
                    continue;
                }

                // Invalid operator usage
                printf("Error: Invalid expression (operator '%c' without operand) on line %d\n", line[i], line_num);
                error_found = 1;
                return;
            }
            // End of expression
            else if (line[i] == ';') {
                if (operator_found) {
                    // If the last operator is missing an operand
                    printf("Error: Invalid expression (operator without operand) on line %d\n", line_num);
                    error_found = 1;
                    return;
                }
                break; // End the line processing
            }
            // Handle invalid characters
            else {
                printf("Error: Invalid character '%c' in expression on line %d\n", line[i], line_num);
                error_found = 1;
                return;
            }
        } else {
            i++; // Move to the next character if not in an assignment
        }
    }

    // If the last operator is missing an operand
    if (operator_found) {
        printf("Error: Invalid expression (operator without operand) on line %d\n", line_num);
        error_found = 1;
    }
}


// Function to check for variable declarations and undeclared variable usage
void check_variable_declarations_and_usage(const char *line, int line_num) {
    // Check for variable declarations (int, float, char, etc.)
    if (strstr(line, "int") || strstr(line, "float") || strstr(line, "char")) {
        char *token = strtok((char *)line, " ,;\n");

        while (token != NULL) {
            if (strcmp(token, "int") == 0 || strcmp(token, "float") == 0 || strcmp(token, "char") == 0) {
                token = strtok(NULL, " ,;\n");  // Move to variable name
                strcpy(declared_variables[declared_variable_count++], token);  // Store declared variable
            }
            token = strtok(NULL, " ,;\n");
        }
    }

    // Check for undeclared variables in expressions
    char *token = strtok((char *)line, " ,();\n");
    while (token != NULL) {
        // Skip keywords like 'int', 'if', etc., and operators
        if (strcmp(token, "int") == 0 || strcmp(token, "float") == 0 || strcmp(token, "char") == 0 ||
            strcmp(token, "if") == 0 || strcmp(token, "for") == 0 || strcmp(token, "=") == 0) {
            token = strtok(NULL, " ,();\n");
            continue;
        }

        // Ignore standard functions like 'printf', 'scanf', 'return', etc.
        if (is_standard_function_or_keyword(token)) {
            token = strtok(NULL, " ,();\n");
            continue;
        }

        // Check if it's a variable (must start with a valid variable character)
        if (is_valid_variable_char(token[0])) {
            int found = 0;
            for (int i = 0; i < declared_variable_count; i++) {
                if (strcmp(declared_variables[i], token) == 0) {
                    found = 1;
                    break;
                }
            }
            if (!found) {
                printf("Error: Undeclared variable '%s' used on line %d\n", token, line_num);
                error_found = 1;
            }
        }

        token = strtok(NULL, " ,();\n");
    }
}

// Function to check if a character is valid in a variable name
int is_valid_variable_char(char c) {
    return isalpha(c) || c == '_';
}

// Function to check if a token is a standard function or keyword (e.g., printf, scanf, return, etc.)
int is_standard_function_or_keyword(const char *token) {
    const char *standard_functions[] = {"printf", "scanf", "malloc", "free", "strlen", "strcpy", "return"};
    int num_standard_functions = sizeof(standard_functions) / sizeof(standard_functions[0]);

    for (int i = 0; i < num_standard_functions; i++) {
        if (strcmp(token, standard_functions[i]) == 0) {
            return 1;  // It's a standard function or keyword
        }
    }

    return 0;  // Not a standard function or keyword
}
