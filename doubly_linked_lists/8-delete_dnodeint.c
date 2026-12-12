#include <stdlib.h>
#include "lists.h"

/**
 * delete_dnodeint_at_index - Deletes the node at a given index
 * @head: Address of the pointer to the head of the list
 * @index: Index of the node to delete, starting from 0
 *
 * Return: 1 if it succeeded, -1 if it failed
 */
int delete_dnodeint_at_index(dlistint_t **head, unsigned int index)
{
	dlistint_t *cur;
	unsigned int i = 0;

	if (head == NULL || *head == NULL)
		return (-1);
	cur = *head;
	while (cur != NULL && i < index)
	{
		cur = cur->next;
		i++;
	}
	if (cur == NULL)
		return (-1);
	if (cur->prev != NULL)
		cur->prev->next = cur->next;
	else
		*head = cur->next;
	if (cur->next != NULL)
		cur->next->prev = cur->prev;
	free(cur);
	return (1);
}
