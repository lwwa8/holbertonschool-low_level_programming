#include <stdlib.h>
#include <string.h>
#include "lists.h"

/**
 * add_node_end - Adds a new node at the end of a list_t list
 * @head: Address of the pointer to the head of the list
 * @str: String to duplicate into the new node
 *
 * Return: Address of the new element, or NULL if it failed
 */
list_t *add_node_end(list_t **head, const char *str)
{
	list_t *node, *last;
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
	node->next = NULL;
	if (*head == NULL)
	{
		*head = node;
		return (node);
	}
	last = *head;
	while (last->next != NULL)
		last = last->next;
	last->next = node;
	return (node);
}
