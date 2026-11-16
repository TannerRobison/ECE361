// balance.c: checks that the brackets on standard input are balanced.
//
//  Usage: ./balance < file
//
//  Reads one character at a time, pushes each '(', '[' and '{', and pops for
//  each ')', ']' and '}'. Every bracket counts, also in comments and strings.
//  Stops at the first error and prints exactly one line; lines and columns
//  count from 1:
//
//      balanced: 6 pairs, deepest 3                    exit status 0
//      line 1, column 8: found ')', expected ']'       exit status 1
//      line 1, column 12: found ')', nothing open      exit status 1
//      end of input: 2 still open, innermost '('       exit status 1
//
//  ECE 361, Fall 2026, HW7. Tanner Robison.

#include <stdbool.h>
#include <stdio.h>

#include "istack.h"

static bool is_opening_bracket(int character)
{
	return character == '(' || character == '[' || character == '{';
}

static bool is_closing_bracket(int character)
{
	return character == ')' || character == ']' || character == '}';
}

// returns the closing bracket that matches opening_bracket, or 0 if it is not
//  '(', '[' or '{'
static int closing_bracket_for(int opening_bracket)
{
	switch (opening_bracket) {
	case '(':
		return ')';
	case '[':
		return ']';
	case '{':
		return '}';
	default:
		return 0;
	}
}

// reads standard input to the end or to the first error, using open_brackets
//  for the brackets not yet closed, and prints the one line of the result.
//  returns the exit status: 0 if balanced, 1 otherwise
static int check_brackets(istack_t *open_brackets)
{
	size_t line = 1;
	size_t column = 0;
	size_t pairs = 0;
	size_t deepest = 0;
	int character;

	while ((character = getchar()) != EOF) {
		if (character == '\n') {
			line++;
			column = 0;
			continue;
		}
		column++;

		if (is_opening_bracket(character)) {
			if (istack_push(open_brackets, character) != 0) {
				fprintf(stderr, "balance: out of memory\n");
				return 1;
			}
			if (istack_count(open_brackets) > deepest) {
				deepest = istack_count(open_brackets);
			}
		} else if (is_closing_bracket(character)) {
			int opening_bracket;
			if (istack_pop(open_brackets, &opening_bracket) != 0) {
				printf("line %zu, column %zu: found '%c', nothing open\n",
				       line, column, character);
				return 1;
			}
			int expected_bracket = closing_bracket_for(opening_bracket);
			if (character != expected_bracket) {
				printf("line %zu, column %zu: found '%c', expected '%c'\n",
				       line, column, character, expected_bracket);
				return 1;
			}
			pairs++;
		}
	}

	// getchar returns EOF on a read error too, not only at the end of input
	if (ferror(stdin)) {
		fprintf(stderr, "balance: cannot read standard input\n");
		return 1;
	}

	if (!istack_is_empty(open_brackets)) {
		int innermost_bracket;
		istack_peek(open_brackets, &innermost_bracket);
		printf("end of input: %zu still open, innermost '%c'\n",
		       istack_count(open_brackets), innermost_bracket);
		return 1;
	}

	printf("balanced: %zu pairs, deepest %zu\n", pairs, deepest);
	return 0;
}

int main(void)
{
	istack_t *open_brackets = istack_create();
	if (open_brackets == NULL) {
		fprintf(stderr, "balance: out of memory\n");
		return 1;
	}

	// check_brackets returns on every path, so this one destroy frees the
	//  stack on every path
	int exit_status = check_brackets(open_brackets);
	istack_destroy(open_brackets);
	return exit_status;
}
