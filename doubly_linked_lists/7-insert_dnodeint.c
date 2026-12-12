#include <stdlib.h>
#include "lists.h"

/**
 * insert_dnodeint_at_index - Inserts a new node at a given position
 * @h: Address of the pointer to the head of the list
 * @idx: Index where the new node should be added, starting from 0
 * @n: Value of the new node
 *
 * Return: Address of the new node, or NULL if it failed
 */
dlistint_t *insert_dnodeint_at_index(dlistint_t **h, unsigned int idx, int n)
{
	dlistint_t *cur, *node;
	unsigned int i = 0;

	if (h == NULL)
		return (NULL);
	if (idx == 0)
		return (add_dnodeint(h, n));
	cur = *h;
	while (cur != NULL && i < idx - 1)
	{
		cur = cur->next;
		i++;
	}
	if (cur == NULL)
		return (NULL);
	if (cur->next == NULL)
		return (add_dnodeint_end(h, n));
	node = malloc(sizeof(dlistint_t));
	if (node == NULL)
		return (NULL);
	node->n = n;
	node->prev = cur;
	node->next = cur->next;
	cur->next->prev = node;
	cur->next = node;
	return (node);
}
