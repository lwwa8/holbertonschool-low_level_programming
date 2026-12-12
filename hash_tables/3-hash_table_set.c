#include <stdlib.h>
#include <string.h>
#include "hash_tables.h"

/**
 * hash_table_set - Adds or updates an element in the hash table
 * @ht: The hash table
 * @key: The key, cannot be an empty string
 * @value: The value associated with the key, duplicated
 *
 * Return: 1 if it succeeded, 0 otherwise
 */
int hash_table_set(hash_table_t *ht, const char *key, const char *value)
{
	unsigned long int idx;
	hash_node_t *node;
	char *dup;

	if (ht == NULL || key == NULL || *key == '\0' || value == NULL)
		return (0);
	dup = strdup(value);
	if (dup == NULL)
		return (0);
	idx = key_index((const unsigned char *)key, ht->size);
	for (node = ht->array[idx]; node != NULL; node = node->next)
	{
		if (strcmp(node->key, key) == 0)
		{
			free(node->value);
			node->value = dup;
			return (1);
		}
	}
	node = malloc(sizeof(hash_node_t));
	if (node == NULL)
	{
		free(dup);
		return (0);
	}
	node->key = strdup(key);
	if (node->key == NULL)
	{
		free(dup);
		free(node);
		return (0);
	}
	node->value = dup;
	node->next = ht->array[idx];
	ht->array[idx] = node;
	return (1);
}
