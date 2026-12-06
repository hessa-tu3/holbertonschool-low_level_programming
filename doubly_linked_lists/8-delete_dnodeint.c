#include <stdlib.h>
#include "lists.h"

/**
 * delete_dnodeint_at_index - deletes the node at a given index
 * @head: address of the pointer to the first node
 * @index: index of the node to delete, starting from 0
 *
 * Return: 1 if it succeeded, -1 if it failed
 */
int delete_dnodeint_at_index(dlistint_t **head, unsigned int index)
{
	dlistint_t *cur;
	unsigned int i;

	if (head == NULL || *head == NULL)
		return (-1);

	cur = *head;
	for (i = 0; i < index && cur != NULL; i++)
		cur = cur->next;

	if (cur == NULL)
		return (-1);

	if (cur->prev == NULL)
		*head = cur->next;
	else
		cur->prev->next = cur->next;

	if (cur->next != NULL)
		cur->next->prev = cur->prev;

	free(cur);

	return (1);
}
