#include <stdlib.h>
#include "main.h"

/**
 * string_nconcat - Concatenates s1 and the first n bytes of s2
 * @s1: First string (NULL is treated as empty)
 * @s2: Second string (NULL is treated as empty)
 * @n: Maximum number of bytes of s2 to use
 *
 * Return: Pointer to the new string, or NULL on failure
 */
char *string_nconcat(char *s1, char *s2, unsigned int n)
{
	char *res;
	unsigned int len1 = 0, len2 = 0, i, j;

	if (s1 == NULL)
		s1 = "";
	if (s2 == NULL)
		s2 = "";
	while (s1[len1])
		len1++;
	while (s2[len2])
		len2++;
	if (n > len2)
		n = len2;
	res = malloc(sizeof(char) * (len1 + n + 1));
	if (res == NULL)
		return (NULL);
	for (i = 0; i < len1; i++)
		res[i] = s1[i];
	for (j = 0; j < n; j++)
		res[i + j] = s2[j];
	res[i + j] = '\0';
	return (res);
}
