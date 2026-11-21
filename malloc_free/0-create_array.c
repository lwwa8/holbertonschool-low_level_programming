#include <stdlib.h>
#include "main.h"

/**
 * create_array - Creates an array of chars initialized with a char
 * @size: Size of the array
 * @c: Character to fill the array with
 *
 * Return: Pointer to the array, or NULL if size is 0 or on failure
 */
char *create_array(unsigned int size, char c)
{
	char *arr;
	unsigned int i;

	if (size == 0)
		return (NULL);
	arr = malloc(sizeof(char) * size);
	if (arr == NULL)
		return (NULL);
	for (i = 0; i < size; i++)
		arr[i] = c;
	return (arr);
}
