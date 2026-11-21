#include <stdlib.h>
#include "dog.h"

/**
 * _copy - Allocates and returns a copy of a string
 * @s: The string to copy
 *
 * Return: Pointer to the copy, or NULL on failure
 */
static char *_copy(char *s)
{
	char *c;
	int len = 0, i;

	if (s == NULL)
		return (NULL);
	while (s[len])
		len++;
	c = malloc(len + 1);
	if (c == NULL)
		return (NULL);
	for (i = 0; i <= len; i++)
		c[i] = s[i];
	return (c);
}

/**
 * new_dog - Creates a new dog
 * @name: Name of the dog
 * @age: Age of the dog
 * @owner: Owner of the dog
 *
 * Return: Pointer to the new dog, or NULL on failure
 */
dog_t *new_dog(char *name, float age, char *owner)
{
	dog_t *d;

	d = malloc(sizeof(dog_t));
	if (d == NULL)
		return (NULL);
	d->name = _copy(name);
	if (name != NULL && d->name == NULL)
	{
		free(d);
		return (NULL);
	}
	d->owner = _copy(owner);
	if (owner != NULL && d->owner == NULL)
	{
		free(d->name);
		free(d);
		return (NULL);
	}
	d->age = age;
	return (d);
}
