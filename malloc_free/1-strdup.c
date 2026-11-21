#include <stdlib.h>
#include "main.h"

/**
 * _strdup - Returns a pointer to a newly allocated copy of a string
 * @str: The string to duplicate
 *
 * Return: Pointer to the copy, or NULL if str is NULL or on failure
 */
char *_strdup(char *str)
{
	char *dup;
	int len = 0, i;

	if (str == NULL)
		return (NULL);
	while (str[len])
		len++;
	dup = malloc(sizeof(char) * (len + 1));
	if (dup == NULL)
		return (NULL);
	for (i = 0; i <= len; i++)
		dup[i] = str[i];
	return (dup);
}
