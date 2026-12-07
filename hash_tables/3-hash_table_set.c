#include <stdlib.h>
#include <string.h>
#include "hash_tables.h"

/**
 * make_node - creates a new node
 * @key: the key (duplicated)
 * @value: the value (already duplicated, ownership is taken)
 * @next: the node to link after the new one
 *
 * Return: pointer to the new node, or NULL if it failed
 */
static hash_node_t *make_node(const char *key, char *value, hash_node_t *next)
{
	hash_node_t *node;

	node = malloc(sizeof(hash_node_t));
	if (node == NULL)
		return (NULL);

	node->key = strdup(key);
	if (node->key == NULL)
	{
		free(node);
		return (NULL);
	}

	node->value = value;
	node->next = next;

	return (node);
}

/**
 * hash_table_set - adds or updates an element in a hash table
 * @ht: the hash table
 * @key: the key (cannot be an empty string)
 * @value: the value associated with the key (duplicated)
 *
 * Return: 1 if it succeeded, 0 otherwise
 */
int hash_table_set(hash_table_t *ht, const char *key, const char *value)
{
	hash_node_t *node;
	char *new_value;
	unsigned long int index;

	if (ht == NULL || key == NULL || *key == '\0' || value == NULL)
		return (0);

	new_value = strdup(value);
	if (new_value == NULL)
		return (0);

	index = key_index((const unsigned char *)key, ht->size);

	for (node = ht->array[index]; node != NULL; node = node->next)
	{
		if (strcmp(node->key, key) == 0)
		{
			free(node->value);
			node->value = new_value;
			return (1);
		}
	}

	node = make_node(key, new_value, ht->array[index]);
	if (node == NULL)
	{
		free(new_value);
		return (0);
	}

	ht->array[index] = node;

	return (1);
}
