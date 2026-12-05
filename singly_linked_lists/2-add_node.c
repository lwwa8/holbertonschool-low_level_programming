#include <stdlib.h>
#include <string.h>
#include "lists.h"

/**
 * add_node - Adds a new node at the beginning of a list_t list
 * @head: Address of the pointer to the head of the list
 * @str: String to duplicate into the new node
 *
 * Return: Address of the new element, or NULL if it failed
 */
list_t *add_node(list_t **head, const char *str)
{
	list_t *node;
	unsigned int len = 0;

	if (head == NULL)
		return (NULL);
	node = malloc(sizeof(list_t));
	if (node == NULL)
		return (NULL);
	node->str = strdup(str);
	if (str != NULL && node->str == NULL)
	{
		free(node);
		return (NULL);
	}
	while (str != NULL && str[len] != '\0')
		len++;
	node->len = len;
	node->next = *head;
	*head = node;
	return (node);
}
