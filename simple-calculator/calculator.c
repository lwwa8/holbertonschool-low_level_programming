#include <stdio.h>

/**
 * print_menu - Prints the calculator menu and the choice prompt
 */
void print_menu(void)
{
	printf("1) Add\n");
	printf("2) Subtract\n");
	printf("3) Multiply\n");
	printf("4) Divide\n");
	printf("0) Quit\n");
	printf("Choice: ");
}

/**
 * read_operands - Reads two integer operands from the user
 * @a: Pointer where the first operand is stored
 * @b: Pointer where the second operand is stored
 *
 * Return: 1 if both operands were read, 0 otherwise
 */
int read_operands(int *a, int *b)
{
	printf("A: ");
	if (scanf("%d", a) != 1)
		return (0);
	printf("B: ");
	if (scanf("%d", b) != 1)
		return (0);
	return (1);
}

/**
 * main - Interactive terminal calculator
 *
 * Return: Always 0
 */
int main(void)
{
	int choice, a, b;

	printf("Simple Calculator\n");
	while (1)
	{
		print_menu();
		if (scanf("%d", &choice) != 1)
			break;
		if (choice == 0)
			break;
		if (choice < 0 || choice > 4)
		{
			printf("Invalid choice\n");
			continue;
		}
		if (!read_operands(&a, &b))
			break;
		if (choice == 1)
			printf("Result: %d\n", a + b);
		else if (choice == 2)
			printf("Result: %d\n", a - b);
		else if (choice == 3)
			printf("Result: %d\n", a * b);
		else if (b == 0)
			printf("Error: division by zero\n");
		else
			printf("Result: %d\n", a / b);
	}
	printf("Bye!\n");
	return (0);
}
